#!/usr/bin/env node
'use strict';

// Optional objdiff.json and raw MIPS ELF32 object generator for OB64 Decomp.
//
// target/*.o files are independently disassembled from the authenticated retail
// US Rev 0 baserom using spimdisasm (with per-scope symbol tables) and assembled
// by the pinned GNU MIPS assembler.
//
// base/*.o files are genuine unlinked compiler objects produced directly by
// KMC GCC 2.7.2 + GNU as (or SGI IDO 5.3 cc) from tracked src/ C sources, with
// real .text/.rodata/.data/.bss sections and .rel.text relocations.
//
// Only PURE_C units receive base_path by default (HYBRID_C and unreplaced ASM
// remain unmatched). objdiff GUI live rebuilds invoke this script with
// --build-base <base_obj_path> via custom_make / custom_args.

const crypto = require('crypto');
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync } = require('child_process');
const { loadAcceptedModel } = require('./lib/phase7_conventional');
const { resolveLocalTools } = require('./lib/local_tools');
const { loadCompilerProfiles } = require('./lib/compiler_profiles');
const { assertToolchainAvailable, loadToolchainConfig } = require('./lib/real_mips_toolchain');
const { classifySource, compilationInputBytes, SOURCE_CLASSES, tokenizeC } = require('./lib/source_policy');
const { mapConcurrent, defaultConcurrency } = require('./lib/parallel');

const ROOT = path.resolve(__dirname, '..');
const DEFAULT_OUT = path.join(ROOT, 'build', 'objdiff');
const DEFAULT_CONFIG = path.join(ROOT, 'objdiff.json');
const DEFAULT_STATE = path.join(ROOT, 'build', 'current', 'state.json');
const DEFAULT_ROM = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
const PHASE7_CONFIG_PATH = path.join(ROOT, 'config', 'phase7', 'conventional-build.json');
const PHASE8_CONFIG_PATH = path.join(ROOT, 'config', 'phase8', 'matching-c.json');
const LINKAGE_CONFIG_PATH = path.join(ROOT, 'config', 'matching-c-linkage.json');
const GROUPS_CONFIG_PATH = path.join(ROOT, 'config', 'matching-c-compilation-groups.json');
const TU_CONFIG_PATH = path.join(ROOT, 'config', 'translation-units.json');
const DISASM_WORKER_PATH = path.join(ROOT, 'tools', 'lib', 'objdiff_disasm.py');
const OBJDIFF_SCHEMA_URL = 'https://raw.githubusercontent.com/encounter/objdiff/main/config.schema.json';

const RESIDENT_SCOPES = new Set([
  'early-boot-linear',
  'boot-initialized-data-0003ddc0',
  'boot-resource-loader-0003f1b0',
  'cold-boot-loader-00040e80',
]);

// Mutually non-overlapping runtime co-resident overlay / load-slab partners
// derived from OB64's overlay memory map so cross-overlay calls disassemble
// with their real canonical function symbols rather than raw func_80XXXXXX.
const STAGE_MAP_CO_RESIDENT = ['ovl_02', 'ovl_03', 'ovl_07', 'ovl_08', 'ovl_09'];
const CO_RESIDENT_SCOPES = Object.freeze({
  ovl_02: ['ovl_03', 'ovl_07', 'ovl_08', 'ovl_09'],
  ovl_03: ['ovl_02', 'ovl_07', 'ovl_08', 'ovl_09', 'ovl_18', 'ovl18-table-loader-001c3300'],
  ovl_04: ['ovl_02', 'ovl_10', 'ovl_16'],
  ovl_06: ['ovl_03'],
  ovl_07: ['ovl_02', 'ovl_03', 'ovl_08', 'ovl_09'],
  ovl_08: ['ovl_02', 'ovl_03', 'ovl_07', 'ovl_09'],
  ovl_09: ['ovl_02', 'ovl_03', 'ovl_07', 'ovl_08'],
  ovl_10: ['ovl_12'],
  ovl_11: ['ovl_10', 'ovl_12', 'ovl_13'],
  ovl_12: ['ovl_10', 'ovl_11', 'ovl_13'],
  ovl_13: ['ovl_10', 'ovl_11', 'ovl_12'],
  ovl_14: ['ovl_10', 'ovl_12', 'resource-loader-00213b10', 'loader-dma-0029a4c0', 'resource-dispatcher-002a8d20', 'resource-dispatcher-002ae3c0'],
  ovl_16: ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_12', 'resource-loader-00213b10'],
  ovl_17: ['ovl_18', 'ovl18-table-loader-001c3300'],
  'cold-boot-loader-00079730': ['ovl_01'],
  'loader-dma-00087200': ['ovl_01', 'ovl_18', 'ovl18-table-loader-001c9050'],
  'ovl18-table-loader-001c3300': ['ovl_03', 'ovl_07', 'ovl_08', 'ovl_17', 'ovl_18'],
  'ovl18-table-loader-001c9050': ['ovl_17', 'ovl_18'],
  'resource-loader-00213b10': ['ovl_10', 'resource-loader-0022a280', 'ovl_12'],
  'resource-loader-0022a280': ['ovl_10', 'resource-loader-00213b10', 'ovl_12'],
  'cold-boot-loader-0023b220': ['ovl_10', 'resource-loader-00213b10', 'ovl_12'],
  'cold-boot-loader-002447a0': ['ovl_10', 'ovl_12'],
  'loader-dma-0029a4c0': ['ovl_04', 'ovl_10', 'ovl_12', 'ovl_14', 'resource-dispatcher-002a8d20', 'resource-dispatcher-002ae3c0'],
  'resource-dispatcher-00286bd0': ['ovl_10', 'ovl_12', 'ovl_14'],
  'resource-dispatcher-002a8d20': ['ovl_10', 'ovl_12', 'ovl_14', 'loader-dma-0029a4c0'],
  'resource-dispatcher-002ae3c0': ['ovl_10', 'ovl_12', 'ovl_14', 'loader-dma-0029a4c0'],
});

function coResidentScopesFor(scope) {
  if (CO_RESIDENT_SCOPES[scope]) return CO_RESIDENT_SCOPES[scope];
  if (scope.startsWith('scenario-loader-')) return STAGE_MAP_CO_RESIDENT;
  return [];
}

const MODULE_LABELS = {
  'early-boot-linear': 'Boot / OS / Core Lib',
  'boot-resource-loader-0003f1b0': 'Boot Res Loader',
  'cold-boot-loader-00040e80': 'Resident Core Engine',
  'cold-boot-loader-00071280': 'Cold Boot 071280',
  'cold-boot-loader-00079730': 'Cold Boot 079730',
  'loader-dma-00087200': 'Loader / DMA 087200',
  'cold-boot-loader-0023a3a0': 'Cold Boot 23A3A0',
  'cold-boot-loader-0023b220': 'Cold Boot 23B220',
  'cold-boot-loader-002447a0': 'Cold Boot 2447A0',
  'resource-loader-00213b10': 'Battle Engine 213B10',
  'resource-loader-0022a280': 'Battle Engine 22A280',
  'resource-dispatcher-00286bd0': 'Dispatcher 286BD0',
  'loader-dma-0029a4c0': 'Loader / DMA 29A4C0',
  'resource-dispatcher-002a8d20': 'Dispatcher 2A8D20',
  'resource-dispatcher-002ae3c0': 'Dispatcher 2AE3C0',
  'ovl18-table-loader-001c3300': 'Ovl18 Table 1C3300',
  'ovl18-table-loader-001c9050': 'Ovl18 Table 1C9050',
};

