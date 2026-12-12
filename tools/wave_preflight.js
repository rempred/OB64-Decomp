#!/usr/bin/env node
'use strict';

const childProcess = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const cInterfaces = require('./lib/c_interfaces');
const cInterfaceExceptions = require('./lib/c_interface_exceptions');
const { resolveLocalTools } = require('./lib/local_tools');
const { defaultConcurrency, mapConcurrent } = require('./lib/parallel');
const {
  ROOT,
  hex,
  normalizePath,
  parseElfFile,
  renderLinkerScript,
  sha256Buffer,
  verifyRuntimeTools,
} = require('./lib/phase7_conventional');
const p8 = require('./lib/phase8_matching_c');
const {
  SOURCE_CLASSES,
  classifySource,
  classifyTargetSourcesAsync,
  compilationInputBytes,
  resolvePreprocessor,
} = require('./lib/source_policy');
const { BASELINE_STATE_PATH } = require('./lib/current_workflow');

function usage() {
  console.log('Usage: node tools/wave_preflight.js [<symbol> ...] [--targets <a,b,...>] [--from-git] [--require-pure] [--skip-compile] [--skip-c-interfaces] [--json]');
  console.log('');
  console.log('Fast pre-verify wave integration gate (~10 to 30s) before running tools/verify.js.');
  console.log('1. Wave-only compileTarget() smoke pass (full split/projection/relocation pipeline).');
  console.log('2. Whole-ROM symbol, renamed-symbol, and leading-padding relocation audit.');
  console.log('3. Scoped Clang C-interface gate (outgoing callees + incoming callers + baseline drift).');
  console.log('');
  console.log('Diagnostic only; run tools/verify.js --fresh for canonical ROM acceptance.');
}

function parseArgs(argv) {
  const result = {
    help: false,
    fromGit: false,
    json: false,
    requirePure: false,
    skipCompile: false,
    skipCInterfaces: false,
    targets: [],
  };
  for (let i = 0; i < argv.length; i += 1) {
    const arg = argv[i];
    if (arg === '--help' || arg === '-h') {
      result.help = true;
    } else if (arg === '--from-git') {
      result.fromGit = true;
    } else if (arg === '--json') {
      result.json = true;
    } else if (arg === '--require-pure') {
      result.requirePure = true;
    } else if (arg === '--skip-compile') {
      result.skipCompile = true;
    } else if (arg === '--skip-c-interfaces') {
      result.skipCInterfaces = true;
    } else if (arg === '--targets') {
      if (!argv[i + 1] || argv[i + 1].startsWith('--')) {
        throw new Error('missing comma-separated symbol list after --targets');
      }
      for (const item of argv[++i].split(',')) {
        const trimmed = item.trim();
        if (trimmed) result.targets.push(trimmed);
      }
    } else if (arg.startsWith('--')) {
      throw new Error(`unknown argument: ${arg}`);
    } else {
      result.targets.push(arg);
    }
  }
  if (!result.help && result.targets.length === 0) {
    result.fromGit = true;
  }
  return result;
}

function runGit(args, cwd = ROOT) {
  const res = childProcess.spawnSync('git', args, { cwd, encoding: 'utf8' });
  if (res.status !== 0) {
    throw new Error(`git ${args.join(' ')} failed: ${(res.stderr || res.stdout || '').trim()}`);
  }
  return res.stdout;
}

function parseGitPorcelainPaths(output) {
  const paths = new Set();
  for (const rawLine of String(output || '').split(/\r?\n/)) {
    if (!rawLine || rawLine.length < 4) continue;
    let body = rawLine.slice(3).trim();
    if (body.includes(' -> ')) {
      body = body.split(' -> ').pop().trim();
    }
    if (body.startsWith('"') && body.endsWith('"')) {
      body = body.slice(1, -1);
    }
    if (body) paths.add(body.replace(/\\/g, '/'));
  }
  return [...paths];
}

function extractIncludeTargets(sourceText) {
  const results = [];
  const regex = /^\s*#\s*include\s*["<]([^">]+)[">]/gm;
  let match;
  while ((match = regex.exec(String(sourceText || ''))) !== null) {
    results.push(match[1].replace(/\\/g, '/'));
  }
  return results;
}

function buildHeaderIncludeGraph(root = ROOT) {
  const includeRoot = path.join(root, 'include');
  const headerTexts = new Map();
  const headerParents = new Map();

  if (!fs.existsSync(includeRoot)) {
    return { headerTexts, headerParents };
  }

  function walk(dir, prefix) {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const abs = path.join(dir, entry.name);
      const rel = prefix ? `${prefix}/${entry.name}` : entry.name;
      if (entry.isDirectory()) {
        walk(abs, rel);
      } else if (entry.isFile() && entry.name.endsWith('.h')) {
        headerTexts.set(rel, fs.readFileSync(abs, 'utf8'));
      }
    }
  }
  walk(includeRoot, '');

  for (const [headerRel, text] of headerTexts.entries()) {
    const dirName = path.posix.dirname(headerRel);
    for (const rawInc of extractIncludeTargets(text)) {
      let resolved = null;
      if (headerTexts.has(rawInc)) {
        resolved = rawInc;
      } else if (dirName && dirName !== '.') {
        const candidate = path.posix.normalize(path.posix.join(dirName, rawInc));
        if (headerTexts.has(candidate)) resolved = candidate;
      }
      if (resolved) {
        if (!headerParents.has(resolved)) headerParents.set(resolved, new Set());
        headerParents.get(resolved).add(headerRel);
      }
    }
  }

  return { headerTexts, headerParents };
}

function expandHeadersTransitively(initialHeaders, headerParents) {
  const closure = new Set(initialHeaders);
  const queue = [...closure];
  while (queue.length > 0) {
    const current = queue.shift();
    for (const parent of headerParents.get(current) || []) {
      if (!closure.has(parent)) {
        closure.add(parent);
        queue.push(parent);
      }
    }
  }
  return closure;
}

