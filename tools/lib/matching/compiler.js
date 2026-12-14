'use strict';
const diagnosticContext = require('./diagnostic_context');

const crypto = require('crypto');
const fs = require('fs');
const textContract = require('../text_contract');
const path = require('path');
const {
  ROOT,
  elfSectionBytes,
  parseElfFile,
  run,
  sha256Buffer,
  sha256File,
} = require('../phase7_conventional');
const {
  relocationRecords,
  verifyCompiler,
  verifyRuntimeTools,
} = require('../phase8_matching_c');
const {
  classifySource,
  compilationInputBytes,
  preprocessorIdentity,
  resolvePreprocessor,
  verifyClassificationInputs,
} = require('../source_policy');
const { prepareContext, writeJson } = require('../current_workflow');
const {
  compareCandidateDiagnostic,
  comparisonIsCurrent,
  prepareTargetDiagnostic,
} = require('./diagnostic_link');
const { canonicalJson, digest, targetRecord } = require('./target_model');
const { requestStore } = require('./store');
const { assertScratchCapability, assertExecutablePrefixSelection, executablePrefixComparisonScope, originalOwnerComparison,
  assertExecutablePrefixReportScope } = require('./target_model');
const { SCRATCH_ASSEMBLY_POLICY, assertScratchEnvironment, scratchAssemblerInput } = require('./scratch_assembly');

const MATCHING_ROOT = path.join(ROOT, 'build', 'matching');
const SCRATCH_TEXT_TAIL_ALIGNMENT_LIMIT = 12;

function compileArtifactDirectory(runId, matchingRoot = MATCHING_ROOT) {
  // Keep transient compiler paths independent of the target symbol. The
  // accepted legacy Windows cc1 cannot create outputs beyond MAX_PATH, and a
  // target-symbol directory plus a symbol-named assembly file duplicated long
  // names in the old build/matching/targets/<symbol>/runs/<run> layout.
  return path.join(matchingRoot, 'runs', runId);
}

function relative(file) {
  const value = path.relative(ROOT, file).replace(/\\/g, '/');
  if (!value || value === '..' || value.startsWith('../')) throw new Error(`matching candidate escapes repository: ${file}`);
  return value;
}

function ensureDirectory(directory) {
  fs.mkdirSync(directory, { recursive: true });
}

function sourceSnapshot(target, sourceText, candidateId, matchingRoot = MATCHING_ROOT) {
  if (typeof target.symbol !== 'string' || target.symbol === '.' || target.symbol === '..'
      || !/^[A-Za-z0-9_.$]+$/.test(target.symbol)
      || typeof candidateId !== 'string' || !/^[A-F0-9]{64}$/i.test(candidateId)) {
    throw new Error('candidate snapshot identity is unsafe');
  }
  const root = ensurePlainMatchingRoot(matchingRoot);
  const targets = ensurePlainChildDirectory(root, 'targets', 'matching targets directory');
  const symbol = ensurePlainChildDirectory(targets, target.symbol, 'matching target directory');
  const directory = ensurePlainChildDirectory(symbol, 'candidates', 'matching candidates directory');
  const file = path.join(directory, `${candidateId}.c`);
  if (fs.existsSync(file)) {
    assertPlainChildFile(file, directory, 'candidate snapshot');
    if (fs.readFileSync(file, 'utf8') !== sourceText) throw new Error(`candidate snapshot identity conflict: ${file}`);
  } else {
    try {
      fs.writeFileSync(file, sourceText, { encoding: 'utf8', flag: 'wx' });
    } catch (error) {
      if (error.code !== 'EEXIST') throw error;
      assertPlainChildFile(file, directory, 'candidate snapshot');
      if (fs.readFileSync(file, 'utf8') !== sourceText) throw new Error(`candidate snapshot identity conflict: ${file}`);
    }
    assertPlainChildFile(file, directory, 'candidate snapshot');
  }
  return file;
}

function candidateRecord(target, sourceText, options = {}) {
  const sourceSha256 = sha256Buffer(Buffer.from(sourceText, 'utf8'));
  const candidateIdentity = {
    schemaVersion: 2,
    targetId: target.targetId,
    sourceSha256,
    sourceText,
  };
  const candidateId = digest(candidateIdentity);
  const observationIdentity = {
    schemaVersion: 1,
    candidateId,
    origin: options.origin || 'manual-scratch',
    variant: options.variant || null,
    parentCandidateId: options.parentCandidateId || null,
    metadata: { ...(options.metadata || {}), ...(target.requestedSymbol ? { requestedSymbol: target.requestedSymbol } : {}) },
  };
  return {
    candidateId,
    observationId: digest(observationIdentity),
    targetId: target.targetId,
    sourceSha256,
    sourceText,
    origin: observationIdentity.origin,
    variant: observationIdentity.variant,
    parentCandidateId: observationIdentity.parentCandidateId,
    metadata: observationIdentity.metadata,
    createdAt: options.createdAt || new Date().toISOString(),
  };
}

function syncTargets(workbench, storeOptions = {}, options = {}) {
  const observedAt = new Date().toISOString();
  return requestStore({
    action: 'sync_targets',
    modelId: workbench.modelId,
    modelManifest: workbench.modelManifest,
    targetCount: workbench.targets.length + (workbench.logicalTargets || []).length,
    force: options.force === true,
    records: [...workbench.targets, ...(workbench.logicalTargets || [])].map((target) => targetRecord(target, observedAt)),
  }, storeOptions);
}

function prepareCompilerSession(options = {}) {
  const context = options.context || (options.privateWorkspace === true
    ? require('./private_preparation').preparePrivateContext(options) : prepareContext());
  require('./input_set').assertContext(context, options.inputs);
  const runtimeOptions = {
    powershellRuntimeRoot: context.localTools.powershellRuntimeRoot,
    splatPython: context.localTools.splatPython,
    splatSplit: context.localTools.splatSplit,
    asmDifferRoot: context.localTools.asmDifferRoot,
  };
  const runtime = diagnosticContext.isDiagnosticContext(context) ? diagnosticContext.runtime(context, options.inputs) : verifyRuntimeTools(diagnosticContext.producerModel(context).model, runtimeOptions);
  verifyCompiler(diagnosticContext.producerModel(context), context.localTools.compiler);
  const preprocessor = resolvePreprocessor(undefined, options.inputs);
  const tool = {
    schemaVersion: 1,
    ...(require('../execution_paths').bundle()?{bundleId:require('../execution_paths').bundle().id}:{}),
    compilerSha256: sha256File(context.localTools.compiler),
    compilerFlags: diagnosticContext.producerModel(context).config.compiler.compileFlags,
    assembler: diagnosticContext.producerModel(context).toolchain.identity,
    sourcePolicyPreprocessor: preprocessorIdentity(preprocessor),
    workbenchCompilerContract: 12,
    terminalTailImplementation: sha256File(require.resolve('./terminal_tail')),
    ...(options.inputs ? { inputSetId: options.inputs.id } : {}),
    scratchAssembly: SCRATCH_ASSEMBLY_POLICY,
  };
  return { context, runtime, preprocessor, tool, toolId: digest(tool) };
}