function moduleKeyForSlice(slice) {
  return slice.placementKind === 'overlay'
    ? `ovl_${String(slice.overlayDescriptorId).padStart(2, '0')}`
    : (slice.loadSlabId || slice.placementKind);
}

function moduleLabelForKey(key) {
  if (MODULE_LABELS[key]) return MODULE_LABELS[key];
  const sc = key.match(/^scenario-loader-([0-9a-f]{8})$/);
  if (sc) return `Scenario ${sc[1].slice(2).toUpperCase()}`;
  return key;
}

function sha256Hex(buffer) {
  return crypto.createHash('sha256').update(buffer).digest('hex').toLowerCase();
}

function sha256FileUpper(filePath) {
  return crypto.createHash('sha256').update(fs.readFileSync(filePath)).digest('hex').toUpperCase();
}

function toPosixRelative(fromDir, targetPath) {
  return path.relative(fromDir, targetPath).replace(/\\/g, '/');
}

function writeFileClean(filePath, content) {
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, content);
}

function pruneStaleObjects(rootDir, expectedAbsSet) {
  const root = path.resolve(rootDir);
  const expected = process.platform === 'win32'
    ? new Set([...expectedAbsSet].map((p) => p.toLowerCase()))
    : expectedAbsSet;

  function visit(file) {
    const stat = fs.lstatSync(file, { throwIfNoEntry: false });
    if (!stat || stat.isSymbolicLink()) return;
    if (stat.isDirectory()) {
      for (const child of fs.readdirSync(file)) visit(path.join(file, child));
      if (file !== root && fs.readdirSync(file).length === 0) fs.rmdirSync(file);
    } else if (file !== root && stat.isFile() && file.endsWith('.o')) {
      const key = process.platform === 'win32' ? file.toLowerCase() : file;
      if (!expected.has(key)) fs.unlinkSync(file);
    }
  }

  visit(root);
}

function atomicCopyFile(srcPath, destPath) {
  fs.mkdirSync(path.dirname(destPath), { recursive: true });
  const tmpPath = `${destPath}.tmp.${process.pid}.${Date.now()}`;
  try {
    fs.copyFileSync(srcPath, tmpPath);
    fs.renameSync(tmpPath, destPath);
  } catch (err) {
    try {
      if (fs.existsSync(tmpPath)) fs.unlinkSync(tmpPath);
    } catch (_) {
      // ignore cleanup error
    }
    throw err;
  }
}