function discoverTargetsFromGit(phase8, options = {}) {
  const cwd = options.cwd || ROOT;
  const porcelain = options.porcelain !== undefined
    ? options.porcelain
    : runGit(['status', '--porcelain', '--untracked-files=all'], cwd);
  const changedPaths = parseGitPorcelainPaths(porcelain);

  const bySource = new Map();
  for (const target of phase8.targets) {
    const key = normalizePath(target.source);
    if (!bySource.has(key)) bySource.set(key, []);
    bySource.get(key).push(target);
  }

  const matchedSymbols = new Set();
  const changedHeaders = [];

  for (const rel of changedPaths) {
    if (rel.startsWith('src/') && rel.endsWith('.c')) {
      for (const target of bySource.get(rel) || []) {
        matchedSymbols.add(target.symbol);
      }
    } else if (rel.startsWith('include/') && rel.endsWith('.h')) {
      changedHeaders.push(rel.slice('include/'.length));
    }
  }

  // Expand changed shared headers transitively through include/**/*.h to active C sources.
  if (changedHeaders.length > 0) {
    const { headerParents } = buildHeaderIncludeGraph(cwd);
    const affectedHeaders = expandHeadersTransitively(changedHeaders, headerParents);
    const checkedSources = new Set();
    for (const target of phase8.targets) {
      const src = normalizePath(target.source);
      if (checkedSources.has(src)) continue;
      checkedSources.add(src);
      const abs = path.join(cwd, ...src.split('/'));
      if (!fs.existsSync(abs)) continue;
      const includes = extractIncludeTargets(fs.readFileSync(abs, 'utf8'));
      if (includes.some((inc) => affectedHeaders.has(inc))) {
        for (const member of bySource.get(src) || []) {
          matchedSymbols.add(member.symbol);
        }
      }
    }
  }

  // Also pick up targets whose config entries changed relative to HEAD.
  if (changedPaths.includes('config/matching-c-targets.json') && options.porcelain === undefined) {
    try {
      const headJson = JSON.parse(runGit(['show', 'HEAD:config/matching-c-targets.json'], cwd));
      const headBySym = new Map((headJson.targets || []).map((t) => [t.symbol, JSON.stringify(t)]));
      const curJson = JSON.parse(fs.readFileSync(path.join(cwd, 'config', 'matching-c-targets.json'), 'utf8'));
      for (const t of curJson.targets || []) {
        if (headBySym.get(t.symbol) !== JSON.stringify(t)) {
          matchedSymbols.add(t.symbol);
        }
      }
    } catch (_) {
      // Ignore if HEAD lacks matching-c-targets.json in synthetic checkouts.
    }
  }
  if (changedPaths.includes('config/translation-units.json') && options.porcelain === undefined) {
    try {
      let headById = new Map();
      try {
        const headJson = JSON.parse(runGit(['show', 'HEAD:config/translation-units.json'], cwd));
        headById = new Map((headJson.units || []).map((u) => [u.id, JSON.stringify(u)]));
      } catch (_) {
        // HEAD may predate config/translation-units.json.
      }
      const curJson = JSON.parse(fs.readFileSync(path.join(cwd, 'config', 'translation-units.json'), 'utf8'));
      const activeBySym = new Set(phase8.targets.map((t) => t.symbol));
      for (const u of curJson.units || []) {
        if (headById.get(u.id) !== JSON.stringify(u)) {
          for (const member of u.members || []) {
            const sym = typeof member === 'string' ? member : member?.symbol;
            if (sym && activeBySym.has(sym)) matchedSymbols.add(sym);
          }
        }
      }
    } catch (_) {
      // Ignore synthetic checkouts without git history.
    }
  }

  return [...matchedSymbols].sort();
}

function resolveRequestedTargets(phase8, requestedSymbols) {
  const byLower = new Map();
  for (const target of phase8.targets) {
    byLower.set(target.symbol.toLowerCase(), target);
  }
  const byGroupId = new Map();
  const byTuId = new Map();
  for (const target of phase8.targets) {
    const gid = target.compilationGroup?.id;
    if (gid) {
      if (!byGroupId.has(gid)) byGroupId.set(gid, []);
      byGroupId.get(gid).push(target);
    }
    const tid = target.translationUnit?.id;
    if (tid) {
      if (!byTuId.has(tid)) byTuId.set(tid, []);
      byTuId.get(tid).push(target);
    }
  }

  const resolved = [];
  const seen = new Set();
  for (const raw of requestedSymbols) {
    const target = byLower.get(String(raw).toLowerCase());
    if (!target) {
      throw new Error(`requested target is not active in matching-c-targets.json: ${raw}`);
    }
    const members = target.compilationGroup?.id
      ? (byGroupId.get(target.compilationGroup.id) || [target])
      : target.translationUnit?.id
        ? (byTuId.get(target.translationUnit.id) || [target])
        : [target];
    for (const member of members) {
      if (seen.has(member.symbol)) continue;
      seen.add(member.symbol);
      resolved.push(member);
    }
  }
  return resolved;
}

function resolveTargetPhysicalSymbols(target) {
  const result = [];
  const phys = target.model ? p8.physicalInterface(target) : (target.physicalInterface || null);
  if (phys && phys.symbol) result.push(phys);
  const multiPhys = target.model ? p8.multiOwnerPhysicalInterface(target) : (target.multiOwnerPhysicalInterface || null);
  if (multiPhys && multiPhys.symbol && !result.some((item) => item.symbol === multiPhys.symbol)) {
    result.push(multiPhys);
  }
  return result;
}

