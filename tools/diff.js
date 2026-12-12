#!/usr/bin/env node
'use strict';

const crypto = require('crypto');
const fs = require('fs');
const path = require('path');
const textContract = require('./lib/text_contract');
const scratchRetention = require('./lib/scratch_retention');
const { compilationInputBytes } = require('./lib/source_policy');
const {
  ROOT,
  assertBuildOutputLocation,
  assertBuildPathSeparation,
  copyPhase7Objects,
  linkPhase8,
  pathIndependentRuntime,
  runTargetAsmDiffer,
  sha256File,
  verifyCompiler,
  verifyCompilerProfiles,
  verifyPhase7Input,
  verifyRuntimeTools,
  writeLayout,
  writeObjectManifest,
} = require('./lib/phase8_matching_c');
const {
  IMPLEMENTATION_FILES,
  compileDiffTargets,
  compileDiffTargetsAsync,
  loadVerifiedCurrentSeed,
  sha256Value,
} = require('./lib/diff_object_cache');
const {
  createDiffProfiler,
  profileOutputPath,
  writeProfileReport,
} = require('./lib/diff_profile');
const {
  ensureBaseline,
  prepareContext,
  prepareContextAsync,
} = require('./lib/current_workflow');

function usage() {
  console.log('Usage: node tools/diff.js [--profile] <symbol> | --batch <symbol> [<symbol> ...]');
}

function parseArguments(argv) {
  if (!Array.isArray(argv)) throw new Error('diff arguments are malformed');
  if (argv.length === 1 && (argv[0] === '--help' || argv[0] === '-h')) return { command: 'help' };
  let profile = false;
  let batch = false;
  const symbols = [];
  for (const argument of argv) {
    if (argument === '--profile') {
      if (profile) throw new Error('--profile may be specified only once');
      profile = true;
    } else if (argument === '--batch') {
      if (batch) throw new Error('--batch may be specified only once');
      batch = true;
    } else if (typeof argument === 'string' && argument.startsWith('--')) {
      throw new Error(`unknown option: ${argument}`);
    } else {
      symbols.push(argument);
    }
  }
  if (!symbols.length || symbols.some(s => typeof s !== 'string' || !s.length) || (!batch && symbols.length !== 1)) throw new Error('one target symbol is required unless --batch is used');
  if (new Set(symbols.map(s => s.toLowerCase())).size !== symbols.length) throw new Error('duplicate requested target');
  return batch ? { command: 'diff', profile, batch, symbols, symbol: symbols[0] } : { command: 'diff', profile, symbol: symbols[0] };
}

function selectTarget(phase8, symbol) {
  const matches = phase8.targets.filter((target) => target.symbol.toLowerCase() === symbol.toLowerCase());
  if (matches.length !== 1) throw new Error(`target does not resolve uniquely: ${symbol}`);
  return matches[0];
}

function prepareContextOptions(symbol, profiler = null) {
  const options = Array.isArray(symbol)
    ? { allowMissingRelocationContracts: symbol, diffPreprocessSymbols: symbol }
    : { allowMissingRelocationContracts: [symbol], diffPreprocessSymbol: symbol };
  if (profiler) options.profile = profiler;
  return options;
}

function batchSelection(phase8, requested) {
  const groups = [
    ...new Map(phase8.targets.filter(t => t.compilationGroup).map(t =>
      [`group:${t.compilationGroup.id}`, t.compilationGroup.members.map(m => m.symbol)])).values(),
    ...new Map(phase8.targets.filter(t => t.translationUnit).map(t =>
      [`tu:${t.translationUnit.id}`, t.translationUnit.members.map(m => m.symbol)])).values(),
  ];
  const claimed = new Set(requested.flatMap(t => (
    t.compilationGroup
      ? t.compilationGroup.members.map(m => m.symbol)
      : t.translationUnit
        ? t.translationUnit.members.map(m => m.symbol)
        : [t.symbol]
  )));
  const producers = [...new Map(requested.map(t => [
    t.compilationGroup ? `group:${t.compilationGroup.id}` : t.translationUnit ? `tu:${t.translationUnit.id}` : `target:${t.symbol}`,
    t.compilationGroup
      ? phase8.targets.find(v => v.symbol === t.compilationGroup.members[0].symbol)
      : t.translationUnit
        ? phase8.targets.find(v => v.symbol === t.translationUnit.members[0].symbol)
        : t,
  ])).values()];
  if (producers.some(t => !t)) throw new Error('missing requested producer');
  return { groups, claimed: [...claimed], producers };
}