function unitNameFromSource(sourcePath) {
  return sourcePath.replace(/^src\//, '').replace(/\.c$/i, '');
}

function unitNameFromAsm(partFile, fallbackName) {
  if (partFile) {
    return 'asm/' + partFile.replace(/^asm\/original\/rev0\//, '').replace(/\.s$/i, '');
  }
  return `asm/${fallbackName}`;
}

function loadToolchainAndProfiles() {
  const toolchainConfig = assertToolchainAvailable(loadToolchainConfig());
  const phase8Cfg = JSON.parse(fs.readFileSync(PHASE8_CONFIG_PATH, 'utf8'));
  const compilerProfiles = loadCompilerProfiles(phase8Cfg && phase8Cfg.compiler, {
    expectedProfile: 'us-rev0',
  });
  return { toolchainConfig, compilerProfiles, assemblerPath: toolchainConfig.assemblerAbs };
}

function makeSpaceFreeTempDir(prefix) {
  const base = process.env.OB64_IDO_TMPDIR ? path.resolve(process.env.OB64_IDO_TMPDIR) : os.tmpdir();
  const dir = fs.mkdtempSync(path.join(base, prefix));
  if (/\s/.test(dir)) {
    fs.rmSync(dir, { recursive: true, force: true });
    throw new Error(`IDO compilation requires a space-free temporary directory; got: ${dir}`);
  }
  return dir;
}

function idoEnvWithGnuBin(gnuBinDir) {
  const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
  const binDir = path.resolve(gnuBinDir);
  let pathKey = 'PATH';
  for (const key of Object.keys(env)) {
    if (key.toUpperCase() === 'PATH') {
      pathKey = key;
      break;
    }
  }
  env[pathKey] = env[pathKey] ? `${binDir}${path.delimiter}${env[pathKey]}` : binDir;
  return env;
}

// Compile a single tracked C unit directly from src/ + include/ into a raw,
// unlinked ELF32 big-endian MIPS .o file using the pinned compiler profile.
// Mechanically enforces PURE_C via source_policy unless allowHybrid is true.
function compileRawUnitObject({
  sourcePath,
  profileId = 'kmc-o2',
  outObjPath,
  allowHybrid = false,
  localTools,
  compilerProfiles,
  toolchainConfig,
  assemblerPath,
}) {
  const resolvedSource = path.isAbsolute(sourcePath)
    ? sourcePath
    : path.join(ROOT, ...sourcePath.split('/'));
  if (!fs.existsSync(resolvedSource)) {
    throw new Error(`Source file does not exist: ${sourcePath}`);
  }

  const classification = classifySource(sourcePath);
  if (classification.class !== SOURCE_CLASSES.PURE_C && !(allowHybrid && classification.class === SOURCE_CLASSES.HYBRID_C)) {
    throw new Error(
      `Source policy rejected ${sourcePath}: got ${classification.class} (only PURE_C is allowed for objdiff base objects)`
    );
  }
  const inputBytes = compilationInputBytes(classification);

  const profile = compilerProfiles.profilesById.get(profileId || compilerProfiles.defaultProfileId);
  if (!profile) {
    throw new Error(`Unknown compiler profile for ${sourcePath}: ${profileId}`);
  }

  if (profile.pipeline === 'kmc-cc1-as') {
    const cc1Path = localTools.compiler;
    if (!cc1Path || !fs.existsSync(cc1Path)) {
      throw new Error(`KMC compiler executable missing: ${cc1Path}`);
    }
    const cc1Sha = sha256FileUpper(cc1Path);
    if (cc1Sha !== profile.executableSha256) {
      throw new Error(`KMC compiler SHA-256 mismatch: expected ${profile.executableSha256}, got ${cc1Sha}`);
    }
    const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-objdiff-kmc-'));
    try {
      const tmpIn = path.join(tmpDir, 'unit.i');
      const tmpAsm = path.join(tmpDir, 'unit.s');
      const tmpObj = path.join(tmpDir, 'unit.o');
      fs.writeFileSync(tmpIn, inputBytes);
      execFileSync(cc1Path, [...profile.compileFlags, '-o', tmpAsm, tmpIn], {
        cwd: ROOT,
        stdio: ['ignore', 'pipe', 'pipe'],
        windowsHide: true,
      });
      execFileSync(assemblerPath, [...toolchainConfig.compilerAssemblerFlags, '-o', tmpObj, tmpAsm], {
        cwd: ROOT,
        stdio: ['ignore', 'pipe', 'pipe'],
        windowsHide: true,
      });
      atomicCopyFile(tmpObj, outObjPath);
    } finally {
      fs.rmSync(tmpDir, { recursive: true, force: true });
    }
    return { sourcePath, profileId: profile.id, sourceClass: classification.class, outObjPath };
  }

  if (profile.pipeline === 'ido-direct-object') {
    const idoManifest = compilerProfiles.manifestByProfileId.get(profile.id);
    if (!idoManifest) {
      throw new Error(`IDO manifest missing for profile ${profile.id}`);
    }
    const ccPath = path.join(ROOT, ...idoManifest.driver.path.split('/'));
    if (!fs.existsSync(ccPath)) {
      throw new Error(`IDO compiler driver missing: ${ccPath}`);
    }
    const ccSha = sha256FileUpper(ccPath);
    if (ccSha !== profile.executableSha256) {
      throw new Error(`IDO compiler SHA-256 mismatch: expected ${profile.executableSha256}, got ${ccSha}`);
    }
    const text = inputBytes.toString('utf8');
    if (!Buffer.from(text, 'utf8').equals(inputBytes)) {
      throw new Error(`IDO input is not valid UTF-8: ${sourcePath}`);
    }
    const lfText = text.replace(/\r\n/g, '\n');
    if (lfText.includes('\r')) {
      throw new Error(`IDO input contains bare CR line endings: ${sourcePath}`);
    }
    const tmpDir = makeSpaceFreeTempDir('ob64-objdiff-ido-');
    try {
      const env = idoEnvWithGnuBin(path.dirname(assemblerPath));
      fs.writeFileSync(path.join(tmpDir, 'in.c'), Buffer.from(lfText, 'utf8'));
      execFileSync(ccPath, [...profile.compileFlags, '-o', 'raw.o', 'in.c'], {
        cwd: tmpDir,
        env,
        stdio: ['ignore', 'pipe', 'pipe'],
        windowsHide: true,
      });
      atomicCopyFile(path.join(tmpDir, 'raw.o'), outObjPath);
    } finally {
      fs.rmSync(tmpDir, { recursive: true, force: true });
    }
    return { sourcePath, profileId: profile.id, sourceClass: classification.class, outObjPath };
  }

  throw new Error(`Unsupported compiler pipeline: ${profile.pipeline}`);
}

// Audited US Rev 0 extents in bytes. Check both the winning linkage name and
// address. Unsized arrays cover only their first record unless the header
// supplies a count. A pointer variable never inherits its pointee's extent.
const HEADER_DATA = new Map([
  // include/game/character_record.h (PLAYER_CHARACTER_TABLE_COUNT)
  ['g_player_character_records', [0x80193BC0, 100 * 0x38]],
  ['g_scenario_character_records', [0x80195560, 0x34]],
  ['g_class_records', [0x80187C14, 0x48]],
  // include/game/army_records.h (SQUAD_RECORD_COUNT)
  ['g_squad_records', [0x801971F0, 30 * 0x19]],
  ['g_legion_records', [0x801969B8, 0x0B]],
  // include/game/battle_clash.h
  ['g_player_soldier_pool', [0x80190F80, 0x16C]],
  ['g_scenario_soldier_pool', [0x801953F0, 0x16C]],
  ['g_battle_clash_descriptor', [0x801976D8, 0x1C]],
  ['g_battle_side0_source', [0x801976DC, 0x0C]],
  ['g_battle_side1_source', [0x801976E8, 0x0C]],
  // include/game/equipment_data.h, stage_site.h, scenario_item_views.h
  ['g_equipment_table', [0x8018C40C, 0x20]],
  ['g_attack_table', [0x8018AA7C, 0x10]],
  ['g_stage_site_records', [0x801951CC, 0x24]],
  ['g_item_inventory', [0x80193AC0, 4]],
  // include/game/ovl04_window_records.h and sound_request_queue.h
  ['g_state_slot_records', [0x800E82C8, 0xA8]],
  ['D_800EB8F0', [0x800EB8F0, 16 * 8]],
  // include/game/cold_boot_loader_options.h and cold_boot_loader_79730.h
  ['D_800E9C0A', [0x800E9C0A, 0x10]],
  ['D_801A76B8', [0x801A76B8, 13 * 0x10, 'cold-boot-loader-00079730']],
  ['D_801A7510', [0x801A7510, 8, 'cold-boot-loader-00079730']],
  ['D_801A6FB8', [0x801A6FB8, 8, 'cold-boot-loader-00079730']],
]);

// The source-policy manifest lists the tracked headers and included C files.
// A direct reference to an interior label anywhere in that input protects it.
function collectUnitIdentifiers(targets, selected) {
  const identifiers = new Map();
  const files = new Map();
  for (const target of targets) {
    if (!selected.has(target.source) || identifiers.has(target.source)) continue;
    const names = new Set();
    for (const file of [target.source, ...target.dependencies.map((d) => d.path)]) {
      if (!files.has(file)) {
        const text = fs.readFileSync(path.join(ROOT, file), 'utf8');
        const namesInFile = new Set();
        for (const token of tokenizeC(text)) {
          if (token.kind === 'identifier' && (HEADER_DATA.has(token.value) || /^D_[0-9A-Fa-f]{8}$/.test(token.value))) {
            namesInFile.add(token.value);
          }
        }
        files.set(file, namesInFile);
      }
      for (const name of files.get(file)) names.add(name);
    }
    identifiers.set(target.source, names);
  }
  return identifiers;
}

// Build one scope-isolated symbol_addrs file per placement scope (overlay or
// load slab). Each scope only sees resident symbols plus symbols in its own
// scope, strictly restricted to KSEG0 RAM (0x80000000..0x80800000) so hardware
// MMIO registers never become fake relocations.
function writeScopedSymbolTables({
  symsDir,
  fnsByScope,
  textSpansByScope,
  auxRodataByScope,
  namedDataByScope,
  linkageSymbols,
  unitsByScope = new Map(),
}) {
  fs.mkdirSync(symsDir, { recursive: true });
  const symFilesByScope = new Map();

  for (const scope of fnsByScope.keys()) {
    const symByAddr = new Map();
    const activeSpans = [];
    const activeAuxRo = [];
    const namedDataRanges = [];

    for (const k of new Set([...RESIDENT_SCOPES, scope])) {
      for (const f of fnsByScope.get(k) || []) {
        symByAddr.set(f.vram, { name: f.name, type: 'func', size: f.size, prio: 5 });
      }
      for (const span of textSpansByScope.get(k) || []) activeSpans.push(span);
      for (const rng of auxRodataByScope.get(k) || []) activeAuxRo.push(rng);
      for (const nd of namedDataByScope.get(k) || []) {
        symByAddr.set(nd.vram, { name: nd.name, type: null, size: nd.split ? null : nd.size, prio: 4 });
        if (nd.size) namedDataRanges.push([nd.vram, (nd.vram + nd.size) >>> 0]);
      }
    }

    for (const partner of coResidentScopesFor(scope)) {
      if (partner === scope || RESIDENT_SCOPES.has(partner)) continue;
      for (const f of fnsByScope.get(partner) || []) {
        if (!symByAddr.has(f.vram)) {
          symByAddr.set(f.vram, { name: f.name, type: 'func', size: f.size, prio: 4.5 });
        }
      }
      for (const span of textSpansByScope.get(partner) || []) activeSpans.push(span);
      for (const nd of namedDataByScope.get(partner) || []) {
        if (!symByAddr.has(nd.vram)) {
          symByAddr.set(nd.vram, { name: nd.name, type: null, size: nd.split ? null : nd.size, prio: 3.5 });
          if (nd.size) namedDataRanges.push([nd.vram, (nd.vram + nd.size) >>> 0]);
        }
      }
    }

    activeSpans.sort((a, b) => a[0] - b[0]);
    const insideTextSpan = (addr) => {
      let lo = 0;
      let hi = activeSpans.length - 1;
      while (lo <= hi) {
        const mid = (lo + hi) >> 1;
        const [s, e] = activeSpans[mid];
        if (addr < s) hi = mid - 1;
        else if (addr >= e) lo = mid + 1;
        else return true;
      }
      return false;
    };
    const insideAuxRo = (addr) => activeAuxRo.some(([s, e]) => addr >= s && addr < e);
    const insideNamedData = (addr) => namedDataRanges.some(([s, e]) => addr > s && addr < e);

    for (const sym of linkageSymbols) {
      const addr = parseInt(sym.address, 16) >>> 0;
      if (addr < 0x80000000 || addr >= 0x80800000) continue;
      if (insideTextSpan(addr)) continue;
      if (insideAuxRo(addr)) continue;
      if (insideNamedData(addr)) continue;
      const isGeneric = /^(?:D_|data_|func_|jtbl_|RO_)[0-9A-Fa-f]{8}$/.test(sym.name);
      const isScopedAlias = /^(?:g_func_[0-9A-Fa-f]{8}_|D_[0-9A-Fa-f]{8}_|[ep]\d+_[A-Za-z0-9_]*_[0-9A-Fa-f]{8}$)/.test(sym.name);
      const prio = isGeneric ? 1 : (isScopedAlias ? 1.5 : 2);
      const prev = symByAddr.get(addr);
      if (!prev || prio > prev.prio) {
        symByAddr.set(addr, { name: sym.name, type: null, size: null, prio });
      }
    }

    const lines = [];
    const entries = [...symByAddr.entries()].sort((a, b) => a[0] - b[0]);
    const interiors = [];
    let parent = null;
    for (const [addr, info] of entries) {
      // spimdisasm uses the nearest symbol, so a real nested object or a
      // function ends the run of replaceable anonymous interior labels.
      if (parent && addr < parent.end && info.prio === 1 && /^D_[0-9A-Fa-f]{8}$/.test(info.name)) {
        interiors.push({ index: lines.length, name: info.name, base: parent.name });
      } else {
        parent = null;
      }
      const spec = HEADER_DATA.get(info.name);
      if (spec && info.prio <= 2 && spec[0] === addr && (!spec[2] || spec[2] === scope)) {
        const end = addr + spec[1];
        const overlaps = ([start, stop]) => start < end && stop > addr;
        if (!activeSpans.some(overlaps) && !activeAuxRo.some(overlaps)) {
          info.type = 'data';
          info.size = spec[1];
          parent = { name: info.name, end };
        }
      }
      let line = `${info.name} = 0x${addr.toString(16).toUpperCase().padStart(8, '0')};`;
      const attrs = [];
      if (info.type) attrs.push(`type:${info.type}`);
      if (info.size) attrs.push(`size:0x${info.size.toString(16)}`);
      if (attrs.length) line += ` // ${attrs.join(' ')}`;
      lines.push(line);
    }

    const symFile = path.join(symsDir, `${scope}.txt`);
    fs.writeFileSync(symFile, lines.join('\n') + '\n', 'utf8');
    symFilesByScope.set(scope, symFile);

    // Keep the shared scope intact. Only a C unit naming the enclosing
    // object can omit anonymous labels, and only up to its first direct use.
    const variants = new Map();
    for (const { source, names } of unitsByScope.get(scope) || []) {
      const omit = new Set();
      const shadowed = new Set();
      for (const { index, name, base } of interiors) {
        if (names.has(name)) shadowed.add(base);
        if (names.has(base) && !shadowed.has(base)) omit.add(index);
      }
      if (!omit.size) continue;
      const key = [...omit].join(',');
      if (!variants.has(key)) {
        const variant = path.join(symsDir, `${scope}.${variants.size}.txt`);
        fs.writeFileSync(variant, lines.filter((_, i) => !omit.has(i)).join('\n') + '\n', 'utf8');
        variants.set(key, variant);
      }
      symFilesByScope.set(source, variants.get(key));
    }
  }

  return symFilesByScope;
}

function resolveCustomMake(configDir) {
  const relNode = toPosixRelative(configDir, process.execPath);
  if (!relNode.startsWith('..') && !path.isAbsolute(relNode)) {
    return relNode;
  }
  return process.execPath;
}

function buildBaseObject(basePathArg, options = {}) {
  if (!basePathArg) {
    throw new Error('--build-base requires a target base .o path');
  }
  const outDir = path.resolve(options.outDir || DEFAULT_OUT);
  const indexPath = path.resolve(options.indexPath || path.join(outDir, 'unit-index.json'));
  if (!fs.existsSync(indexPath)) {
    throw new Error(`Missing objdiff unit index at ${indexPath}. Run "node tools/generate_objdiff.js" first.`);
  }
  const index = JSON.parse(fs.readFileSync(indexPath, 'utf8'));
  const normArg = basePathArg.replace(/\\/g, '/').replace(/^\.\//, '');
  const absArg = path.resolve(basePathArg).toLowerCase();

  let entry = index.byBasePath && index.byBasePath[normArg];
  if (!entry && index.byBasePath) {
    const configDir = index.configDir ? path.resolve(index.configDir) : ROOT;
    for (const [key, value] of Object.entries(index.byBasePath)) {
      const candidateAbs = path.resolve(configDir, ...key.split('/')).toLowerCase();
      if (candidateAbs === absArg || (value.baseObjAbs && path.resolve(value.baseObjAbs).toLowerCase() === absArg)) {
        entry = value;
        break;
      }
    }
  }
  if (!entry) {
    throw new Error(`Requested base object is not in objdiff unit index: ${basePathArg}`);
  }

  const localTools = options.localTools || resolveLocalTools({ readOnly: true });
  const { toolchainConfig, compilerProfiles, assemblerPath } = loadToolchainAndProfiles();
  const outObjPath = entry.baseObjAbs ? path.resolve(entry.baseObjAbs) : path.resolve(basePathArg);

  return compileRawUnitObject({
    sourcePath: entry.sourcePath,
    profileId: entry.compilerProfile,
    outObjPath,
    allowHybrid: Boolean(entry.allowHybrid),
    localTools,
    compilerProfiles,
    toolchainConfig,
    assemblerPath,
  });
}

function mergeContiguousSlices(slices) {
  const sorted = slices.slice().sort((a, b) => a.romStart - b.romStart || b.romEnd - a.romEnd);
  const merged = [];
  for (const cur of sorted) {
    const prev = merged[merged.length - 1];
    if (prev && cur.romStart >= prev.romStart && cur.romEnd <= prev.romEnd) continue;
    if (
      prev
      && prev.kind === cur.kind
      && prev.romEnd === cur.romStart
      && ((prev.vram + (prev.romEnd - prev.romStart)) >>> 0) === cur.vram
    ) {
      prev.romEnd = cur.romEnd;
    } else {
      merged.push({ ...cur });
    }
  }
  return merged;
}

async function generateObjdiff(options = {}) {
  const outDir = path.resolve(options.outDir || DEFAULT_OUT);
  const configPath = path.resolve(options.configPath || DEFAULT_CONFIG);
  const statePath = path.resolve(options.statePath || DEFAULT_STATE);
  const romPath = path.resolve(options.romPath || DEFAULT_ROM);
  const includeHybrid = Boolean(options.includeHybrid);
  const freshCompile = Boolean(options.freshCompile);
  const skipRomHashCheck = Boolean(options.skipRomHashCheck);
  const unitFilter = typeof options.unitFilter === 'function' ? options.unitFilter : null;

  if (!fs.existsSync(statePath)) {
    throw new Error(`Missing build state at ${statePath}. Run "node tools/build.js" or "node tools/verify.js" first.`);
  }
  if (!fs.existsSync(romPath)) {
    throw new Error(`Missing normalized US Rev 0 baserom at ${romPath}. Run "node tools/verify_baserom.js" first.`);
  }

  const phase7Cfg = JSON.parse(fs.readFileSync(PHASE7_CONFIG_PATH, 'utf8'));
  const rom = fs.readFileSync(romPath);
  if (!skipRomHashCheck) {
    const expectedSha = String((phase7Cfg.rom && phase7Cfg.rom.sha256) || '').toLowerCase();
    const actualSha = sha256Hex(rom);
    if (!/^[0-9a-f]{64}$/.test(expectedSha) || actualSha !== expectedSha) {
      throw new Error(`Baserom SHA-256 mismatch: expected ${expectedSha}, got ${actualSha}`);
    }
  }

  const state = JSON.parse(fs.readFileSync(statePath, 'utf8'));
  const buildDir = options.buildDir ? path.resolve(options.buildDir) : state.output;
  if (!buildDir || !fs.existsSync(buildDir)) {
    throw new Error(`Build output directory missing: ${buildDir}`);
  }
  const reportPath = path.join(buildDir, 'build-report.json');
  if (!fs.existsSync(reportPath)) {
    throw new Error(`Missing build-report.json in ${buildDir}`);
  }
  const reportBytes = fs.readFileSync(reportPath);
  if (!freshCompile) {
    const expectedSha = String((state.buildReport && state.buildReport.sha256) || '').toLowerCase();
    const actualSha = sha256Hex(reportBytes);
    if (!/^[0-9a-f]{64}$/.test(expectedSha) || actualSha !== expectedSha) {
      throw new Error(`Build report SHA-256 mismatch: expected ${expectedSha || '(missing)'}, got ${actualSha}`);
    }
  }
  const report = JSON.parse(reportBytes.toString('utf8'));

  const localTools = options.localTools || resolveLocalTools({ readOnly: true });
  const splatPython = localTools.splatPython;
  if (!splatPython || !fs.existsSync(splatPython)) {
    throw new Error(`Configured splatPython executable missing: ${splatPython}`);
  }
  const { toolchainConfig, compilerProfiles, assemblerPath } = loadToolchainAndProfiles();

  const model = options.model || loadAcceptedModel();
  const linkageCfg = options.linkage || JSON.parse(fs.readFileSync(LINKAGE_CONFIG_PATH, 'utf8'));
  const groupsCfg = options.compilationGroups || JSON.parse(fs.readFileSync(GROUPS_CONFIG_PATH, 'utf8'));
  const tuCfg = options.translationUnits || JSON.parse(fs.readFileSync(TU_CONFIG_PATH, 'utf8'));

  const cutById = new Map((phase7Cfg.retainedPaddingCuts || []).map((c) => [c.id, c]));
  const rowByIdx = new Map(model.rows.map((r) => [r.index, r]));
  const sliceBySec = new Map();
  for (const r of model.rows) {
    for (const s of r.slices || []) sliceBySec.set(s.sectionName, { row: r, slice: s });
  }
  const tuBySource = new Map((tuCfg.units || []).map((u) => [u.source, u]));
  const linkTargetBySym = new Map((linkageCfg.targets || []).map((t) => [t.symbol, t]));

  const addTo = (map, key, val) => {
    if (!map.has(key)) map.set(key, []);
    map.get(key).push(val);
  };

  // Index all function symbols, text spans, aux rodata ranges, and TU-owned data symbols by scope
  const coveredSections = new Set();
  const fnsByScope = new Map();
  const textSpansByScope = new Map();
  const auxRodataByScope = new Map();
  const namedDataByScope = new Map();
  const unitsBySource = new Map();
  const seenCategories = new Map();

  function recordAuxiliary(unit, scope, sections, retained, mixed) {
    // Retained literal references use absolute symbols and keep their ASM owner.
    if (retained) {
      const key = `${Number(retained.romStart)}:${retained.bytes}`;
      unit.retainedRanges.set(key, retained.bytes);
    }
    for (const section of sections || []) {
      if (section.compilerSection !== '.rodata') continue;
      let romStart = Number(section.romStart);
      let romEnd = Number(section.romEndExclusive);
      let vram = Number(section.vramStart);
      if (!Number.isInteger(romStart) || !Number.isInteger(romEnd) || !Number.isInteger(vram)
          || romStart < 0 || romEnd <= romStart || romEnd > rom.length
          || (section.bytes != null && romEnd - romStart !== section.bytes)) {
        throw new Error(`Invalid auxiliary .rodata range for ${unit.sourcePath}`);
      }
      // A mixed group projects only its jump table at link time. The raw
      // compiler section also contains the surrounding literals and padding.
      if (mixed) {
        if (sections.length !== 1 || !Number.isInteger(mixed.tableOffset) || mixed.tableOffset < 0
            || !Number.isInteger(mixed.bytes) || mixed.tableOffset + (romEnd - romStart) > mixed.bytes
            || romStart < mixed.tableOffset || romStart - mixed.tableOffset + mixed.bytes > rom.length) {
          throw new Error(`Invalid mixed .rodata range for ${unit.sourcePath}`);
        }
        romStart -= mixed.tableOffset;
        vram -= mixed.tableOffset;
        romEnd = romStart + mixed.bytes;
      }
      unit.auxEntries.push({ romStart, romEnd, vram, kind: 'aux' });
      addTo(auxRodataByScope, scope, [vram, vram + (romEnd - romStart)]);
    }
  }

  for (const t of report.targetReplacements || []) {
    const owners = (t.owners && t.owners.length) ? t.owners : [{ sectionName: t.sectionName }];
    const ownerSlices = [];
    for (const o of owners) {
      const info = sliceBySec.get(o.sectionName);
      if (!info) throw new Error(`Missing accepted model slice ${o.sectionName} for ${t.symbol}`);
      coveredSections.add(o.sectionName);
      ownerSlices.push(info.slice);
      const sc = moduleKeyForSlice(info.slice);
      addTo(textSpansByScope, sc, [info.slice.vramStart >>> 0, info.slice.vramEndExclusive >>> 0]);
      if (!seenCategories.has(sc)) seenCategories.set(sc, moduleLabelForKey(sc));
    }
    ownerSlices.sort((a, b) => a.romStart - b.romStart);
    const firstSlice = ownerSlices[0];
    const scope = moduleKeyForSlice(firstSlice);
    const totalBytes = ownerSlices.reduce((acc, s) => acc + s.bytes, 0);

    const ctfs = (t.compilerTextFunctions && t.compilerTextFunctions.length)
      ? t.compilerTextFunctions
      : [{ symbol: t.symbol, offset: '0x0', bytes: totalBytes }];
    for (const cf of ctfs) {
      const off = typeof cf.offset === 'string' ? parseInt(cf.offset, 16) : (cf.offset || 0);
      addTo(fnsByScope, scope, {
        name: cf.symbol,
        vram: (firstSlice.vramStart + off) >>> 0,
        rom: firstSlice.romStart + off,
        size: cf.bytes,
      });
    }

    let unit = unitsBySource.get(t.source);
    if (!unit) {
      unit = {
        name: unitNameFromSource(t.source),
        sourcePath: t.source,
        categories: new Set(),
        members: [],
        slices: [],
        auxEntries: [],
        retainedRanges: new Map(),
      };
      unitsBySource.set(t.source, unit);
    }
    unit.categories.add(scope);
    unit.members.push(t);
    for (const s of ownerSlices) unit.slices.push(s);
    const lt = linkTargetBySym.get(t.symbol);
    if (lt) recordAuxiliary(unit, scope, lt.auxiliarySections, lt.retainedLiteralReferences);
  }

  for (const group of groupsCfg.groups || []) {
    const unit = unitsBySource.get(group.source);
    if (!unit) continue;
    recordAuxiliary(unit, moduleKeyForSlice(unit.slices[0]), group.auxiliary?.sections,
      group.retainedLiteralReferences, group.auxiliary?.mixed);
  }

  for (const u of tuCfg.units || []) {
    const recordDataSyms = (owners, syms) => {
      if (!owners || !owners.length || !syms || !syms.length) return;
      const baseRow = rowByIdx.get(owners[0]);
      if (!baseRow || !baseRow.slices || !baseRow.slices.length) return;
      const baseSlice = baseRow.slices[0];
      const sc = moduleKeyForSlice(baseSlice);
      // Contiguous owners are merged into one disassembled slice, so only
      // non-contiguous slice boundaries split a symbol's emitted extent.
      const mergedOwners = mergeContiguousSlices(
        owners.map((id) => {
          const s = rowByIdx.get(id).slices[0];
          return { romStart: s.romStart, romEnd: s.romEndExclusive, vram: s.vramStart >>> 0 };
        }),
      );
      const cuts = mergedOwners.slice(1).map((s) => s.vram);
      for (const sym of syms) {
        const vram = (baseSlice.vramStart + (sym.offset || 0)) >>> 0;
        addTo(namedDataByScope, sc, {
          name: sym.symbol,
          vram,
          split: cuts.some((cut) => vram < cut && cut < vram + sym.bytes),
          size: sym.bytes || null,
        });
      }
    };
    recordDataSyms(u.rodataOwners, u.rodataSymbols);
    recordDataSyms(u.dataOwners, u.dataSymbols);
    if (u.bssContract) {
      const tuUnit = unitsBySource.get(u.source);
      const bssScope = tuUnit && tuUnit.slices.length ? moduleKeyForSlice(tuUnit.slices[0]) : null;
      if (bssScope) {
        for (const sym of u.bssContract.commonSymbols || []) {
          if (sym.symbol && sym.vram) {
            addTo(namedDataByScope, bssScope, {
              name: sym.symbol,
              vram: parseInt(sym.vram, 16) >>> 0,
              size: sym.bytes || null,
            });
          }
        }
        if (u.bssContract.staticBase && Array.isArray(u.bssContract.staticSymbols)) {
          const staticBase = parseInt(u.bssContract.staticBase, 16) >>> 0;
          for (const sym of u.bssContract.staticSymbols) {
            if (sym.symbol) {
              addTo(namedDataByScope, bssScope, {
                name: sym.symbol,
                vram: (staticBase + (sym.offset || 0)) >>> 0,
                size: sym.bytes || null,
              });
            }
          }
        }
      }
    }
  }

  // Collect remaining unreplaced executable ASM slices
  const asmByUnit = new Map();
  for (const r of model.rows) {
    for (const s of r.slices || []) {
      if (!s.executable) continue;
      if (s.retainedPaddingId && cutById.get(s.retainedPaddingId)?.retainedKind !== 'original-asm-tail') continue;
      if (coveredSections.has(s.sectionName)) continue;

      const sc = moduleKeyForSlice(s);
      if (!seenCategories.has(sc)) seenCategories.set(sc, moduleLabelForKey(sc));
      const symBase = (r.part && r.part.name) || `row_${r.index}`;
      const symName = s.retainedPaddingId
        ? `${symBase}_tail_${s.sectionName.replace(/[^a-zA-Z0-9_]/g, '_')}`
        : symBase;
      addTo(fnsByScope, sc, { name: symName, vram: s.vramStart >>> 0, rom: s.romStart, size: s.bytes });
      addTo(textSpansByScope, sc, [s.vramStart >>> 0, s.vramEndExclusive >>> 0]);

      const uName = unitNameFromAsm(r.part && r.part.file, symName);
      let unit = asmByUnit.get(uName);
      if (!unit) {
        unit = { name: uName, categories: new Set(), slices: [], symbols: [] };
        asmByUnit.set(uName, unit);
      }
      unit.categories.add(sc);
      unit.slices.push(s);
      unit.symbols.push(symName);
    }
  }

  const configDir = path.dirname(configPath);
  const symsDir = path.join(outDir, 'syms');
  const targetRoot = path.join(outDir, 'target');
  const baseRoot = path.join(outDir, 'base');
  fs.mkdirSync(targetRoot, { recursive: true });
  fs.mkdirSync(baseRoot, { recursive: true });

  const selected = [...unitsBySource.values()].filter((u) => !unitFilter || unitFilter(u.name));
  const identifiers = collectUnitIdentifiers(report.sourcePolicy.targets, new Set(selected.map((u) => u.sourcePath)));
  const unitsByScope = new Map();
  for (const u of selected) {
    const names = identifiers.get(u.sourcePath);
    if (names) addTo(unitsByScope, moduleKeyForSlice(u.slices[0]), { source: u.sourcePath, names });
  }
  const symFilesByScope = writeScopedSymbolTables({
    unitsByScope,
    symsDir,
    fnsByScope,
    textSpansByScope,
    auxRodataByScope,
    namedDataByScope,
    linkageSymbols: linkageCfg.symbols || [],
  });

  const disasmUnits = [];
  const freshCompileQueue = [];
  const objdiffUnits = [];
  const unitIndexByBasePath = {};

  const stats = {
    totalUnits: 0,
    pureCUnits: 0,
    hybridUnits: 0,
    asmUnits: 0,
    pureCFunctions: 0,
    pureCBytes: 0,
    hybridFunctions: 0,
    hybridBytes: 0,
    asmFunctions: 0,
    asmBytes: 0,
    totalExecutableBytes: 0,
    retainedLiteralUnits: 0,
    retainedLiteralBytes: 0,
  };

  const sortedCUnits = selected.sort((a, b) => a.name.localeCompare(b.name));
  for (const u of sortedCUnits) {
    if (u.retainedRanges.size) {
      stats.retainedLiteralUnits++;
      for (const bytes of u.retainedRanges.values()) stats.retainedLiteralBytes += bytes;
    }
    const hasPure = u.members.some((m) => m.sourceClass === SOURCE_CLASSES.PURE_C);
    const allPure = u.members.every((m) => m.sourceClass === SOURCE_CLASSES.PURE_C);
    if (!allPure && hasPure) {
      throw new Error(`Mixed PURE_C and non-PURE_C unit is unsupported: ${u.sourcePath}`);
    }
    const emitBase = allPure || (includeHybrid && u.members.length > 0);

    u.slices.sort((a, b) => a.romStart - b.romStart);
    for (let i = 1; i < u.slices.length; i++) {
      if (u.slices[i].romStart !== u.slices[i - 1].romEndExclusive
          || u.slices[i].vramStart !== u.slices[i - 1].vramEndExclusive) {
        throw new Error(`Non-contiguous .text slices in unit ${u.sourcePath}`);
      }
    }
    const scope = moduleKeyForSlice(u.slices[0]);
    const textRomStart = u.slices[0].romStart;
    const textRomEnd = u.slices[u.slices.length - 1].romEndExclusive;
    const textVramStart = u.slices[0].vramStart >>> 0;
    const textBytes = textRomEnd - textRomStart;
    const first = u.members[0];
    const profileId = first.compilerProfile || compilerProfiles.defaultProfileId;

    const unitFnCount = u.members.reduce(
      (acc, m) => acc + ((m.compilerTextFunctions && m.compilerTextFunctions.length) || 1),
      0
    );
    stats.totalExecutableBytes += textBytes;
    if (allPure) {
      stats.pureCFunctions += unitFnCount;
      stats.pureCBytes += textBytes;
    } else {
      stats.hybridFunctions += unitFnCount;
      stats.hybridBytes += textBytes;
    }

    // Collect TU-owned .rodata and .data slices
    const tu = tuBySource.get(u.sourcePath);
    const namedRodata = [];
    const seenRoRanges = [];
    if (tu && tu.rodataOwners) {
      for (const rIdx of tu.rodataOwners) {
        const s = rowByIdx.get(rIdx).slices[0];
        namedRodata.push({ romStart: s.romStart, romEnd: s.romEndExclusive, vram: s.vramStart >>> 0, kind: 'named' });
        seenRoRanges.push([s.romStart, s.romEndExclusive]);
      }
    }
    const auxEntries = u.auxEntries.filter((a) =>
      !seenRoRanges.some(([s, e]) => a.romStart >= s && a.romEnd <= e));
    const rodataSlices = [
      ...mergeContiguousSlices(namedRodata),
      ...mergeContiguousSlices(auxEntries),
    ];
    rodataSlices.sort((a, b) => a.romStart - b.romStart);

    const rawDataSlices = [];
    if (tu && tu.dataOwners) {
      for (const rIdx of tu.dataOwners) {
        const s = rowByIdx.get(rIdx).slices[0];
        rawDataSlices.push({ romStart: s.romStart, romEnd: s.romEndExclusive, vram: s.vramStart >>> 0 });
      }
    }
    const dataSlices = mergeContiguousSlices(rawDataSlices);

    const relObj = `${u.name}.o`;
    const targetFile = path.join(targetRoot, ...relObj.split('/'));
    const baseFile = path.join(baseRoot, ...relObj.split('/'));

    let baseMode = 'none';
    let compilerAssemblyAbs = null;
    let rawCompilerObjectAbs = null;
    if (emitBase) {
      if (freshCompile) {
        freshCompileQueue.push({
          sourcePath: u.sourcePath,
          profileId,
          outObjPath: baseFile,
          allowHybrid: !allPure,
        });
      } else if (first.rawCompilerObject) {
        rawCompilerObjectAbs = path.join(buildDir, ...first.rawCompilerObject.split('/'));
        if (!fs.existsSync(rawCompilerObjectAbs)) {
          throw new Error(`Missing rawCompilerObject in build dir: ${rawCompilerObjectAbs}`);
        }
        baseMode = 'copy-raw';
      } else if (first.compilerAssembly) {
        compilerAssemblyAbs = path.join(buildDir, ...first.compilerAssembly.split('/'));
        if (!fs.existsSync(compilerAssemblyAbs)) {
          throw new Error(`Missing compilerAssembly in build dir: ${compilerAssemblyAbs}`);
        }
        baseMode = 'assemble-compiler-s';
      } else {
        freshCompileQueue.push({
          sourcePath: u.sourcePath,
          profileId,
          outObjPath: baseFile,
          allowHybrid: !allPure,
        });
      }
    }

    disasmUnits.push({
      name: u.name,
      profile: profileId,
      symFile: symFilesByScope.get(u.sourcePath) || symFilesByScope.get(scope),
      textRomStart,
      textRomEnd,
      textVramStart,
      rodataSlices,
      dataSlices,
      targetObj: targetFile,
      baseObj: emitBase ? baseFile : null,
      baseMode,
      compilerAssembly: compilerAssemblyAbs,
      rawCompilerObject: rawCompilerObjectAbs,
    });

    const unitEntry = {
      name: u.name,
      target_path: toPosixRelative(configDir, targetFile),
      metadata: {
        source_path: u.sourcePath,
        progress_categories: [...u.categories].sort(),
      },
    };
    if (emitBase) {
      const baseRel = toPosixRelative(configDir, baseFile);
      unitEntry.base_path = baseRel;
      unitIndexByBasePath[baseRel] = {
        name: u.name,
        sourcePath: u.sourcePath,
        compilerProfile: profileId,
        sourceClass: allPure ? SOURCE_CLASSES.PURE_C : SOURCE_CLASSES.HYBRID_C,
        allowHybrid: !allPure,
        baseObjAbs: baseFile,
      };
    }
    if (allPure) stats.pureCUnits++;
    else stats.hybridUnits++;
    objdiffUnits.push(unitEntry);
  }

  const sortedAsmUnits = [...asmByUnit.values()].sort((a, b) => a.name.localeCompare(b.name));
  for (const u of sortedAsmUnits) {
    if (unitFilter && !unitFilter(u.name)) continue;
    u.slices.sort((a, b) => a.romStart - b.romStart);
    const scope = moduleKeyForSlice(u.slices[0]);
    const textRomStart = u.slices[0].romStart;
    const textRomEnd = u.slices[u.slices.length - 1].romEndExclusive;
    const textVramStart = u.slices[0].vramStart >>> 0;
    const textBytes = textRomEnd - textRomStart;
    stats.asmFunctions += u.slices.length;
    stats.asmBytes += textBytes;
    stats.totalExecutableBytes += textBytes;
    stats.asmUnits++;

    const relObj = `${u.name}.o`;
    const targetFile = path.join(targetRoot, ...relObj.split('/'));

    disasmUnits.push({
      name: u.name,
      profile: 'kmc-o2',
      symFile: symFilesByScope.get(scope),
      textRomStart,
      textRomEnd,
      textVramStart,
      rodataSlices: [],
      dataSlices: [],
      targetObj: targetFile,
      baseObj: null,
      baseMode: 'none',
      compilerAssembly: null,
      rawCompilerObject: null,
    });

    objdiffUnits.push({
      name: u.name,
      target_path: toPosixRelative(configDir, targetFile),
      metadata: {
        progress_categories: [...u.categories].sort(),
      },
    });
  }

  stats.totalUnits = objdiffUnits.length;

  // Run independent spimdisasm + GNU as worker for all target/*.o (and fast base/*.o)
  const manifestPath = path.join(outDir, 'disasm-manifest.json');
  writeFileClean(manifestPath, JSON.stringify({
    romPath,
    asBin: assemblerPath,
    asFlags: toolchainConfig.compilerAssemblerFlags,
    outRoot: outDir,
    units: disasmUnits,
  }, null, 2) + '\n');

  execFileSync(splatPython, [DISASM_WORKER_PATH, manifestPath], {
    cwd: ROOT,
    stdio: ['ignore', 'pipe', 'inherit'],
    windowsHide: true,
    maxBuffer: 32 * 1024 * 1024,
  });

  // Freshly compile any queued base/*.o files directly from src/
  if (freshCompileQueue.length > 0) {
    const concurrency = Math.min(defaultConcurrency(), freshCompileQueue.length);
    await mapConcurrent(freshCompileQueue, concurrency, async (job) => (
      compileRawUnitObject({
        ...job,
        localTools,
        compilerProfiles,
        toolchainConfig,
        assemblerPath,
      })
    ));
  }

  const indexPath = path.join(outDir, 'unit-index.json');
  writeFileClean(indexPath, JSON.stringify({
    schemaVersion: 2,
    configDir,
    outDir,
    byBasePath: unitIndexByBasePath,
  }, null, 2) + '\n');

  const progressCategories = [...seenCategories.entries()]
    .sort((a, b) => a[1].localeCompare(b[1]))
    .map(([id, name]) => ({ id, name }));

  const objdiffConfig = {
    $schema: OBJDIFF_SCHEMA_URL,
    min_version: '2.0.0',
    custom_make: resolveCustomMake(configDir),
    custom_args: [
      toPosixRelative(configDir, __filename),
      '--index',
      toPosixRelative(configDir, indexPath),
      '--build-base',
    ],
    build_target: false,
    build_base: true,
    watch_patterns: ['src/**/*.c', 'include/**/*.h', 'third_party/lha/ob64/**/*.c'],
    progress_categories: progressCategories,
    units: objdiffUnits,
  };

  writeFileClean(configPath, JSON.stringify(objdiffConfig, null, 2) + '\n');

  if (!unitFilter) {
    pruneStaleObjects(targetRoot, new Set(disasmUnits.map((u) => u.targetObj)));
    pruneStaleObjects(baseRoot, new Set(disasmUnits.map((u) => u.baseObj).filter(Boolean)));
  }

  return {
    status: 'ok',
    configPath,
    outDir,
    indexPath,
    buildStatus: state.status || 'unknown',
    freshCompile,
    categories: progressCategories.length,
    stats,
  };
}

function parseArgs(argv) {
  const args = {
    outDir: DEFAULT_OUT,
    configPath: DEFAULT_CONFIG,
    statePath: DEFAULT_STATE,
    romPath: DEFAULT_ROM,
    indexPath: null,
    buildBase: null,
    includeHybrid: false,
    freshCompile: false,
    json: false,
    help: false,
  };
  const requireValue = (flag, idx) => {
    if (idx + 1 >= argv.length) {
      throw new Error(`Option ${flag} requires a value`);
    }
    return argv[idx + 1];
  };
  for (let i = 0; i < argv.length; i++) {
    const a = argv[i];
    if (a === '--help' || a === '-h') args.help = true;
    else if (a === '--include-hybrid') args.includeHybrid = true;
    else if (a === '--fresh-compile') args.freshCompile = true;
    else if (a === '--json') args.json = true;
    else if (a === '--out') { args.outDir = requireValue(a, i); i++; }
    else if (a === '--config') { args.configPath = requireValue(a, i); i++; }
    else if (a === '--state') { args.statePath = requireValue(a, i); i++; }
    else if (a === '--rom') { args.romPath = requireValue(a, i); i++; }
    else if (a === '--index') { args.indexPath = requireValue(a, i); i++; }
    else if (a === '--build-base') { args.buildBase = requireValue(a, i); i++; }
    else throw new Error(`Unknown option: ${a}`);
  }
  return args;
}

function usage() {
  console.log([
    'Usage: node tools/generate_objdiff.js [options]',
    '',
    'Generates objdiff.json and raw unlinked MIPS ELF32 target/base object pairs.',
    'target/*.o files are independently disassembled from the authenticated retail',
    'US Rev 0 baserom via spimdisasm and assembled with GNU MIPS as.',
    'base/*.o files are raw compiler objects from KMC GCC 2.7.2 or SGI IDO 5.3.',
    'Only PURE_C units receive base_path by default (HYBRID_C and ASM remain unmatched).',
    '',
    'Options:',
    '  --out <dir>           Output root for target/, base/, syms/ (default: build/objdiff)',
    '  --config <file>       Output path for objdiff.json (default: ./objdiff.json)',
    '  --state <file>        CURRENT state file (default: build/current/state.json)',
    '  --rom <file>          Normalized US Rev 0 baserom (default: build/baserom.us_rev0.z64)',
    '  --index <file>        Unit index path for --build-base (default: <out>/unit-index.json)',
    '  --build-base <obj>    Recompile a single base/*.o file live from src/ (used by objdiff GUI)',
    '  --fresh-compile       Compile every base/*.o fresh from src/ instead of reusing build/current raw outputs',
    '  --include-hybrid      Include HYBRID_C units in base/ (default: false)',
    '  --json                Print machine-readable JSON summary',
    '  -h, --help            Show this help message',
    '',
    'After generating, run:',
    '  objdiff-cli report generate -o build/objdiff/report.json -f json-pretty',
  ].join('\n'));
}

async function main() {
  const args = parseArgs(process.argv.slice(2));
  if (args.help) {
    usage();
    return;
  }
  if (args.buildBase) {
    const built = buildBaseObject(args.buildBase, {
      outDir: args.outDir,
      indexPath: args.indexPath,
    });
    if (args.json) {
      console.log(JSON.stringify(built, null, 2));
    } else {
      console.log(`Built ${built.outObjPath} from ${built.sourcePath} (${built.profileId}, ${built.sourceClass})`);
    }
    return;
  }

  const result = await generateObjdiff(args);
  if (args.json) {
    console.log(JSON.stringify(result, null, 2));
    return;
  }
  const s = result.stats;
  console.log(`Generated ${result.configPath} (${result.categories} categories, ${s.totalUnits} units)`);
  console.log(`  PURE_C base objects: ${s.pureCUnits} units, ${s.pureCFunctions} functions (${s.pureCBytes} B)`);
  console.log(`  ASM-owned retained literals excluded from targets: ${s.retainedLiteralUnits} units (${s.retainedLiteralBytes} B)`);
  console.log(`  Unmatched (no base_path): ${s.hybridUnits} HYBRID_C (${s.hybridBytes} B), ${s.asmUnits} ASM (${s.asmBytes} B)`);
  console.log(`  Live rebuild (build_base: true): enabled via --build-base`);
  console.log(`  Build state: ${result.buildStatus}`);
}

if (require.main === module) {
  main().catch((err) => {
    console.error(`generate_objdiff error: ${err.message}`);
    process.exitCode = 1;
  });
}

module.exports = {
  generateObjdiff,
  buildBaseObject,
  compileRawUnitObject,
  writeScopedSymbolTables,
  parseArgs,
  moduleKeyForSlice,
  moduleLabelForKey,
  RESIDENT_SCOPES,
  CO_RESIDENT_SCOPES,
  coResidentScopesFor,
  mergeContiguousSlices,
  pruneStaleObjects,
};
