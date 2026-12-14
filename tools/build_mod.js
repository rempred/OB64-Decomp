#!/usr/bin/env node
'use strict';

// Functional non-matching mod ROM builder for OB64 Decomp.
//
// Compiles modified PURE_C translation units directly from src/ + include/ using
// the pinned KMC GCC 2.7.2 / SGI IDO 5.3 profiles, links authentic unprojected ELF
// objects (.text, .rodata, .data, .bss, COMMON) with GNU ld 2.6, preserves remaining
// unclaimed non-pointer ASM data slices via exported ELF symbols (failing closed if
// an unclaimed slice embeds a raw RAM pointer into a shifted region), cascades moved
// symbol addresses to dependent scopes, updates OB64's 40-byte overlay descriptors
// (relocating expanded overlays into the verified 0xFF ROM tail at
// 0x0275DD40..0x02800000 when needed), and recalculates the N64 CIC-6102 boot CRC.
//
// Usage:
//   node tools/build_mod.js [--out build/mod/ob64_mod.z64] [--scope ovl_10] [--scopes ovl_10,ovl_12] [--all] [--json]

const fs = require('fs');
const path = require('path');
const p7 = require('./lib/phase7_conventional');
const p8 = require('./lib/phase8_matching_c');
const realTc = require('./lib/real_mips_toolchain');
const { resolveLocalTools } = require('./lib/local_tools');
const { loadCompilerProfiles } = require('./lib/compiler_profiles');
const { classifySource, compilationInputBytes, SOURCE_CLASSES } = require('./lib/source_policy');
const n64 = require('./lib/n64_rom');
const shiftable = require('./check_shiftable');
const { compileRawUnitObject } = require('./generate_objdiff');
const { mapConcurrent, defaultConcurrency, spawnAsync } = require('./lib/parallel');

const ROOT = p7.ROOT;
const DEFAULT_OUT_ROM = path.join(ROOT, 'build', 'mod', 'ob64_mod.z64');
const DEFAULT_BASEROM = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
const DEFAULT_WORK_DIR = path.join(ROOT, 'build', 'mod', 'work');

const RESIDENT_SCOPES = [
  'slab:early-boot-linear',
  'slab:boot-resource-loader-0003f1b0',
  'slab:cold-boot-loader-00040e80',
];

async function runToolAsync(exe, args, cwd) {
  const res = await spawnAsync(exe, args, { cwd, encoding: 'utf8', maxBuffer: 32 * 1024 * 1024 });
  if (res.error) throw res.error;
  if (res.status !== 0) {
    throw new Error(`${path.basename(exe)} exited ${res.status}: ${(res.stderr || res.stdout || '').trim().slice(0, 1200)}`);
  }
  return res;
}

function contiguousOwnerSpan(owners) {
  if (!owners || owners.length === 0) return null;
  const sorted = owners.slice().sort((a, b) => a.romStartNumber - b.romStartNumber);
  for (let i = 1; i < sorted.length; i += 1) {
    if (sorted[i].romStartNumber !== sorted[i - 1].romEndNumber
        || sorted[i].vramStartNumber !== sorted[i - 1].vramEndNumber) {
      return null;
    }
  }
  return {
    romStart: sorted[0].romStartNumber,
    romEnd: sorted[sorted.length - 1].romEndNumber,
    vramStart: sorted[0].vramStartNumber,
    vramEnd: sorted[sorted.length - 1].vramEndNumber,
    bytes: sorted[sorted.length - 1].romEndNumber - sorted[0].romStartNumber,
  };
}

function parseCliArgs(args) {
  const opts = {};
  let asJson = false;
  let help = false;
  const scopes = [];
  const needVal = (flag, idx) => {
    if (idx + 1 >= args.length || args[idx + 1].startsWith('--')) {
      throw new Error(`Missing value for ${flag}`);
    }
    return args[idx + 1];
  };
  for (let i = 0; i < args.length; i += 1) {
    const arg = args[i];
    if (arg === '--out') {
      opts.outRom = needVal(arg, i);
      i += 1;
    } else if (arg === '--baserom') {
      opts.baserom = needVal(arg, i);
      i += 1;
    } else if (arg === '--work-dir') {
      opts.workDir = needVal(arg, i);
      i += 1;
    } else if (arg === '--scope' || arg === '--scopes') {
      scopes.push(...needVal(arg, i).split(',').map((s) => s.trim()).filter(Boolean));
      i += 1;
    } else if (arg === '--all') {
      opts.all = true;
    } else if (arg === '--json') {
      asJson = true;
    } else if (arg === '--help' || arg === '-h') {
      help = true;
    } else {
      throw new Error(`Unknown argument: ${arg}`);
    }
  }
  if (scopes.length > 0) opts.scopes = scopes;
  return { opts, asJson, help };
}

