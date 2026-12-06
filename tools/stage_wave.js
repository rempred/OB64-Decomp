#!/usr/bin/env node
'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');
const { encodeRelocations, formatLinkageConfig } = require('./lib/linkage_format');
const {
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  loadActiveTargetModel,
  resolveAcceptedRows,
} = require('./lib/active_targets');
const {
  ROOT,
  elfSectionBytes,
  hex,
  normalizePath,
  parseElfFile,
  run,
  sha256Buffer,
  verifyRuntimeTools,
} = require('./lib/phase7_conventional');
const {
  adjustSectionAssembly,
  relocationRecords,
  verifyCompiler,
} = require('./lib/phase8_matching_c');
const {
  classifySource,
  compilationInputBytes,
  resolvePreprocessor,
} = require('./lib/source_policy');
const { resolveLocalTools } = require('./lib/local_tools');
const { BASELINE_STATE_PATH } = require('./lib/current_workflow');

function usage() {
  console.log('Usage: node tools/stage_wave.js [--dry-run] [--sync <symbol> ...] [<symbol>:<src/relative/path.c> ...]');
  console.log('');
  console.log('Fast (< 2s/target) preflight and config stager for matching-C wave integration.');
  console.log('- Compiles only the specified targets with pinned KMC cc1 + as');
  console.log('- Derives exact sorted .rel.text expectedRelocations');
  console.log('- Auto-registers missing address-named RAM symbols (D_80XXXXXX / func_80XXXXXX / jtbl_80XXXXXX)');
  console.log('- Flags genuinely undefined non-address symbols immediately before a full verify');
  console.log('- Reports any .rodata section for auxiliarySections review');
}

function parseArgs(argv) {
  const result = { dryRun: false, help: false, add: [], sync: [] };
  for (let i = 0; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === '--help' || arg === '-h') {
      result.help = true;
    } else if (arg === '--dry-run') {
      result.dryRun = true;
    } else if (arg === '--sync') {
      if (!argv[i + 1] || argv[i + 1].startsWith('--')) throw new Error('missing symbol after --sync');
      result.sync.push(argv[++i]);
    } else if (arg.startsWith('--')) {
      throw new Error(`unknown argument: ${arg}`);
    } else {
      const colon = arg.indexOf(':');
      if (colon <= 0 || colon === arg.length - 1) {
        throw new Error(`expected <symbol>:<src/path.c>, got: ${arg}`);
      }
      result.add.push({
        symbol: arg.slice(0, colon),
        source: arg.slice(colon + 1).replace(/\\/g, '/'),
      });
    }
  }
  return result;
}

function loadKnownDefinedSymbols(linkageConfig, targetsConfig) {
  const known = new Set();
  for (const sym of linkageConfig.symbols || []) known.add(sym.name);
  for (const target of targetsConfig.targets || []) known.add(target.symbol);
  if (fs.existsSync(BASELINE_STATE_PATH)) {
    const baseline = JSON.parse(fs.readFileSync(BASELINE_STATE_PATH, 'utf8'));
    if (baseline && baseline.phase7Output) {
      const elfPath = path.join(baseline.phase7Output, 'phase7.elf');
      if (fs.existsSync(elfPath)) {
        const elf = parseElfFile(elfPath);
        for (const sym of elf.symbols) {
          if (sym.name && sym.sectionIndex !== 0 && sym.binding === 1) known.add(sym.name);
        }
      }
    }
  }
  return known;
}

function addressFromName(name) {
  const match = /^(?:D|func|jtbl|g)_([0-9A-Fa-f]{8})$/.exec(name);
  if (!match) return null;
  const addr = Number.parseInt(match[1], 16) >>> 0;
  if (addr < 0x80000000 || addr >= 0x80800000) return null;
  return `0x${addr.toString(16).toUpperCase().padStart(8, '0')}`;
}