function scratchSectionEvidence(section) {
  return {
    name: section.name,
    index: section.index,
    type: section.type,
    flags: section.flags,
    alignment: section.alignment,
    bytes: section.size,
  };
}

function scratchSymbolEvidence(symbol, elf) {
  const specialSection = {
    0: 'SHN_UNDEF',
    0xFFF1: 'SHN_ABS',
    0xFFF2: 'SHN_COMMON',
  }[symbol.sectionIndex];
  return {
    name: symbol.name,
    value: symbol.value,
    bytes: symbol.size,
    binding: symbol.binding,
    symbolType: symbol.symbolType,
    visibility: symbol.visibility,
    sectionIndex: symbol.sectionIndex,
    section: specialSection || elf.sections[symbol.sectionIndex]?.name || '<invalid-section>',
  };
}

function validateScratchSymbolOwnership(elf, textSection, rodataSections, reginfoSections, primary, functions = [primary]) {
  const rodataIndexes = new Set(rodataSections.map((section) => section.index));
  const allowedSectionIndexes = new Set([
    textSection.index,
    ...rodataIndexes,
    ...reginfoSections.map((section) => section.index),
  ]);
  const owned = [];
  for (const symbol of elf.symbols) {
    if (functions.includes(symbol) || symbol.sectionIndex === 0) continue;
    const evidence = scratchSymbolEvidence(symbol, elf);
    if (symbol.symbolType === 4 && symbol.binding === 0 && symbol.sectionIndex === 0xFFF1) {
      continue;
    }
    const referencedSection = elf.sections[symbol.sectionIndex];
    if (symbol.symbolType === 3 && symbol.binding === 0
        && (allowedSectionIndexes.has(symbol.sectionIndex) || referencedSection?.size === 0
          || (referencedSection && (referencedSection.flags & 2) === 0))) {
      continue;
    }
    if (symbol.sectionIndex === textSection.index && symbol.binding === 0 && symbol.symbolType === 0
        && symbol.size === 0 && symbol.value >= 0 && symbol.value <= textSection.size) {
      owned.push(evidence);
      continue;
    }
    const markerSection = elf.sections[symbol.sectionIndex];
    if (symbol.name === 'gcc2_compiled.' && markerSection?.name === '.text'
        && markerSection.type === 1 && markerSection.flags === 6 && (markerSection.size === 0 || markerSection.index === textSection.index)
        && symbol.binding === 0 && symbol.symbolType === 1 && symbol.size === 0 && symbol.value === 0) {
      owned.push(evidence);
      continue;
    }
    const rodata = rodataSections.find((section) => section.index === symbol.sectionIndex);
    if (rodata && symbol.binding === 0 && (symbol.symbolType === 0 || symbol.symbolType === 1)
        && symbol.value >= 0 && symbol.size >= 0 && symbol.value + symbol.size <= rodata.size) {
      owned.push(evidence);
      continue;
    }
    throw new Error(`scratch object has unexpected symbol ownership: ${symbol.name || '<anonymous>'} (${evidence.section})`);
  }
  return owned;
}

function validateLogicalFunctionCensus(functions, expected, textSize, admittedBindings = null) {
  // Callers authenticate the complete registered producer before supplying bindings.
  // A binding field on ordinary/legacy expected metadata never grants LOCAL.
  if(admittedBindings !== null && (!Array.isArray(admittedBindings) || admittedBindings.length !== expected.length
      || admittedBindings.some((binding,i)=>i===0 ? binding!=='GLOBAL' : (binding!=='LOCAL' && !(binding==='GLOBAL' && expected[i]?.entryEvidence==='fixed-address-call'))))) throw new Error('scratch admitted binding census drift');
  const ordered = [...functions].sort((a, b) => a.value - b.value);
  if (ordered.length !== expected.length) throw new Error(`scratch object function census differs: expected ${expected.length}, found ${ordered.length}`);
  let end = 0;
  for (const [index, actual] of ordered.entries()) {
    if (actual.name !== expected[index].symbol || actual.value !== end
      || actual.binding !== (admittedBindings?.[index] === 'LOCAL' ? 0 : 1) || actual.visibility !== 0 || actual.symbolType !== 2 || !Number.isInteger(actual.size)
      || actual.size <= 0 || actual.size % 4 || actual.value + actual.size > textSize) {
      throw new Error('scratch object has missing, reordered, overlapping, or malformed logical functions');
    }
    end += actual.size;
  }
  return end;
}

// Both fresh and replay consumers obtain authority from the exact live context.
function admittedFunctionCensus(context, target, elf, section) {
  const expected = diagnosticContext.completeOwnerExpectation(context, target);
  if (!expected) return null;
  const functions = elf.symbols.filter(s => s.symbolType === 2);
  if (functions.some(s => s.sectionIndex !== section.index)
      || elf.symbols.some(s => expected.markers.includes(s.name) && s.sectionIndex !== 0)) {
    throw new Error('complete owner unexpected function or physical marker');
  }
  const end = validateLogicalFunctionCensus(functions, expected.functions, section.size, expected.functions.map(f => f.binding));
  const actual = [...functions].sort((a,b) => a.value-b.value).map(f => ({symbol:f.name,offset:f.value,bytes:f.size,binding:f.binding===1?'GLOBAL':'LOCAL'}));
  return {admissible:true,exact:canonicalJson(actual)===canonicalJson(expected.functions),expected:expected.functions,actual,end};
}