function buildSymbolAuditIndex(phase8, options = {}) {
  const definedSymbols = new Set();
  const renamedSymbols = new Map();
  const replacedTextSections = new Set();
  const targetBySection = new Map();
  const atomicBoundarySymbols = new Map();

  for (const target of phase8.targets) {
    if (!target.isLocalFunction) definedSymbols.add(target.symbol);
    for (const fn of target.compilerTextFunctions || []) {
      if (fn.binding === 'GLOBAL' && fn.symbol) {
        definedSymbols.add(fn.symbol);
      }
    }
    const owners = p8.targetTextOwners(target);
    for (let ownerIdx = 0; ownerIdx < owners.length; ownerIdx += 1) {
      const owner = owners[ownerIdx];
      replacedTextSections.add(owner.sectionName);
      if (!targetBySection.has(owner.sectionName)) {
        targetBySection.set(owner.sectionName, target);
      }
      if (ownerIdx > 0 && owner.symbol) {
        definedSymbols.add(owner.symbol);
        if (target.atomicText) {
          atomicBoundarySymbols.set(owner.symbol, {
            ownerTarget: target.symbol,
            sectionName: owner.sectionName,
          });
        }
      }
    }
    for (const aux of target.auxiliarySections || []) {
      if (aux.ownerSymbol) definedSymbols.add(aux.ownerSymbol);
    }
    for (const phys of resolveTargetPhysicalSymbols(target)) {
      definedSymbols.add(phys.symbol);
    }
    if (target.ownerSymbol && target.ownerSymbol !== target.symbol) {
      renamedSymbols.set(target.ownerSymbol, target.symbol);
    }
  }

  for (const tu of phase8.translationUnits || []) {
    for (const owner of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
      if (owner && owner.sectionName) replacedTextSections.add(owner.sectionName);
    }
    for (const sym of [...(tu.rodataSymbols || []), ...(tu.dataSymbols || [])]) {
      if (!sym.local && sym.symbol) definedSymbols.add(sym.symbol);
    }
    for (const sym of tu.bssContract?.commonSymbols || []) {
      if (sym.symbol) definedSymbols.add(sym.symbol);
    }
  }

  // Include all Phase 7 linker-script boundary symbols (__ob64_rXXXX_vram_start, etc.).
  if (phase8.model?.rows?.length && Array.isArray(phase8.model.overlays)) {
    try {
      const ldText = renderLinkerScript(phase8.model);
      for (const line of ldText.split(/\r?\n/)) {
        const match = /^\s*([A-Za-z_.$][A-Za-z0-9_.$]*)\s*=/.exec(line);
        if (match) definedSymbols.add(match[1]);
      }
    } catch (_) {
      // Synthetic test models may omit full linker-script fields.
    }
  }

  for (const sym of phase8.linkageConfig?.symbols || []) {
    if (sym && sym.name) definedSymbols.add(sym.name);
  }
  for (const name of Object.keys(phase8.linkSymbols || {})) {
    definedSymbols.add(name);
  }

  // Track rows whose leading slice is zero padding or non-executable while a later slice holds the real body.
  const leadingPaddingSymbols = new Map();
  const nonExecutableRowSymbols = new Map();
  for (const row of phase8.model?.rows || []) {
    const slices = row.slices || [];
    const rowLabel = row.part?.name;
    if (slices.length >= 2 && rowLabel) {
      const first = slices[0];
      const body = slices.find((s) => !s.retainedPaddingId && s.executable);
      if (body) {
        const bodyTarget = targetBySection.get(body.sectionName);
        const bodySymbol = bodyTarget ? bodyTarget.symbol : null;
        if (first.retainedPaddingId && bodySymbol && bodySymbol !== rowLabel) {
          leadingPaddingSymbols.set(rowLabel, {
            rowIndex: row.index,
            paddingId: first.retainedPaddingId,
            paddingBytes: first.bytes,
            paddingVram: hex(first.vramStart),
            bodySection: body.sectionName,
            bodySymbol,
            bodyVram: hex(body.vramStart),
          });
        } else if (!first.executable && bodySymbol && bodySymbol !== rowLabel) {
          nonExecutableRowSymbols.set(rowLabel, {
            rowIndex: row.index,
            prefixBytes: first.bytes,
            prefixVram: hex(first.vramStart),
            bodySection: body.sectionName,
            bodySymbol,
            bodyVram: hex(body.vramStart),
          });
        }
      }
    }

    // Fallback surviving assembly/data row symbols when phase7.elf is unavailable.
    if (rowLabel && slices.length > 0 && !replacedTextSections.has(slices[0].sectionName)) {
      definedSymbols.add(rowLabel);
    }
  }

  // Enrich with exact surviving global symbols from phase7.elf when a verified baseline exists.
  let phase7ElfUsed = false;
  const baselinePath = options.baselineStatePath !== undefined ? options.baselineStatePath : BASELINE_STATE_PATH;
  if (baselinePath && fs.existsSync(baselinePath)) {
    try {
      const baseline = JSON.parse(fs.readFileSync(baselinePath, 'utf8'));
      const elfPath = baseline?.phase7Output ? path.join(baseline.phase7Output, 'phase7.elf') : null;
      if (elfPath && fs.existsSync(elfPath)) {
        const elf = parseElfFile(elfPath);
        const sectionNames = new Map();
        for (const sec of elf.sections || []) {
          sectionNames.set(sec.index, sec.name);
        }
        for (const sym of elf.symbols || []) {
          if (!sym.name || sym.binding !== 1 || sym.sectionIndex === 0) continue;
          const secName = sectionNames.get(sym.sectionIndex);
          if (secName && replacedTextSections.has(secName)) continue;
          definedSymbols.add(sym.name);
        }
        phase7ElfUsed = true;
      }
    } catch (_) {
      phase7ElfUsed = false;
    }
  }

  // Also ensure any renamed ownerSymbol whose old section was replaced is not accidentally marked defined.
  for (const oldSym of renamedSymbols.keys()) {
    const stillActive = phase8.targets.some((t) => t.symbol === oldSym)
      || Boolean(phase8.linkSymbols && Object.prototype.hasOwnProperty.call(phase8.linkSymbols, oldSym));
    if (!stillActive) {
      definedSymbols.delete(oldSym);
    }
  }

  const definedLowerMap = new Map();
  for (const sym of definedSymbols) {
    const lower = sym.toLowerCase();
    if (!definedLowerMap.has(lower)) definedLowerMap.set(lower, []);
    definedLowerMap.get(lower).push(sym);
  }

  return {
    definedSymbols,
    definedLowerMap,
    renamedSymbols,
    leadingPaddingSymbols,
    nonExecutableRowSymbols,
    atomicBoundarySymbols,
    phase7ElfUsed,
  };
}