function batchBudget(selection, classifications, requested) {
  const captures = selection.producers.reduce((sum, target) => {
    const c = classifications.get(target.symbol); return sum + c.sourceBytes + c.compilationInput.bytes;
  }, 0);
  // Diagnostic reservation only, not an admission or acceptance size limit.
  // Allow 1MiB fixed JSON overhead plus 64x input/contract size per requested
  // member; capture verifies actual serialized reports before writing any.
  const reports = requested.reduce((sum, target) => sum + 1024 * 1024
    + 64 * (classifications.get(target.symbol).compilationInput.bytes
      + Buffer.byteLength(JSON.stringify(require('./lib/diff_object_cache').projectTargetContract(target)))), 0);
  const config = scratchRetention.settings();
  // Two report copies (retained and latest), plus bounded manifest/census metadata.
  if (![captures, reports, config.peakBytes + captures + 3 * reports].every(Number.isSafeInteger)) throw new Error('batch reservation overflow');
  return { config: { ...config, peakBytes: config.peakBytes + captures + 3 * reports }, reportAllowance: reports, captureBytes: captures };
}

function comparisonLabel(comparison) {
  if (!comparison
      || typeof comparison.exact !== 'boolean'
      || typeof comparison.asmDifferPairwiseExact !== 'boolean'
      || typeof comparison.rawBytesExact !== 'boolean') {
    throw new Error('target comparison result is malformed');
  }
  if (comparison.exact !== (comparison.asmDifferPairwiseExact && comparison.rawBytesExact)) {
    throw new Error('target comparison exactness is inconsistent');
  }
  if (comparison.exact) return 'EXACT';
  if (comparison.asmDifferPairwiseExact && !comparison.rawBytesExact) return 'RAW BYTES DIFFER';
  return 'DIFFERS';
}

function fileIdentity(relative) {
  const file = path.join(ROOT, ...relative.split('/'));
  const status = fs.lstatSync(file);
  if (!status.isFile() || status.isSymbolicLink()) {
    throw new Error(`profile implementation identity is not a regular file: ${relative}`);
  }
  return { path: relative, bytes: status.size, sha256: sha256File(file) };
}

function profileMetadata(options) {
  const {
    baseline,
    compilerIdentity,
    comparison,
    context,
    output,
    profileFile,
    relocationContractMatches,
    reportFile,
    runtime,
    sourcePolicy,
    target,
    targetCompilation,
    targetSourcePolicy,
  } = options;
  const sourceRecords = sourcePolicy.targets.map((record) => ({
    symbol: record.symbol,
    source: record.source,
    sourceBytes: record.sourceBytes,
    sourceSha256: record.sourceSha256,
    preprocessedSha256: record.preprocessedSha256,
    compilationInput: record.compilationInput,
    dependencies: record.dependencies,
    class: record.class,
    digest: record.digest,
  })).sort((left, right) => left.symbol.localeCompare(right.symbol));
  const cacheEntries = targetCompilation.cache.entries.map((entry) => ({
    symbol: entry.symbol,
    status: entry.status,
    key: entry.key,
    reason: entry.reason,
  })).sort((left, right) => left.symbol.localeCompare(right.symbol));
  const cacheKeys = cacheEntries.filter((entry) => entry.key !== null)
    .map((entry) => ({ symbol: entry.symbol, key: entry.key }));
  return {
    target: {
      symbol: target.symbol,
      source: target.source,
      sourceClass: targetSourcePolicy.class,
      sourcePolicyDigest: targetSourcePolicy.digest,
    },
    fingerprints: {
      baseline: context.baselineFingerprint,
      current: context.currentFingerprint,
    },
    baseline: {
      reused: baseline.reused,
      phase7Output: baseline.phase7Output,
      rom: baseline.rom,
    },
    tools: {
      compiler: compilerIdentity,
      runtime: pathIndependentRuntime(runtime),
      toolchain: context.phase8.toolchain.identity,
    },
    sourcePolicy: {
      schemaVersion: sourcePolicy.schemaVersion,
      status: sourcePolicy.status,
      targetCount: sourceRecords.length,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
      preprocessor: sourcePolicy.preprocessor,
      targetIdentityDigest: sha256Value(sourceRecords),
    },
    objectCache: {
      schemaVersion: targetCompilation.cache.schemaVersion,
      root: targetCompilation.cache.root,
      requestedFresh: targetCompilation.cache.requestedFresh,
      hits: targetCompilation.cache.hits,
      misses: targetCompilation.cache.misses,
      rebuilt: targetCompilation.cache.rebuilt,
      compilerInvocations: targetCompilation.cache.compilerInvocations,
      keyCount: cacheKeys.length,
      keyDigest: sha256Value(cacheKeys),
      entryDigest: sha256Value(cacheEntries),
    },
    preprocessCache: context.diffPreprocess.stats,
    implementation: IMPLEMENTATION_FILES.map(fileIdentity),
    outcome: {
      exact: comparison.exact,
      asmDifferPairwiseExact: comparison.asmDifferPairwiseExact,
      rawBytesExact: comparison.rawBytesExact,
      currentScore: comparison.currentScore,
      maxScore: comparison.maxScore,
      differingByteCount: comparison.differingByteCount,
      differingInstructionWordCount: comparison.differingInstructionWordCount,
      linkedTargetSha256: comparison.linkedTargetSha256,
      expectedTargetSha256: comparison.expectedTargetSha256,
      relocationContractMatches,
    },
    artifacts: {
      output,
      diffReport: { path: reportFile, sha256: sha256File(reportFile) },
      timingReport: profileFile,
    },
  };
}