function compileScratchCandidate({ session, target, sourceFile, artifactDir, classification = null }) {
  assertScratchEnvironment();
  assertExecutablePrefixSelection(session?.context?.phase8, target);
  if (target?.placementKind === 'rom-only') throw new Error('scratch compilation requires qualified runtime placement');
  if (target?.logicalFunctions && !target.logicalCoverageComplete) throw new Error('complete candidate blocked by unresolved logical coverage');
  if (!session || !session.context || !session.runtime || !target
      || typeof target.symbol !== 'string' || typeof target.sectionName !== 'string'
      || typeof sourceFile !== 'string' || typeof artifactDir !== 'string') {
    throw new Error('scratch candidate compiler inputs are malformed');
  }
  diagnosticContext.completeOwnerExpectation(session.context,target);
  target = textContract.bindWorkbenchTarget(session, target);
  const candidateClassification = classification || classifySource(relative(sourceFile), {
    preprocessor: session.preprocessor,
  });
  if (!['PURE_C', 'HYBRID_C'].includes(candidateClassification.class)) {
    throw new Error(`scratch candidate source classification is ${candidateClassification.class}: ${candidateClassification.error || 'unsupported source'}`);
  }
  if (candidateClassification.source !== relative(sourceFile)
      || candidateClassification.sourceSha256 !== sha256File(sourceFile)) {
    throw new Error('scratch candidate authored-source identity drift');
  }
  verifyClassificationInputs(candidateClassification);
  ensureDirectory(artifactDir);
  const compilerInput = path.join(artifactDir, 'candidate.input.c');
  const compilerAssembly = path.join(artifactDir, 'candidate.compiler.s');
  const adjustedAssembly = path.join(artifactDir, 'candidate.s');
  const objectFile = path.join(artifactDir, 'candidate.o');
  const inputBytes = compilationInputBytes(candidateClassification);
  if (fs.existsSync(compilerInput)) {
    const status = fs.lstatSync(compilerInput);
    if (!status.isFile() || status.isSymbolicLink() || !fs.readFileSync(compilerInput).equals(inputBytes)) {
      throw new Error('scratch candidate compilation-input artifact collision');
    }
  } else {
    fs.writeFileSync(compilerInput, inputBytes, { flag: 'wx' });
  }
  if (fs.statSync(compilerInput).size !== candidateClassification.compilationInput.bytes
      || sha256File(compilerInput) !== candidateClassification.compilationInput.sha256) {
    throw new Error('scratch candidate compilation-input identity drift');
  }
  const compilerArgs = [
    ...diagnosticContext.producerModel(session.context).config.compiler.compileFlags,
    '-o',
    compilerAssembly,
    'candidate.input.c',
  ];
  const compilerResult = session.measure ? session.measure('nativeCompilerMs',()=>run(session.context.localTools.compiler,compilerArgs,{cwd:artifactDir})) : run(session.context.localTools.compiler, compilerArgs, { cwd: artifactDir });
  verifyClassificationInputs(candidateClassification);
  const compilerBytes = fs.readFileSync(compilerAssembly);
  const adjustedBytes = scratchAssemblerInput(compilerBytes, target);
  fs.writeFileSync(adjustedAssembly, adjustedBytes);
  const assembler = session.runtime.tools['mips-kmc-elf-as.exe'].path;
  const assemblerArgs = [
    ...diagnosticContext.producerModel(session.context).model.config.binutils.compilerAssemblerFlags,
    '-o',
    objectFile,
    adjustedAssembly,
  ];
  const assemblerResult = session.measure ? session.measure('nativeAssemblerMs',()=>run(assembler,assemblerArgs,{cwd:artifactDir})) : run(assembler, assemblerArgs, { cwd: artifactDir });
  const elf = parseElfFile(objectFile);
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(elf);

  const textSections = elf.sections.filter((section) => section.name === textContract.inputSection(target, target.sectionName));
  if (textSections.length !== 1) throw new Error('scratch object target section count is not one');
  const textSection = textSections[0];
  if (textSection.type !== 1 || (textSection.flags & 6) !== 6 || (textSection.flags & 1) !== 0) {
    throw new Error('scratch object target section is not executable nonwritable PROGBITS');
  }
  const executableSections = elf.sections.filter((section) => section.size > 0 && (section.flags & 4) !== 0);
  if (executableSections.length !== 1 || executableSections[0].index !== textSection.index) {
    throw new Error('scratch object must own exactly one nonempty executable section');
  }
  const sectionFunctions = elf.symbols.filter((symbol) => (
    symbol.sectionIndex === textSection.index && symbol.symbolType === 2
  ));
  const expectedFunctions = target.logicalFunctions || [{ symbol: target.symbol }];
  sectionFunctions.sort((a, b) => a.value - b.value);
  const completeCensus = admittedFunctionCensus(session.context,target,elf,textSection);
  const functionEnd = completeCensus?.end ?? validateLogicalFunctionCensus(sectionFunctions, expectedFunctions, textSection.size, target.selectionKind === 'registered-padding-producer' ? expectedFunctions.map(fn=>fn.binding) : null);
  const primary = sectionFunctions[0];
  if (primary.name !== target.symbol || primary.value !== 0 || primary.binding !== 1
      || primary.visibility !== 0 || !Number.isInteger(primary.size) || primary.size <= 0
      || primary.size % 4 !== 0 || primary.size > textSection.size) {
    throw new Error(`scratch object requested global function symbol is malformed: ${target.symbol}`);
  }

  const textSectionBytes = Buffer.from(elfSectionBytes(elf, textSection));
  const objectText = Buffer.from(target.logicalFunctions ? textSectionBytes : textSectionBytes.subarray(0, functionEnd));
  const tail = Buffer.from(textSectionBytes.subarray(functionEnd));
  if (tail.length % 4 !== 0 || tail.length > SCRATCH_TEXT_TAIL_ALIGNMENT_LIMIT || tail.some((byte) => byte !== 0)) {
    throw new Error(`scratch object owns executable bytes outside the primary function: ${target.symbol}`);
  }

  const compilerText = compilerBytes.toString('utf8');
  const firstRodataMatch = /^[ \t]*\.section[ \t]+\.rodata[ \t]*\r?$/m.exec(compilerText);
  const beforeFirstRodata = firstRodataMatch ? compilerText.slice(0, firstRodataMatch.index) : compilerText;
  const hasWritableDataDirectives = /^[ \t]*(?:\.(?:data|bss|sdata|sbss)\b|\.section[ \t]+\.(?:data|bss|sdata|sbss)\b)/m.test(compilerText);
  const allowLiPseudoRodataWriteFlag = !hasWritableDataDirectives && /^[ \t]+li\.[ds]\b/m.test(beforeFirstRodata);

  const writableSections = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0
    && !(allowLiPseudoRodataWriteFlag && section.name === '.rodata' && section.type === 1 && section.flags === 1)
  ));
  if (writableSections.length > 0) {
    throw new Error(`scratch object unexpectedly owns writable bytes: ${writableSections[0].name}`);
  }
  for (const name of ['.data', '.bss', '.sdata', '.sbss']) {
    const owned = elf.sections.filter((section) => section.name === name && section.size > 0);
    if (owned.length > 0) throw new Error(`scratch object unexpectedly owns ${name} bytes: ${target.symbol}`);
  }
  const rodataSections = elf.sections.filter((section) => section.name === '.rodata' && section.size > 0);
  if (completeCensus && rodataSections.length) throw new Error('complete owner auxiliary scratch sections unsupported');
  if (rodataSections.length > 1) throw new Error('scratch object has multiple .rodata sections');
  if (rodataSections.some((section) => section.type !== 1
      || (section.flags !== 2 && !(allowLiPseudoRodataWriteFlag && section.flags === 1)))) {
    throw new Error('scratch object .rodata is not read-only allocated PROGBITS');
  }
  const reginfoSections = elf.sections.filter((section) => section.name === '.reginfo' && section.size > 0);
  if (reginfoSections.length > 1
      || reginfoSections.some((section) => section.type !== 0x70000006 || section.flags !== 2)) {
    throw new Error('scratch object .reginfo shape is malformed');
  }
  const allowedAllocatedIndexes = new Set([
    textSection.index,
    ...rodataSections.map((section) => section.index),
    ...reginfoSections.map((section) => section.index),
  ]);
  const unexpectedAllocated = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !allowedAllocatedIndexes.has(section.index)
  ));
  if (unexpectedAllocated.length > 0) {
    throw new Error(`scratch object owns an unexpected allocated section: ${unexpectedAllocated[0].name}`);
  }
  const ownedDataAndLabels = validateScratchSymbolOwnership(
    elf,
    textSection,
    rodataSections,
    reginfoSections,
    primary,
    sectionFunctions,
  );

  const relocationTarget = {
    symbol: target.symbol,
    bytes: functionEnd,
    sectionName: textContract.inputSection(target, target.sectionName),
    compilerTextFunctions: sectionFunctions.map(fn => ({ symbol: fn.name, offsetNumber: fn.value })),
    auxiliarySections: rodataSections.length === 1
      ? [{ compilerSection: '.rodata', outputSection: '.rodata' }]
      : [],
  };
  const relocations = relocationRecords(elf, relocationTarget);
  for (const relocation of relocations) {
    const offset = typeof relocation.offset === 'string'
      ? Number.parseInt(relocation.offset, 16)
      : relocation.offset;
    if (!Number.isInteger(offset) || offset < 0 || offset % 4 !== 0 || offset + 4 > functionEnd) {
      throw new Error(`scratch object relocation escapes the primary function: ${target.symbol}`);
    }
  }
  const rodata = rodataSections.length === 1 ? rodataSections[0] : null;
  const rodataRelocationSection = rodata
    ? elf.sections.find((section) => section.name === '.rel.rodata')
    : null;
  const nativeContract = target.nativeTextTail ? textContract.resolveTextContract(target) : null;
  if (nativeContract) {
    const owners = textContract.ownerEvidence(elf, nativeContract);
    textContract.tailEvidence(nativeContract, owners, relocations);
    if (!textContract.same(textContract.functionCensus(elf, [textSection]), nativeContract.compilerTextFunctions)
        || elf.symbols.filter((symbol) => symbol.symbolType === 2).length !== 1 || rodataSections.length) {
      throw new Error('native scratch function or allocated ownership drift');
    }
  }
  const scratchContract = {
    schemaVersion: 3,
    textContract: nativeContract,
    fullOwner: { bytes: textSectionBytes.length, sha256: sha256Buffer(textSectionBytes), tailBytes: tail.length },
    kind: target.logicalFunctions ? 'logical-functions-scratch-object' : 'single-function-scratch-object',
    logicalFunctions: sectionFunctions.map(fn => ({ symbol: fn.name, offset: fn.value, bytes: fn.size, ...(completeCensus || target.selectionKind === 'registered-padding-producer' ? { binding: fn.binding === 1 ? 'GLOBAL' : 'LOCAL' } : {}) })),
    ...(completeCensus ? {completeOwnerCensus:completeCensus} : {}),
    logicalCoverageComplete: target.logicalCoverageComplete ?? null,
    primarySymbol: {
      name: primary.name,
      value: primary.value,
      bytes: primary.size,
      binding: 'GLOBAL',
      visibility: 'DEFAULT',
      symbolType: 'STT_FUNC',
    },
    textSection: {
      ...scratchSectionEvidence(textSection),
      functionBytes: functionEnd,
      functionSha256: sha256Buffer(textSectionBytes.subarray(0, functionEnd)),
      comparedBytes: objectText.length,
      comparedSha256: sha256Buffer(objectText),
      trailingAlignmentBytes: tail.length,
      trailingAlignmentSha256: sha256Buffer(tail),
      trailingAlignmentLimit: SCRATCH_TEXT_TAIL_ALIGNMENT_LIMIT,
    },
    readOnlyData: rodata ? {
      ...scratchSectionEvidence(rodata),
      sha256: sha256Buffer(Buffer.from(elfSectionBytes(elf, rodata))),
      relocationEntries: rodataRelocationSection ? rodataRelocationSection.size / 8 : 0,
    } : null,
    allocatedSections: elf.sections
      .filter((section) => section.size > 0 && (section.flags & 2) !== 0)
      .map(scratchSectionEvidence),
    ownedDataAndLabels: {
      count: ownedDataAndLabels.length,
      samples: ownedDataAndLabels.slice(0, 16),
      omitted: Math.max(0, ownedDataAndLabels.length - 16),
    },
    textRelocations: relocations,
    commands: {
      compiler: { executable: session.context.localTools.compiler, args: compilerArgs, cwd: artifactDir },
      assembler: { executable: assembler, args: assemblerArgs, cwd: artifactDir },
    },
    assemblyProvenance: {
      schemaVersion: 1, mode: nativeContract ? 'untouched-native-text' : 'section-assigned',
      instructionPolicy: SCRATCH_ASSEMBLY_POLICY,
      compilerAssembly: { path: relative(compilerAssembly), bytes: compilerBytes.length, sha256: sha256Buffer(compilerBytes) },
      assemblerInput: { path: relative(adjustedAssembly), bytes: adjustedBytes.length, sha256: sha256Buffer(adjustedBytes) },
    },
    artifacts: {
      rawObject: { path: relative(objectFile), bytes: fs.statSync(objectFile).size, sha256: sha256File(objectFile) },
      compilationInput: {
        path: relative(compilerInput),
        bytes: inputBytes.length,
        sha256: sha256Buffer(inputBytes),
      },
      compilerAssembly: relative(compilerAssembly),
      adjustedAssembly: relative(adjustedAssembly),
      object: relative(objectFile),
      objectSha256: sha256File(objectFile),
    },
  };
  return {
    objectText,
    relocations,
    scratchContract,
    stdout: [compilerResult.stdout, assemblerResult.stdout].filter(Boolean).join('\n'),
    stderr: [compilerResult.stderr, assemblerResult.stderr].filter(Boolean).join('\n'),
  };
}