function auditTargetRelocations(targets, compiledBySymbol, auditIndex) {
  const issues = [];
  const seen = new Set();

  for (const target of targets) {
    const compiled = compiledBySymbol?.get(target.symbol);
    const relocations = compiled?.relocations || target.expectedRelocations || [];
    for (const rel of relocations) {
      const sym = rel?.symbol;
      if (!sym || sym.startsWith('.') || /^__ob64_readonly_anchor_\d+$/.test(sym)) continue;

      if (auditIndex.renamedSymbols.has(sym) && !auditIndex.definedSymbols.has(sym)) {
        const suggestedSymbol = auditIndex.renamedSymbols.get(sym);
        const key = `${target.symbol}|renamed|${sym}`;
        if (!seen.has(key)) {
          seen.add(key);
          issues.push({
            kind: 'renamed-symbol',
            target: target.symbol,
            source: target.source,
            symbol: sym,
            relocType: rel.type,
            offset: rel.offset,
            suggestedSymbol,
            message: `${target.symbol} references renamed symbol ${sym}; use ${suggestedSymbol}`,
          });
        }
        continue;
      }

      if (auditIndex.leadingPaddingSymbols.has(sym)) {
        const info = auditIndex.leadingPaddingSymbols.get(sym);
        const key = `${target.symbol}|leading-pad|${sym}`;
        if (!seen.has(key)) {
          seen.add(key);
          issues.push({
            kind: 'leading-padding-label',
            target: target.symbol,
            source: target.source,
            symbol: sym,
            relocType: rel.type,
            offset: rel.offset,
            suggestedSymbol: info.bodySymbol,
            rowIndex: info.rowIndex,
            paddingId: info.paddingId,
            paddingBytes: info.paddingBytes,
            message: `${target.symbol} references leading-padding label ${sym} (${info.paddingVram}, ${info.paddingBytes} B pad); use ${info.bodySymbol} (${info.bodyVram})`,
          });
        }
        continue;
      }

      if (rel.type === 'R_MIPS_26' && auditIndex.nonExecutableRowSymbols.has(sym)) {
        const info = auditIndex.nonExecutableRowSymbols.get(sym);
        const key = `${target.symbol}|non-exec-call|${sym}`;
        if (!seen.has(key)) {
          seen.add(key);
          issues.push({
            kind: 'non-executable-call-target',
            target: target.symbol,
            source: target.source,
            symbol: sym,
            relocType: rel.type,
            offset: rel.offset,
            suggestedSymbol: info.bodySymbol,
            rowIndex: info.rowIndex,
            message: `${target.symbol} calls non-executable prefix label ${sym} (${info.prefixVram}); use ${info.bodySymbol} (${info.bodyVram})`,
          });
        }
        continue;
      }

      if (rel.type === 'R_MIPS_26' && auditIndex.atomicBoundarySymbols?.has(sym)) {
        const info = auditIndex.atomicBoundarySymbols.get(sym);
        const key = `${target.symbol}|atomic-boundary-call|${sym}`;
        if (!seen.has(key)) {
          seen.add(key);
          issues.push({
            kind: 'atomic-boundary-call-target',
            target: target.symbol,
            source: target.source,
            symbol: sym,
            relocType: rel.type,
            offset: rel.offset,
            ownerTarget: info.ownerTarget,
            message: `${target.symbol} calls atomicText continuation boundary marker ${sym} (owned by ${info.ownerTarget}); callable references to atomic boundary markers are rejected`,
          });
        }
        continue;
      }

      if (!auditIndex.definedSymbols.has(sym)) {
        const key = `${target.symbol}|undefined|${sym}`;
        if (!seen.has(key)) {
          seen.add(key);
          const caseMatches = auditIndex.definedLowerMap.get(sym.toLowerCase()) || [];
          issues.push({
            kind: 'undefined-symbol',
            target: target.symbol,
            source: target.source,
            symbol: sym,
            relocType: rel.type,
            offset: rel.offset,
            caseSuggestion: caseMatches.length === 1 ? caseMatches[0] : null,
            message: caseMatches.length === 1
              ? `${target.symbol} references undefined symbol ${sym} (did you mean ${caseMatches[0]}?)`
              : `${target.symbol} references undefined symbol ${sym}`,
          });
        }
      }
    }
  }

  return issues;
}

function runCompileSmoke(phase8, targets, localTools, runtime, classificationBySymbol, options = {}) {
  const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-wave-preflight-compile-'));
  const compiledBySymbol = new Map();
  const errors = [];
  const asPath = runtime.tools['mips-kmc-elf-as.exe'].path;
  const objcopyPath = runtime.tools['mips-kmc-elf-objcopy.exe'].path;

  try {
    for (const target of targets) {
      const classification = classificationBySymbol.get(target.symbol);
      if (!classification || ![SOURCE_CLASSES.PURE_C, SOURCE_CLASSES.HYBRID_C].includes(classification.class)) {
        errors.push({
          target: target.symbol,
          source: target.source,
          kind: 'source-policy',
          message: `source classification failed (${classification ? classification.class : 'MISSING'})`,
        });
        continue;
      }
      if (options.requirePure && classification.class !== SOURCE_CLASSES.PURE_C) {
        errors.push({
          target: target.symbol,
          source: target.source,
          kind: 'source-policy-not-pure',
          message: `target classified as ${classification.class}, expected PURE_C`,
        });
        continue;
      }
      try {
        const result = p8.compileTarget(
          phase8,
          target,
          scratch,
          localTools.compiler,
          asPath,
          objcopyPath,
          { classification },
        );
        compiledBySymbol.set(target.symbol, result);
      } catch (error) {
        errors.push({
          target: target.symbol,
          source: target.source,
          kind: 'compile-target',
          message: error.message,
        });
      }
    }
  } finally {
    fs.rmSync(scratch, { recursive: true, force: true });
  }

  return { compiledBySymbol, errors };
}

