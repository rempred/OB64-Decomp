'use strict';

const fs = require('fs');
const path = require('path');
const textContract = require('../text_contract');
const auxiliaryProjection = require('../auxiliary_projection');
const literals = require('../retained_literal_references');
const compilationGroups = require('../compilation_groups');
const translationUnits = require('../translation_units');
const atomic = require('../atomic_owner_union');
const { projectInterior } = require('../auxiliary_interior');
const {
  elfSectionBytes,
  ensureDir,
  fail,
  normalizePath,
  parseElfFile,
  run,
  sha256Buffer,
  sha256File,
} = require('../phase7_conventional');
const { auxiliaryInputSection, isMixedAuxiliary } = require('../active_targets');
const {
  compileIdoDirectObjectAsync,
  compileIdoDirectObjectSync,
  isDirectObjectProfile,
  targetCompilerProfile,
  verifyFinalIdoAncillarySectionsRemoved,
  verifyIdoTrailingZeroBytes,
  verifyRawToRenamedIdoObject,
} = require('../compiler_profiles');
const { splitRelocatableTextSection } = require('../elf_text_split');
const {
  SOURCE_CLASSES,
  compilationInputBytes,
  createVerifiedInputPass,
  verifyClassificationInputs,
  verifyRecordedInputsFresh,
} = require('../source_policy');
const { defaultConcurrency, mapConcurrent, runAsync } = require('../parallel');
const {
  sameJson,
  safeRelative,
  resolveRelative,
  targetTextOwners,
} = require('./common');
const { adjustSectionAssembly } = require('./assembly');
const { relocationRecords } = require('./relocations');
const {
  physicalInterface,
  multiOwnerPhysicalInterface,
  projectMultiOwnerPhysicalInterface,
  projectPhysicalInterface,
  primaryCompilerFunctionBytes,
  verifyCompilerTextFunctions,
} = require('./physical_interface');
const {
  verifyRetainedAuxiliaryCompilerAssembly,
  verifyAuxiliarySourceObjectSection,
  verifyAuxiliaryLinkedObjectSection,
  selectAuxiliarySourceObjectPrefixes,
  verifyAuxiliaryCompilerOccurrences,
} = require('./auxiliary');
const {
  isProofWorkerEligible,
  cloneWorkerTarget,
  defaultProofWorkerCount,
  buildWorkerShards,
  runProofWorkers,
  verifyDeferredCompileRecords,
} = require('./worker_pool');

function validateTargetClassification(target, classification, options = {}) {
  if (!classification || typeof classification !== 'object'
      || classification.symbol !== target.symbol
      || classification.source !== target.source
      || classification.bytes !== target.bytes
      || classification.sourceSha256 !== target.sourceSha256
      || !Number.isInteger(classification.sourceBytes) || classification.sourceBytes <= 0
      || !classification.compilationInput || !Number.isInteger(classification.compilationInput.bytes)
      || classification.compilationInput.bytes <= 0
      || typeof classification.compilationInput.sha256 !== 'string'
      || !/^[0-9A-F]{64}$/.test(classification.compilationInput.sha256)
      || classification.preprocessedSha256 !== classification.compilationInput.sha256
      || !Array.isArray(classification.dependencies)
      || !classification.preprocessor || !classification.preprocessor.config
      || typeof classification.digest !== 'string'
      || !/^[0-9A-F]{64}$/.test(classification.digest)
      || ![SOURCE_CLASSES.PURE_C, SOURCE_CLASSES.HYBRID_C].includes(classification.class)) {
    fail('active target source classification drift: ' + target.symbol);
  }
  try {
    verifyClassificationInputs(classification, options.verifiedPass ? { verifiedPass: options.verifiedPass } : {});
  } catch (error) {
    fail(error.message + ': ' + target.symbol);
  }
  return classification;
}

function validateTargetClassifications(phase8, sourcePolicy, options = {}) {
  if (!sourcePolicy || sourcePolicy.schemaVersion !== 2 || sourcePolicy.status !== 'pass'
      || !Array.isArray(sourcePolicy.targets) || sourcePolicy.targets.length !== phase8.targets.length) {
    fail('active target source-classification census drift');
  }
  const bySymbol = new Map();
  for (const classification of sourcePolicy.targets) {
    if (!classification || typeof classification.symbol !== 'string' || bySymbol.has(classification.symbol)) {
      fail('active target source-classification symbol drift');
    }
    bySymbol.set(classification.symbol, classification);
  }
  for (const target of phase8.targets) validateTargetClassification(target, bySymbol.get(target.symbol), options);
  const expectedCounts = Object.fromEntries(Object.values(SOURCE_CLASSES).map((name) => [
    name,
    sourcePolicy.targets.filter((classification) => classification.class === name).length,
  ]));
  const expectedBytes = Object.fromEntries(Object.values(SOURCE_CLASSES).map((name) => [
    name,
    sourcePolicy.targets.filter((classification) => classification.class === name).reduce((sum, classification) => sum + classification.bytes, 0),
  ]));
  if (!sameJson(sourcePolicy.counts, expectedCounts) || !sameJson(sourcePolicy.bytes, expectedBytes)) {
    fail('active target source-classification aggregate drift');
  }
  return bySymbol;
}