function recordCandidate(workbench, target, sourceText, options = {}) {
  assertScratchCapability(workbench, target);
  const storeOptions = options.storeOptions || {};
  if (options.syncTargets !== false) syncTargets(workbench, storeOptions);
  const candidate = candidateRecord(target, sourceText, options);
  if (!options.deferCompletion) (options.storeRequest || requestStore)({ action: 'put_candidate', record: candidate }, storeOptions);
  const sourceFile = sourceSnapshot(target, sourceText, candidate.candidateId, options.matchingRoot || MATCHING_ROOT);
  return { candidate, sourceFile };
}

function acceptedExpectedRelocationEvidence(session, target) {
  const acceptedTargets = diagnosticContext.producerModel(session?.context)?.targets;
  if (!Array.isArray(acceptedTargets)) {
    return { available: false, records: null, reason: 'accepted phase8 target census is unavailable' };
  }
  const symbolMatches = acceptedTargets.filter((candidate) => (
    (typeof candidate.symbol === 'string'
      && candidate.symbol.toLowerCase() === target.symbol.toLowerCase())
    || (typeof candidate.ownerSymbol === 'string'
      && candidate.ownerSymbol.toLowerCase() === target.symbol.toLowerCase())
  ));
  const identityMatches = symbolMatches.filter((candidate) => (
    candidate.bytes === target.bytes
      && candidate.romStartNumber === target.romStart
      && candidate.vramStartNumber === target.vramStart
  ));
  if (identityMatches.length !== 1) {
    const reason = symbolMatches.length === 0
      ? 'target is not an accepted phase8 C target'
      : `accepted phase8 target identity is ${identityMatches.length === 0 ? 'incompatible' : 'ambiguous'}`;
    return { available: false, records: null, reason };
  }
  if (!Array.isArray(identityMatches[0].expectedRelocations)) {
    return { available: false, records: null, reason: 'accepted phase8 relocation contract is malformed' };
  }
  return {
    available: true,
    records: identityMatches[0].expectedRelocations,
    reason: null,
  };
}

function makeComparisonRecord(runId, comparison) {
  return {
    comparisonId: digest({ runId, comparison }),
    runId,
    primaryClass: comparison.primaryClass,
    exactBytes: comparison.exactBytes,
    relocationMaskedExact: comparison.relocationMaskedExact,
    score: comparison.score,
    details: comparison,
    createdAt: new Date().toISOString(),
  };
}