function seconds(milliseconds) {
  return (milliseconds / 1000).toFixed(3);
}

function printSummary(options) {
  const {
    candidateRelocations,
    comparison,
    relocationContractMatches,
    reportFile,
    target,
    targetCompilation,
    targetSourcePolicy,
    preprocessCache,
  } = options;
  console.log('');
  console.log(`${target.symbol} ........ ${comparisonLabel(comparison)}`);
  console.log(`Source class ............... ${targetSourcePolicy.class}`);
  console.log(`Score ...................... ${comparison.currentScore} / ${comparison.maxScore}`);
  console.log(`Decoded instruction rows ... ${comparison.asmDifferPairwiseExact ? 'EXACT' : 'DIFFER'}`);
  console.log(`Raw linked bytes ........... ${comparison.rawBytesExact ? 'EXACT' : 'DIFFER'}`);
  console.log(`Differing bytes ............ ${comparison.differingByteCount}`);
  console.log(`Differing instruction words  ${comparison.differingInstructionWordCount}`);
  console.log(`Linked target SHA-256 ...... ${comparison.linkedTargetSha256}`);
  console.log(`Expected target SHA-256 .... ${comparison.expectedTargetSha256}`);
  console.log(`Relocation contract ........ ${target.relocationContractSource === 'missing-diff-only' ? 'MISSING' : relocationContractMatches ? 'MATCH' : 'DIFFERS'}`);
  console.log(`Sibling object cache ....... ${targetCompilation.cache.hits} hit / ${targetCompilation.cache.misses} miss / ${targetCompilation.cache.rebuilt} rebuilt`);
  console.log(`Compiler invocations ....... ${targetCompilation.cache.compilerInvocations} (requested target always fresh)`);
  console.log(`Sibling CPP bytes .......... ${preprocessCache.hits} reused / ${preprocessCache.fresh} fresh (requested producer always fresh)`);
  if (!relocationContractMatches) {
    console.log('Candidate relocations .......');
    console.log(JSON.stringify(candidateRelocations, null, 2));
  }
  console.log(`Report ..................... ${reportFile}`);
}

function main(argv = process.argv.slice(2)) {
  return textContract.withObjectEvidenceMemo(() => runDiff(argv));
}