function buildScopedLinkedModel(phase8, unitsBySource, options = {}) {
  const root = options.root || ROOT;
  const sections = [{ index: 0, name: '', flags: 0, address: 0, size: 0 }];
  const sectionIndexByName = new Map();
  const symbols = [];
  const emittedSymbols = new Set();

  function ensureSection(owner) {
    if (sectionIndexByName.has(owner.sectionName)) {
      return sectionIndexByName.get(owner.sectionName);
    }
    const index = sections.length;
    sections.push({
      index,
      name: owner.sectionName,
      flags: 6,
      address: owner.vramStartNumber,
      size: owner.bytes,
    });
    sectionIndexByName.set(owner.sectionName, index);
    return index;
  }

  for (const unit of unitsBySource.values()) {
    for (const target of unit.targets) {
      const owners = p8.targetTextOwners(target);
      for (const owner of owners) ensureSection(owner);

      const textFns = (target.compilerTextFunctions && target.compilerTextFunctions.length > 0)
        ? target.compilerTextFunctions
        : [{ symbol: target.symbol, offsetNumber: 0, bytes: target.bytes, binding: 'GLOBAL' }];

      for (const fn of textFns) {
        if (fn.binding !== 'GLOBAL' || !fn.symbol) continue;
        const offset = Number.isFinite(fn.offsetNumber) ? fn.offsetNumber : 0;
        const owner = owners.find((o) => offset >= o.logicalOffset && offset < o.logicalOffset + o.bytes) || owners[0];
        const secIndex = ensureSection(owner);
        const value = owner.vramStartNumber + (offset - owner.logicalOffset);
        const symKey = `${fn.symbol}|${secIndex}|${value}`;
        if (emittedSymbols.has(symKey)) continue;
        emittedSymbols.add(symKey);
        symbols.push({
          name: fn.symbol,
          binding: 1,
          symbolType: 2,
          sectionIndex: secIndex,
          value,
          size: fn.bytes || owner.bytes,
        });
      }

      // Emit physicalInterface / multiOwnerPhysicalInterface aliases at size 0 so
      // c_interfaces.js resolves callers by section:value without breaking ABS size > 0 uniqueness.
      for (const phys of resolveTargetPhysicalSymbols(target)) {
        const owner = owners.find((o) => o.sectionName === phys.sectionName) || owners[0];
        if (!owner) continue;
        const secIndex = ensureSection(owner);
        const value = owner.vramStartNumber;
        const symKey = `${phys.symbol}|${secIndex}|${value}`;
        if (emittedSymbols.has(symKey)) continue;
        emittedSymbols.add(symKey);
        symbols.push({
          name: phys.symbol,
          binding: 1,
          symbolType: 2,
          sectionIndex: secIndex,
          value,
          size: 0,
        });
      }
    }
    const tu = unit.targets[0]?.translationUnit;
    if (tu) {
      for (const [owners, syms, flags] of [
        [tu.rodataOwners || [], tu.rodataSymbols || [], 2],
        [tu.dataOwners || [], tu.dataSymbols || [], 3],
      ]) {
        for (const owner of owners) {
          if (!sectionIndexByName.has(owner.sectionName)) {
            const index = sections.length;
            sections.push({ index, name: owner.sectionName, flags, address: owner.vramStartNumber, size: owner.bytes });
            sectionIndexByName.set(owner.sectionName, index);
          }
        }
        for (const sym of syms) {
          if (sym.local || !sym.symbol) continue;
          const owner = owners.find((o) => sym.offset >= o.tuOffset && sym.offset < o.tuEnd) || owners[0];
          if (!owner) continue;
          const secIndex = sectionIndexByName.get(owner.sectionName);
          const value = owner.vramStartNumber + (sym.offset - owner.tuOffset);
          const symKey = `obj|${sym.symbol}|${secIndex}|${value}`;
          if (emittedSymbols.has(symKey)) continue;
          emittedSymbols.add(symKey);
          symbols.push({ name: sym.symbol, binding: 1, symbolType: 1, sectionIndex: secIndex, value, size: sym.bytes });
        }
      }
      for (const sym of tu.bssContract?.commonSymbols || []) {
        if (!sym.symbol) continue;
        const symKey = `obj|${sym.symbol}|65521|${sym.vramNumber}`;
        if (emittedSymbols.has(symKey)) continue;
        emittedSymbols.add(symKey);
        symbols.push({ name: sym.symbol, binding: 1, symbolType: 1, sectionIndex: 0xFFF1, value: sym.vramNumber, size: sym.bytes });
      }
    }
  }

  const absoluteSymbols = phase8.linkageConfig?.symbols || [];
  for (const abs of absoluteSymbols) {
    if (!abs || !abs.name) continue;
    const value = Number(abs.address);
    if (!Number.isFinite(value)) continue;
    symbols.push({
      name: abs.name,
      binding: 1,
      symbolType: 0,
      sectionIndex: 0xFFF1,
      value,
      size: 0,
    });
  }

  let overlayReservations = [];
  const overlayPath = path.join(root, 'config', 'splat', 'us_rev0.overlay-linker-inputs.json');
  if (fs.existsSync(overlayPath)) {
    overlayReservations = JSON.parse(fs.readFileSync(overlayPath, 'utf8')).overlayReservations || [];
  }

  return {
    linked: { sections, symbols },
    authority: {
      absoluteSymbols,
      overlayReservations,
    },
  };
}

function escapeRegex(str) {
  return str.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
}

function findIncomingCallerSources(phase8, waveSources, waveDefinedNames, root = ROOT) {
  if (waveDefinedNames.size === 0) return [];
  const pattern = new RegExp(`\\b(?:${[...waveDefinedNames].map(escapeRegex).join('|')})\\b`);
  const { headerTexts, headerParents } = buildHeaderIncludeGraph(root);
  const directHeaders = [];
  for (const [headerRel, text] of headerTexts.entries()) {
    if (pattern.test(text)) directHeaders.push(headerRel);
  }
  const affectedHeaders = directHeaders.length > 0
    ? expandHeadersTransitively(directHeaders, headerParents)
    : new Set();

  const checked = new Set();
  const callers = [];
  for (const target of phase8.targets) {
    const src = normalizePath(target.source);
    if (waveSources.has(src) || checked.has(src)) continue;
    checked.add(src);
    const abs = path.join(root, ...src.split('/'));
    if (!fs.existsSync(abs)) continue;
    const raw = fs.readFileSync(abs, 'utf8');
    if (pattern.test(raw)) {
      callers.push(src);
      continue;
    }
    if (affectedHeaders.size > 0) {
      const includes = extractIncludeTargets(raw);
      if (includes.some((inc) => affectedHeaders.has(inc))) {
        callers.push(src);
      }
    }
  }
  return callers;
}