function compileAttemptIdentity(cacheKey, attemptStartedAt, nonce = crypto.randomBytes(32).toString('hex')) {
  return digest({ cacheKey, kind: 'compile-run', attemptStartedAt, nonce });
}

function plainDirectory(directory, label) {
  const stat = fs.lstatSync(directory);
  if (!stat.isDirectory() || stat.isSymbolicLink()) {
    throw new Error(`${label} is not a plain directory`);
  }
}

function realRepositoryContained(candidate, label, allowRoot = false) {
  const realRepository = fs.realpathSync(ROOT);
  const realCandidate = fs.realpathSync(candidate);
  const relation = path.relative(realRepository, realCandidate);
  if ((!allowRoot && !relation) || relation === '..' || relation.startsWith(`..${path.sep}`)
      || path.isAbsolute(relation)) {
    throw new Error(`${label} escapes the real repository root`);
  }
  return realCandidate;
}

function ensurePlainMatchingRoot(matchingRoot, create = true) {
  const root = path.resolve(matchingRoot);
  if (!fs.existsSync(root)) {
    if (!create) throw new Error('matching artifact root is missing');
    const parent = path.dirname(root);
    plainDirectory(parent, 'matching artifact parent');
    realRepositoryContained(parent, 'matching artifact parent', true);
    fs.mkdirSync(root);
  }
  plainDirectory(root, 'matching artifact root');
  realRepositoryContained(root, 'matching artifact root');
  return root;
}

function ensurePlainChildDirectory(parent, name, label) {
  plainDirectory(parent, `${label} parent`);
  const directory = path.join(parent, name);
  if (!fs.existsSync(directory)) {
    try {
      fs.mkdirSync(directory);
    } catch (error) {
      if (error.code !== 'EEXIST') throw error;
    }
  }
  plainDirectory(directory, label);
  if (path.dirname(fs.realpathSync(directory)) !== fs.realpathSync(parent)) {
    throw new Error(`${label} escapes its real parent`);
  }
  return directory;
}

function assertPlainChildFile(file, parent, label) {
  const stat = fs.lstatSync(file);
  if (!stat.isFile() || stat.isSymbolicLink() || stat.nlink !== 1
      || path.dirname(fs.realpathSync(file)) !== fs.realpathSync(parent)) {
    throw new Error(`${label} is not a plain contained file`);
  }
}

function resolveRunArtifactDirectory(run, matchingRoot = MATCHING_ROOT) {
  const relativeDirectory = run.artifact_dir || run.artifactDir;
  if (typeof relativeDirectory !== 'string' || !relativeDirectory || path.isAbsolute(relativeDirectory)) {
    throw new Error('cached compilation artifact directory is malformed');
  }
  if (typeof run.run_id !== 'string' || !/^[A-F0-9]{64}$/i.test(run.run_id)) {
    throw new Error('cached compilation run identity is malformed');
  }
  const directory = path.resolve(ROOT, ...relativeDirectory.replace(/\\/g, '/').split('/'));
  const root = ensurePlainMatchingRoot(matchingRoot, false);
  const expected = path.resolve(compileArtifactDirectory(run.run_id, root));
  if (directory !== expected) {
    throw new Error('cached compilation artifact directory is not the authenticated run directory');
  }
  plainDirectory(path.join(root, 'runs'), 'matching runs directory');
  plainDirectory(directory, 'cached compilation artifact directory');
  const realRoot = fs.realpathSync(root);
  const realDirectory = fs.realpathSync(directory);
  if (path.relative(realRoot, realDirectory) !== path.join('runs', run.run_id)) {
    throw new Error('cached compilation artifact directory escapes its real matching root');
  }
  return directory;
}

function authenticateFreshRunArtifactDirectory(runId, matchingRoot = MATCHING_ROOT) {
  if (typeof runId !== 'string' || !/^[A-F0-9]{64}$/i.test(runId)) {
    throw new Error('fresh compilation run identity is malformed');
  }
  const root = ensurePlainMatchingRoot(matchingRoot);
  const runs = ensurePlainChildDirectory(root, 'runs', 'matching runs directory');
  const directory = path.join(runs, runId);
  try {
    fs.mkdirSync(directory);
  } catch (error) {
    if (error.code === 'EEXIST') {
      throw new Error(`fresh compilation artifact directory already exists: ${runId}`);
    }
    throw error;
  }
  plainDirectory(directory, 'fresh compilation artifact directory');
  if (path.dirname(fs.realpathSync(directory)) !== fs.realpathSync(runs)) {
    throw new Error('fresh compilation artifact directory escapes its real runs directory');
  }
  return resolveRunArtifactDirectory({
    run_id: runId,
    artifact_dir: relative(directory),
  }, root);
}

function assertPlainRunOutput(file, directory) {
  if (!fs.existsSync(file)) return;
  const stat = fs.lstatSync(file);
  if (!stat.isFile() || stat.isSymbolicLink() || stat.nlink !== 1
      || path.dirname(fs.realpathSync(file)) !== fs.realpathSync(directory)) {
    throw new Error('cached diagnostic report is not a plain run artifact');
  }
}

function writeUniqueRunJson(file, value, directory) {
  const encoded = `${JSON.stringify(value, null, 2)}\n`;
  try {
    fs.writeFileSync(file, encoded, { encoding: 'utf8', flag: 'wx' });
  } catch (error) {
    if (error.code !== 'EEXIST') throw error;
    assertPlainRunOutput(file, directory);
    if (fs.readFileSync(file, 'utf8') !== encoded) {
      throw new Error(`conflicting diagnostic report identity: ${file}`);
    }
  }
  assertPlainRunOutput(file, directory);
}

function candidateArtifactFromScratch(result) {
  const record = result?.scratchContract?.artifacts;
  if (!record || typeof record.object !== 'string' || typeof record.objectSha256 !== 'string') {
    throw new Error('fresh scratch compilation omitted object provenance');
  }
  return { objectFile: path.resolve(ROOT, ...record.object.split('/')), objectSha256: record.objectSha256 };
}