function runDiff(argv) {
  const parsed = parseArguments(argv);
  if (parsed.command === 'help') {
    usage();
    return;
  }

  const profiler = parsed.profile ? createDiffProfiler() : null;
  const measure = profiler ? profiler.measure : (_name, callback) => callback();
  let profileFile = null;
  let profileFinished = false;
  let target = null;
  let output = null;
  let linkContext = null;
  let scratch = null;
  let capturedSource = null;
  const batchSources = [], reports = [];
  let requested = [], budget = null;
  let retainedBatch = null;
  let batchCaptureAttempted = false;
  let capturedComplete = false;
  let originalError = null;
  if (profiler) profiler.installChildProcessObserver();

  try {
    const context = measure('prepare-context', () => prepareContext(
      prepareContextOptions(parsed.batch ? parsed.symbols : parsed.symbol, profiler),
    ));
    requested = measure('select-target', () => (parsed.symbols || [parsed.symbol]).map(symbol => selectTarget(context.phase8, symbol)));
    target = requested[0];
    const selection = batchSelection(context.phase8, requested);
    const classificationBySymbol = new Map(context.sourcePolicy.targets.map((record) => [record.symbol, record]));
    budget = parsed.batch ? batchBudget(selection, classificationBySymbol, requested) : null;
    if (profiler) profileFile = profileOutputPath(ROOT, target.symbol, profiler.startedAt);
    measure('initialize-output', () => {
      const suffix = `${Date.now()}-${crypto.randomBytes(3).toString('hex')}`;
      const root = path.join(context.localTools.workRoot, 'diff');
      output = path.join(root, `${target.symbol}-${suffix}`);
      assertBuildOutputLocation(output);
      scratch = scratchRetention.begin({ root, output, claimedSymbols: selection.claimed, producerGroups: selection.groups,
        ...(budget ? { config: budget.config } : {}) });
      const accounting = scratchRetention.accounting(root, scratch.config);
      for (const warning of accounting.warnings) console.warn(warning);
    });
    const baseline = measure('ensure-baseline', () => ensureBaseline(context, {
      // ensureBaseline calls onStep before any split/build subprocess when reuse fails.
      // The provisional diff slot does not budget a new baseline build.
      onStep: () => { throw new Error('Diff storage admission requires an existing reusable baseline; run separately budgeted setup before retrying'); },
    }));
    assertBuildPathSeparation(output, baseline.phase7Output);

    measure('print-start', () => console.log(`Compiling ${target.symbol}...`));
    const runtimeOptions = {
      powershellRuntimeRoot: context.localTools.powershellRuntimeRoot,
      splatPython: context.localTools.splatPython,
      splatSplit: context.localTools.splatSplit,
      asmDifferRoot: context.localTools.asmDifferRoot,
    };
    const runtime = measure('verify-runtime-tools', () => verifyRuntimeTools(context.phase8.model, runtimeOptions));
    const compilerIdentity = measure('verify-compiler', () => verifyCompiler(
      context.phase8,
      context.localTools.compiler,
    ));
    measure('verify-compiler-profiles', () => verifyCompilerProfiles(
      context.phase8,
      context.localTools.compiler,
    ));
    const sourcePolicy = measure('classify-target-sources', () => context.sourcePolicy);
    if (parsed.batch) {
      for (const [index, producer] of selection.producers.entries()) {
        const classification = classificationBySymbol.get(producer.symbol);
        batchSources.push(scratchRetention.captureBatchSource(scratch, ROOT, classification,
          compilationInputBytes(classification), index,
          producer.compilationGroup?.members.map(m => m.symbol)
            || producer.translationUnit?.members.map(m => m.symbol)
            || [producer.symbol]));
      }
    } else capturedSource = scratchRetention.captureSource(scratch, ROOT,
      classificationBySymbol.get(target.symbol), compilationInputBytes(classificationBySymbol.get(target.symbol)));
    const phase7 = measure('verify-phase7-input', () => verifyPhase7Input(
      context.phase8,
      baseline.phase7Output,
    ));
    scratch.check('before-copy');
    const replacement = measure('copy-phase7-objects', () => copyPhase7Objects(
      context.phase8,
      phase7,
      output,
      runtime.tools['mips-kmc-elf-objcopy.exe'].path,
    ));
    scratch.check('before-compile');
    const targetCompilation = measure('compile-diff-targets', () => compileDiffTargets({
      phase8: context.phase8,
      requestedTargets: requested,
      output,
      compiler: context.localTools.compiler,
      assemblerPath: runtime.tools['mips-kmc-elf-as.exe'].path,
      objcopyPath: runtime.tools['mips-kmc-elf-objcopy.exe'].path,
      verifiedCompiler: compilerIdentity,
      assembler: runtime.tools['mips-kmc-elf-as.exe'],
      objcopy: runtime.tools['mips-kmc-elf-objcopy.exe'],
      preprocessor: sourcePolicy.preprocessor,
      classificationBySymbol,
      seedContext: loadVerifiedCurrentSeed(),
      fastDiagnosticSeed: true,
      profile: profiler,
    }));
    const { compiled } = targetCompilation;
    const objectManifest = measure('write-object-manifest', () => writeObjectManifest(
      output,
      replacement.linkedObjects,
      context.phase8,
      replacement.replacements,
      compiled,
    ));
    scratch.check('before-link');
    measure('link-phase8', () => linkPhase8(context.phase8, output, objectManifest, runtime.tools));
    linkContext = measure('prepare-linked-evidence', () => textContract.linkContext(
      output, require('./lib/phase8_matching_c').loadCanonicalBaserom(context.phase8),
    ));
    measure('write-layout', () => writeLayout(
      context.phase8,
      phase7,
      output,
      replacement.replacements,
      { linkContext, compiledBySymbol: compiled, diagnosticTargetSymbols: new Set(requested.map((t) => t.symbol)) },
    ));
    for (const target of requested) {
    const comparison = measure(parsed.batch ? 'compare-target-' + target.symbol.toLowerCase().replace(/[^a-z0-9.-]/g, '-') : 'compare-target', () => runTargetAsmDiffer(context.phase8, target, {
      output,
      asmDifferRoot: context.localTools.asmDifferRoot,
      python: context.localTools.splatPython,
      objdump: runtime.tools['mips-kmc-elf-objdump.exe'].path,
      objcopy: runtime.tools['mips-kmc-elf-objcopy.exe'].path,
      relocations: compiled.get(target.symbol).relocations,
      requireExact: false,
      linkContext,
      canonicalBaserom: linkContext.canonicalBaserom,
    }));
    const targetSourcePolicy = classificationBySymbol.get(target.symbol);
    const candidateRelocations = compiled.get(target.symbol).relocations;
    const relocationContractMatches = target.relocationContractSource !== 'missing-diff-only'
      && JSON.stringify(candidateRelocations) === JSON.stringify(target.expectedRelocations);
    const report = measure('build-diff-report', () => ({
      schemaVersion: 5,
      symbol: target.symbol,
      source: target.source,
      sourceClass: targetSourcePolicy.class,
      sourcePolicyDigest: targetSourcePolicy.digest,
      compilationInput: targetSourcePolicy.compilationInput,
      dependencies: targetSourcePolicy.dependencies,
      toolchain: context.phase8.toolchain.identity,
      objectCache: targetCompilation.cache,
      output,
      object: compiled.get(target.symbol),
      ...textContract.recordsForTarget(target, output, linkContext),
      relocationContract: {
        source: target.relocationContractSource,
        matches: relocationContractMatches,
        accepted: target.relocationContractSource === 'missing-diff-only' ? null : target.expectedRelocations,
        candidate: candidateRelocations,
      },
      comparison,
    }));
    reports.push(report);
    }
    measure('verify-linked-evidence-identity', () => textContract.finishLinkContext(linkContext));
    linkContext = null;
    measure('verify-preprocessing-identity', () => context.diffPreprocess.finish());
    if (parsed.batch) {
      batchCaptureAttempted = true;
      retainedBatch = scratchRetention.captureBatchReport(scratch, batchSources, requested.map(t => t.symbol), reports, budget.reportAllowance);
      capturedComplete = true;
    }
    for (const report of reports) {
    const target = requested.find(t => t.symbol === report.symbol);
    const comparison = report.comparison, targetSourcePolicy = classificationBySymbol.get(target.symbol);
    const candidateRelocations = report.relocationContract.candidate, relocationContractMatches = report.relocationContract.matches;
    const reportFile = path.join(ROOT, 'build', 'diff', `${target.symbol}.json`);
    measure('write-diff-report', () => scratchRetention.publishLatest(path.dirname(reportFile), target.symbol,
      retainedBatch ? { ...report, diagnosticOnly: true, batch: { manifest: retainedBatch.path, ...retainedBatch.identity, allExact: retainedBatch.manifest.allExact } } : report));
    measure('print-summary', () => printSummary({
      candidateRelocations,
      comparison,
      relocationContractMatches,
      reportFile,
      target,
      targetCompilation,
      targetSourcePolicy,
      preprocessCache: context.diffPreprocess.stats,
    }));
    }

    const report = reports[0], comparison = report.comparison;
    const relocationContractMatches = report.relocationContract.matches;
    const targetSourcePolicy = classificationBySymbol.get(target.symbol);
    const reportFile = path.join(ROOT, 'build', 'diff', `${target.symbol}.json`);

    if (profiler) {
      const metadata = measure('profile-metadata', () => profileMetadata({
        baseline,
        compilerIdentity,
        comparison,
        context,
        output,
        profileFile,
        relocationContractMatches,
        reportFile,
        runtime,
        sourcePolicy,
        target,
        targetCompilation,
        targetSourcePolicy,
      }));
      const timingReport = profiler.finish({ status: 'pass', ...metadata,
        ...(retainedBatch ? { batch: { requested: requested.map(t => t.symbol), allExact: retainedBatch.manifest.allExact, reservation: budget } } : {}) });
      profileFinished = true;
      writeProfileReport(profileFile, timingReport);
      console.log(`Timing profile .............. ${profileFile}`);
      console.log(`Profiled wall time .......... ${seconds(timingReport.totalMs)} s`);
      console.log(`Child-process wall time ..... ${seconds(timingReport.childProcessMs)} s`);
    }
    if (!parsed.batch) scratchRetention.captureReport(scratch, capturedSource, report);
    capturedComplete = true;
    const accounting = scratchRetention.accounting(scratch.root, scratch.config);
    console.log(`Retained source/report bytes .. ${accounting.totals.retainedBytes} (measured records; no deletion)`);
    for (const warning of accounting.warnings) console.warn(warning);
    if (retainedBatch) console.log(`Batch diagnostics complete: ${reports.filter(r => r.comparison.exact).length} exact / ${reports.filter(r => !r.comparison.exact).length} nonmatching; canonical acceptance not established`);
    return retainedBatch ? { ...retainedBatch.manifest, reports } : report;
  } catch (error) {
    originalError = error;
    if (parsed.batch) capturedComplete = false;
    if (parsed.batch && scratch && batchSources.length && !batchCaptureAttempted) {
      batchCaptureAttempted = true;
      try { scratchRetention.captureBatchReport(scratch, batchSources, requested.map(t => t.symbol), reports, budget.reportAllowance, error); }
      catch (captureError) { error.batchCaptureError = captureError.message; }
    }
    if (profiler && !profileFinished) {
      try {
        const timingReport = profiler.finish({
          status: 'error',
          target: target ? { symbol: target.symbol, source: target.source } : { requestedSymbol: parsed.symbol },
          output,
          error: { name: error.name, message: error.message },
        });
        profileFinished = true;
        if (profileFile) {
          writeProfileReport(profileFile, timingReport);
          error.diffProfileFile = profileFile;
        }
      } catch (profileError) {
        profiler.restoreChildProcessObserver();
        error.diffProfileError = profileError.message;
      }
    }
    throw error;
  } finally {
    if (scratch) {
      try { scratch.release(capturedComplete ? 'complete' : 'failed'); }
      catch (releaseError) {
        if (!originalError) throw releaseError;
        originalError.scratchReleaseError = releaseError.message;
      }
    }
  }
}