function buildFallbackVramMap(phase8, stateOutputDir) {
  const fallbackVram = new Map();
  for (const [name, addr] of Object.entries(phase8.linkSymbols || {})) fallbackVram.set(name, Number(addr));
  for (const t of phase8.targets) {
    if (!fallbackVram.has(t.symbol)) fallbackVram.set(t.symbol, t.vramStartNumber);
    for (const fn of t.compilerTextFunctions || []) {
      if (fn.binding === 'GLOBAL' && !fallbackVram.has(fn.symbol)) {
        fallbackVram.set(fn.symbol, t.vramStartNumber + fn.offsetNumber);
      }
    }
    for (const o of t.textOwners.slice(1)) {
      if (o.symbol && !fallbackVram.has(o.symbol)) fallbackVram.set(o.symbol, o.vramStartNumber);
    }
    if (t.ownerSymbol && !fallbackVram.has(t.ownerSymbol)) fallbackVram.set(t.ownerSymbol, t.vramStartNumber);
    const phys = p8.physicalInterface(t);
    if (phys && phys.symbol && !fallbackVram.has(phys.symbol)) fallbackVram.set(phys.symbol, t.vramStartNumber);
  }
  for (const u of phase8.translationUnits || []) {
    for (const s of u.rodataSymbols || []) if (!s.local && !fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, u.rodataVramStart + s.offset);
    for (const s of u.dataSymbols || []) if (!s.local && !fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, u.dataVramStart + s.offset);
    for (const s of u.bssContract?.commonSymbols || []) if (!fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, s.vramNumber);
  }
  for (const row of phase8.model.rows) {
    const s = row.slices[0];
    if (row.part?.name && s && !fallbackVram.has(row.part.name)) {
      fallbackVram.set(row.part.name, s.vramStart + (row.part.symbolByteOffset || 0));
    }
  }
  const ldRef = p7.renderLinkerScript(phase8.model);
  for (const line of ldRef.split(/\r?\n/)) {
    const m = /^\s*([A-Za-z_.$][A-Za-z0-9_.$]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;/.exec(line);
    if (m && !fallbackVram.has(m[1])) fallbackVram.set(m[1], parseInt(m[2].slice(2), 16));
  }
  const elfRepPath = path.join(stateOutputDir, 'phase8.elf-report.json');
  if (fs.existsSync(elfRepPath)) {
    const elfRep = JSON.parse(fs.readFileSync(elfRepPath, 'utf8'));
    for (const sym of elfRep.symbols || []) {
      if (sym.name && sym.binding === 1 && sym.sectionIndex > 0 && !fallbackVram.has(sym.name)) {
        fallbackVram.set(sym.name, sym.value);
      }
    }
  }
  return fallbackVram;
}

// Shared unclaimed-ASM analysis and pointer scanning live in tools/lib/n64_rom.js.
const analyzeScopeRetailLayout = n64.analyzeScopeRetailLayout;
const findUnrelocatedPointersInUnclaimedChunks = n64.findUnrelocatedPointersInUnclaimedChunks;

// Assemble a helper ELF object containing a scope's unclaimed retail ASM data
// slices and exporting every referenced symbol inside those slices so they move
// cleanly with the scope when C code grows or shifts.
async function buildRetainedAsmDataObject({
  scope,
  chunks,
  referencedSyms,
  fallbackVram,
  baserom,
  tc,
  outDir,
}) {
  if (!chunks || chunks.length === 0) return null;
  const sorted = chunks.slice().sort((a, b) => a.vramStart - b.vramStart);
  const symDefs = new Map();
  for (const sym of referencedSyms) {
    const v = fallbackVram.get(sym);
    if (!Number.isInteger(v)) continue;
    for (let i = 0; i < sorted.length; i += 1) {
      const ch = sorted[i];
      if (v >= ch.vramStart && v < ch.vramEnd) {
        if (!symDefs.has(i)) symDefs.set(i, []);
        symDefs.get(i).push({ sym, offset: v - ch.vramStart });
        break;
      }
    }
  }
  const lines = ['.section .data,"aw",@progbits'];
  const exported = new Set();
  for (let i = 0; i < sorted.length; i += 1) {
    const ch = sorted[i];
    const align = (ch.vramStart & 7) === 0 ? 8 : 4;
    const lbl = `.Lret_${i}`;
    lines.push(`.balign ${align}`);
    lines.push(`${lbl}:`);
    for (const def of symDefs.get(i) || []) {
      if (exported.has(def.sym)) continue;
      exported.add(def.sym);
      lines.push(`.globl ${def.sym}`);
      lines.push(`.type ${def.sym},@object`);
      lines.push(`.set ${def.sym}, ${lbl} + ${def.offset}`);
    }
    const slice = baserom.subarray(ch.romStart, ch.romEnd);
    for (let off = 0; off < slice.length; off += 16) {
      const end = Math.min(off + 16, slice.length);
      const vals = [];
      for (let j = off; j < end; j += 1) vals.push(`0x${slice[j].toString(16).padStart(2, '0')}`);
      lines.push(`  .byte ${vals.join(', ')}`);
    }
  }
  lines.push('');
  const safeScope = scope.replace(/[^A-Za-z0-9_.-]/g, '_');
  const asmPath = path.join(outDir, `retained_${safeScope}.s`);
  const rawObj = path.join(outDir, `retained_${safeScope}.raw.o`);
  const objPath = path.join(outDir, `retained_${safeScope}.o`);
  fs.writeFileSync(asmPath, lines.join('\n'));
  await runToolAsync(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', rawObj, asmPath], outDir);
  await runToolAsync(
    tc.objcopyAbs,
    ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', rawObj, objPath],
    outDir,
  );
  fs.unlinkSync(rawObj);
  return { objPath, exported, totalBytes: sorted.reduce((a, c) => a + c.bytes, 0) };
}

// Assemble a helper ELF object containing a scope's unowned retail .bss
// intervals (excluding C-owned bssContract static/common spans) and exporting
// every referenced unowned retail .bss symbol so it relocates cleanly in .bss
// and can never collide with packed .data/.rodata/.text or C .bss.
async function buildRetainedBssObject({
  scope,
  retailBssStart,
  retailBssEnd,
  producers,
  referencedSyms,
  definedSyms,
  fallbackVram,
  tc,
  outDir,
}) {
  if (!Number.isInteger(retailBssStart) || !Number.isInteger(retailBssEnd) || retailBssEnd <= retailBssStart) {
    return null;
  }
  const owned = [];
  for (const prod of producers) {
    const bc = prod.bssContract;
    if (!bc) continue;
    if (Number.isInteger(bc.staticBaseNumber) && Number.isInteger(bc.staticBytes) && bc.staticBytes > 0) {
      owned.push([bc.staticBaseNumber, bc.staticBaseNumber + bc.staticBytes]);
    }
    for (const c of bc.commonSymbols || []) {
      const sz = c.bytes || c.size || 4;
      if (Number.isInteger(c.vramNumber) && sz > 0) {
        owned.push([c.vramNumber, c.vramNumber + sz]);
      }
    }
  }
  owned.sort((a, b) => a[0] - b[0] || a[1] - b[1]);
  const unownedIntervals = [];
  let cursor = retailBssStart;
  for (const [os, oe] of owned) {
    if (oe <= cursor) continue;
    if (os >= retailBssEnd) break;
    if (os > cursor) unownedIntervals.push({ vramStart: cursor, vramEnd: Math.min(os, retailBssEnd) });
    cursor = Math.max(cursor, oe);
  }
  if (cursor < retailBssEnd) unownedIntervals.push({ vramStart: cursor, vramEnd: retailBssEnd });
  if (unownedIntervals.length === 0) return null;

  const symDefs = new Map();
  for (const sym of referencedSyms) {
    if (definedSyms.has(sym) || shiftable.SEGMENT_BOUNDARY_SYMBOL_RE?.test(sym)) continue;
    const v = fallbackVram.get(sym);
    if (!Number.isInteger(v) || v < retailBssStart || v >= retailBssEnd) continue;
    for (let i = 0; i < unownedIntervals.length; i += 1) {
      const iv = unownedIntervals[i];
      if (v >= iv.vramStart && v < iv.vramEnd) {
        if (!symDefs.has(i)) symDefs.set(i, []);
        symDefs.get(i).push({ sym, offset: v - iv.vramStart });
        break;
      }
    }
  }
  if (symDefs.size === 0) return null;

  const lines = ['.section .bss,"aw",@nobits'];
  const exported = new Set();
  let totalBytes = 0;
  for (let i = 0; i < unownedIntervals.length; i += 1) {
    const defs = symDefs.get(i);
    if (!defs || defs.length === 0) continue;
    defs.sort((a, b) => a.offset - b.offset || a.sym.localeCompare(b.sym));
    const iv = unownedIntervals[i];
    const align = (iv.vramStart & 7) === 0 ? 8 : (iv.vramStart & 3) === 0 ? 4 : (iv.vramStart & 1) === 0 ? 2 : 1;
    const lbl = `.Lret_bss_${i}`;
    lines.push(`.balign ${align}`);
    lines.push(`${lbl}:`);
    for (const def of defs) {
      if (exported.has(def.sym)) continue;
      exported.add(def.sym);
      lines.push(`.globl ${def.sym}`);
      lines.push(`.type ${def.sym},@object`);
      lines.push(`.set ${def.sym}, ${lbl} + ${def.offset}`);
    }
    const span = iv.vramEnd - iv.vramStart;
    lines.push(`  .space ${span}`);
    totalBytes += span;
  }
  lines.push('');
  const safeScope = scope.replace(/[^A-Za-z0-9_.-]/g, '_');
  const asmPath = path.join(outDir, `retained_bss_${safeScope}.s`);
  const rawObj = path.join(outDir, `retained_bss_${safeScope}.raw.o`);
  const objPath = path.join(outDir, `retained_bss_${safeScope}.o`);
  fs.writeFileSync(asmPath, lines.join('\n'));
  await runToolAsync(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', rawObj, asmPath], outDir);
  await runToolAsync(
    tc.objcopyAbs,
    ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', rawObj, objPath],
    outDir,
  );
  fs.unlinkSync(rawObj);
  return { objPath, exported, totalBytes };
}

function extractLinkedScopeImage(elf, startVram) {
  const textSec = elf.sections.find((s) => s.name === '.text');
  const roSec = elf.sections.find((s) => s.name === '.rodata');
  const dataSec = elf.sections.find((s) => s.name === '.data');
  const bssSec = elf.sections.find((s) => s.name === '.bss');

  const textEnd = n64.alignUp(textSec && textSec.size > 0 ? textSec.address + textSec.size : startVram, 16);
  let dataEnd = textEnd;
  for (const sec of [roSec, dataSec]) {
    if (sec && sec.size > 0 && sec.address + sec.size > dataEnd) {
      dataEnd = sec.address + sec.size;
    }
  }
  const dataRodataEnd = n64.alignUp(dataEnd, 16);
  const bssStart = dataRodataEnd;
  const bssEnd = n64.alignUp(
    bssSec && bssSec.size > 0 ? Math.max(bssStart, bssSec.address + bssSec.size) : bssStart,
    16,
  );
  const imageLen = dataRodataEnd - startVram;
  const image = Buffer.alloc(imageLen, 0);
  for (const sec of [textSec, roSec, dataSec]) {
    if (!sec || sec.size === 0) continue;
    const dstOff = sec.address - startVram;
    if (dstOff < 0 || dstOff + sec.size > imageLen) {
      throw new Error(`Section ${sec.name} (${p7.hex(sec.address)}..${p7.hex(sec.address + sec.size)}) falls outside flat image [${p7.hex(startVram)}..${p7.hex(dataRodataEnd)})`);
    }
    p7.elfSectionBytes(elf, sec).copy(image, dstOff);
  }
  return {
    image,
    vramStart: startVram,
    textStart: startVram,
    textEnd,
    dataRodataStart: textEnd,
    dataRodataEnd,
    bssStart,
    bssEnd,
    vramEnd: bssEnd,
  };
}

async function buildModRom(options = {}) {
  const started = Date.now();
  const outRomPath = path.resolve(options.outRom || DEFAULT_OUT_ROM);
  const baseromPath = path.resolve(options.baserom || DEFAULT_BASEROM);
  const workDir = path.resolve(options.workDir || DEFAULT_WORK_DIR);
  const requestedScopes = options.scopes ? new Set(options.scopes) : null;
  const rebuildAll = Boolean(options.all);
  const sourceOverrides = options.sourceOverrides || new Map();

  if (!fs.existsSync(baseromPath)) {
    throw new Error(`Normalized US Rev 0 baserom not found: ${baseromPath}`);
  }
  const phase8 = p8.loadPhase8Model();
  const baserom = fs.readFileSync(baseromPath);
  const expectedRomSha = phase8.model.config?.rom?.sha256;
  if (!expectedRomSha || p7.sha256Buffer(baserom) !== expectedRomSha) {
    throw new Error(`Baserom SHA-256 mismatch: expected ${expectedRomSha || '<missing>'}`);
  }

  const stPath = path.join(ROOT, 'build', 'current', 'state.json');
  if (!fs.existsSync(stPath)) {
    throw new Error('Verified build/current/state.json is required; run tools/verify.js first');
  }
  const st = JSON.parse(fs.readFileSync(stPath, 'utf8'));
  const repBytes = fs.readFileSync(st.report);
  if (st.buildReport?.sha256 && p7.sha256Buffer(repBytes) !== st.buildReport.sha256) {
    throw new Error('build/current build-report.json SHA-256 mismatch');
  }
  const rep = JSON.parse(repBytes.toString('utf8'));

  const tc = realTc.assertToolchainAvailable(realTc.loadToolchainConfig());
  const localTools = resolveLocalTools({ readOnly: true });
  const compilerProfiles = loadCompilerProfiles();
  const idoCfg = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'ido-5.3-toolchain.json'), 'utf8'));
  const idoObjcopy = path.resolve(ROOT, idoCfg.objcopy.path);
  if (!fs.existsSync(idoObjcopy) || p7.sha256File(idoObjcopy) !== idoCfg.objcopy.sha256) {
    throw new Error('Pinned mips64-elf-objcopy.exe missing or hash drift');
  }

  const objDir = path.join(workDir, 'objects');
  const linkDir = path.join(workDir, 'links');
  fs.mkdirSync(objDir, { recursive: true });
  fs.mkdirSync(linkDir, { recursive: true });

  const targetBySym = new Map(phase8.targets.map((t) => [t.symbol, t]));
  const overlayById = new Map(phase8.model.overlays.map((o) => [o.descriptor_id, o]));
  const overlayGroups = n64.loadOverlayGroups();
  const overlayPredecessors = n64.buildOverlayPredecessors(overlayById, overlayGroups);
  const fallbackVram = buildFallbackVramMap(phase8, st.output);
  const { scopeRetail, unclaimedByScope } = analyzeScopeRetailLayout(phase8, rep);

  // Group producers by scope identically to check_shiftable.js, capturing
  // contiguous retail section slots for in-place direct-DMA slab patching.
  const tuBySource = new Map((phase8.translationUnits || []).map((u) => [u.source, u]));
  const sectionSlotByName = new Map();
  for (const row of phase8.model.rows) {
    for (const sl of row.slices) {
      sectionSlotByName.set(sl.sectionName, {
        vramStart: sl.vramStart,
        romStart: sl.romStart,
        bytes: sl.bytes,
      });
    }
  }
  const producersByKey = new Map();
  const scopes = new Map();
  for (const r of rep.targetReplacements) {
    const t = targetBySym.get(r.symbol);
    if (!t) throw new Error(`Missing Phase 8 target for ${r.symbol}`);
    const scope = shiftable.resolveTargetScope(t);
    const isKmc = Boolean(r.compilerAssembly);
    const inputRel = isKmc ? r.compilerAssembly : (r.rawCompilerObject || r.sourceObject.replace(/\.source-object\.o$/, '.raw-compiler-object.o'));
    const key = `${scope}|${inputRel}`;
    if (!producersByKey.has(key)) {
      const idx = producersByKey.size;
      const safeName = `u_${String(idx).padStart(4, '0')}_${path.basename(inputRel).replace(/[^A-Za-z0-9_.-]/g, '_')}.o`;
      const tu = tuBySource.get(t.source) || null;
      producersByKey.set(key, {
        key,
        scope,
        source: t.source,
        compilerProfile: r.compilerProfile || compilerProfiles.defaultProfileId,
        expectedSourceSha256: r.sourceSha256 || null,
        expectedInputSha256: r.compilationInput?.sha256 || null,
        isKmc,
        inputRel,
        inputAbs: path.join(st.output, inputRel),
        phase8SourceObjAbs: r.sourceObject ? path.join(st.output, r.sourceObject) : null,
        phase8CObjectAbs: r.cObject ? path.join(st.output, r.cObject) : null,
        expectedAsmSha256: isKmc ? r.compilerAssemblySha256 : null,
        expectedRawObjSha256: !isKmc ? (r.rawCompilerObjectSha256 || null) : null,
        outObjAbs: path.join(objDir, safeName),
        minVram: Infinity,
        targets: [],
        tu,
        retailRodata: tu ? contiguousOwnerSpan(tu.rodataOwners) : null,
        retailData: tu ? contiguousOwnerSpan(tu.dataOwners) : null,
        bssContract: tu?.bssContract || null,
        hasAuxiliaries: false,
      });
      if (!scopes.has(scope)) scopes.set(scope, { scope, overlayId: t.overlayDescriptorId, producers: [], minVram: Infinity });
      scopes.get(scope).producers.push(producersByKey.get(key));
    }
    const prod = producersByKey.get(key);
    prod.targets.push(t);
    if ((t.auxiliarySections || []).length > 0 || t.auxiliaryProjection) prod.hasAuxiliaries = true;
    if (t.vramStartNumber < prod.minVram) prod.minVram = t.vramStartNumber;
    if (t.vramStartNumber < scopes.get(scope).minVram) scopes.get(scope).minVram = t.vramStartNumber;
  }

  for (const prod of producersByKey.values()) {
    prod.retailText = contiguousOwnerSpan(prod.targets.flatMap((t) => t.textOwners || []));
  }

  for (const sc of scopes.values()) {
    sc.producers.sort((a, b) => a.minVram - b.minVram || a.key.localeCompare(b.key));
  }

  // Detect modified tracked C sources (or explicit test overrides) against build/current.
  const dirtyScopes = new Set();
  const modifiedSources = [];
  const explicitTargetMode = Boolean(rebuildAll || requestedScopes || sourceOverrides.size > 0);
  const autoScanWorkingTree = options.scanWorkingTree !== undefined
    ? Boolean(options.scanWorkingTree)
    : !explicitTargetMode;

  const prodsToScan = [];
  for (const prod of producersByKey.values()) {
    const overrideSource = sourceOverrides.get(prod.source);
    if (overrideSource) {
      prod.overrideSource = overrideSource;
      prod.needsFreshCompile = true;
      dirtyScopes.add(prod.scope);
      modifiedSources.push(prod.source);
      continue;
    }
    if ((rebuildAll && prod.scope.startsWith('ovl_')) || requestedScopes?.has(prod.scope)) {
      prod.needsFreshCompile = true;
      dirtyScopes.add(prod.scope);
      continue;
    }
    if (autoScanWorkingTree && prod.expectedInputSha256) {
      prodsToScan.push(prod);
    }
  }
  if (prodsToScan.length > 0) {
    // Fast path: check raw source file SHA-256 and newest include/ header mtime first.
    let newestHeaderMtimeMs = 0;
    const includeRoot = path.join(ROOT, 'include');
    const walkHeaders = (dir) => {
      if (!fs.existsSync(dir)) return;
      for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
        const full = path.join(dir, entry.name);
        if (entry.isDirectory()) walkHeaders(full);
        else if (entry.isFile()) {
          const mt = fs.statSync(full).mtimeMs;
          if (mt > newestHeaderMtimeMs) newestHeaderMtimeMs = mt;
        }
      }
    };
    walkHeaders(includeRoot);
    const stateMtimeMs = fs.statSync(stPath).mtimeMs;
    const headersMaybeDirty = newestHeaderMtimeMs > stateMtimeMs;

    const toPreprocess = [];
    for (const prod of prodsToScan) {
      const srcAbs = path.join(ROOT, ...prod.source.split('/'));
      const rawChanged = !prod.expectedSourceSha256 || p7.sha256File(srcAbs) !== prod.expectedSourceSha256;
      if (rawChanged || headersMaybeDirty) toPreprocess.push(prod);
    }
    if (toPreprocess.length > 0) {
      await mapConcurrent(toPreprocess, defaultConcurrency(), async (prod) => {
        const cls = classifySource(prod.source);
        const curSha = p7.sha256Buffer(compilationInputBytes(cls));
        if (curSha !== prod.expectedInputSha256) {
          prod.needsFreshCompile = true;
          dirtyScopes.add(prod.scope);
          modifiedSources.push(prod.source);
        }
      });
    }
  }
  if (requestedScopes) {
    for (const s of requestedScopes) {
      if (!scopes.has(s)) throw new Error(`Unknown scope in --scopes: ${s}`);
      dirtyScopes.add(s);
    }
  }

  // Zero-edit fast path: write clean retail copy with verified CIC-6102 CRC.
  if (dirtyScopes.size === 0) {
    const outRom = Buffer.from(baserom);
    const crc = n64.patchCic6102Crc(outRom);
    fs.mkdirSync(path.dirname(outRomPath), { recursive: true });
    fs.writeFileSync(outRomPath, outRom);
    return {
      status: 'pass',
      outRom: outRomPath,
      romBytes: outRom.length,
      crc1: p7.hex(crc.crc1),
      crc2: p7.hex(crc.crc2),
      modifiedSources: [],
      linkedScopes: [],
      patchedOverlays: [],
      patchedSlabs: [],
      elapsedMs: Date.now() - started,
    };
  }

  // Reject edits to mixed libultra-ASM early-boot-linear cleanly instead of corrupting boot code.
  for (const s of dirtyScopes) {
    if (scopeRetail.get(s)?.hasAsmCode) {
      throw new Error(`Scope ${s} mixes C with unreplaced ASM code and cannot be relocated independently by build_mod.js`);
    }
  }

  // Ensure every producer object is compiled or materialized for symbol/dependency tracking.
  const preparedProducers = new Set();
  async function ensureProducersBuilt(scopeNames) {
    const todo = [];
    for (const name of scopeNames) {
      const sc = scopes.get(name);
      if (!sc) continue;
      for (const prod of sc.producers) {
        if (preparedProducers.has(prod.key)) continue;
        preparedProducers.add(prod.key);
        todo.push(prod);
      }
    }
    if (todo.length === 0) return;
    await mapConcurrent(todo, defaultConcurrency(), async (prod) => {
      if (prod.needsFreshCompile) {
        const srcPath = prod.overrideSource || prod.source;
        const rawObj = prod.outObjAbs + '.raw.o';
        compileRawUnitObject({
          sourcePath: srcPath,
          profileId: prod.compilerProfile,
          outObjPath: rawObj,
          allowHybrid: false,
          localTools,
          compilerProfiles,
          toolchainConfig: tc,
          assemblerPath: tc.assemblerAbs,
        });
        const stripTool = prod.isKmc ? tc.objcopyAbs : idoObjcopy;
        const stripFlags = prod.isKmc
          ? ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note']
          : ['--remove-section=.mdebug', '--remove-section=.reginfo', '--remove-section=.options', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note'];
        await runToolAsync(stripTool, [...stripFlags, rawObj, prod.outObjAbs], objDir);
        fs.unlinkSync(rawObj);
      } else if (prod.isKmc) {
        if (prod.expectedAsmSha256 && p7.sha256File(prod.inputAbs) !== prod.expectedAsmSha256) {
          throw new Error(`Authenticated compiler assembly hash drift: ${prod.inputAbs}`);
        }
        const rawObj = prod.outObjAbs + '.raw.o';
        await runToolAsync(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', rawObj, prod.inputAbs], objDir);
        const rawElf = p7.parseElfFile(rawObj);
        await runToolAsync(
          tc.objcopyAbs,
          [
            '--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note',
            ...(n64.hasWritableUnallocatedRodata(rawElf) ? ['--set-section-flags', '.rodata=alloc,readonly,load,data'] : []),
            rawObj,
            prod.outObjAbs,
          ],
          objDir,
        );
        fs.unlinkSync(rawObj);
      } else {
        if (prod.expectedRawObjSha256 && p7.sha256File(prod.inputAbs) !== prod.expectedRawObjSha256) {
          throw new Error(`Authenticated raw IDO object hash drift: ${prod.inputAbs}`);
        }
        await runToolAsync(
          idoObjcopy,
          ['--remove-section=.mdebug', '--remove-section=.reginfo', '--remove-section=.options', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', prod.inputAbs, prod.outObjAbs],
          objDir,
        );
      }
      const elf = p7.parseElfFile(prod.outObjAbs);
      prod.elf = elf;
      prod.definedGlobals = new Set();
      prod.undefinedRefs = new Set();
      prod.commonSymbols = [];
      for (const s of elf.symbols) {
        if (s.name && s.sectionIndex !== 0 && (s.sectionIndex < 0xFF00 || s.sectionIndex === 0xFFF2) && s.binding === 1) {
          prod.definedGlobals.add(s.name);
        }
        if (s.name && s.sectionIndex === 0xFFF2 && s.binding === 1) {
          prod.commonSymbols.push({ name: s.name, size: s.size });
        }
      }
      for (const relSec of elf.sections.filter((s) => (s.type === 9 || s.type === 4) && s.size > 0)) {
        for (const r of shiftable.readRelRecords(elf, relSec.name)) {
          if (r.symName && r.symSec === 0) prod.undefinedRefs.add(r.symName);
        }
      }
    });
  }

  // Scan Phase 8 source objects across ALL 49 scopes once (~0.6s, zero tool spawns)
  // to build a complete global reverse-caller index (sym -> referencing scopes) and
  // mixed-ASM fixed-caller guard (slab:early-boot-linear).
  const allScopeNames = [...scopes.keys()];
  const mixedAsmScopes = allScopeNames.filter((s) => scopeRetail.get(s)?.hasAsmCode);
  const mixedAsmScopeSet = new Set(mixedAsmScopes);
  const residentScopeSet = new Set(RESIDENT_SCOPES);
  const retailDescById = new Map();
  const retailDescVramEndById = new Map();
  for (const id of overlayById.keys()) {
    const desc = n64.readOverlayDescriptor(baserom, id);
    retailDescById.set(id, desc);
    retailDescVramEndById.set(id, desc.vramEnd);
  }

  function canCoexistAtRuntime(scopeA, scopeB) {
    if (scopeA === scopeB) return true;
    const ra = scopeRetail.get(scopeA);
    const rb = scopeRetail.get(scopeB);
    if (!ra || !rb) return false;
    return ra.bssCeiling <= rb.vramStart || rb.bssCeiling <= ra.vramStart;
  }

  const globalCallerScopesBySym = new Map();
  const fixedCallerRefs = new Map();
  for (const prod of producersByKey.values()) {
    if (!prod.phase8SourceObjAbs || !fs.existsSync(prod.phase8SourceObjAbs)) {
      throw new Error(`Missing Phase 8 source object for ${prod.source}: ${prod.phase8SourceObjAbs}`);
    }
    const srcElf = p7.parseElfFile(prod.phase8SourceObjAbs);
    const defs = new Set();
    for (const sym of srcElf.symbols) {
      if (sym.name && sym.sectionIndex !== 0 && (sym.sectionIndex < 0xFF00 || sym.sectionIndex === 0xFFF2) && sym.binding === 1) {
        defs.add(sym.name);
      }
    }
    prod.phase8DefinedGlobals = defs;
    const refs = new Set();
    for (const relSec of srcElf.sections.filter((s) => (s.type === 9 || s.type === 4) && s.size > 0)) {
      for (const r of shiftable.readRelRecords(srcElf, relSec.name)) {
        if (r.symName && r.symSec === 0) refs.add(r.symName);
      }
    }
    prod.phase8UndefinedRefs = refs;
    for (const sym of refs) {
      if (!globalCallerScopesBySym.has(sym)) globalCallerScopesBySym.set(sym, new Set());
      globalCallerScopesBySym.get(sym).add(prod.scope);
      if (mixedAsmScopeSet.has(prod.scope)) {
        if (!fixedCallerRefs.has(sym)) fixedCallerRefs.set(sym, new Set());
        fixedCallerRefs.get(sym).add(prod.source);
      }
    }
  }

  await ensureProducersBuilt(dirtyScopes);

  // Index cold_*/overlay_* loader segment boundary symbols (including dcache_bss_start
  // and overlay_{a,b,c}_* scenario loader symbols).
  const SCENARIO_BOUNDARY_KEY_BY_SCOPE = Object.freeze({
    'slab:scenario-loader-00171ea0': 'a',
    'slab:scenario-loader-001a2c20': 'b',
    'slab:scenario-loader-001b2670': 'c',
  });
  const boundarySymbolsByKey = new Map();
  const BOUNDARY_SYM_RE = /^(?:cold|overlay)_([0-9a-f]+|[a-c])_(dma_text_start|icache_text_start|icache_data_start|dcache_data_start|dcache_bss_start|bss_start|bss_end)$/;
  for (const sym of fallbackVram.keys()) {
    const m = BOUNDARY_SYM_RE.exec(sym);
    if (!m) continue;
    const keyId = m[1].toLowerCase();
    if (!boundarySymbolsByKey.has(keyId)) boundarySymbolsByKey.set(keyId, []);
    boundarySymbolsByKey.get(keyId).push({ sym, kind: m[2] });
  }

  const retainedByScope = new Map();
  const retainedBssByScope = new Map();
  let dirtyGeneration = 0;
  function collectCoResidentRefsFor(scopeName) {
    const refs = new Set();
    const sc = scopes.get(scopeName);
    for (const prod of sc.producers) {
      for (const u of prod.undefinedRefs || prod.phase8UndefinedRefs || []) refs.add(u);
    }
    for (const [sym, callerScopes] of globalCallerScopesBySym.entries()) {
      for (const other of callerScopes) {
        if (other !== scopeName && canCoexistAtRuntime(scopeName, other)) {
          refs.add(sym);
          break;
        }
      }
    }
    for (const dirty of dirtyScopes) {
      if (dirty === scopeName || !canCoexistAtRuntime(scopeName, dirty)) continue;
      for (const prod of scopes.get(dirty)?.producers || []) {
        for (const u of prod.undefinedRefs || []) refs.add(u);
      }
    }
    return refs;
  }

  async function getRetainedObj(scopeName) {
    const cached = retainedByScope.get(scopeName);
    if (cached && cached.generation === dirtyGeneration) return cached.built;
    const built = await buildRetainedAsmDataObject({
      scope: scopeName,
      chunks: unclaimedByScope.get(scopeName) || [],
      referencedSyms: collectCoResidentRefsFor(scopeName),
      fallbackVram,
      baserom,
      tc,
      outDir: objDir,
    });
    retainedByScope.set(scopeName, { generation: dirtyGeneration, built });
    return built;
  }

  async function getRetainedBssObj(scopeName, definedSyms) {
    const cached = retainedBssByScope.get(scopeName);
    if (cached && cached.generation === dirtyGeneration) return cached.built;
    const sc = scopes.get(scopeName);
    const retailBssStart = sc.overlayId !== null
      ? overlayById.get(sc.overlayId).bss_start
      : scopeRetail.get(scopeName)?.vramEnd;
    const retailBssEnd = sc.overlayId !== null
      ? overlayById.get(sc.overlayId).bss_end_exclusive
      : scopeRetail.get(scopeName)?.bssCeiling;
    const built = await buildRetainedBssObject({
      scope: scopeName,
      retailBssStart,
      retailBssEnd,
      producers: sc.producers,
      referencedSyms: collectCoResidentRefsFor(scopeName),
      definedSyms,
      fallbackVram,
      tc,
      outDir: objDir,
    });
    retainedBssByScope.set(scopeName, { generation: dirtyGeneration, built });
    return built;
  }

  async function linkModScope(sc, startVram, externalOverrides) {
    const retained = await getRetainedObj(sc.scope);
    const defined = new Set(sc.producers.flatMap((p) => [...p.definedGlobals]));
    if (retained) for (const s of retained.exported) defined.add(s);
    const retainedBss = await getRetainedBssObj(sc.scope, defined);
    if (retainedBss) for (const s of retainedBss.exported) defined.add(s);
    const undef = new Set(sc.producers.flatMap((p) => [...p.undefinedRefs]).filter((s) => !defined.has(s)));

    const aliasLines = [];
    const usedFallbackAliases = new Map();
    const missing = [];
    for (const sym of [...undef].sort()) {
      if (externalOverrides && externalOverrides.has(sym)) {
        aliasLines.push(`${sym} = ${p7.hex(externalOverrides.get(sym))};`);
      } else if (fallbackVram.has(sym)) {
        const addr = fallbackVram.get(sym);
        aliasLines.push(`${sym} = ${p7.hex(addr)};`);
        usedFallbackAliases.set(sym, addr);
      } else {
        missing.push(sym);
      }
    }
    if (missing.length > 0) {
      throw new Error(`Mod link failed: scope ${sc.scope} has unresolved symbols: ${missing.slice(0, 10).join(', ')}`);
    }

    const safeScope = sc.scope.replace(/[^A-Za-z0-9_.-]/g, '_');
    const ldPath = path.join(linkDir, `${safeScope}.ld`);
    const elfPath = path.join(linkDir, `${safeScope}.elf`);
    const mapPath = path.join(linkDir, `${safeScope}.map`);
    const ldText = [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .text ${p7.hex(startVram)} : {`,
      '    *(.text)',
      '  }',
      '  . = ALIGN(16);',
      '  .rodata : { *(.rodata) }',
      '  . = ALIGN(16);',
      '  .data : { *(.data) }',
      '  . = ALIGN(16);',
      '  .bss (NOLOAD) : { *(.bss) *(.sbss) *(.scommon) *(COMMON) }',
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) *(.mdebug) *(.options) }',
      '}',
      ...aliasLines,
      '',
    ].join('\n');
    fs.writeFileSync(ldPath, ldText);
    const objInputs = sc.producers.map((p) => path.relative(linkDir, p.outObjAbs));
    if (retained) objInputs.push(path.relative(linkDir, retained.objPath));
    if (retainedBss) objInputs.push(path.relative(linkDir, retainedBss.objPath));
    await runToolAsync(
      tc.toolsAbs.linker,
      [...tc.linkerFlags, '-Map', mapPath, '-T', ldPath, '-o', elfPath, ...objInputs],
      linkDir,
    );
    const elf = p7.parseElfFile(elfPath);
    const parsed = shiftable.parseLinkSymbols(elf);
    const extracted = extractLinkedScopeImage(elf, startVram);
    return { mode: 'full', elf, parsed, extracted, usedFallbackAliases };
  }

  // Link affected producer(s) of a scope in place at their exact retail section
  // addresses when not explicitly forced into full relink and not displaced by a
  // growing predecessor overlay: freshly compiled modified producers when they fit
  // within their retail .text/.rodata/.data/.bss slots, and unmodified caller
  // producers (pulled in by a moved symbol) via their Phase 8 projected source
  // objects. Keeps all unrelated producers and fixed early-boot-linear targets unmoved.
  async function tryLinkScopeInPlace(sc, startVram, retailStart, externalOverrides) {
    if (requestedScopes?.has(sc.scope)) return null;
    if (sc.overlayId !== null && startVram !== retailStart) return null;
    const affectedProds = sc.producers.filter((p) => (
      p.needsFreshCompile
      || (externalOverrides && externalOverrides.size > 0 && [...(p.undefinedRefs || p.phase8UndefinedRefs || [])].some((u) => externalOverrides.has(u)))
    ));
    if (affectedProds.length === 0) return null;

    const secInfo = (elf, name) => elf.sections.find((s) => s.name === name) || null;
    const fitsWithZeroTailPad = (elf, secName, slot) => {
      const sec = secInfo(elf, secName);
      if (!sec || sec.size === 0) return { ok: true, size: 0 };
      if (!slot) return { ok: false, size: sec.size };
      if (sec.size <= slot.bytes) return { ok: true, size: sec.size };
      const align = Math.max(sec.alignment || 4, 16);
      if (sec.size > n64.alignUp(slot.bytes, align)) return { ok: false, size: sec.size };
      const bytes = p7.elfSectionBytes(elf, sec);
      for (let i = slot.bytes; i < bytes.length; i += 1) {
        if (bytes[i] !== 0) return { ok: false, size: sec.size };
      }
      return { ok: true, size: sec.size, trimToSlot: true };
    };
    const producerAuxSlotMap = (prod) => {
      const m = new Map();
      for (const a of prod.tu?.auxiliaries || []) {
        if (a.inputSection && a.auxiliary) {
          m.set(a.inputSection, {
            vramStart: a.auxiliary.vramStartNumber,
            romStart: a.auxiliary.romStartNumber,
            bytes: a.auxiliary.bytes,
            allowSourcePrefixTrim: Boolean(a.auxiliary.sourceObjectPrefix
              && (a.auxiliary.sourceObjectPrefix.discardedTerminalAlignment
                || a.auxiliary.sourceObjectPrefix.prefixBytes === a.auxiliary.bytes)),
          });
        }
      }
      for (const t of prod.targets) {
        for (const a of t.auxiliarySections || []) {
          if (a.outputSection && !m.has(a.outputSection)) {
            m.set(a.outputSection, {
              vramStart: a.vramStartNumber,
              romStart: a.romStartNumber,
              bytes: a.bytes,
              allowSourcePrefixTrim: Boolean(a.sourceObjectPrefix
                && (a.sourceObjectPrefix.discardedTerminalAlignment
                  || a.sourceObjectPrefix.prefixBytes === a.bytes)),
            });
          }
        }
      }
      return m;
    };

    const plan = [];
    for (const prod of affectedProds) {
      if (prod.needsFreshCompile) {
        if (prod.hasAuxiliaries || !prod.retailText) return null;
        const tFit = fitsWithZeroTailPad(prod.elf, '.text', prod.retailText);
        const rFit = fitsWithZeroTailPad(prod.elf, '.rodata', prod.retailRodata);
        const dFit = fitsWithZeroTailPad(prod.elf, '.data', prod.retailData);
        const bSize = secInfo(prod.elf, '.bss')?.size || 0;
        if (!tFit.ok || !rFit.ok || !dFit.ok) return null;
        if (bSize > 0 && (!prod.bssContract || !Number.isInteger(prod.bssContract.staticBaseNumber)
            || bSize > (prod.bssContract.staticBytes || 0))) {
          return null;
        }
        const contractCommon = new Map(
          (prod.bssContract?.commonSymbols || []).map((c) => [c.symbol, { vramNumber: c.vramNumber, bytes: c.bytes }]),
        );
        for (const c of prod.commonSymbols || []) {
          const spec = contractCommon.get(c.name);
          if (!spec || !Number.isInteger(spec.bytes) || c.size > spec.bytes) return null;
        }
        plan.push({
          kind: 'modified',
          prod,
          tSize: tFit.size,
          rSize: rFit.size,
          dSize: dFit.size,
          bSize,
          trimMap: { '.text': Boolean(tFit.trimToSlot), '.rodata': Boolean(rFit.trimToSlot), '.data': Boolean(dFit.trimToSlot) },
          contractCommon,
        });
      } else {
        const callerObjAbs = (prod.phase8CObjectAbs && fs.existsSync(prod.phase8CObjectAbs))
          ? prod.phase8CObjectAbs
          : prod.phase8SourceObjAbs;
        if (!callerObjAbs || !fs.existsSync(callerObjAbs)) return null;
        const srcElf = p7.parseElfFile(callerObjAbs);
        const auxSlots = producerAuxSlotMap(prod);
        const hasWritableRodata = n64.hasWritableUnallocatedRodata(srcElf);
        const allocSecs = srcElf.sections.filter(
          (s) => (((s.flags & 2) !== 0) || (s.name === '.rodata' && s.flags === 0x1)) && s.size > 0 && s.name !== '.reginfo',
        );
        const secEntries = [];
        for (const s of allocSecs) {
          if (s.name === '.bss') {
            if (!prod.bssContract || !Number.isInteger(prod.bssContract.staticBaseNumber)) return null;
            secEntries.push({ name: '.bss', isBss: true, vramStart: prod.bssContract.staticBaseNumber, alignment: s.alignment });
            continue;
          }
          const slot = auxSlots.get(s.name)
            || sectionSlotByName.get(s.name)
            || (s.name === '.rodata' ? prod.retailRodata : s.name === '.data' ? prod.retailData : null);
          if (!slot) return null;
          if (s.size > slot.bytes && !slot.allowSourcePrefixTrim) return null;
          secEntries.push({ name: s.name, isBss: false, slot, alignment: s.alignment, size: s.size });
        }
        if (secEntries.length === 0) return null;
        const contractCommon = new Map(
          (prod.bssContract?.commonSymbols || []).map((c) => [c.symbol, { vramNumber: c.vramNumber, bytes: c.bytes }]),
        );
        const srcUndef = new Set();
        const srcDef = new Set();
        const srcAbs = new Set();
        for (const sym of srcElf.symbols) {
          if (!sym.name || sym.binding !== 1 || sym.sectionIndex === 0) continue;
          if (sym.sectionIndex < 0xFF00 || sym.sectionIndex === 0xFFF2) srcDef.add(sym.name);
          else if (sym.sectionIndex === 0xFFF1) srcAbs.add(sym.name);
        }
        for (const relSec of srcElf.sections.filter((s) => (s.type === 9 || s.type === 4) && s.size > 0)) {
          for (const r of shiftable.readRelRecords(srcElf, relSec.name)) {
            if (r.symName && r.symSec === 0) srcUndef.add(r.symName);
          }
        }
        plan.push({
          kind: 'caller-projected',
          prod,
          callerObjAbs,
          hasWritableRodata,
          secEntries,
          contractCommon,
          srcDef,
          srcAbs,
          srcUndef,
        });
      }
    }

    const patches = [];
    const byName = new Map();
    const safeScope = sc.scope.replace(/[^A-Za-z0-9_.-]/g, '_');
    for (let idx = 0; idx < plan.length; idx += 1) {
      const item = plan[idx];
      const { prod, contractCommon } = item;
      const aliasLines = [];
      const missing = [];
      for (const [sym, spec] of contractCommon.entries()) {
        if (item.kind === 'caller-projected' && (item.srcDef.has(sym) || item.srcAbs.has(sym))) continue;
        aliasLines.push(`${sym} = ${p7.hex(spec.vramNumber)};`);
      }
      const undefSet = item.kind === 'caller-projected' ? item.srcUndef : (prod.undefinedRefs || new Set());
      const defSet = item.kind === 'caller-projected' ? item.srcDef : prod.definedGlobals;
      for (const sym of [...undefSet].sort()) {
        if (defSet.has(sym) || contractCommon.has(sym) || (item.kind === 'caller-projected' && item.srcAbs.has(sym))) continue;
        if (externalOverrides && externalOverrides.has(sym)) {
          aliasLines.push(`${sym} = ${p7.hex(externalOverrides.get(sym))};`);
        } else if (fallbackVram.has(sym)) {
          aliasLines.push(`${sym} = ${p7.hex(fallbackVram.get(sym))};`);
        } else {
          missing.push(sym);
        }
      }
      if (missing.length > 0) {
        throw new Error(`In-place mod link failed for ${prod.source}: unresolved symbols: ${missing.slice(0, 10).join(', ')}`);
      }

      const ldPath = path.join(linkDir, `${safeScope}_inplace_${idx}.ld`);
      const elfPath = path.join(linkDir, `${safeScope}_inplace_${idx}.elf`);
      const mapPath = path.join(linkDir, `${safeScope}_inplace_${idx}.map`);
      const sections = [];
      let objPathToLink;
      if (item.kind === 'modified') {
        const alignArgs = [];
        for (const [secName, slot] of [
          ['.text', prod.retailText],
          ['.rodata', item.rSize > 0 ? prod.retailRodata : null],
          ['.data', item.dSize > 0 ? prod.retailData : null],
        ]) {
          const sec = slot ? secInfo(prod.elf, secName) : null;
          if (sec && sec.alignment > 4 && (slot.vramStart % sec.alignment) !== 0) {
            const slotAlign = Math.max(4, Math.min(sec.alignment, (slot.vramStart & -slot.vramStart) >>> 0));
            alignArgs.push('--set-section-alignment', `${secName}=${slotAlign}`);
          }
        }
        if (alignArgs.length > 0) {
          objPathToLink = path.join(linkDir, `${safeScope}_inplace_${idx}.aligned.o`);
          await runToolAsync(idoObjcopy, [...alignArgs, prod.outObjAbs, objPathToLink], linkDir);
        } else {
          objPathToLink = prod.outObjAbs;
        }
        sections.push(`  .text ${p7.hex(prod.retailText.vramStart)} : { *(.text) }`);
        if (item.rSize > 0) sections.push(`  .rodata ${p7.hex(prod.retailRodata.vramStart)} : { *(.rodata) }`);
        if (item.dSize > 0) sections.push(`  .data ${p7.hex(prod.retailData.vramStart)} : { *(.data) }`);
        if (item.bSize > 0) sections.push(`  .bss ${p7.hex(prod.bssContract.staticBaseNumber)} (NOLOAD) : { *(.bss) }`);
      } else {
        const objcopyArgs = [];
        if (item.hasWritableRodata) {
          objcopyArgs.push('--set-section-flags', '.rodata=alloc,readonly,load,data');
        }
        for (const se of item.secEntries) {
          const targetVram = se.isBss ? se.vramStart : se.slot.vramStart;
          if (se.alignment > 4 && (targetVram % se.alignment) !== 0) {
            const slotAlign = Math.max(4, Math.min(se.alignment, (targetVram & -targetVram) >>> 0));
            objcopyArgs.push('--set-section-alignment', `${se.name}=${slotAlign}`);
          }
        }
        if (objcopyArgs.length > 0) {
          objPathToLink = path.join(linkDir, `${safeScope}_inplace_${idx}.aligned.o`);
          await runToolAsync(idoObjcopy, [...objcopyArgs, item.callerObjAbs, objPathToLink], linkDir);
        } else {
          objPathToLink = item.callerObjAbs;
        }
        for (const se of item.secEntries) {
          if (se.isBss) {
            sections.push(`  .bss ${p7.hex(se.vramStart)} (NOLOAD) : { *(.bss) }`);
          } else {
            sections.push(`  ${se.name} ${p7.hex(se.slot.vramStart)} : { *(${se.name}) }`);
          }
        }
      }
      sections.push('  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) *(.mdebug) *(.options) }');
      const ldText = [
        'OUTPUT_ARCH(mips)',
        'SECTIONS {',
        ...sections,
        '}',
        ...aliasLines,
        '',
      ].join('\n');
      fs.writeFileSync(ldPath, ldText);
      await runToolAsync(
        tc.toolsAbs.linker,
        [...tc.linkerFlags, '-Map', mapPath, '-T', ldPath, '-o', elfPath, path.relative(linkDir, objPathToLink)],
        linkDir,
      );
      const elf = p7.parseElfFile(elfPath);
      const unplacedZero = elf.sections.find(
        (s) => s.size > 0 && (s.flags & 3) !== 0 && s.address === 0 && !s.name.startsWith('.rel'),
      );
      if (unplacedZero) return null;
      const parsed = shiftable.parseLinkSymbols(elf);
      for (const [sym, info] of parsed.byName.entries()) byName.set(sym, info);
      if (item.kind === 'modified') {
        const secSpecs = [
          { name: '.text', slot: prod.retailText, active: item.tSize > 0 },
          { name: '.rodata', slot: prod.retailRodata, active: item.rSize > 0 },
          { name: '.data', slot: prod.retailData, active: item.dSize > 0 },
        ];
        for (const spec of secSpecs) {
          if (!spec.active) continue;
          const sec = elf.sections.find((s) => s.name === spec.name);
          if (!sec || sec.address !== spec.slot.vramStart) return null;
          const raw = Buffer.from(p7.elfSectionBytes(elf, sec));
          let trimmed = raw;
          if (raw.length > spec.slot.bytes) {
            if (!item.trimMap[spec.name]) return null;
            for (let i = spec.slot.bytes; i < raw.length; i += 1) {
              if (raw[i] !== 0) return null;
            }
            trimmed = raw.subarray(0, spec.slot.bytes);
          }
          patches.push({
            source: prod.source,
            section: spec.name,
            romStart: spec.slot.romStart,
            slotBytes: spec.slot.bytes,
            bytes: trimmed,
          });
        }
      } else {
        for (const se of item.secEntries) {
          if (se.isBss) continue;
          const sec = elf.sections.find((s) => s.name === se.name);
          if (!sec || sec.address !== se.slot.vramStart) return null;
          const raw = Buffer.from(p7.elfSectionBytes(elf, sec));
          if (raw.length > se.size) return null;
          let trimmed = raw;
          if (raw.length > se.slot.bytes) {
            if (!se.slot.allowSourcePrefixTrim) return null;
            for (let i = se.slot.bytes; i < raw.length; i += 1) {
              if (raw[i] !== 0) return null;
            }
            trimmed = raw.subarray(0, se.slot.bytes);
          }
          if (trimmed.length > se.slot.bytes) return null;
          patches.push({
            source: prod.source,
            section: se.name,
            romStart: se.slot.romStart,
            slotBytes: se.slot.bytes,
            bytes: trimmed,
          });
        }
      }
    }
    return { mode: 'in-place', parsed: { byName }, patches };
  }

  // Iteratively link dirty scopes, propagate moved symbols and displaced overlay
  // successors (including reservation ceilings) to all co-resident callers, and
  // converge on a consistent global link.
  const linkedResults = new Map();
  const overlayLayout = new Map();
  for (const [id, ovl] of overlayById.entries()) {
    const desc = retailDescById.get(id);
    overlayLayout.set(id, {
      vramStart: ovl.text_start,
      vramEnd: ovl.bss_end_exclusive,
      descriptorVramEnd: desc.vramEnd,
    });
  }
  function effectiveOverlayEndForSucc(predId, succId) {
    const layPred = overlayLayout.get(predId);
    const retPredDescEnd = retailDescVramEndById.get(predId);
    const retSuccStart = overlayById.get(succId).text_start;
    if (Number.isInteger(retPredDescEnd) && retPredDescEnd <= retSuccStart) {
      return Math.max(layPred.vramEnd, layPred.descriptorVramEnd);
    }
    return layPred.vramEnd;
  }

  const movedByScope = new Map();
  const MAX_CONVERGENCE_PASSES = 8;
  let converged = false;

  for (let pass = 0; pass < MAX_CONVERGENCE_PASSES; pass += 1) {
    const orderedDirty = [...dirtyScopes]
      .map((name) => scopes.get(name))
      .sort((a, b) => a.minVram - b.minVram || a.scope.localeCompare(b.scope));

    const prevDirtyCount = dirtyScopes.size;
    let symChanged = false;

    for (const sc of orderedDirty) {
      const retailStart = sc.overlayId !== null ? overlayById.get(sc.overlayId).text_start : scopeRetail.get(sc.scope).vramStart;
      let startVram = retailStart;
      if (sc.overlayId !== null) {
        for (const predId of overlayPredecessors.get(sc.overlayId) || new Set()) {
          startVram = Math.max(startVram, effectiveOverlayEndForSucc(predId, sc.overlayId));
        }
      }
      const external = new Map();
      for (const [otherScope, symMap] of movedByScope.entries()) {
        if (otherScope === sc.scope || !canCoexistAtRuntime(otherScope, sc.scope)) continue;
        for (const [sym, addr] of symMap) external.set(sym, addr);
      }
      const inPlaceExternal = new Map(external);
      for (const [sym, addr] of movedByScope.get(sc.scope) || new Map()) {
        inPlaceExternal.set(sym, addr);
      }
      const inPlaceRes = await tryLinkScopeInPlace(sc, startVram, retailStart, inPlaceExternal);
      const res = inPlaceRes || await linkModScope(sc, startVram, external);
      linkedResults.set(sc.scope, res);

      if (sc.overlayId !== null && res.mode === 'full') {
        const retailDesc = retailDescById.get(sc.overlayId);
        const baseShift = res.extracted.vramStart - retailDesc.vramStart;
        const descriptorVramEnd = n64.alignUp(
          Math.max(retailDesc.vramEnd + baseShift, res.extracted.vramEnd),
          16,
        );
        overlayLayout.set(sc.overlayId, {
          vramStart: res.extracted.vramStart,
          vramEnd: res.extracted.vramEnd,
          descriptorVramEnd,
        });
        // If this overlay (or its reservation ceiling) grew into a retail-disjoint successor, pull it in.
        for (const [otherId, preds] of overlayPredecessors.entries()) {
          if (preds.has(sc.overlayId) && effectiveOverlayEndForSucc(sc.overlayId, otherId) > overlayLayout.get(otherId).vramStart) {
            const succScope = `ovl_${String(otherId).padStart(2, '0')}`;
            if (scopes.has(succScope) && !dirtyScopes.has(succScope)) {
              dirtyScopes.add(succScope);
            }
          }
        }
      }

      const prevMap = movedByScope.get(sc.scope);
      const nextMap = new Map();
      for (const [sym, info] of res.parsed.byName.entries()) {
        const retailV = fallbackVram.get(sym);
        if (retailV !== info.value) nextMap.set(sym, info.value);
      }
      // Track moved loader segment-boundary symbols (cold_* / overlay_*, including
      // dcache_bss_start and overlay_{a,b,c}_*) when a direct-DMA slab is full-linked.
      if (res.mode === 'full' && sc.overlayId === null) {
        const keyIds = [];
        const hexMatch = /-00([0-9a-f]{6})$/i.exec(sc.scope);
        if (hexMatch) keyIds.push(hexMatch[1].toLowerCase());
        if (SCENARIO_BOUNDARY_KEY_BY_SCOPE[sc.scope]) keyIds.push(SCENARIO_BOUNDARY_KEY_BY_SCOPE[sc.scope]);
        const valByKind = {
          dma_text_start: res.extracted.textStart,
          icache_text_start: res.extracted.textStart,
          icache_data_start: res.extracted.dataRodataStart,
          dcache_data_start: res.extracted.dataRodataStart,
          dcache_bss_start: res.extracted.bssStart,
          bss_start: res.extracted.bssStart,
          bss_end: res.extracted.bssEnd,
        };
        for (const keyId of keyIds) {
          for (const { sym, kind } of boundarySymbolsByKey.get(keyId) || []) {
            const nextV = valByKind[kind];
            if (Number.isInteger(nextV) && fallbackVram.get(sym) !== nextV) {
              nextMap.set(sym, nextV);
            }
          }
        }
      }
      if (!prevMap || prevMap.size !== nextMap.size || [...nextMap].some(([k, v]) => prevMap.get(k) !== v)) {
        symChanged = true;
      }
      movedByScope.set(sc.scope, nextMap);
    }

    // Pull in ANY co-resident scope across the entire ROM referencing a moved symbol.
    for (const [moverScope, symMap] of movedByScope.entries()) {
      for (const sym of symMap.keys()) {
        for (const callerScope of globalCallerScopesBySym.get(sym) || []) {
          if (dirtyScopes.has(callerScope) || mixedAsmScopeSet.has(callerScope)) continue;
          if (!canCoexistAtRuntime(moverScope, callerScope)) continue;
          dirtyScopes.add(callerScope);
        }
      }
    }

    if (dirtyScopes.size > prevDirtyCount) {
      dirtyGeneration += 1;
      await ensureProducersBuilt(dirtyScopes);
      continue;
    }
    if (!symChanged) {
      converged = true;
      break;
    }
  }
  if (!converged) {
    throw new Error(`Mod linker failed to converge within ${MAX_CONVERGENCE_PASSES} passes for scopes: ${[...dirtyScopes].sort().join(', ')}`);
  }

  // Fail closed if any modified producer removed or renamed a previously defined
  // retail global symbol that still has live callers in any co-resident scope.
  const danglingRemoved = [];
  for (const scopeName of [...dirtyScopes].sort()) {
    const sc = scopes.get(scopeName);
    const scopeDefinedNow = new Set();
    for (const p of sc.producers) {
      const defs = p.needsFreshCompile ? (p.definedGlobals || new Set()) : (p.phase8DefinedGlobals || new Set());
      for (const s of defs) scopeDefinedNow.add(s);
    }
    for (const prod of sc.producers) {
      if (!prod.needsFreshCompile) continue;
      for (const sym of [...(prod.phase8DefinedGlobals || [])].sort()) {
        if (scopeDefinedNow.has(sym)) continue;
        const liveCallers = [];
        const candidateCallerScopes = new Set(globalCallerScopesBySym.get(sym) || []);
        for (const dScope of dirtyScopes) candidateCallerScopes.add(dScope);
        for (const callerScope of candidateCallerScopes) {
          if (!canCoexistAtRuntime(scopeName, callerScope)) continue;
          const cSc = scopes.get(callerScope);
          for (const cp of cSc?.producers || []) {
            const refs = cp.needsFreshCompile ? (cp.undefinedRefs || new Set()) : (cp.phase8UndefinedRefs || new Set());
            if (refs.has(sym)) liveCallers.push(`${callerScope}:${cp.source}`);
          }
        }
        if (liveCallers.length > 0) {
          danglingRemoved.push(`${sym} (removed from ${prod.source}, still referenced by ${liveCallers.slice(0, 3).join(', ')})`);
        }
      }
    }
  }
  if (danglingRemoved.length > 0) {
    throw new Error(
      `Mod build blocked: ${danglingRemoved.length} removed global symbol(s) still have live callers: ${danglingRemoved.slice(0, 6).join('; ')}`,
    );
  }

  // Fail closed if any moved symbol is referenced by a mixed-ASM scope (slab:early-boot-linear)
  // that cannot be re-linked safely, instead of outputting a silently broken ROM.
  const finalMovedSyms = new Set();
  for (const symMap of movedByScope.values()) {
    for (const sym of symMap.keys()) finalMovedSyms.add(sym);
  }
  const blockedByFixed = [];
  for (const sym of [...finalMovedSyms].sort()) {
    if (fixedCallerRefs.has(sym)) {
      blockedByFixed.push(`${sym} (referenced by ${[...fixedCallerRefs.get(sym)].sort().slice(0, 3).join(', ')})`);
    }
  }
  if (blockedByFixed.length > 0) {
    throw new Error(
      `Mod build blocked: ${blockedByFixed.length} moved symbol(s) are referenced by mixed-ASM scope(s) (${mixedAsmScopes.join(', ')}) and cannot be relocated safely: ${blockedByFixed.slice(0, 6).join('; ')}`,
    );
  }

  // Fail closed if any scope anywhere in the ROM retains an unclaimed ASM data slice
  // containing raw RAM pointers into any shifted/dirty scope.
  const shiftedVramRanges = [...dirtyScopes]
    .filter((s) => (movedByScope.get(s)?.size || 0) > 0)
    .map((s) => {
      const sc = scopes.get(s);
      if (sc.overlayId !== null) {
        const ovl = overlayById.get(sc.overlayId);
        return { scope: s, vramStart: ovl.text_start, vramEnd: ovl.bss_end_exclusive };
      }
      const r = scopeRetail.get(s);
      return { scope: s, vramStart: r.vramStart, vramEnd: r.bssCeiling };
    });
  if (shiftedVramRanges.length > 0) {
    for (const s of allScopeNames) {
      const rawPtrHits = findUnrelocatedPointersInUnclaimedChunks(unclaimedByScope.get(s), baserom, shiftedVramRanges);
      if (rawPtrHits.length > 0) {
        const sample = rawPtrHits.slice(0, 5).map((h) => `row ${h.rowIndex}@${h.vram}=${h.value}->${h.targetScope}`).join(', ');
        throw new Error(
          `Scope ${s} has ${rawPtrHits.length} unrelocated RAM pointer(s) in unclaimed ASM data pointing into shifted scope(s): ${sample}`,
        );
      }
    }
  }

  // Fail closed if any linked full-mode scope still resolves an unowned fixed
  // fallbackVram symbol whose address falls inside its own (or a co-resident
  // linked scope's) packed [vramStart, vramEnd) range.
  const fixedStorageCollisions = [];
  for (const scopeName of [...dirtyScopes].sort()) {
    const res = linkedResults.get(scopeName);
    if (!res || res.mode !== 'full' || !res.usedFallbackAliases) continue;
    for (const [sym, addr] of res.usedFallbackAliases.entries()) {
      if (shiftable.SEGMENT_BOUNDARY_SYMBOL_RE?.test(sym)) continue;
      for (const otherName of dirtyScopes) {
        if (!canCoexistAtRuntime(scopeName, otherName)) continue;
        const otherRes = linkedResults.get(otherName);
        if (!otherRes || otherRes.mode !== 'full') continue;
        if (otherRes.parsed.byName.get(sym)?.value === addr) continue;
        if (addr >= otherRes.extracted.vramStart && addr < otherRes.extracted.vramEnd) {
          fixedStorageCollisions.push(`${scopeName} references fixed ${sym}@${p7.hex(addr)} inside ${otherName} [${p7.hex(otherRes.extracted.vramStart)}..${p7.hex(otherRes.extracted.vramEnd)})`);
          break;
        }
      }
    }
  }
  if (fixedStorageCollisions.length > 0) {
    throw new Error(
      `Mod build blocked: ${fixedStorageCollisions.length} fixed-storage address collision(s): ${fixedStorageCollisions.slice(0, 6).join('; ')}`,
    );
  }

  // Enforce zero pairwise overlap across all 11 physical overlay groups (including
  // reservation ceilings where retail-disjoint) and 4 MiB RDRAM ceiling.
  const disjoint = n64.verifyOverlayGroupDisjointness(overlayLayout, overlayById, overlayGroups, retailDescVramEndById);
  if (disjoint.overlaps.length > 0 || disjoint.rdramOverflows.length > 0) {
    throw new Error(`Mod overlay layout failed disjointness/RDRAM checks: ${JSON.stringify(disjoint)}`);
  }

  // Enforce zero pairwise VRAM overlap between expanded overlays and co-resident
  // direct-DMA slabs (e.g. ovl_18 vs ovl18-table-loader-*, resource-loader slabs).
  const finalScopeLayouts = new Map();
  for (const s of allScopeNames) {
    const sc = scopes.get(s);
    const linked = linkedResults.get(s);
    if (sc.overlayId !== null) {
      const lay = overlayLayout.get(sc.overlayId);
      finalScopeLayouts.set(s, { vramStart: lay.vramStart, vramEnd: lay.vramEnd });
    } else if (linked && linked.mode === 'full') {
      finalScopeLayouts.set(s, { vramStart: linked.extracted.vramStart, vramEnd: linked.extracted.vramEnd });
    } else {
      const retail = scopeRetail.get(s);
      if (retail) finalScopeLayouts.set(s, { vramStart: retail.vramStart, vramEnd: retail.bssCeiling });
    }
  }
  const slabDisjoint = n64.verifyCoResidentSlabDisjointness(finalScopeLayouts, scopeRetail, allScopeNames);
  if (slabDisjoint.overlaps.length > 0) {
    throw new Error(`Mod layout failed co-resident overlay/slab disjointness checks: ${JSON.stringify(slabDisjoint)}`);
  }

  // Patch output ROM buffer.
  let outRom = Buffer.from(baserom);
  let tailCursor = n64.alignUp(n64.RETAIL_ROM_TAIL_PAD_START, 16);
  const patchedOverlays = [];
  const patchedSlabs = [];

  for (const scopeName of [...dirtyScopes].sort()) {
    const sc = scopes.get(scopeName);
    const linked = linkedResults.get(scopeName);
    if (linked.mode === 'in-place') {
      for (const patch of linked.patches) {
        patch.bytes.copy(outRom, patch.romStart);
        if (patch.bytes.length < patch.slotBytes) {
          outRom.fill(0, patch.romStart + patch.bytes.length, patch.romStart + patch.slotBytes);
        }
      }
      const entry = {
        scope: scopeName,
        ...(sc.overlayId !== null ? { overlayId: sc.overlayId } : {}),
        mode: 'in-place',
        producers: [...new Set(linked.patches.map((p) => p.source))].sort(),
        sectionsPatched: linked.patches.map((p) => ({
          source: p.source,
          section: p.section,
          romStart: p7.hex(p.romStart),
          bytes: p.bytes.length,
          slotBytes: p.slotBytes,
        })),
      };
      if (sc.overlayId !== null) patchedOverlays.push(entry);
      else patchedSlabs.push(entry);
      continue;
    }
    const { extracted } = linked;
    const image = extracted.image;

    if (sc.overlayId !== null) {
      const retailDesc = n64.readOverlayDescriptor(baserom, sc.overlayId);
      const baseShift = extracted.vramStart - retailDesc.vramStart;
      // Preserve retail arena/table reservation headroom above BSS (+0x04) so
      // boot_resource_table_mask_apply does not expose reserved overlay regions.
      const descriptorVramEnd = n64.alignUp(
        Math.max(retailDesc.vramEnd + baseShift, extracted.vramEnd),
        16,
      );
      if (descriptorVramEnd > n64.RDRAM_CEILING) {
        throw new Error(`Overlay ${scopeName} reserved VRAM end (${p7.hex(descriptorVramEnd)}) overflows 4 MiB RDRAM`);
      }
      const retailRomSize = retailDesc.romEnd - retailDesc.romStart;
      let romStart = retailDesc.romStart;
      let relocatedToTail = false;
      if (image.length <= retailRomSize) {
        image.copy(outRom, romStart);
        if (image.length < retailRomSize) {
          outRom.fill(0, romStart + image.length, retailDesc.romEnd);
        }
      } else {
        relocatedToTail = true;
        romStart = tailCursor;
        const neededEnd = romStart + image.length;
        if (neededEnd > outRom.length) {
          const grown = Buffer.alloc(n64.alignUp(neededEnd, 16), 0xFF);
          outRom.copy(grown);
          outRom = grown;
        }
        image.copy(outRom, romStart);
        tailCursor = n64.alignUp(neededEnd, 16);
      }
      const romEnd = romStart + image.length;
      n64.writeOverlayDescriptor(outRom, sc.overlayId, {
        vramStart: extracted.vramStart,
        vramEnd: descriptorVramEnd,
        romStart,
        romEnd,
        bssStart: extracted.bssStart,
        bssEnd: extracted.bssEnd,
        textStart: extracted.textStart,
        textEnd: extracted.textEnd,
        dataRodataStart: extracted.dataRodataStart,
        dataRodataEnd: extracted.dataRodataEnd,
      });
      patchedOverlays.push({
        scope: scopeName,
        overlayId: sc.overlayId,
        vramStart: p7.hex(extracted.vramStart),
        vramEnd: p7.hex(descriptorVramEnd),
        bssEnd: p7.hex(extracted.bssEnd),
        romStart: p7.hex(romStart),
        romEnd: p7.hex(romEnd),
        imageBytes: image.length,
        retailRomBytes: retailRomSize,
        relocatedToTail,
      });
    } else {
      const retail = scopeRetail.get(scopeName);
      const retailRomSize = retail.romEnd - retail.romStart;
      if (image.length > retailRomSize) {
        throw new Error(
          `Direct-DMA slab ${scopeName} grew to ${image.length} B, exceeding its fixed retail ROM slot (${retailRomSize} B). `
          + 'Direct-DMA slabs have hardcoded DMA lengths rather than an overlay descriptor table.',
        );
      }
      if (extracted.vramEnd > n64.RDRAM_CEILING) {
        throw new Error(`Slab ${scopeName} overflows 4 MiB RDRAM (${p7.hex(extracted.vramEnd)})`);
      }
      // Enforce direct-DMA slab VRAM/BSS ceiling against its retail reservation and
      // any strictly higher co-resident scope.
      let vramCeiling = retail.bssCeiling;
      for (const dep of n64.dependentScopesFor(scopeName, allScopeNames)) {
        const depSc = scopes.get(dep);
        if (!depSc) continue;
        const depStart = depSc.overlayId !== null
          ? overlayLayout.get(depSc.overlayId).vramStart
          : scopeRetail.get(dep)?.vramStart;
        if (Number.isInteger(depStart) && depStart >= retail.vramEnd && depStart < vramCeiling) {
          vramCeiling = depStart;
        }
      }
      if (extracted.vramEnd > vramCeiling) {
        throw new Error(
          `Direct-DMA slab ${scopeName} VRAM/BSS end (${p7.hex(extracted.vramEnd)}) exceeds its retail VRAM/BSS ceiling (${p7.hex(vramCeiling)})`,
        );
      }
      image.copy(outRom, retail.romStart);
      if (image.length < retailRomSize) {
        outRom.fill(0, retail.romStart + image.length, retail.romEnd);
      }
      patchedSlabs.push({
        scope: scopeName,
        romStart: p7.hex(retail.romStart),
        romEnd: p7.hex(retail.romStart + image.length),
        imageBytes: image.length,
        retailRomBytes: retailRomSize,
      });
    }
  }

  const crc = n64.patchCic6102Crc(outRom);
  fs.mkdirSync(path.dirname(outRomPath), { recursive: true });
  fs.writeFileSync(outRomPath, outRom);

  return {
    status: 'pass',
    outRom: outRomPath,
    romBytes: outRom.length,
    crc1: p7.hex(crc.crc1),
    crc2: p7.hex(crc.crc2),
    modifiedSources: modifiedSources.sort(),
    linkedScopes: [...dirtyScopes].sort(),
    patchedOverlays,
    patchedSlabs,
    overlayGroupDisjointness: disjoint,
    coResidentSlabDisjointness: slabDisjoint,
    elapsedMs: Date.now() - started,
  };
}

if (require.main === module) {
  let parsed;
  try {
    parsed = parseCliArgs(process.argv.slice(2));
  } catch (err) {
    console.error(err.message);
    process.exit(1);
  }
  if (parsed.help) {
    console.log('Usage: node tools/build_mod.js [--out build/mod/ob64_mod.z64] [--scope ovl_10] [--scopes ovl_10,ovl_12] [--all] [--json]');
    process.exit(0);
  }
  const { opts, asJson } = parsed;
  buildModRom(opts).then((summary) => {
    if (asJson) {
      console.log(JSON.stringify(summary, null, 2));
    } else {
      console.log(JSON.stringify({
        status: summary.status,
        outRom: summary.outRom,
        romBytes: summary.romBytes,
        crc1: summary.crc1,
        crc2: summary.crc2,
        linkedScopes: summary.linkedScopes.length,
        patchedOverlays: summary.patchedOverlays.length,
        patchedSlabs: summary.patchedSlabs.length,
        elapsedMs: summary.elapsedMs,
      }, null, 2));
    }
  }).catch((err) => {
    console.error(err.stack || err.message || String(err));
    process.exit(1);
  });
}

module.exports = {
  buildModRom,
  extractLinkedScopeImage,
  findUnrelocatedPointersInUnclaimedChunks,
  parseCliArgs,
};