function verifyNativeScratchProvenance(scratch, target, directory) {
  const contract = textContract.resolveTextContract(target);
  if (!target.nativeTextTail || scratch?.schemaVersion !== 3 || !textContract.same(scratch.textContract, contract)
      || scratch.assemblyProvenance?.schemaVersion !== 1 || scratch.assemblyProvenance?.mode !== 'untouched-native-text') {
    throw new Error('cached native scratch contract is stale or malformed');
  }
  for (const [role, name] of [['compilerAssembly', 'candidate.compiler.s'], ['assemblerInput', 'candidate.s']]) {
    const identity = textContract.artifact(directory, name);
    const expected = { ...identity, path: relative(path.join(directory, name)) };
    if (!textContract.same(scratch.assemblyProvenance[role], expected)) throw new Error('cached native assembly identity drift');
  }
  if (!fs.readFileSync(path.join(directory, 'candidate.compiler.s')).equals(fs.readFileSync(path.join(directory, 'candidate.s')))) {
    throw new Error('cached native compiler output was rewritten');
  }
  const identity = textContract.artifact(directory, 'candidate.o');
  if (!textContract.same(scratch.artifacts.rawObject, { ...identity, path: relative(path.join(directory, 'candidate.o')) })) {
    throw new Error('cached native raw object identity drift');
  }
  const elf = parseElfFile(path.join(directory, 'candidate.o'));
  const owners = textContract.ownerEvidence(elf, contract);
  textContract.nativeObjectAllocationEvidence(elf);
  if (!textContract.same(scratch.fullOwner, { bytes: owners[0].bytes.length, sha256: owners[0].record.sha256, tailBytes: contract.tail.bytes })) {
    throw new Error('cached native full-owner evidence drift');
  }
  const relocations = relocationRecords(elf, textContract.inputTarget(target));
  textContract.tailEvidence(contract, owners, relocations);
  if (!textContract.same(textContract.functionCensus(elf, owners.map(owner => owner.section)), contract.compilerTextFunctions)
      || elf.symbols.filter(symbol => symbol.symbolType === 2).length !== 1
      || !textContract.same(relocations, scratch.textRelocations)) throw new Error('cached native object census drift');
}
function cachedCandidateArtifact(run, candidate, target, matchingRoot = MATCHING_ROOT, authority = null, context = null) {
  diagnosticContext.completeOwnerExpectation(context,target);
  assertExecutablePrefixSelection(authority, target);
  assertScratchEnvironment();
  const directory = resolveRunArtifactDirectory(run, matchingRoot);
  const reportFile = path.join(directory, 'workbench-report.json');
  if (!fs.existsSync(reportFile)) throw new Error('cached compilation report is missing');
  const reportStat = fs.lstatSync(reportFile);
  if (!reportStat.isFile() || reportStat.isSymbolicLink()
      || path.dirname(fs.realpathSync(reportFile)) !== fs.realpathSync(directory)) {
    throw new Error('cached compilation report is not a plain run artifact');
  }
  const report = JSON.parse(fs.readFileSync(reportFile, 'utf8'));
  assertExecutablePrefixReportScope(target, report.target);
  if (report.schemaVersion !== 3 || report.target?.targetId !== target.targetId
      || report.candidate?.candidateId !== candidate.candidateId
      || report.compile?.runId !== run.run_id || report.compile?.cacheKey !== run.cache_key
      || report.compile?.candidateId !== candidate.candidateId
      || report.compile?.status !== 'compiled'
      || report.compile?.objectText !== run.object_text
      || canonicalJson(report.compile?.relocations) !== canonicalJson(run.relocations)
      || canonicalJson(report.compile?.tool) !== canonicalJson(run.tool)
      || canonicalJson(report.sourcePolicy) !== canonicalJson(run.tool?.candidateSourcePolicy)) {
    throw new Error('cached compilation report provenance is stale or malformed');
  }
  const record = report.scratchContract?.artifacts;
  if (!record || typeof record.object !== 'string' || typeof record.objectSha256 !== 'string') {
    throw new Error('cached compilation report omitted object provenance');
  }
  const objectFile = path.resolve(ROOT, ...record.object.split('/'));
  if (objectFile !== path.join(directory, 'candidate.o')) {
    throw new Error('cached object artifact is not the authenticated candidate object');
  }
  if (!fs.existsSync(objectFile)) throw new Error('cached object artifact is missing');
  const objectStat = fs.lstatSync(objectFile);
  if (!objectStat.isFile() || objectStat.isSymbolicLink()
      || path.dirname(fs.realpathSync(objectFile)) !== fs.realpathSync(directory)) {
    throw new Error('cached object artifact escapes its real run directory');
  }
  if (sha256File(objectFile) !== record.objectSha256) {
    throw new Error('cached object artifact identity drift');
  }
  if (target.logicalFunctions) {
    if (!target.logicalCoverageComplete) throw new Error('cached candidate has incomplete logical coverage');
    const elf = parseElfFile(objectFile);
    const sections = elf.sections.filter(section => section.name === textContract.inputSection(target, target.sectionName));
    if (sections.length !== 1) throw new Error('cached logical text section census drift');
    const section = sections[0];
    const functions = elf.symbols.filter(symbol => symbol.sectionIndex === section.index && symbol.symbolType === 2);
    const completeCensus = admittedFunctionCensus(context,target,elf,section);
    const end = completeCensus?.end ?? validateLogicalFunctionCensus(functions, target.logicalFunctions, section.size, target.selectionKind === 'registered-padding-producer' ? target.logicalFunctions.map(fn=>fn.binding) : null);
    if (completeCensus && (canonicalJson(completeCensus)!==canonicalJson(report.scratchContract.completeOwnerCensus)
        || canonicalJson(completeCensus.actual)!==canonicalJson(report.scratchContract.logicalFunctions))) throw new Error('cached complete owner census drift');
    if (target.selectionKind === 'registered-padding-producer') {
      const actualFunctions = [...functions].sort((a,b)=>a.value-b.value).map(fn=>({symbol:fn.name,offset:fn.value,bytes:fn.size,binding:fn.binding===1?'GLOBAL':'LOCAL'}));
      if(canonicalJson(report.scratchContract.logicalFunctions)!==canonicalJson(actualFunctions))throw new Error('cached admitted compiler binding evidence drift');
    }
    const bytes = Buffer.from(elfSectionBytes(elf, section));
    const tail = bytes.subarray(end);
    if (tail.length > SCRATCH_TEXT_TAIL_ALIGNMENT_LIMIT || tail.length % 4 || tail.some(byte => byte !== 0)
      || bytes.toString('base64') !== run.object_text) throw new Error('cached logical text coverage drift');
  }
  const input = record.compilationInput;
  const inputFile = input && typeof input.path === 'string'
    ? path.resolve(ROOT, ...input.path.split('/'))
    : null;
  if (!input || !inputFile || inputFile !== path.join(directory, 'candidate.input.c')
      || !Number.isInteger(input.bytes) || input.bytes <= 0
      || typeof input.sha256 !== 'string' || !/^[A-F0-9]{64}$/.test(input.sha256)
      || input.bytes !== report.sourcePolicy?.compilationInput?.bytes
      || input.sha256 !== report.sourcePolicy?.compilationInput?.sha256
      || !fs.existsSync(inputFile)) {
    throw new Error('cached compilation input provenance is malformed');
  }
  const inputStat = fs.lstatSync(inputFile);
  if (!inputStat.isFile() || inputStat.isSymbolicLink()
      || path.dirname(fs.realpathSync(inputFile)) !== fs.realpathSync(directory)
      || inputStat.size !== input.bytes || sha256File(inputFile) !== input.sha256) {
    throw new Error('cached compilation input identity drift');
  }
  if (target.nativeTextTail) verifyNativeScratchProvenance(report.scratchContract, target, directory);
  verifyScratchAssemblyProvenance(report.scratchContract, target, directory);
  return { objectFile, objectSha256: record.objectSha256 };
}