function compileTarget(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  require('../active_targets').validateRetainedAuxiliaryComposition(target);
  if (target.compilationGroup) return compilationGroups.compile(phase8, target, output, compiler, assembler, objcopy, options);
  if (target.translationUnit) return translationUnits.compile(phase8, target, output, compiler, assembler, objcopy, options);
  const enforceAcceptedContract = options.enforceAcceptedContract !== false;
  const acceptedAuxiliarySections = target.auxiliarySections || [];
  const profile = targetCompilerProfile(target, phase8);
  const directObject = isDirectObjectProfile(profile);
  const classification = validateTargetClassification(target, options.classification, options);
  const generatedRoot = path.join(output, 'generated', 'c');
  const objectRoot = path.join(output, 'objects', 'c');
  ensureDir(generatedRoot);
  ensureDir(objectRoot);
  const compilerAssembly = directObject ? null : path.join(generatedRoot, target.symbol + '.compiler.s');
  const linkedAssembly = directObject ? null : path.join(generatedRoot, target.symbol + '.s');
  const rawCompilerObjectFile = directObject ? path.join(objectRoot, target.symbol + '.raw-compiler-object.o') : null;
  const objectFile = path.join(objectRoot, target.symbol + '.o');
  const proofObjectFile = path.join(objectRoot, target.symbol + '.source-object.o');
  const assemblerObjectFile = !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || targetTextOwners(target).length > 1)
    ? path.join(objectRoot, target.symbol + '.assembler-object.o')
    : proofObjectFile;
  for (const file of new Set([compilerAssembly, linkedAssembly, rawCompilerObjectFile, objectFile, proofObjectFile, assemblerObjectFile].filter(Boolean))) {
    if (fs.existsSync(file)) fail('fresh compiler output already exists: ' + target.symbol);
  }
  const sourceRelative = safeRelative(target.source, 'target source');
  const compilerInputFile = resolveRelative(output, sourceRelative, 'compiler input');
  ensureDir(path.dirname(compilerInputFile));
  if (fs.existsSync(compilerInputFile)) fail('KMC compiler input already exists: ' + target.symbol);
  const compilerInputBytes = compilationInputBytes(classification);
  fs.writeFileSync(compilerInputFile, compilerInputBytes, { flag: 'wx' });
  if (fs.statSync(compilerInputFile).size !== classification.compilationInput.bytes
      || sha256File(compilerInputFile) !== classification.compilationInput.sha256) {
    fail('KMC compiler input identity drift: ' + target.symbol);
  }
  if (directObject) {
    compileIdoDirectObjectSync({
      phase8,
      target,
      compilationInput: compilerInputBytes,
      rawObjectFile: rawCompilerObjectFile,
      proofObjectFile,
      objectFile,
      gnuObjcopyPath: objcopy,
    });
    try {
      verifyClassificationInputs(classification);
    } catch (error) {
      fail(error.message + ': ' + target.symbol);
    }
    verifyRawToRenamedIdoObject(fs.readFileSync(rawCompilerObjectFile), fs.readFileSync(proofObjectFile), target);
  } else {
    run(compiler, [...profile.compileFlags, '-o', compilerAssembly, sourceRelative], { cwd: output });
    try {
      verifyClassificationInputs(classification);
    } catch (error) {
      fail(error.message + ': ' + target.symbol);
    }

    const compilerBytes = fs.readFileSync(compilerAssembly);
    verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
    const linkedBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
      allowAuxiliaryReadOnlySections: options.allowAuxiliaryReadOnlySections === true,
      auxiliarySections: acceptedAuxiliarySections,
      legalizeCop1BinaryInstructions: options.legalizeCop1BinaryInstructions === true,
    });
    fs.writeFileSync(linkedAssembly, linkedBytes);
    run(assembler, [
      ...phase8.model.config.binutils.compilerAssemblerFlags,
      '-o',
      normalizePath(path.relative(output, assemblerObjectFile)),
      normalizePath(path.relative(output, linkedAssembly)),
    ], { cwd: output });
  }

  let splitResult = null;
  let literalProjection = null;
  if (!directObject && target.retainedLiteralReferences) {
    literalProjection = literals.projectComplete(fs.readFileSync(assemblerObjectFile), target);
    fs.writeFileSync(path.join(objectRoot, target.symbol + '.literal-projected.o'), literalProjection.referenceProjected);
    fs.writeFileSync(proofObjectFile, literalProjection.buffer);
    splitResult = literalProjection.splitResult || null;
  }
  if (!directObject && physicalInterface(target)) fs.writeFileSync(proofObjectFile,projectPhysicalInterface(fs.readFileSync(assemblerObjectFile),target).buffer);
  if (!directObject && (target.auxiliaryProjection || target.atomicText)) {
    fs.writeFileSync(proofObjectFile, (target.atomicText ? atomic : auxiliaryProjection).project(fs.readFileSync(assemblerObjectFile), target).buffer);
  }
  if (!directObject && multiOwnerPhysicalInterface(target)) {
    const projected = projectMultiOwnerPhysicalInterface(fs.readFileSync(assemblerObjectFile), target);
    splitResult = projected.splitResult;
    fs.writeFileSync(proofObjectFile, projected.buffer);
  } else if (!directObject && !target.retainedLiteralReferences && !target.atomicText && targetTextOwners(target).length > 1) {
    splitResult = splitRelocatableTextSection(
      fs.readFileSync(assemblerObjectFile),
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.ownerIndex === 0 ? target.symbol : owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    fs.writeFileSync(proofObjectFile, splitResult.buffer);
  }
  const elf = parseElfFile(proofObjectFile);
  const ownerSectionRecords = atomic.objectOwners(target).map((owner) => {
    const sections = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail('KMC target object section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
    return { owner, section: sections[0], bytes };
  });
  const textBytes = Buffer.concat(ownerSectionRecords.map((record) => record.bytes));
  if (enforceAcceptedContract && textBytes.length !== target.bytes) {
    fail('KMC target object logical text extent drift: ' + target.symbol);
  }
  const compilerTextFunctions = verifyCompilerTextFunctions(elf, target, ownerSectionRecords[0].section);
  const primaryFunctionBytes = primaryCompilerFunctionBytes(target);
  const symbols = elf.symbols.filter((symbol) => symbol.name === target.symbol && symbol.sectionIndex !== 0);
  if (symbols.length !== 1 || symbols[0].value !== 0 || symbols[0].size !== primaryFunctionBytes || symbols[0].binding !== 1
      || symbols[0].symbolType !== 2 || symbols[0].sectionIndex !== ownerSectionRecords[0].section.index
      || (enforceAcceptedContract && primaryFunctionBytes > target.bytes)) {
    fail('KMC target object symbol drift: ' + target.symbol);
  }
  for (const record of ownerSectionRecords.slice(1)) {
    const boundarySymbols = elf.symbols.filter((symbol) => symbol.name === record.owner.symbol);
    if (boundarySymbols.length !== 1 || boundarySymbols[0].value !== 0 || boundarySymbols[0].size !== 0
        || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
        || boundarySymbols[0].sectionIndex !== record.section.index) {
      fail('KMC target object continuation symbol drift: ' + target.symbol + ' ' + record.owner.symbol);
    }
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(elf);
  for (const name of ['.data', '.bss']) {
    const section = elf.sections.find((candidate) => candidate.name === name);
    if (section && section.size !== 0) fail('KMC target unexpectedly owns ' + name + ' bytes: ' + target.symbol);
  }
  const auxiliaryRecords = [];
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const auxiliaryRelocations = sourceEvidence.relocations;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      auxiliaryRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    auxiliaryRecords.push({
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: auxiliary.alignment,
      flags: 2,
      relocations: auxiliaryRelocations,
      ...paddingEvidence,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
      ...(auxiliary.preservedPrefix ? {
        preservedPrefix: {
          inputSection: auxiliary.ownerPrefixSection,
          alignment: auxiliary.ownerPrefixAlignment,
          bytes: auxiliary.ownerPrefixBytes,
          sha256: auxiliary.ownerPrefixSha256,
          romStart: auxiliary.ownerPrefixRomStartNumber,
          romEndExclusive: auxiliary.ownerPrefixRomEndNumber,
          vramStart: auxiliary.ownerPrefixVramStartNumber,
          vramEndExclusive: auxiliary.ownerPrefixVramEndNumber,
          ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
        },
      } : {}),
      retainedInteriorBefore: projectInterior(auxiliary),
    });
  }
  const acceptedAllocSections = new Set([
    ...atomic.objectOwners(target).map((owner) => textContract.inputSection(target, owner.sectionName)),
    ...acceptedAuxiliarySections.map((auxiliary) => auxiliaryInputSection(auxiliary)),
    '.reginfo',
  ]);
  const unexpectedAllocSections = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !acceptedAllocSections.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedAllocSections.length > 0) {
    fail('KMC target owns an uncontracted allocated section: ' + target.symbol + ' ' + unexpectedAllocSections[0].name);
  }
  const acceptedSourceWritable = new Set(acceptedAuxiliarySections
    .filter((auxiliary) => isMixedAuxiliary(auxiliary) && auxiliary.sourceObjectPrefix
      && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE']))
    .map((auxiliary) => auxiliaryInputSection(auxiliary)));
  const unexpectedSourceWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedSourceWritable.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedSourceWritable.length > 0) {
    fail('KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedSourceWritable[0].name);
  }
  const relocations = relocationRecords(elf, textContract.inputTarget(target));
  if (enforceAcceptedContract && !sameJson(relocations, target.expectedRelocations)) {
    fail('KMC target relocation contract drift: ' + target.symbol);
  }
  if (directObject) verifyIdoTrailingZeroBytes(elf, target, ownerSectionRecords[0].section, relocations);
  if (!directObject) {
    run(objcopy, [
      '--remove-section=.reginfo',
      '--remove-section=.pdr',
      '--remove-section=.comment',
      '--remove-section=.note',
      normalizePath(path.relative(output, proofObjectFile)),
      normalizePath(path.relative(output, target.retainedLiteralReferences ? path.join(objectRoot, target.symbol + '.strip-intermediate.o') : objectFile)),
    ], { cwd: output });
  }
  if (!directObject && target.retainedLiteralReferences) {
    const intermediate = fs.readFileSync(path.join(objectRoot, target.symbol + '.strip-intermediate.o'));
    fs.writeFileSync(objectFile, literals.correctStrip(fs.readFileSync(proofObjectFile), intermediate, target, literalProjection.evidence).buffer);
  }
  if (!directObject && acceptedAuxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix)) {
    const selection = selectAuxiliarySourceObjectPrefixes(fs.readFileSync(objectFile), target);
    if (selection.selections.length !== acceptedAuxiliarySections.filter((auxiliary) => (
      auxiliary.sourceObjectPrefix
    )).length) {
      fail('auxiliary source-object prefix selection census drift: ' + target.symbol);
    }
    fs.writeFileSync(objectFile, selection.buffer);
  }
  const linkedObjectElf = parseElfFile(objectFile);
  if (directObject) {
    verifyFinalIdoAncillarySectionsRemoved(linkedObjectElf, target);
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(linkedObjectElf, false);
  const linkedTextBytes = Buffer.concat(atomic.objectOwners(target).map((owner) => {
    const linkedSections = linkedObjectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (linkedSections.length !== 1 || linkedSections[0].size !== owner.bytes) {
      fail('ancillary-section removal changed target owner shape: ' + target.symbol + ' ' + owner.sectionName);
    }
    return Buffer.from(elfSectionBytes(linkedObjectElf, linkedSections[0]));
  }));
  if (!linkedTextBytes.equals(textBytes)) {
    fail('ancillary-section removal changed target bytes: ' + target.symbol);
  }
  const linkedPrimarySection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
  if (!sameJson(
    verifyCompilerTextFunctions(linkedObjectElf, target, linkedPrimarySection),
    compilerTextFunctions,
  )) {
    fail('ancillary-section removal changed compiler text-function evidence: ' + target.symbol);
  }
  if (directObject) verifyIdoTrailingZeroBytes(linkedObjectElf, target, linkedPrimarySection, relocations);
  for (const [ownerIndex, owner] of atomic.objectOwners(target).entries()) {
    const linkedSection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, owner.sectionName));
    const expectedSymbol = ownerIndex === 0 ? target.symbol : owner.symbol;
    const linkedSymbols = linkedObjectElf.symbols.filter((symbol) => symbol.name === expectedSymbol);
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (!linkedSection || linkedSymbols.length !== 1 || linkedSymbols[0].value !== 0
        || linkedSymbols[0].size !== expectedSize || linkedSymbols[0].binding !== 1
        || linkedSymbols[0].symbolType !== 2 || linkedSymbols[0].sectionIndex !== linkedSection.index) {
      fail('ancillary-section removal changed target owner symbol: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const unexpectedLinkedWritable = linkedObjectElf.sections.filter((section) => section.size > 0 && (section.flags & 1) !== 0);
  if (enforceAcceptedContract && unexpectedLinkedWritable.length > 0) {
    fail('linked KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedLinkedWritable[0].name);
  }
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object after ancillary removal',
    );
    const linkedEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' final link object',
    );
    const expectedLinkedFlags = auxiliary.sourceObjectPrefix ? 2 : sourceEvidence.section.flags;
    const expectedLinkedAlignment = auxiliary.sourceObjectPrefix ? auxiliary.alignment : sourceEvidence.section.alignment;
    if (linkedEvidence.section.type !== sourceEvidence.section.type
        || linkedEvidence.section.flags !== expectedLinkedFlags
        || linkedEvidence.section.alignment !== expectedLinkedAlignment
        || !linkedEvidence.bytes.equals(sourceEvidence.selectedBytes)
        || !sameJson(linkedEvidence.relocations, sourceEvidence.relocations)) {
      fail('ancillary-section removal changed auxiliary evidence: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  }
  return {
    ...textContract.recordsForTarget(target, output),
    symbol: target.symbol,
    ...(target.compilerProfileId ? { compilerProfile: profile.id } : {}),
    objectRelative: compilationGroups.objectPath(target),
    objectSha256: sha256File(objectFile),
    proofObjectRelative: compilationGroups.objectPath(target, '.source-object.o'),
    proofObjectSha256: sha256File(proofObjectFile),
    ...(directObject ? {
      rawCompilerObjectRelative: compilationGroups.objectPath(target, '.raw-compiler-object.o'),
      rawCompilerObjectSha256: sha256File(rawCompilerObjectFile),
    } : {}),
    assemblerObjectRelative: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? compilationGroups.objectPath(target, '.assembler-object.o') : null,
    assemblerObjectSha256: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? sha256File(assemblerObjectFile) : null,
    compilerAssemblyRelative: directObject ? null : compilationGroups.assemblyPath(target),
    compilerAssemblySha256: directObject ? null : sha256File(compilerAssembly),
    linkedAssemblyRelative: directObject ? null : compilationGroups.assemblyPath(target, '.s'),
    linkedAssemblySha256: directObject ? null : sha256File(linkedAssembly),
    compilationInput: {
      path: sourceRelative,
      bytes: compilerInputBytes.length,
      sha256: sha256Buffer(compilerInputBytes),
    },
    sourceClass: classification.class,
    sourcePolicyDigest: classification.digest,
    compilerAssemblyRewritten: false,
    textBytes: textBytes.length,
    textSha256: sha256Buffer(textBytes),
    compilerTextFunctions,
    textOwners: ownerSectionRecords.map((record) => ({
      sectionName: record.owner.sectionName,
      logicalOffset: record.owner.logicalOffset,
      bytes: record.bytes.length,
      sha256: sha256Buffer(record.bytes),
    })),
    splitContract: splitResult ? {
      sourceSection: splitResult.sourceSection,
      sourceBytes: splitResult.sourceBytes,
      owners: splitResult.owners,
      relocationSections: splitResult.relocationSections,
    } : null,
    relocations,
    auxiliarySections: auxiliaryRecords,
  };
}

async function compileTargetAsync(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  require('../active_targets').validateRetainedAuxiliaryComposition(target);
  if (target.compilationGroup) return compilationGroups.compileAsync(phase8, target, output, compiler, assembler, objcopy, options);
  if (target.translationUnit) return translationUnits.compileAsync(phase8, target, output, compiler, assembler, objcopy, options);
  const enforceAcceptedContract = options.enforceAcceptedContract !== false;
  const acceptedAuxiliarySections = target.auxiliarySections || [];
  const profile = targetCompilerProfile(target, phase8);
  const directObject = isDirectObjectProfile(profile);
  const classification = validateTargetClassification(target, options.classification, options);
  const generatedRoot = path.join(output, 'generated', 'c');
  const objectRoot = path.join(output, 'objects', 'c');
  ensureDir(generatedRoot);
  ensureDir(objectRoot);
  const compilerAssembly = directObject ? null : path.join(generatedRoot, target.symbol + '.compiler.s');
  const linkedAssembly = directObject ? null : path.join(generatedRoot, target.symbol + '.s');
  const rawCompilerObjectFile = directObject ? path.join(objectRoot, target.symbol + '.raw-compiler-object.o') : null;
  const objectFile = path.join(objectRoot, target.symbol + '.o');
  const proofObjectFile = path.join(objectRoot, target.symbol + '.source-object.o');
  const assemblerObjectFile = !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || targetTextOwners(target).length > 1)
    ? path.join(objectRoot, target.symbol + '.assembler-object.o')
    : proofObjectFile;
  for (const file of new Set([compilerAssembly, linkedAssembly, rawCompilerObjectFile, objectFile, proofObjectFile, assemblerObjectFile].filter(Boolean))) {
    if (fs.existsSync(file)) fail('fresh compiler output already exists: ' + target.symbol);
  }
  const sourceRelative = safeRelative(target.source, 'target source');
  const compilerInputFile = resolveRelative(output, sourceRelative, 'compiler input');
  ensureDir(path.dirname(compilerInputFile));
  if (fs.existsSync(compilerInputFile)) fail('KMC compiler input already exists: ' + target.symbol);
  const compilerInputBytes = compilationInputBytes(classification);
  fs.writeFileSync(compilerInputFile, compilerInputBytes, { flag: 'wx' });
  if (fs.statSync(compilerInputFile).size !== classification.compilationInput.bytes
      || sha256File(compilerInputFile) !== classification.compilationInput.sha256) {
    fail('KMC compiler input identity drift: ' + target.symbol);
  }
  if (directObject) {
    await compileIdoDirectObjectAsync({
      phase8,
      target,
      compilationInput: compilerInputBytes,
      rawObjectFile: rawCompilerObjectFile,
      proofObjectFile,
      objectFile,
      gnuObjcopyPath: objcopy,
    });
    if (!options.verifiedPass) {
      try {
        verifyClassificationInputs(classification);
      } catch (error) {
        fail(error.message + ': ' + target.symbol);
      }
    }
    verifyRawToRenamedIdoObject(fs.readFileSync(rawCompilerObjectFile), fs.readFileSync(proofObjectFile), target);
  } else {
    await runAsync(compiler, [...profile.compileFlags, '-o', compilerAssembly, sourceRelative], { cwd: output });
    if (!options.verifiedPass) {
      try {
        verifyClassificationInputs(classification);
      } catch (error) {
        fail(error.message + ': ' + target.symbol);
      }
    }

    const compilerBytes = fs.readFileSync(compilerAssembly);
    verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
    const linkedBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
      allowAuxiliaryReadOnlySections: options.allowAuxiliaryReadOnlySections === true,
      auxiliarySections: acceptedAuxiliarySections,
      legalizeCop1BinaryInstructions: options.legalizeCop1BinaryInstructions === true,
    });
    fs.writeFileSync(linkedAssembly, linkedBytes);
    await runAsync(assembler, [
      ...phase8.model.config.binutils.compilerAssemblerFlags,
      '-o',
      normalizePath(path.relative(output, assemblerObjectFile)),
      normalizePath(path.relative(output, linkedAssembly)),
    ], { cwd: output });
  }

  let splitResult = null;
  let literalProjection = null;
  if (!directObject && target.retainedLiteralReferences) {
    literalProjection = literals.projectComplete(fs.readFileSync(assemblerObjectFile), target);
    fs.writeFileSync(path.join(objectRoot, target.symbol + '.literal-projected.o'), literalProjection.referenceProjected);
    fs.writeFileSync(proofObjectFile, literalProjection.buffer);
    splitResult = literalProjection.splitResult || null;
  }
  if (!directObject && physicalInterface(target)) fs.writeFileSync(proofObjectFile,projectPhysicalInterface(fs.readFileSync(assemblerObjectFile),target).buffer);
  if (!directObject && (target.auxiliaryProjection || target.atomicText)) {
    fs.writeFileSync(proofObjectFile, (target.atomicText ? atomic : auxiliaryProjection).project(fs.readFileSync(assemblerObjectFile), target).buffer);
  }
  if (!directObject && multiOwnerPhysicalInterface(target)) {
    const projected = projectMultiOwnerPhysicalInterface(fs.readFileSync(assemblerObjectFile), target);
    splitResult = projected.splitResult;
    fs.writeFileSync(proofObjectFile, projected.buffer);
  } else if (!directObject && !target.retainedLiteralReferences && !target.atomicText && targetTextOwners(target).length > 1) {
    splitResult = splitRelocatableTextSection(
      fs.readFileSync(assemblerObjectFile),
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.ownerIndex === 0 ? target.symbol : owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    fs.writeFileSync(proofObjectFile, splitResult.buffer);
  }
  const elf = parseElfFile(proofObjectFile);
  const ownerSectionRecords = atomic.objectOwners(target).map((owner) => {
    const sections = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail('KMC target object section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
    return { owner, section: sections[0], bytes };
  });
  const textBytes = Buffer.concat(ownerSectionRecords.map((record) => record.bytes));
  if (enforceAcceptedContract && textBytes.length !== target.bytes) {
    fail('KMC target object logical text extent drift: ' + target.symbol);
  }
  const compilerTextFunctions = verifyCompilerTextFunctions(elf, target, ownerSectionRecords[0].section);
  const primaryFunctionBytes = primaryCompilerFunctionBytes(target);
  const symbols = elf.symbols.filter((symbol) => symbol.name === target.symbol && symbol.sectionIndex !== 0);
  if (symbols.length !== 1 || symbols[0].value !== 0 || symbols[0].size !== primaryFunctionBytes || symbols[0].binding !== 1
      || symbols[0].symbolType !== 2 || symbols[0].sectionIndex !== ownerSectionRecords[0].section.index
      || (enforceAcceptedContract && primaryFunctionBytes > target.bytes)) {
    fail('KMC target object symbol drift: ' + target.symbol);
  }
  for (const record of ownerSectionRecords.slice(1)) {
    const boundarySymbols = elf.symbols.filter((symbol) => symbol.name === record.owner.symbol);
    if (boundarySymbols.length !== 1 || boundarySymbols[0].value !== 0 || boundarySymbols[0].size !== 0
        || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
        || boundarySymbols[0].sectionIndex !== record.section.index) {
      fail('KMC target object continuation symbol drift: ' + target.symbol + ' ' + record.owner.symbol);
    }
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(elf);
  for (const name of ['.data', '.bss']) {
    const section = elf.sections.find((candidate) => candidate.name === name);
    if (section && section.size !== 0) fail('KMC target unexpectedly owns ' + name + ' bytes: ' + target.symbol);
  }
  const auxiliaryRecords = [];
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const auxiliaryRelocations = sourceEvidence.relocations;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      auxiliaryRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    auxiliaryRecords.push({
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: auxiliary.alignment,
      flags: 2,
      relocations: auxiliaryRelocations,
      ...paddingEvidence,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
      ...(auxiliary.preservedPrefix ? {
        preservedPrefix: {
          inputSection: auxiliary.ownerPrefixSection,
          alignment: auxiliary.ownerPrefixAlignment,
          bytes: auxiliary.ownerPrefixBytes,
          sha256: auxiliary.ownerPrefixSha256,
          romStart: auxiliary.ownerPrefixRomStartNumber,
          romEndExclusive: auxiliary.ownerPrefixRomEndNumber,
          vramStart: auxiliary.ownerPrefixVramStartNumber,
          vramEndExclusive: auxiliary.ownerPrefixVramEndNumber,
          ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
        },
      } : {}),
      retainedInteriorBefore: projectInterior(auxiliary),
    });
  }
  const acceptedAllocSections = new Set([
    ...atomic.objectOwners(target).map((owner) => textContract.inputSection(target, owner.sectionName)),
    ...acceptedAuxiliarySections.map((auxiliary) => auxiliaryInputSection(auxiliary)),
    '.reginfo',
  ]);
  const unexpectedAllocSections = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !acceptedAllocSections.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedAllocSections.length > 0) {
    fail('KMC target owns an uncontracted allocated section: ' + target.symbol + ' ' + unexpectedAllocSections[0].name);
  }
  const acceptedSourceWritable = new Set(acceptedAuxiliarySections
    .filter((auxiliary) => isMixedAuxiliary(auxiliary) && auxiliary.sourceObjectPrefix
      && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE']))
    .map((auxiliary) => auxiliaryInputSection(auxiliary)));
  const unexpectedSourceWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedSourceWritable.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedSourceWritable.length > 0) {
    fail('KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedSourceWritable[0].name);
  }
  const relocations = relocationRecords(elf, textContract.inputTarget(target));
  if (enforceAcceptedContract && !sameJson(relocations, target.expectedRelocations)) {
    fail('KMC target relocation contract drift: ' + target.symbol);
  }
  if (directObject) verifyIdoTrailingZeroBytes(elf, target, ownerSectionRecords[0].section, relocations);
  if (!directObject) {
    await runAsync(objcopy, [
      '--remove-section=.reginfo',
      '--remove-section=.pdr',
      '--remove-section=.comment',
      '--remove-section=.note',
      normalizePath(path.relative(output, proofObjectFile)),
      normalizePath(path.relative(output, target.retainedLiteralReferences ? path.join(objectRoot, target.symbol + '.strip-intermediate.o') : objectFile)),
    ], { cwd: output });
  }
  if (!directObject && target.retainedLiteralReferences) {
    const intermediate = fs.readFileSync(path.join(objectRoot, target.symbol + '.strip-intermediate.o'));
    fs.writeFileSync(objectFile, literals.correctStrip(fs.readFileSync(proofObjectFile), intermediate, target, literalProjection.evidence).buffer);
  }
  if (!directObject && acceptedAuxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix)) {
    const selection = selectAuxiliarySourceObjectPrefixes(fs.readFileSync(objectFile), target);
    if (selection.selections.length !== acceptedAuxiliarySections.filter((auxiliary) => (
      auxiliary.sourceObjectPrefix
    )).length) {
      fail('auxiliary source-object prefix selection census drift: ' + target.symbol);
    }
    fs.writeFileSync(objectFile, selection.buffer);
  }
  const linkedObjectElf = parseElfFile(objectFile);
  if (directObject) {
    verifyFinalIdoAncillarySectionsRemoved(linkedObjectElf, target);
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(linkedObjectElf, false);
  const linkedTextBytes = Buffer.concat(atomic.objectOwners(target).map((owner) => {
    const linkedSections = linkedObjectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (linkedSections.length !== 1 || linkedSections[0].size !== owner.bytes) {
      fail('ancillary-section removal changed target owner shape: ' + target.symbol + ' ' + owner.sectionName);
    }
    return Buffer.from(elfSectionBytes(linkedObjectElf, linkedSections[0]));
  }));
  if (!linkedTextBytes.equals(textBytes)) {
    fail('ancillary-section removal changed target bytes: ' + target.symbol);
  }
  const linkedPrimarySection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
  if (!sameJson(
    verifyCompilerTextFunctions(linkedObjectElf, target, linkedPrimarySection),
    compilerTextFunctions,
  )) {
    fail('ancillary-section removal changed compiler text-function evidence: ' + target.symbol);
  }
  if (directObject) verifyIdoTrailingZeroBytes(linkedObjectElf, target, linkedPrimarySection, relocations);
  for (const [ownerIndex, owner] of atomic.objectOwners(target).entries()) {
    const linkedSection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, owner.sectionName));
    const expectedSymbol = ownerIndex === 0 ? target.symbol : owner.symbol;
    const linkedSymbols = linkedObjectElf.symbols.filter((symbol) => symbol.name === expectedSymbol);
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (!linkedSection || linkedSymbols.length !== 1 || linkedSymbols[0].value !== 0
        || linkedSymbols[0].size !== expectedSize || linkedSymbols[0].binding !== 1
        || linkedSymbols[0].symbolType !== 2 || linkedSymbols[0].sectionIndex !== linkedSection.index) {
      fail('ancillary-section removal changed target owner symbol: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const unexpectedLinkedWritable = linkedObjectElf.sections.filter((section) => section.size > 0 && (section.flags & 1) !== 0);
  if (enforceAcceptedContract && unexpectedLinkedWritable.length > 0) {
    fail('linked KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedLinkedWritable[0].name);
  }
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object after ancillary removal',
    );
    const linkedEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' final link object',
    );
    const expectedLinkedFlags = auxiliary.sourceObjectPrefix ? 2 : sourceEvidence.section.flags;
    const expectedLinkedAlignment = auxiliary.sourceObjectPrefix ? auxiliary.alignment : sourceEvidence.section.alignment;
    if (linkedEvidence.section.type !== sourceEvidence.section.type
        || linkedEvidence.section.flags !== expectedLinkedFlags
        || linkedEvidence.section.alignment !== expectedLinkedAlignment
        || !linkedEvidence.bytes.equals(sourceEvidence.selectedBytes)
        || !sameJson(linkedEvidence.relocations, sourceEvidence.relocations)) {
      fail('ancillary-section removal changed auxiliary evidence: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  }
  if (options.deferRecordsForTarget && !isProofWorkerEligible(target)) {
    fail('deferred compile records requested for ineligible target: ' + target.symbol);
  }
  return {
    ...(options.deferRecordsForTarget ? {} : textContract.recordsForTarget(target, output)),
    symbol: target.symbol,
    ...(target.compilerProfileId ? { compilerProfile: profile.id } : {}),
    objectRelative: compilationGroups.objectPath(target),
    objectSha256: sha256File(objectFile),
    proofObjectRelative: compilationGroups.objectPath(target, '.source-object.o'),
    proofObjectSha256: sha256File(proofObjectFile),
    ...(directObject ? {
      rawCompilerObjectRelative: compilationGroups.objectPath(target, '.raw-compiler-object.o'),
      rawCompilerObjectSha256: sha256File(rawCompilerObjectFile),
    } : {}),
    assemblerObjectRelative: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? compilationGroups.objectPath(target, '.assembler-object.o') : null,
    assemblerObjectSha256: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? sha256File(assemblerObjectFile) : null,
    compilerAssemblyRelative: directObject ? null : compilationGroups.assemblyPath(target),
    compilerAssemblySha256: directObject ? null : sha256File(compilerAssembly),
    linkedAssemblyRelative: directObject ? null : compilationGroups.assemblyPath(target, '.s'),
    linkedAssemblySha256: directObject ? null : sha256File(linkedAssembly),
    compilationInput: {
      path: sourceRelative,
      bytes: compilerInputBytes.length,
      sha256: sha256Buffer(compilerInputBytes),
    },
    sourceClass: classification.class,
    sourcePolicyDigest: classification.digest,
    compilerAssemblyRewritten: false,
    textBytes: textBytes.length,
    textSha256: sha256Buffer(textBytes),
    compilerTextFunctions,
    textOwners: ownerSectionRecords.map((record) => ({
      sectionName: record.owner.sectionName,
      logicalOffset: record.owner.logicalOffset,
      bytes: record.bytes.length,
      sha256: sha256Buffer(record.bytes),
    })),
    splitContract: splitResult ? {
      sourceSection: splitResult.sourceSection,
      sourceBytes: splitResult.sourceBytes,
      owners: splitResult.owners,
      relocationSections: splitResult.relocationSections,
    } : null,
    relocations,
    auxiliarySections: auxiliaryRecords,
  };
}

async function compileTargetsParallel(phase8, output, compiler, assembler, objcopy, classificationBySymbol, options = {}) {
  const seenGroups = new Set();
  const seenTus = new Set();
  const primaryJobs = [];
  const secondaryMembers = [];
  for (const target of phase8.targets) {
    if (target.compilationGroup) {
      if (seenGroups.has(target.compilationGroup.id)) {
        secondaryMembers.push(target);
        continue;
      }
      seenGroups.add(target.compilationGroup.id);
    } else if (target.translationUnit) {
      if (seenTus.has(target.translationUnit.id)) {
        secondaryMembers.push(target);
        continue;
      }
      seenTus.add(target.translationUnit.id);
    }
    primaryJobs.push(target);
  }
  const verifiedPass = createVerifiedInputPass();
  const deferredTargets = [];
  const primaryResults = await mapConcurrent(primaryJobs, options.concurrency || defaultConcurrency(), (target) => {
    const deferRecordsForTarget = isProofWorkerEligible(target);
    if (deferRecordsForTarget) deferredTargets.push(target);
    return compileTargetAsync(phase8, target, output, compiler, assembler, objcopy, {
      classification: classificationBySymbol.get(target.symbol),
      verifiedPass,
      deferRecordsForTarget,
    });
  });
  const compiled = new Map();
  for (let i = 0; i < primaryJobs.length; i += 1) {
    compiled.set(primaryJobs[i].symbol, primaryResults[i]);
  }
  for (const target of secondaryMembers) {
    const compileFn = target.translationUnit ? translationUnits.compile : compilationGroups.compile;
    compiled.set(target.symbol, compileFn(phase8, target, output, compiler, assembler, objcopy, {
      classification: classificationBySymbol.get(target.symbol),
      verifiedPass,
    }));
  }
  if (deferredTargets.length > 0) {
    const workerCount = defaultProofWorkerCount(deferredTargets.length, options);
    let recordsBySymbol;
    if (workerCount > 1 && (deferredTargets.length >= 8 || options.forceWorkers)) {
      const shards = buildWorkerShards(deferredTargets.map(cloneWorkerTarget), workerCount, 'targets');
      recordsBySymbol = await runProofWorkers(
        'compile-records',
        deferredTargets.map((target) => target.symbol),
        shards,
        { output: path.resolve(output) },
        options,
      );
    } else {
      recordsBySymbol = require('../current_workflow').withCanonicalRoot(output, () => {
        const map = new Map();
        for (const target of deferredTargets) {
          map.set(target.symbol, { symbol: target.symbol, ...textContract.recordsForTarget(target, output) });
        }
        return map;
      });
    }
    for (const target of deferredTargets) {
      const compiledRecord = compiled.get(target.symbol);
      const workerRecord = recordsBySymbol.get(target.symbol);
      verifyDeferredCompileRecords(target, compiledRecord, workerRecord);
      compiledRecord.textContract = workerRecord.textContract;
      compiledRecord.objectEvidence = workerRecord.objectEvidence;
    }
  }
  verifyRecordedInputsFresh(verifiedPass);
  // Preserve canonical phase8.targets iteration order in the returned Map.
  const ordered = new Map();
  for (const target of phase8.targets) ordered.set(target.symbol, compiled.get(target.symbol));
  return ordered;
}

module.exports = {
  validateTargetClassification,
  validateTargetClassifications,
  compileTarget,
  compileTargetAsync,
  compileTargetsParallel,
};