async function runScopedCInterfaceCheck(phase8, waveTargets, classificationBySymbol, compiledBySymbol, options = {}) {
  const root = options.root || ROOT;
  const frontendConfig = JSON.parse(fs.readFileSync(path.join(root, 'config', 'c-interface-frontend.json'), 'utf8'));
  const clangExe = cInterfaces.authenticate(root, frontendConfig);
  const baseline = options.baseline
    || JSON.parse(fs.readFileSync(path.join(root, 'config', 'c-interface-baseline.json'), 'utf8'));
  const preprocessor = options.preprocessor || resolvePreprocessor();

  const overlayPath = path.join(root, 'config', 'splat', 'us_rev0.overlay-linker-inputs.json');
  const overlayReservations = fs.existsSync(overlayPath)
    ? (JSON.parse(fs.readFileSync(overlayPath, 'utf8')).overlayReservations || [])
    : [];

  const targetsBySource = new Map();
  const targetByGlobalSymbol = new Map();
  const residentTargetByVram = new Map();
  for (const target of phase8.targets) {
    const src = normalizePath(target.source);
    if (!targetsBySource.has(src)) targetsBySource.set(src, []);
    targetsBySource.get(src).push(target);
    if (!target.isLocalFunction) targetByGlobalSymbol.set(target.symbol, target);
    for (const fn of target.compilerTextFunctions || []) {
      if (fn.binding === 'GLOBAL' && fn.symbol) {
        targetByGlobalSymbol.set(fn.symbol, target);
      }
    }
    for (const phys of resolveTargetPhysicalSymbols(target)) {
      targetByGlobalSymbol.set(phys.symbol, target);
    }
    const owner = p8.targetTextOwners(target)[0];
    if (owner) {
      const inOverlay = overlayReservations.some(
        (r) => owner.vramStartNumber < r.vram_end_exclusive && r.vram_start < owner.vramStartNumber + owner.bytes,
      );
      if (!inOverlay && !residentTargetByVram.has(owner.vramStartNumber)) {
        residentTargetByVram.set(owner.vramStartNumber, target);
      }
    }
  }
  for (const tu of phase8.translationUnits || []) {
    const rep = tu.members[0] ? phase8.targets.find((t) => t.symbol === tu.members[0].symbol) : null;
    if (!rep) continue;
    for (const sym of [...(tu.rodataSymbols || []), ...(tu.dataSymbols || [])]) {
      if (!sym.local && sym.symbol && !targetByGlobalSymbol.has(sym.symbol)) {
        targetByGlobalSymbol.set(sym.symbol, rep);
      }
    }
    for (const sym of tu.bssContract?.commonSymbols || []) {
      if (sym.symbol && !targetByGlobalSymbol.has(sym.symbol)) {
        targetByGlobalSymbol.set(sym.symbol, rep);
      }
    }
  }
  for (const abs of phase8.linkageConfig?.symbols || []) {
    if (!abs || !abs.name) continue;
    const addr = Number(abs.address);
    const resident = residentTargetByVram.get(addr);
    if (resident && !targetByGlobalSymbol.has(abs.name)) {
      targetByGlobalSymbol.set(abs.name, resident);
    }
  }

  const waveSources = new Set(waveTargets.map((t) => normalizePath(t.source)));
  const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-wave-preflight-ci-'));

  try {
    async function buildParsedUnit(src, classMap = classificationBySymbol) {
      const targets = targetsBySource.get(src) || [];
      let classification = null;
      for (const t of targets) {
        if (classMap?.has(t.symbol)) {
          classification = classMap.get(t.symbol);
          break;
        }
      }
      if (!classification) {
        classification = classifySource(src, { preprocessor });
      }
      const absSourcePath = path.join(root, ...src.split('/'));
      const authoredSha256 = fs.existsSync(absSourcePath) ? sha256Buffer(fs.readFileSync(absSourcePath)) : '0'.repeat(64);
      let inputBytes = null;
      let inputSha256 = authoredSha256;
      let tmpFile = null;
      let analysis = null;
      if (classification && [SOURCE_CLASSES.PURE_C, SOURCE_CLASSES.HYBRID_C].includes(classification.class)) {
        inputBytes = compilationInputBytes(classification);
        inputSha256 = sha256Buffer(inputBytes);
        tmpFile = path.join(tmpDir, `${src.replace(/[\\/]/g, '_')}.i`);
        fs.writeFileSync(tmpFile, inputBytes);
        analysis = await cInterfaces.parseAsync(clangExe, tmpFile, inputBytes.toString('utf8'));
      } else {
        analysis = {
          status: 'unparsed',
          unparsedInputSha256: authoredSha256,
          diagnostics: [classification?.error || `source classification is ${classification?.class || 'UNKNOWN'}`],
          functions: [],
          calls: [],
          unsupported: [],
        };
      }

      const entries = [];
      const sections = [];
      const dataSections = [];
      const relocations = [];
      for (const target of targets) {
        const textFns = (target.compilerTextFunctions && target.compilerTextFunctions.length > 0)
          ? target.compilerTextFunctions
          : [{ symbol: target.symbol, binding: 'GLOBAL' }];
        for (const fn of textFns) {
          const entry = { symbol: fn.symbol, binding: fn.binding || 'GLOBAL' };
          if (!entries.some((e) => e.symbol === entry.symbol && e.binding === entry.binding)) {
            entries.push(entry);
          }
        }
        for (const owner of p8.targetTextOwners(target)) {
          if (!sections.includes(owner.sectionName)) sections.push(owner.sectionName);
        }
        const compiled = compiledBySymbol?.get(target.symbol);
        relocations.push(...(compiled?.relocations || target.expectedRelocations || []));
      }
      const tu = targets[0]?.translationUnit;
      if (tu) {
        for (const o of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
          if (!dataSections.includes(o.sectionName)) dataSections.push(o.sectionName);
        }
        relocations.push(...(tu.expectedRodataRelocations || []), ...(tu.expectedDataRelocations || []));
      }

      return {
        file: tmpFile,
        source: inputBytes ? inputBytes.toString('utf8') : '',
        identity: { source: src, sha256: inputSha256, authoredSha256 },
        entries,
        sections,
        dataSections,
        relocations,
        targets,
        analysis,
      };
    }

    const unitsBySource = new Map();
    const waveParsed = await mapConcurrent(
      [...waveSources],
      defaultConcurrency(),
      (src) => buildParsedUnit(src, classificationBySymbol),
    );
    for (const unit of waveParsed) unitsBySource.set(unit.identity.source, unit);

    // Collect outgoing callees/declarations and wave-defined globals (plus physical-interface and fixed-address aliases).
    const outgoingSources = new Set();
    const waveDefinedNames = new Set();
    const waveResidentVrams = new Set();

    for (const unit of waveParsed) {
      for (const target of unit.targets) {
        for (const phys of resolveTargetPhysicalSymbols(target)) {
          waveDefinedNames.add(phys.symbol);
        }
        const owner = p8.targetTextOwners(target)[0];
        if (!owner) continue;
        const inOverlay = overlayReservations.some(
          (r) => owner.vramStartNumber < r.vram_end_exclusive && r.vram_start < owner.vramStartNumber + owner.bytes,
        );
        if (!inOverlay) waveResidentVrams.add(owner.vramStartNumber);
      }
      if (unit.analysis.status !== 'parsed') continue;
      for (const fn of unit.analysis.functions || []) {
        if (fn.definition && !fn.local) {
          waveDefinedNames.add(fn.name);
        } else if (!fn.definition && !fn.local) {
          const provider = targetByGlobalSymbol.get(fn.linkerName || fn.name);
          if (provider) {
            const pSrc = normalizePath(provider.source);
            if (!waveSources.has(pSrc)) outgoingSources.add(pSrc);
          }
        }
      }
      for (const v of unit.analysis.variables || []) {
        if (v.definition && !v.local) {
          waveDefinedNames.add(v.name);
        } else if (!v.definition && !v.local) {
          const provider = targetByGlobalSymbol.get(v.linkerName || v.name);
          if (provider) {
            const pSrc = normalizePath(provider.source);
            if (!waveSources.has(pSrc)) outgoingSources.add(pSrc);
          }
        }
      }
      for (const call of unit.analysis.calls || []) {
        const calleeName = call.name || call.addressedDeclaration?.name;
        if (!calleeName) continue;
        const provider = targetByGlobalSymbol.get(calleeName);
        if (provider) {
          const pSrc = normalizePath(provider.source);
          if (!waveSources.has(pSrc)) outgoingSources.add(pSrc);
        }
      }
    }

    for (const abs of phase8.linkageConfig?.symbols || []) {
      const addr = Number(abs.address);
      if (waveResidentVrams.has(addr)) {
        waveDefinedNames.add(abs.name);
      }
    }

    const incomingSources = findIncomingCallerSources(phase8, waveSources, waveDefinedNames, root);
    const neighborSources = [...new Set([...outgoingSources, ...incomingSources])].sort();
    // Batch-preprocess neighbor producers in parallel before invoking Clang.
    const neighborTargetsToClassify = [];
    for (const src of neighborSources) {
      const list = targetsBySource.get(src) || [];
      if (list.length > 0 && !list.some((t) => classificationBySymbol?.has(t.symbol))) {
        neighborTargetsToClassify.push(list[0]);
      }
    }
    const localClassifications = new Map(classificationBySymbol || []);
    if (neighborTargetsToClassify.length > 0) {
      const batch = await classifyTargetSourcesAsync(neighborTargetsToClassify, { preprocessor });
      for (const cls of batch.targets) {
        localClassifications.set(cls.symbol, cls);
      }
    }
    const neighborParsed = await mapConcurrent(
      neighborSources,
      defaultConcurrency(),
      (src) => buildParsedUnit(src, localClassifications),
    );
    for (const unit of neighborParsed) unitsBySource.set(unit.identity.source, unit);

    const units = [...unitsBySource.values()];
    const { linked, authority } = buildScopedLinkedModel(phase8, unitsBySource, { root });
    const rawReport = cInterfaces.analyze(units, linked, authority);

    // Filter conflicts to those involving at least one wave producer.
    const waveFindings = rawReport.findings.filter(
      (f) => waveSources.has(f.caller?.source) || waveSources.has(f.provider?.source),
    );
    const allRichConflicts = cInterfaceExceptions.liveConflicts(rawReport.comparisons, units);
    const retailCalls = require('./lib/c_interface_retail_calls').assess(
      root,
      null,
      null,
      rawReport,
      units,
      linked,
      allRichConflicts,
      { scopedSources: new Set(units.map((u) => u.identity.source)) },
    );
    const waveRichConflicts = allRichConflicts
      .filter((c) => !retailCalls.waivedIds.has(c.id))
      .filter((c) => waveSources.has(c.caller) || waveSources.has(c.provider));

    // Check blocking gaps and baseline drift strictly on wave producers.
    const waveGaps = rawReport.gaps.filter((g) => waveSources.has(g.producer?.source));
    const verdict = cInterfaces.compareBaseline({ findings: waveFindings, gaps: waveGaps }, baseline);

    // Detect stale baseline hashes when an already-baselined wave producer was edited.
    const baselineProducers = new Map((baseline.producers || []).map((p) => [p.source, p]));
    const staleBaselineProducers = [];
    for (const src of waveSources) {
      const unit = unitsBySource.get(src);
      const baseEntry = baselineProducers.get(src);
      if (!baseEntry || !unit) continue;
      if (baseEntry.sha256 !== unit.identity.sha256 || baseEntry.authoredSha256 !== unit.identity.authoredSha256) {
        staleBaselineProducers.push({
          source: src,
          expectedSha256: baseEntry.sha256,
          actualSha256: unit.identity.sha256,
          expectedAuthoredSha256: baseEntry.authoredSha256,
          actualAuthoredSha256: unit.identity.authoredSha256,
        });
      }
    }

    // Stale baseline hashes are informational warnings: compareBaseline keys limitation IDs
    // by { source, ...shape }, so hash-only changes without new limitations still pass verify.js.
    const pass = waveFindings.length === 0
      && waveRichConflicts.length === 0
      && verdict.changedUnresolved.length === 0;

    return {
      pass,
      waveProducers: waveSources.size,
      outgoingNeighbors: outgoingSources.size,
      incomingNeighbors: incomingSources.length,
      totalParsed: units.length,
      findings: waveFindings,
      richConflicts: waveRichConflicts,
      blockingGaps: verdict.changedUnresolved,
      staleBaselineProducers,
    };
  } finally {
    fs.rmSync(tmpDir, { recursive: true, force: true });
  }
}