function verifyScratchAssemblyProvenance(scratch, target, directory) {
  const provenance = scratch?.assemblyProvenance;
  if (scratch?.schemaVersion !== 3 || provenance?.schemaVersion !== 1
      || provenance.mode !== (target.nativeTextTail ? 'untouched-native-text' : 'section-assigned')
      || !textContract.same(provenance.instructionPolicy, SCRATCH_ASSEMBLY_POLICY)) {
    throw new Error('cached scratch assembly policy is stale or malformed');
  }
  for (const [role, name] of [['compilerAssembly', 'candidate.compiler.s'], ['assemblerInput', 'candidate.s']]) {
    const identity = textContract.artifact(directory, name);
    if (!textContract.same(provenance[role], { ...identity, path: relative(path.join(directory, name)) })) {
      throw new Error('cached scratch assembly identity drift');
    }
  }
  const expected = scratchAssemblerInput(fs.readFileSync(path.join(directory, 'candidate.compiler.s')), target);
  if (!expected.equals(fs.readFileSync(path.join(directory, 'candidate.s')))) {
    throw new Error('cached scratch compiler instructions were rewritten');
  }
}

function diagnosticPreparedForCandidate(prepared, artifact) {
  if (!prepared.available) return prepared;
  return {
    ...prepared,
    inputId: digest({
      schemaVersion: 1,
      targetDiagnosticInputId: prepared.inputId,
      candidateObjectSha256: artifact.objectSha256,
    }),
  };
}

function compilePublicationRequiresReauthentication(stored) {
  return stored?.cached === true && stored.run?.status === 'compiled';
}

function candidateCompileCacheKey(session, target, candidate, sourcePolicy, expectedRelocationEvidence) {
  if (!session || typeof session.toolId !== 'string' || !target || typeof target.targetId !== 'string'
      || !candidate || typeof candidate.candidateId !== 'string'
      || !sourcePolicy || typeof sourcePolicy.digest !== 'string') {
    throw new Error('candidate compile cache-key inputs are malformed');
  }
  return digest({
    schemaVersion: 4,
    textContract: (() => { const bound = textContract.bindWorkbenchTarget(session, target); return bound.nativeTextTail ? textContract.resolveTextContract(bound) : null; })(),
    candidateId: candidate.candidateId,
    targetId: target.targetId,
    toolId: session.toolId,
    sourcePolicy,
    expectedRelocationEvidence,
  });
}