function detectExternInlineDefinitions(sourceText) {
  const stripped = String(sourceText || '')
    .replace(/\/\*[\s\S]*?\*\//g, ' ')
    .replace(/\/\/[^\n]*/g, ' ');
  const matches = [];
  const regex = /\bextern\s+(?:__inline__|inline)\s+[^;{]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{}]*\)\s*\{/g;
  let match;
  while ((match = regex.exec(stripped)) !== null) {
    matches.push(match[1]);
  }
  return [...new Set(matches)];
}

function detectMultiOwnerUnion(model, resolvedRow, compiledTextBytes, romBytes = null) {
  if (!resolvedRow || !Array.isArray(resolvedRow.owners) || resolvedRow.owners.length !== 1) return null;
  const first = resolvedRow.owners[0];
  if (!Number.isFinite(compiledTextBytes) || compiledTextBytes <= first.bytes) return null;
  const rows = model && Array.isArray(model.rows) ? model.rows : [];
  let idx = first.rowIndex;
  let total = first.bytes;
  let romEnd = first.romEndNumber;
  let vramEnd = first.vramEndNumber;
  const ownerRows = [first.rowIndex];
  while (total < compiledTextBytes && idx + 1 < rows.length) {
    const next = rows[++idx];
    if (!next || next.inputKind !== 'tracked-assembly' || next.romStart !== romEnd) break;
    const nextSlice = next.slices && next.slices[0];
    if (!nextSlice || !nextSlice.executable || nextSlice.vramStart !== vramEnd) break;
    ownerRows.push(next.index);
    total += next.bytes;
    romEnd = next.romEndExclusive;
    vramEnd = nextSlice.vramEndExclusive;
  }
  if (total !== compiledTextBytes || ownerRows.length < 2) return null;
  const notice = {
    ownerRows,
    romStart: hex(first.romStartNumber),
    romEndExclusive: hex(romEnd),
    vramStart: hex(first.vramStartNumber),
    vramEndExclusive: hex(vramEnd),
    bytes: total,
  };
  if (romBytes && romEnd <= romBytes.length) {
    notice.expectedTextSha256 = sha256Buffer(romBytes.subarray(first.romStartNumber, romEnd));
  }
  return notice;
}

function main(argv = process.argv.slice(2)) {
  const args = parseArgs(argv);
  if (args.help || (args.add.length === 0 && args.sync.length === 0)) {
    usage();
    return;
  }

  const targetsConfig = JSON.parse(fs.readFileSync(CONFIG_PATH, 'utf8'));
  const linkageConfig = JSON.parse(fs.readFileSync(LINKAGE_CONFIG_PATH, 'utf8'));
  const active = loadActiveTargetModel();
  const localTools = resolveLocalTools();
  const runtime = verifyRuntimeTools(active.model, localTools);
  verifyCompiler(active, localTools.compiler);
  const preprocessor = resolvePreprocessor();
  const knownSymbols = loadKnownDefinedSymbols(linkageConfig, targetsConfig);

  const items = [];
  for (const entry of args.add) {
    items.push({ symbol: entry.symbol, source: entry.source, isAdd: true });
    knownSymbols.add(entry.symbol);
  }
  for (const sym of args.sync) {
    const existing = targetsConfig.targets.find((t) => t.symbol.toLowerCase() === sym.toLowerCase());
    if (!existing) throw new Error(`--sync symbol not found in matching-c-targets.json: ${sym}`);
    items.push({ symbol: existing.symbol, source: existing.source, isAdd: false });
  }

  const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-stage-wave-'));
  const addedLinkSymbols = [];
  const unresolvedSymbols = [];
  const rodataNotices = [];
  const multiOwnerNotices = [];
  const warnings = [];
  const stagedSummaries = [];
  const baseromPath = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
  const romBytes = fs.existsSync(baseromPath) ? fs.readFileSync(baseromPath) : null;
  const multiOwnerPath = path.join(ROOT, 'config', 'matching-c-multi-owner.json');
  const existingMultiOwners = new Set(
    (fs.existsSync(multiOwnerPath) ? (JSON.parse(fs.readFileSync(multiOwnerPath, 'utf8')).targets || []) : [])
      .map((t) => String(t.symbol || '').toLowerCase()),
  );

  try {
    for (const item of items) {
      const resolvedRow = resolveAcceptedRows(active.model, item.symbol);
      const sectionName = resolvedRow.owners[0].sectionName;
      const classification = classifySource(item.source, { preprocessor });
      if (!['PURE_C', 'HYBRID_C'].includes(classification.class)) {
        throw new Error(`source classification failed for ${item.symbol} (${item.source}): ${classification.class} ${classification.error || ''}`);
      }
      const rawSourceText = fs.readFileSync(path.join(ROOT, ...item.source.split('/')), 'utf8');
      const externInlines = detectExternInlineDefinitions(rawSourceText);
      if (externInlines.length > 0) {
        warnings.push({
          target: item.symbol,
          source: item.source,
          kind: 'extern-inline-definition',
          functions: externInlines,
          message: `Found extern inline definition(s) (${externInlines.join(', ')}); use static __inline__ to avoid C-interface unresolved external linker identity failures.`,
        });
      }
      const inputPath = path.join(scratch, ...item.source.split('/'));
      fs.mkdirSync(path.dirname(inputPath), { recursive: true });
      fs.writeFileSync(inputPath, compilationInputBytes(classification));
      const compilerS = path.join(scratch, `${item.symbol}.compiler.s`);
      const adjustedS = path.join(scratch, `${item.symbol}.s`);
      const objFile = path.join(scratch, `${item.symbol}.o`);

      run(localTools.compiler, [...active.config.compiler.compileFlags, '-o', compilerS, item.source], { cwd: scratch });
      const compilerBytes = fs.readFileSync(compilerS);
      const adjustedBytes = adjustSectionAssembly(compilerBytes, sectionName, { allowAuxiliaryReadOnlySections: true });
      fs.writeFileSync(adjustedS, adjustedBytes);
      run(runtime.tools['mips-kmc-elf-as.exe'].path, [
        ...active.model.config.binutils.compilerAssemblerFlags,
        '-o', normalizePath(path.relative(scratch, objFile)),
        normalizePath(path.relative(scratch, adjustedS)),
      ], { cwd: scratch });

      const elf = parseElfFile(objFile);
      const textSection = elf.sections.find((s) => s.name === sectionName);
      const compiledTextBytes = textSection ? textSection.size : 0;
      const multiOwnerSuggestion = existingMultiOwners.has(item.symbol.toLowerCase())
        ? null
        : detectMultiOwnerUnion(active.model, resolvedRow, compiledTextBytes, romBytes);
      if (multiOwnerSuggestion) {
        multiOwnerNotices.push({
          symbol: item.symbol,
          ...multiOwnerSuggestion,
          message: `Compiled ${compiledTextBytes} B matches consecutive rows ${multiOwnerSuggestion.ownerRows.join('+')}; add this entry to config/matching-c-multi-owner.json before verifying.`,
        });
      }
      const fakeTarget = { symbol: item.symbol, sectionName, textOwners: resolvedRow.owners };
      const relocations = relocationRecords(elf, fakeTarget);

      // Check undefined external symbols referenced by relocations.
      for (const rel of relocations) {
        if (!rel.symbol || rel.symbol.startsWith('.') || rel.symbol === item.symbol) continue;
        if (knownSymbols.has(rel.symbol)) continue;
        const addr = addressFromName(rel.symbol);
        if (addr) {
          knownSymbols.add(rel.symbol);
          addedLinkSymbols.push({ name: rel.symbol, address: addr });
        } else {
          unresolvedSymbols.push({ target: item.symbol, symbol: rel.symbol });
        }
      }

      // Detect any .rodata section for auxiliarySections review.
      const rodata = elf.sections.find((s) => s.name === '.rodata' && s.size > 0);
      if (rodata) {
        const roBytes = Buffer.from(elfSectionBytes(elf, rodata));
        rodataNotices.push({
          symbol: item.symbol,
          bytes: roBytes.length,
          alignment: rodata.alignment,
          objectSha256: sha256Buffer(roBytes),
        });
      }

      // Stage into targetsConfig & linkageConfig in memory.
      if (item.isAdd) {
        const idx = targetsConfig.targets.findIndex((t) => t.symbol.toLowerCase() === item.symbol.toLowerCase());
        const targetEntry = { symbol: item.symbol, source: item.source };
        if (idx >= 0) targetsConfig.targets[idx] = targetEntry;
        else targetsConfig.targets.push(targetEntry);
      }
      const encodedRelocs = linkageConfig.schemaVersion === 5 ? encodeRelocations(relocations, '.rel.text') : relocations;
      const lIdx = linkageConfig.targets.findIndex((t) => t.symbol.toLowerCase() === item.symbol.toLowerCase());
      if (lIdx >= 0) {
        linkageConfig.targets[lIdx] = { ...linkageConfig.targets[lIdx], symbol: item.symbol, expectedRelocations: encodedRelocs };
      } else {
        linkageConfig.targets.push({ symbol: item.symbol, expectedRelocations: encodedRelocs });
      }
      stagedSummaries.push({
        symbol: item.symbol,
        source: item.source,
        sourceClass: classification.class,
        relocations: relocations.length,
        rodataBytes: rodata ? rodata.size : 0,
      });
    }
  } finally {
    fs.rmSync(scratch, { recursive: true, force: true });
  }

  if (unresolvedSymbols.length > 0) {
    const list = unresolvedSymbols.map((u) => `  ${u.target} -> ${u.symbol}`).join('\n');
    throw new Error(`preflight detected unresolved non-address symbols:\n${list}`);
  }

  if (addedLinkSymbols.length > 0) {
    linkageConfig.symbols.push(...addedLinkSymbols);
    linkageConfig.symbols.sort((a, b) => a.name.localeCompare(b.name));
  }

  if (!args.dryRun) {
    fs.writeFileSync(CONFIG_PATH, `${JSON.stringify(targetsConfig, null, 2)}\n`);
    const linkageOut = linkageConfig.schemaVersion === 5 ? formatLinkageConfig(linkageConfig) : `${JSON.stringify(linkageConfig, null, 2)}\n`;
    fs.writeFileSync(LINKAGE_CONFIG_PATH, linkageOut);
  }

  console.log(JSON.stringify({
    status: 'pass',
    dryRun: args.dryRun,
    staged: stagedSummaries,
    addedAddressSymbols: addedLinkSymbols,
    rodataNotices,
    multiOwnerNotices,
    warnings,
  }, null, 2));
}

if (require.main === module) {
  try {
    main();
  } catch (error) {
    console.error(`stage_wave failed: ${error.message}`);
    process.exitCode = 1;
  }
}

module.exports = {
  main,
  parseArgs,
  addressFromName,
  detectExternInlineDefinitions,
  detectMultiOwnerUnion,
};