function formatSignature(sig) {
  if (!sig) return '<unknown>';
  const ret = sig.returnType?.spelling || '?';
  const params = Array.isArray(sig.params) ? sig.params.map((p) => p.spelling || '?').join(', ') : '';
  return `${ret} ${sig.name || '?'}(${params})`;
}

async function runPreflight(argv = process.argv.slice(2)) {
  const args = parseArgs(argv);
  if (args.help) {
    usage();
    return { status: 'help' };
  }

  const startedAt = Date.now();
  const phase8 = p8.loadPhase8Model();
  const requestedSymbols = args.fromGit
    ? discoverTargetsFromGit(phase8)
    : args.targets;

  if (requestedSymbols.length === 0) {
    const emptyResult = {
      status: 'pass',
      targets: [],
      elapsedMs: Date.now() - startedAt,
      note: 'No active wave targets detected from git working tree.',
    };
    if (args.json) {
      console.log(JSON.stringify(emptyResult, null, 2));
    } else {
      console.log('OB64 Wave Preflight: no modified or added active targets detected.');
    }
    return emptyResult;
  }

  const targets = resolveRequestedTargets(phase8, requestedSymbols);
  const preprocessor = resolvePreprocessor();
  const classificationBySymbol = new Map();
  try {
    const classified = await classifyTargetSourcesAsync(targets, { preprocessor });
    for (const cls of classified.targets) {
      classificationBySymbol.set(cls.symbol, cls);
    }
  } catch (_) {
    for (const target of targets) {
      try {
        const cls = classifySource(target.source, { preprocessor });
        classificationBySymbol.set(target.symbol, { ...cls, symbol: target.symbol, source: target.source });
      } catch (error) {
        classificationBySymbol.set(target.symbol, {
          symbol: target.symbol,
          source: target.source,
          class: SOURCE_CLASSES.UNKNOWN,
          error: error.message,
        });
      }
    }
  }

  let compileResult = { compiledBySymbol: new Map(), errors: [] };
  if (!args.skipCompile) {
    const localTools = resolveLocalTools();
    const runtime = verifyRuntimeTools(phase8.model, localTools);
    p8.verifyCompiler(phase8, localTools.compiler);
    p8.verifyCompilerProfiles(phase8, localTools.compiler);
    compileResult = runCompileSmoke(phase8, targets, localTools, runtime, classificationBySymbol, {
      requirePure: args.requirePure,
    });
  }

  const auditIndex = buildSymbolAuditIndex(phase8);
  const relocationIssues = auditTargetRelocations(targets, compileResult.compiledBySymbol, auditIndex);

  let cInterfaceResult = null;
  if (!args.skipCInterfaces) {
    cInterfaceResult = await runScopedCInterfaceCheck(
      phase8,
      targets,
      classificationBySymbol,
      compileResult.compiledBySymbol,
      { preprocessor },
    );
  }

  const pass = compileResult.errors.length === 0
    && relocationIssues.length === 0
    && (!cInterfaceResult || cInterfaceResult.pass);

  const summary = {
    status: pass ? 'pass' : 'fail',
    elapsedMs: Date.now() - startedAt,
    targets: targets.map((t) => ({
      symbol: t.symbol,
      source: t.source,
      sourceClass: classificationBySymbol.get(t.symbol)?.class || 'UNKNOWN',
      bytes: t.bytes,
    })),
    compile: {
      skipped: args.skipCompile,
      compiled: compileResult.compiledBySymbol.size,
      errors: compileResult.errors,
    },
    relocations: {
      phase7ElfUsed: auditIndex.phase7ElfUsed,
      issues: relocationIssues,
    },
    cInterfaces: cInterfaceResult
      ? {
        skipped: false,
        pass: cInterfaceResult.pass,
        waveProducers: cInterfaceResult.waveProducers,
        outgoingNeighbors: cInterfaceResult.outgoingNeighbors,
        incomingNeighbors: cInterfaceResult.incomingNeighbors,
        totalParsed: cInterfaceResult.totalParsed,
        findings: cInterfaceResult.findings.map((f) => ({
          kind: f.kind,
          caller: f.caller?.source,
          provider: f.provider?.source,
          declaration: formatSignature(f.declaration),
          definition: formatSignature(f.definition),
        })),
        richConflicts: cInterfaceResult.richConflicts.map((c) => ({
          caller: c.caller,
          provider: c.provider,
          name: c.name,
          providerName: c.providerName,
        })),
        blockingGaps: cInterfaceResult.blockingGaps.map((g) => ({
          source: g.producer?.source,
          reason: g.reason,
          name: g.name || null,
          attribute: g.attribute || null,
          owner: g.owner || null,
          offset: g.offset ?? null,
        })),
        staleBaselineProducers: cInterfaceResult.staleBaselineProducers,
      }
      : { skipped: true },
  };

  if (args.json) {
    console.log(JSON.stringify(summary, null, 2));
  } else {
    console.log(`OB64 Wave Preflight (${targets.length} targets, ${(summary.elapsedMs / 1000).toFixed(1)}s)`);
    console.log(`  1. Compile smoke ........ ${args.skipCompile ? 'SKIPPED' : (compileResult.errors.length === 0 ? `PASS (${compileResult.compiledBySymbol.size}/${targets.length})` : `FAIL (${compileResult.errors.length} errors)`)}`);
    for (const err of compileResult.errors) {
      console.log(`     - [${err.kind}] ${err.target} (${err.source}): ${err.message}`);
    }
    console.log(`  2. Symbol/padding scan .. ${relocationIssues.length === 0 ? 'PASS (0 issues)' : `FAIL (${relocationIssues.length} issues)`}`);
    for (const issue of relocationIssues) {
      console.log(`     - [${issue.kind}] ${issue.message}`);
    }
    if (args.skipCInterfaces) {
      console.log('  3. Scoped C interfaces .. SKIPPED');
    } else {
      const ciStatus = cInterfaceResult.pass
        ? `PASS (${cInterfaceResult.waveProducers} wave + ${cInterfaceResult.outgoingNeighbors} outgoing + ${cInterfaceResult.incomingNeighbors} incoming)`
        : 'FAIL';
      console.log(`  3. Scoped C interfaces .. ${ciStatus}`);
      for (const f of summary.cInterfaces.findings) {
        console.log(`     - [conflict:${f.kind}] ${f.caller}: DECL "${f.declaration}" vs DEF "${f.definition}" in ${f.provider}`);
      }
      for (const c of summary.cInterfaces.richConflicts) {
        console.log(`     - [rich-conflict] ${c.caller} -> ${c.provider} (${c.name} / ${c.providerName})`);
      }
      for (const g of summary.cInterfaces.blockingGaps) {
        console.log(`     - [gap:${g.reason}] ${g.source}${g.name ? ` (${g.name}${g.attribute ? `:${g.attribute}` : ''})` : ''}${g.owner ? ` in ${g.owner}` : ''}`);
      }
      for (const s of summary.cInterfaces.staleBaselineProducers) {
        console.log(`     - [warn:stale-baseline] ${s.source} hash differs from config/c-interface-baseline.json (non-blocking)`);
      }
    }
    console.log(`RESULT: ${pass ? 'PREFLIGHT PASS' : 'PREFLIGHT FAIL'}`);
    console.log('Wave preflight diagnostic only; run tools/verify.js --fresh for canonical acceptance.');
  }

  if (!pass) process.exitCode = 1;
  return summary;
}

if (require.main === module) {
  runPreflight().catch((error) => {
    console.error(`Wave preflight failed: ${error.message}`);
    process.exitCode = 1;
  });
}

module.exports = {
  parseArgs,
  parseGitPorcelainPaths,
  extractIncludeTargets,
  buildHeaderIncludeGraph,
  expandHeadersTransitively,
  discoverTargetsFromGit,
  resolveRequestedTargets,
  buildSymbolAuditIndex,
  auditTargetRelocations,
  buildScopedLinkedModel,
  findIncomingCallerSources,
  runScopedCInterfaceCheck,
  runPreflight,
};