function compileCandidate(workbench, target, sourceText, options = {}) {
  assertScratchEnvironment();
  assertScratchCapability(workbench, target, diagnosticContext.producerModel(options.session?.context)?.targets);
  const storeOptions = options.storeOptions || {};
  const storeRequest = options.storeRequest || requestStore;
  if (options.session) require('./input_set').assertContext(options.session.context, options.inputs);
  const { candidate, sourceFile } = recordCandidate(workbench, target, sourceText, options);
  const session = options.session || prepareCompilerSession({ ...options, privateTarget: target });
  target = textContract.bindWorkbenchTarget(session, target);
  const targetForCompile = {
    symbol: target.symbol,
    source: relative(sourceFile),
    sourceSha256: candidate.sourceSha256,
    bytes: target.bytes,
    sectionName: target.sectionName,
  };
  const classification = classifySource(targetForCompile.source, { preprocessor: session.preprocessor });
  let authenticatePrivateSource = () => {};
  let authoredForClosing;
  if (options.privateWorkspace === true) {
    const privateInputs = require('./private_inputs');
    const authoredFile = privateInputs.regular(options.sourcePath);
    const authored = classifySource(authoredFile, {preprocessor: session.preprocessor});
    authoredForClosing=authored;
    privateInputs.assertPrivateClassification(authored);
    privateInputs.assertPrivateClassification(classification);
    privateInputs.equalExpandedInputs(authored, classification, {compilationInputBytes});
    authenticatePrivateSource = () => {
      options.assertPrivateInputs?.();
      verifyClassificationInputs(authored);
      verifyClassificationInputs(classification);
      if (!fs.readFileSync(authoredFile).equals(Buffer.from(sourceText, 'utf8'))) {
        throw new Error('private authored source changed during the check');
      }
    };
    authenticatePrivateSource();
  }
  classification.symbol = target.symbol;
  classification.bytes = target.bytes;
  if (!(options.deferCompletion ? ['PURE_C'] : ['PURE_C', 'HYBRID_C']).includes(classification.class)) {
    throw new Error(`matching candidate source classification is ${classification.class}: ${classification.error || 'unsupported source'}`);
  }
  if (classification.source !== targetForCompile.source
      || classification.sourceSha256 !== candidate.sourceSha256) {
    throw new Error('matching candidate authored-source identity drift');
  }
  verifyClassificationInputs(classification);
  const terminalTail = artifactDir => {
    if(diagnosticContext.isDiagnosticContext(session.context)) {
      options.inputs.sharedImplementation(require.resolve('./terminal_tail'));
      require('./terminal_tail');diagnosticContext.authenticateCode(options.inputs);
    }
    const diagnose=()=>require('./terminal_tail').diagnose({ session, target, classification, artifactDir });
    const value = session.measure ? session.measure('terminalTailMs',diagnose) : diagnose();
    authenticatePrivateSource();
    verifyClassificationInputs(classification);
    return value;
  };
  const sourcePolicy = JSON.parse(JSON.stringify(classification));
  const compileTool = { ...session.tool, candidateSourcePolicy: sourcePolicy };
  const expectedRelocationEvidence = acceptedExpectedRelocationEvidence(session, target);
  const preparedDiagnostic = prepareTargetDiagnostic(
    session,
    target,
    expectedRelocationEvidence,
    options.diagnosticOptions || {},
  );
  const reusableCacheKey = candidateCompileCacheKey(
    session,
    target,
    candidate,
    sourcePolicy,
    expectedRelocationEvidence,
  );
  const cacheKey = options.deferCompletion ? digest({ reusableCacheKey, fresh: require('crypto').randomUUID() }) : reusableCacheKey;
  const cached = options.deferCompletion ? null : storeRequest({ action: 'query', name: 'compile_by_cache', args: { cacheKey } }, storeOptions);
  if (cached && (cached.candidate_id !== candidate.candidateId || canonicalJson(cached.tool) !== canonicalJson(compileTool))) {
    throw new Error(`compile cache digest collision for ${candidate.candidateId}`);
  }
  if (cached && cached.status === 'compiled') {
    const storedComparison = storeRequest({ action: 'query', name: 'comparison_for_run', args: { runId: cached.run_id } }, storeOptions);
    if (!storedComparison) throw new Error(`compiled cache entry is incomplete: ${cached.run_id}`);
    const cachedArtifactDirectory = resolveRunArtifactDirectory(
      cached,
      options.matchingRoot || MATCHING_ROOT,
    );
    if (typeof cached.object_text !== 'string' || !Array.isArray(cached.relocations)) {
      throw new Error(`compiled cache entry lacks reusable object evidence: ${cached.run_id}`);
    }
    const candidateArtifact = cachedCandidateArtifact(
      cached,
      candidate,
      target,
      options.matchingRoot || MATCHING_ROOT,
      workbench,
      session.context,
    );
    const candidatePrepared = diagnosticPreparedForCandidate(
      preparedDiagnostic,
      candidateArtifact,
    );
    if (comparisonIsCurrent(storedComparison, candidatePrepared)) {
      authenticatePrivateSource();
      return { candidate, compile: cached, comparison: storedComparison, cached: true, comparisonRefreshed: false, terminalTail: terminalTail(cachedArtifactDirectory) };
    }
    const comparison = compareCandidateDiagnostic({
      session,
      target,
      objectText: Buffer.from(cached.object_text, 'base64'),
      actualRelocations: cached.relocations,
      expectedRelocationEvidence,
      candidateArtifact,
      artifactDir: cachedArtifactDirectory,
      prepared: candidatePrepared,
    });
    const refreshedRecord = makeComparisonRecord(cached.run_id, comparison);
    const diagnosticReports = ensurePlainChildDirectory(
      cachedArtifactDirectory,
      'diagnostic-reports',
      'cached diagnostic reports directory',
    );
    const diagnosticReportFile = path.join(diagnosticReports, `${refreshedRecord.comparisonId}.json`);
    writeUniqueRunJson(diagnosticReportFile, {
      schemaVersion: 1,
      target: { symbol: target.symbol, targetId: target.targetId, expectedBytesSha256: target.expectedBytesSha256,
        comparisonScope: executablePrefixComparisonScope(target), originalOwnerComparison: originalOwnerComparison(target) },
      candidate: { candidateId: candidate.candidateId, sourceSha256: candidate.sourceSha256 },
      compile: { runId: cached.run_id, cacheKey: cached.cache_key, reused: true },
      comparison,
    }, diagnosticReports);
    authenticatePrivateSource();
    const refreshed = storeRequest({ action: 'replace_comparison', record: refreshedRecord }, storeOptions);
    return { candidate, compile: cached, comparison: refreshed, cached: true, comparisonRefreshed: true, terminalTail: terminalTail(cachedArtifactDirectory) };
  }
  // Successful work is reused by cache key. Failed attempts are retried and
  // retain distinct run identities so a repaired host/tool path is not pinned
  // to an old environmental failure.
  const attemptStartedAt = new Date().toISOString();
  const runId = compileAttemptIdentity(cacheKey, attemptStartedAt);
  const artifactDir = authenticateFreshRunArtifactDirectory(
    runId,
    options.matchingRoot || MATCHING_ROOT,
  );
  const started = Date.now();
  let compileRecord;
  let pendingReport;
  const publishReport = (file, value) => { if(options.deferCompletion) pendingReport={file,value}; else writeJson(file,value); };
  let comparisonRecord = null;
  try {
    const result = compileScratchCandidate({ session, target, sourceFile, artifactDir, classification });
    const objectText = result.objectText;
    compileRecord = {
      runId,
      candidateId: candidate.candidateId,
      cacheKey,
      status: 'compiled',
      sourceClass: classification.class,
      objectText: objectText.toString('base64'),
      relocations: result.relocations,
      artifactDir: relative(artifactDir),
      stdout: result.stdout,
      stderr: result.stderr,
      durationMs: Date.now() - started,
      tool: compileTool,
      createdAt: attemptStartedAt,
    };
    const candidateArtifact = candidateArtifactFromScratch(result);
    const comparison = compareCandidateDiagnostic({
      session,
      target,
      objectText,
      actualRelocations: result.relocations,
      expectedRelocationEvidence,
      candidateArtifact,
      artifactDir,
      prepared: diagnosticPreparedForCandidate(preparedDiagnostic, candidateArtifact),
    });
    authenticatePrivateSource();
    comparison.terminalTail = terminalTail(artifactDir);
    comparisonRecord = makeComparisonRecord(runId, comparison);
    publishReport(path.join(artifactDir, 'workbench-report.json'), {
      schemaVersion: 3,
      target: { symbol: target.symbol, targetId: target.targetId, expectedBytesSha256: target.expectedBytesSha256,
        comparisonScope: executablePrefixComparisonScope(target), originalOwnerComparison: originalOwnerComparison(target) },
      candidate: { ...candidate, sourceText: undefined },
      sourcePolicy,
      compile: compileRecord,
      scratchContract: result.scratchContract,
      comparison,
      caveat: 'Workbench comparison evidence is diagnostic only; canonical ownership, target bytes, and full-ROM verification remain required.',
    });
  } catch (error) {
    require('./input_set').rethrow(error);
    compileRecord = {
      runId,
      candidateId: candidate.candidateId,
      cacheKey,
      status: 'failed',
      sourceClass: classification.class,
      objectText: null,
      relocations: null,
      artifactDir: relative(artifactDir),
      stdout: '',
      stderr: error.message,
      durationMs: Date.now() - started,
      tool: compileTool,
      createdAt: attemptStartedAt,
    };
    publishReport(path.join(artifactDir, 'workbench-report.json'), {
      schemaVersion: 3,
      target: { symbol: target.symbol, targetId: target.targetId },
      candidate: { ...candidate, sourceText: undefined },
      sourcePolicy,
      compile: compileRecord,
    });
  }
  // Input drift is an invalid check, not a failed candidate. In particular the
  // fresh-path catch must not publish a drift failure to the experiment history.
  authenticatePrivateSource();
  if(options.deferCompletion) {
    pendingReport.value.sourcePolicy ||= sourcePolicy;
    options.closingChecks.push(() => {
      authenticatePrivateSource();
      const freshAuthored=classifySource(options.sourcePath,{preprocessor:session.preprocessor});
      const freshSnapshot=classifySource(sourceFile,{preprocessor:session.preprocessor});
      require('./private_inputs').equalExpandedInputs(freshAuthored,authoredForClosing,{compilationInputBytes});
      require('./private_inputs').equalExpandedInputs(freshSnapshot,classification,{compilationInputBytes});
    });
    return {candidate,compile:compileRecord,comparison:comparisonRecord,cached:false,comparisonRefreshed:false,
      completion:{action:'put_compile_result',completionCandidate:candidate,compile:compileRecord,comparison:comparisonRecord,completionReports:[pendingReport]}};
  }
  const stored = storeRequest({
    action: 'put_compile_result',
    compile: compileRecord,
    comparison: comparisonRecord,
  }, storeOptions);
  if (compilePublicationRequiresReauthentication(stored)) {
    // Another process won the stable compile-key race. Its object is reusable,
    // but its comparison may have been produced under a different algorithm or
    // CURRENT provenance, so re-enter the authenticated cache path before any
    // caller observes its score.
    return compileCandidate(workbench, target, sourceText, {
      ...options,
      session,
      syncTargets: false,
    });
  }
  return {
    candidate,
    compile: stored.run,
    comparison: stored.comparison,
    cached: stored.cached,
    comparisonRefreshed: false,
  };
}

module.exports = {
  admittedFunctionCensus,
  validateLogicalFunctionCensus,
  MATCHING_ROOT,
  candidateCompileCacheKey,
  candidateRecord,
  compileArtifactDirectory,
  compileCandidate,
  compileScratchCandidate,
  cachedCandidateArtifact,
  verifyNativeScratchProvenance,
  verifyScratchAssemblyProvenance,
  candidateArtifactFromScratch,
  compileAttemptIdentity,
  authenticateFreshRunArtifactDirectory,
  compilePublicationRequiresReauthentication,
  resolveRunArtifactDirectory,
  prepareCompilerSession,
  recordCandidate,
  sourceSnapshot,
  syncTargets,
};