function mainAsync(argv = process.argv.slice(2)) {
  return textContract.withObjectEvidenceMemo(() => runDiffAsync(argv));
}

async function runDiffAsync(argv) {
  const parsed = parseArguments(argv);
  if (parsed.command === 'help') {
    usage();
    return;
  }

  const profiler = parsed.profile ? createDiffProfiler() : null;
  const measure = profiler ? profiler.measure : (_name, callback) => callback();
  const measureAsync = profiler && typeof profiler.measureAsync === 'function'
    ? profiler.measureAsync
    : (_name, callback) => callback();
  let profileFile = null;
  let profileFinished = false;
  let target = null;
  let output = null;
  let linkContext = null;
  let scratch = null;
  let capturedSource = null;
  const batchSources = [], reports = [];
  let requested = [], budget = null;
  let retainedBatch = null;
  let batchCaptureAttempted = false;
  let capturedComplete = false;
  let originalError = null;
  if (profiler) profiler.installChildProcessObserver();

  try {
    const context = await measureAsync('prepare-context', () => prepareContextAsync(
      prepareContextOptions(parsed.batch ? parsed.symbols : parsed.symbol, profiler),
    ));
    requested = measure('select-target', () => (parsed.symbols || [parsed.symbol]).map(symbol => selectTarget(context.phase8, symbol)));
    target = requested[0];
    const selection = batchSelection(context.phase8, requested);
    const classificationBySymbol = new Map(context.sourcePolicy.targets.map((record) => [record.symbol, record]));
    budget = parsed.batch ? batchBudget(selection, classificationBySymbol, requested) : null;
    if (profiler) profileFile = profileOutputPath(ROOT, target.symbol, profiler.startedAt);
    measure('initialize-output', () => {
      const suffix = `${Date.now()}-${crypto.randomBytes(3).toString('hex')}`;
      const root = path.join(context.localTools.workRoot, 'diff');
      output = path.join(root, `${target.symbol}-${suffix}`);
      assertBuildOutputLocation(output);
      scratch = scratchRetention.begin({ root, output, claimedSymbols: selection.claimed, producerGroups: selection.groups,
        ...(budget ? { config: budget.config } : {}) });
      const accounting = scratchRetention.accounting(root, scratch.config);
      for (const warning of accounting.warnings) console.warn(warning);
    });
    const baseline = measure('ensure-baseline', () => ensureBaseline(context, {
      onStep: () => { throw new Error('Diff storage admission requires an existing reusable baseline; run separately budgeted setup before retrying'); },
    }));
    assertBuildPathSeparation(output, baseline.phase7Output);

    measure('print-start', () => console.log(`Compiling ${target.symbol}...`));
    const runtimeOptions = {
      powershellRuntimeRoot: context.localTools.powershellRuntimeRoot,
      splatPython: context.localTools.splatPython,
      splatSplit: context.localTools.splatSplit,
      asmDifferRoot: context.localTools.asmDifferRoot,
    };
    const runtime = measure('verify-runtime-tools', () => verifyRuntimeTools(context.phase8.model, runtimeOptions));
    const compilerIdentity = measure('verify-compiler', () => verifyCompiler(
      context.phase8,
      context.localTools.compiler,
    ));
    measure('verify-compiler-profiles', () => verifyCompilerProfiles(
      context.phase8,
      context.localTools.compiler,
    ));
    const sourcePolicy = measure('classify-target-sources', () => context.sourcePolicy);
    if (parsed.batch) {
      for (const [index, producer] of selection.producers.entries()) {
        const classification = classificationBySymbol.get(producer.symbol);
        batchSources.push(scratchRetention.captureBatchSource(scratch, ROOT, classification,
          compilationInputBytes(classification), index,
          producer.compilationGroup?.members.map(m => m.symbol)
            || producer.translationUnit?.members.map(m => m.symbol)
            || [producer.symbol]));
      }
    } else capturedSource = scratchRetention.captureSource(scratch, ROOT,
      classificationBySymbol.get(target.symbol), compilationInputBytes(classificationBySymbol.get(target.symbol)));
    const phase7 = measure('verify-phase7-input', () => verifyPhase7Input(
      context.phase8,
      baseline.phase7Output,
    ));
    scratch.check('before-copy');
    const replacement = measure('copy-phase7-objects', () => copyPhase7Objects(
      context.phase8,
      phase7,
      output,
      runtime.tools['mips-kmc-elf-objcopy.exe'].path,
    ));
    scratch.check('before-compile');
    const targetCompilation = await measureAsync('compile-diff-targets', () => compileDiffTargetsAsync({
      phase8: context.phase8,
      requestedTargets: requested,
      output,
      compiler: context.localTools.compiler,
      assemblerPath: runtime.tools['mips-kmc-elf-as.exe'].path,
      objcopyPath: runtime.tools['mips-kmc-elf-objcopy.exe'].path,
      verifiedCompiler: compilerIdentity,
      assembler: runtime.tools['mips-kmc-elf-as.exe'],
      objcopy: runtime.tools['mips-kmc-elf-objcopy.exe'],
      preprocessor: sourcePolicy.preprocessor,
      classificationBySymbol,
      seedContext: loadVerifiedCurrentSeed(),
      fastDiagnosticSeed: true,
      profile: profiler,
    }));
    const { compiled } = targetCompilation;
    const objectManifest = measure('write-object-manifest', () => writeObjectManifest(
      output,
      replacement.linkedObjects,
      context.phase8,
      replacement.replacements,
      compiled,
    ));
    scratch.check('before-link');
    measure('link-phase8', () => linkPhase8(context.phase8, output, objectManifest, runtime.tools));
    linkContext = measure('prepare-linked-evidence', () => textContract.linkContext(
      output, require('./lib/phase8_matching_c').loadCanonicalBaserom(context.phase8),
    ));
    measure('write-layout', () => writeLayout(
      context.phase8,
      phase7,
      output,
      replacement.replacements,
      { linkContext, compiledBySymbol: compiled, diagnosticTargetSymbols: new Set(requested.map((t) => t.symbol)) },
    ));
    for (const target of requested) {
      const comparison = measure(parsed.batch ? 'compare-target-' + target.symbol.toLowerCase().replace(/[^a-z0-9.-]/g, '-') : 'compare-target', () => runTargetAsmDiffer(context.phase8, target, {
        output,
        asmDifferRoot: context.localTools.asmDifferRoot,
        python: context.localTools.splatPython,
        objdump: runtime.tools['mips-kmc-elf-objdump.exe'].path,
        objcopy: runtime.tools['mips-kmc-elf-objcopy.exe'].path,
        relocations: compiled.get(target.symbol).relocations,
        requireExact: false,
        linkContext,
        canonicalBaserom: linkContext.canonicalBaserom,
      }));
      const targetSourcePolicy = classificationBySymbol.get(target.symbol);
      const candidateRelocations = compiled.get(target.symbol).relocations;
      const relocationContractMatches = target.relocationContractSource !== 'missing-diff-only'
        && JSON.stringify(candidateRelocations) === JSON.stringify(target.expectedRelocations);
      const report = measure('build-diff-report', () => ({
        schemaVersion: 5,
        symbol: target.symbol,
        source: target.source,
        sourceClass: targetSourcePolicy.class,
        sourcePolicyDigest: targetSourcePolicy.digest,
        compilationInput: targetSourcePolicy.compilationInput,
        dependencies: targetSourcePolicy.dependencies,
        toolchain: context.phase8.toolchain.identity,
        objectCache: targetCompilation.cache,
        output,
        object: compiled.get(target.symbol),
        ...textContract.recordsForTarget(target, output, linkContext),
        relocationContract: {
          source: target.relocationContractSource,
          matches: relocationContractMatches,
          accepted: target.relocationContractSource === 'missing-diff-only' ? null : target.expectedRelocations,
          candidate: candidateRelocations,
        },
        comparison,
      }));
      reports.push(report);
    }
    measure('verify-linked-evidence-identity', () => textContract.finishLinkContext(linkContext));
    linkContext = null;
    measure('verify-preprocessing-identity', () => context.diffPreprocess.finish());
    if (parsed.batch) {
      batchCaptureAttempted = true;
      retainedBatch = scratchRetention.captureBatchReport(scratch, batchSources, requested.map(t => t.symbol), reports, budget.reportAllowance);
      capturedComplete = true;
    }
    for (const report of reports) {
      const target = requested.find(t => t.symbol === report.symbol);
      const comparison = report.comparison, targetSourcePolicy = classificationBySymbol.get(target.symbol);
      const candidateRelocations = report.relocationContract.candidate, relocationContractMatches = report.relocationContract.matches;
      const reportFile = path.join(ROOT, 'build', 'diff', `${target.symbol}.json`);
      measure('write-diff-report', () => scratchRetention.publishLatest(path.dirname(reportFile), target.symbol,
        retainedBatch ? { ...report, diagnosticOnly: true, batch: { manifest: retainedBatch.path, ...retainedBatch.identity, allExact: retainedBatch.manifest.allExact } } : report));
      measure('print-summary', () => printSummary({
        candidateRelocations,
        comparison,
        relocationContractMatches,
        reportFile,
        target,
        targetCompilation,
        targetSourcePolicy,
        preprocessCache: context.diffPreprocess.stats,
      }));
    }

    const report = reports[0], comparison = report.comparison;
    const relocationContractMatches = report.relocationContract.matches;
    const targetSourcePolicy = classificationBySymbol.get(target.symbol);
    const reportFile = path.join(ROOT, 'build', 'diff', `${target.symbol}.json`);

    if (profiler) {
      const metadata = measure('profile-metadata', () => profileMetadata({
        baseline,
        compilerIdentity,
        comparison,
        context,
        output,
        profileFile,
        relocationContractMatches,
        reportFile,
        runtime,
        sourcePolicy,
        target,
        targetCompilation,
        targetSourcePolicy,
      }));
      const timingReport = profiler.finish({ status: 'pass', ...metadata,
        ...(retainedBatch ? { batch: { requested: requested.map(t => t.symbol), allExact: retainedBatch.manifest.allExact, reservation: budget } } : {}) });
      profileFinished = true;
      writeProfileReport(profileFile, timingReport);
      console.log(`Timing profile .............. ${profileFile}`);
      console.log(`Profiled wall time .......... ${seconds(timingReport.totalMs)} s`);
      console.log(`Child-process wall time ..... ${seconds(timingReport.childProcessMs)} s`);
    }
    if (!parsed.batch) scratchRetention.captureReport(scratch, capturedSource, report);
    capturedComplete = true;
    const accounting = scratchRetention.accounting(scratch.root, scratch.config);
    console.log(`Retained source/report bytes .. ${accounting.totals.retainedBytes} (measured records; no deletion)`);
    for (const warning of accounting.warnings) console.warn(warning);
    if (retainedBatch) console.log(`Batch diagnostics complete: ${reports.filter(r => r.comparison.exact).length} exact / ${reports.filter(r => !r.comparison.exact).length} nonmatching; canonical acceptance not established`);
    return retainedBatch ? { ...retainedBatch.manifest, reports } : report;
  } catch (error) {
    originalError = error;
    if (parsed.batch) capturedComplete = false;
    if (parsed.batch && scratch && batchSources.length && !batchCaptureAttempted) {
      batchCaptureAttempted = true;
      try { scratchRetention.captureBatchReport(scratch, batchSources, requested.map(t => t.symbol), reports, budget.reportAllowance, error); }
      catch (captureError) { error.batchCaptureError = captureError.message; }
    }
    if (profiler && !profileFinished) {
      try {
        const timingReport = profiler.finish({
          status: 'error',
          target: target ? { symbol: target.symbol, source: target.source } : { requestedSymbol: parsed.symbol },
          output,
          error: { name: error.name, message: error.message },
        });
        profileFinished = true;
        if (profileFile) {
          writeProfileReport(profileFile, timingReport);
          error.diffProfileFile = profileFile;
        }
      } catch (profileError) {
        profiler.restoreChildProcessObserver();
        error.diffProfileError = profileError.message;
      }
    }
    throw error;
  } finally {
    if (scratch) {
      try { scratch.release(capturedComplete ? 'complete' : 'failed'); }
      catch (releaseError) {
        if (!originalError) throw releaseError;
        originalError.scratchReleaseError = releaseError.message;
      }
    }
  }
}

if (require.main === module) {
  Promise.resolve().then(() => mainAsync()).catch((error) => {
    console.error('Diff status ................. ERROR');
    console.error(`Diff failed: ${error.message}`);
    if (error.diffProfileFile) console.error(`Timing profile: ${error.diffProfileFile}`);
    if (error.diffProfileError) console.error(`Timing profile failed: ${error.diffProfileError}`);
    process.exitCode = 1;
  });
}

module.exports = { comparisonLabel, main, mainAsync, parseArguments, prepareContextOptions, selectTarget, batchSelection, batchBudget };
