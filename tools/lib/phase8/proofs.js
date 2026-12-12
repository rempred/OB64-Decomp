'use strict';

const fs = require('fs');
const path = require('path');
const { isDeepStrictEqual } = require('util');
const textContract = require('../text_contract');
const preparedLink = require('../prepared_link_view');
const auxiliaryProjection = require('../auxiliary_projection');
const literals = require('../retained_literal_references');
const compilationGroups = require('../compilation_groups');
const translationUnits = require('../translation_units');
const atomic = require('../atomic_owner_union');
const { verifyInteriorArtifacts } = require('../auxiliary_interior');
const { targetStage } = require('../verification_profile');
const {
  ROOT,
  elfSectionBytes,
  fail,
  hex,
  normalizePath,
  parseElfFile,
  readJson,
  sha256Buffer,
  sha256File,
} = require('../phase7_conventional');
const { auxiliaryInputSection } = require('../active_targets');
const {
  isDirectObjectProfile,
  normalizeLfInput,
  proofCompilerRecord,
  targetCompilerProfile,
  verifyFinalIdoAncillarySectionsRemoved,
  verifyIdoTrailingZeroBytes,
  verifyRawToRenamedIdoObject,
} = require('../compiler_profiles');
const { splitRelocatableTextSection } = require('../elf_text_split');
const {
  POLICY_CONFIG_PATH,
  SOURCE_CLASSES,
  classifyTargetSources,
  classifyTargetSourcesAsync,
  compilationInputBytes,
  createVerifiedInputPass,
  verifyRecordedInputsFresh,
} = require('../source_policy');
const {
  sameJson,
  resolveRelative,
  loadCanonicalBaserom,
  targetTextOwners,
  fileIdentity,
  constructionRepresentations,
  verifiedSourceProofs,
} = require('./common');
const { adjustSectionAssembly } = require('./assembly');
const { rawRelocationRecords, relocationRecords } = require('./relocations');
const {
  physicalInterface,
  multiOwnerPhysicalInterface,
  projectMultiOwnerPhysicalInterface,
  projectPhysicalInterface,
  primaryCompilerFunctionBytes,
  verifyCompilerTextFunctions,
  compareLinkedTargetBytes,
} = require('./physical_interface');
const {
  verifyRetainedAuxiliaryCompilerAssembly,
  verifyAuxiliarySourceObjectSection,
  verifyAuxiliaryLinkedObjectSection,
  verifyAuxiliaryCompilerOccurrences,
  compareLinkedAuxiliaryBytes,
} = require('./auxiliary');
const {
  isProofWorkerEligible,
  cloneWorkerTarget,
  defaultProofWorkerCount,
  buildWorkerShards,
  runProofWorkers,
} = require('./worker_pool');
const { validateTargetClassification, validateTargetClassifications } = require('./compile');

let activeIndependentProof = null;

function deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, sharedLinkContext = null, proofOptions = null) {
  const active = activeIndependentProof;
  if (active && active.phase8 === phase8 && active.target === target && path.resolve(output) === active.output
      && classification.digest === active.classificationDigest) {
    // Only an independently derived in-flight proof can seed this scope. A
    // validator may request reconstruction again, but cannot supply its authority.
    return { proof: JSON.parse(active.bytes), proofBytes: Buffer.from(active.bytes) };
  }
  const resolvedElf = linkedElf || parseElfFile(path.join(path.resolve(output), 'phase8.elf'));
  return deriveSourceObjectProofUncached(phase8, target, output, classification, resolvedElf, canonicalBaserom, sharedLinkContext, proofOptions);
}

function deriveSourceObjectProofUncached(phase8, target, output, classification, linkedElf, canonicalBaserom, sharedLinkContext = null, proofOptions = null) {
  require('../active_targets').validateRetainedAuxiliaryComposition(target);
  if (sharedLinkContext && (sharedLinkContext.elf !== linkedElf || sharedLinkContext.canonicalBaserom !== canonicalBaserom)) fail('shared source proof link inputs differ');
  validateTargetClassification(target, classification, proofOptions || {});
  if (target.atomicText) atomic.registerClassification(target,classification);
  const profile = targetCompilerProfile(target, phase8);
  const directObject = isDirectObjectProfile(profile);
  const compilerInputRelative = target.source;
  const compilerRelative = directObject ? null : compilationGroups.assemblyPath(target);
  const sectionRelative = directObject ? null : compilationGroups.assemblyPath(target, '.s');
  const rawCompilerObjectRelative = directObject ? compilationGroups.objectPath(target, '.raw-compiler-object.o') : null;
  const objectRelative = compilationGroups.objectPath(target, '.source-object.o');
  const linkedObjectRelative = compilationGroups.objectPath(target);
  const compilerInputArtifact = fileIdentity(output, compilerInputRelative, 'KMC compilation input');
  if (!sameJson(compilerInputArtifact, {
    path: target.source,
    bytes: classification.compilationInput.bytes,
    sha256: classification.compilationInput.sha256,
  })) {
    fail('classified and compiled translation-unit bytes differ: ' + target.symbol);
  }
  const compilerArtifact = directObject ? null : fileIdentity(output, compilerRelative, 'compiler assembly');
  const sectionArtifact = directObject ? null : fileIdentity(output, sectionRelative, 'section-adjusted assembly');
  const rawCompilerObjectArtifact = directObject ? fileIdentity(output, rawCompilerObjectRelative, 'raw compiler object') : null;
  const objectArtifact = fileIdentity(output, objectRelative, 'matching C object');
  const linkedObjectArtifact = fileIdentity(output, linkedObjectRelative, 'linked matching C object');
  const assemblerRelative = (target.translationUnit
    || (!directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.compilationGroup || targetTextOwners(target).length > 1)))
    ? compilationGroups.objectPath(target, '.assembler-object.o')
    : null;
  const assemblerArtifact = assemblerRelative
    ? fileIdentity(output, assemblerRelative, 'unsplit assembler object')
    : null;
  let objectElf;
  let linkedObjectElf;
  if (target.translationUnit) {
    if (directObject) {
      normalizeLfInput(fs.readFileSync(resolveRelative(output, compilerInputRelative, 'IDO compilation input')), `IDO compilation input ${target.symbol}`);
    }
    const sharedTu = translationUnits.loadSharedTuEvidence(target, output);
    objectElf = sharedTu.rawElf;
    linkedObjectElf = sharedTu.strippedElf;
  } else {
    if (directObject) {
      normalizeLfInput(fs.readFileSync(resolveRelative(output, compilerInputRelative, 'IDO compilation input')), `IDO compilation input ${target.symbol}`);
      verifyRawToRenamedIdoObject(
        fs.readFileSync(resolveRelative(output, rawCompilerObjectRelative, 'raw compiler object')),
        fs.readFileSync(resolveRelative(output, objectRelative, 'matching C object')),
        target,
      );
    } else {
      const compilerBytes = fs.readFileSync(resolveRelative(output, compilerRelative, 'compiler assembly'));
      verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
      const expectedSectionBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
        auxiliarySections: target.auxiliarySections || [],
      });
      const actualSectionBytes = fs.readFileSync(resolveRelative(output, sectionRelative, 'section-adjusted assembly'));
      if (!expectedSectionBytes.equals(actualSectionBytes)) {
        fail('section-adjusted assembly differs from untouched compiler output plus the accepted section change: ' + target.symbol);
      }
    }

    if (assemblerArtifact) {
      const reproduced = multiOwnerPhysicalInterface(target) ? projectMultiOwnerPhysicalInterface(fs.readFileSync(resolveRelative(output,assemblerRelative,'multi-owner native assembler object')),target) : target.retainedLiteralReferences ? literals.projectComplete(fs.readFileSync(resolveRelative(output, assemblerRelative, 'literal native object')), target) : physicalInterface(target) ? projectPhysicalInterface(fs.readFileSync(resolveRelative(output,assemblerRelative,'native interface assembler object')),target) : (target.auxiliaryProjection || target.atomicText) ? (target.atomicText ? atomic : auxiliaryProjection).project(
        fs.readFileSync(resolveRelative(output, assemblerRelative, 'native auxiliary assembler object')), target)
        : target.compilationGroup ? compilationGroups.project(
        fs.readFileSync(resolveRelative(output, assemblerRelative, 'native assembler object')), target.compilationGroup)
        : splitRelocatableTextSection(
        fs.readFileSync(resolveRelative(output, assemblerRelative, 'unsplit assembler object')),
        target.sectionName,
        targetTextOwners(target).map((owner) => ({
          sectionName: owner.sectionName,
          bytes: owner.bytes,
          symbol: owner.ownerIndex === 0 ? target.symbol : owner.symbol,
          symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
        })),
        target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
      );
      if (!reproduced.buffer.equals(fs.readFileSync(resolveRelative(output, objectRelative, 'matching C object')))) {
        fail('source-to-object accepted-owner split is not independently reproducible: ' + target.symbol);
      }
    }
    objectElf = parseElfFile(resolveRelative(output, objectRelative, 'matching C object'));
    linkedObjectElf = parseElfFile(resolveRelative(output, linkedObjectRelative, 'linked matching C object'));
    if (directObject) verifyFinalIdoAncillarySectionsRemoved(linkedObjectElf, target);
  }
  const objectOwnerSections = atomic.objectOwners(target).map((owner) => {
    const objectSections = objectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (objectSections.length !== 1 || objectSections[0].type !== 1 || (objectSections[0].flags & 6) !== 6
        || objectSections[0].size !== owner.bytes) {
      fail('source-to-object proof section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(objectElf, objectSections[0]));
    return { owner, section: objectSections[0], bytes };
  });
  for (const [ownerIndex, record] of objectOwnerSections.entries()) {
    const expectedSymbol = ownerIndex === 0 ? target.symbol : record.owner.symbol;
    const expectedBinding = ownerIndex === 0 && target.isLocalFunction ? 0 : 1;
    const ownerSymbols = objectElf.symbols.filter((symbol) => symbol.name === expectedSymbol
      && (!(ownerIndex === 0 && target.isLocalFunction) || symbol.sectionIndex === record.section.index));
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (ownerSymbols.length !== 1 || ownerSymbols[0].value !== 0 || ownerSymbols[0].size !== expectedSize
        || ownerSymbols[0].binding !== expectedBinding || ownerSymbols[0].symbolType !== 2
        || ownerSymbols[0].sectionIndex !== record.section.index) {
      fail('source-to-object proof owner symbol drift: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const objectText = Buffer.concat(objectOwnerSections.map((record) => record.bytes));
  const objectTextFunctions = verifyCompilerTextFunctions(
    objectElf,
    target,
    objectOwnerSections[0].section,
  );
  const allRelocations = rawRelocationRecords(objectElf);
  const loadRelocationSections = new Set(targetTextOwners(target).map((owner) => '.rel' + textContract.inputSection(target, owner.sectionName)));
  const rawLoadRelevant = allRelocations.filter((record) => loadRelocationSections.has(record.section));
  const normalizedLoadRelevant = relocationRecords(objectElf, textContract.inputTarget(target));
  if (!sameJson(normalizedLoadRelevant, target.expectedRelocations)) {
    fail('source-to-object load-relevant relocation drift: ' + target.symbol);
  }
  if (directObject) verifyIdoTrailingZeroBytes(objectElf, target, objectOwnerSections[0].section, normalizedLoadRelevant);
  const rawComparison = compareLinkedTargetBytes(target, linkedElf, canonicalBaserom);
  const linkedTextSections = linkedElf.sections.filter((section) => section.name === target.sectionName);
  if (linkedTextSections.length !== 1) fail('source-to-object linked text owner drift: ' + target.symbol);
  const linkedTextFunctions = verifyCompilerTextFunctions(linkedElf, target, linkedTextSections[0], true);
  const auxiliaryProofs = (target.auxiliarySections || []).map((auxiliary) => {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      objectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' proof object',
    );
    const linkedObjectEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' linked proof object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const relocationSection = '.rel' + auxiliaryInputSection(auxiliary);
    loadRelocationSections.add(relocationSection);
    const rawRelocations = allRelocations.filter((record) => record.section === relocationSection);
    const normalizedRelocations = sourceEvidence.relocations;
    const linkedComparison = compareLinkedAuxiliaryBytes(target, auxiliary, linkedElf, canonicalBaserom);
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      normalizedRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source-object proof',
      linkedComparison.linkedBytes,
    );
    if (sha256Buffer(bytes) !== auxiliary.expectedObjectSha256
        || !sameJson(normalizedRelocations, auxiliary.expectedRelocations)
        || !linkedObjectEvidence.bytes.equals(bytes)
        || !sameJson(linkedObjectEvidence.relocations, normalizedRelocations)
        || linkedComparison.linkedSha256 !== auxiliary.expectedLinkedSha256
        || linkedComparison.expectedSha256 !== auxiliary.expectedLinkedSha256
        || linkedComparison.rawBytesExact !== true) {
      fail('source-to-object auxiliary evidence drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    return {
      kind: auxiliary.kind,
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      sectionType: auxiliary.sectionType,
      sectionFlags: auxiliary.sectionFlags,
      alignment: auxiliary.alignment,
      objectBytes: bytes.length,
      objectSha256: sha256Buffer(bytes),
      acceptedObjectSha256: auxiliary.expectedObjectSha256,
      entryBytes: paddingEvidence.entryBytes,
      trailingPaddingBytes: paddingEvidence.trailingPaddingBytes,
      trailingPaddingSha256: paddingEvidence.trailingPaddingSha256,
      acceptedTrailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      loadRelevantRelocationsRaw: rawRelocations,
      loadRelevantRelocationsNormalized: normalizedRelocations,
      acceptedLoadRelevantRelocations: auxiliary.expectedRelocations,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
        linkedObjectSection: {
          sectionType: auxiliary.sectionType,
          sectionFlags: auxiliary.sectionFlags,
          alignment: linkedObjectEvidence.section.alignment,
          bytes: linkedObjectEvidence.bytes.length,
          sha256: sha256Buffer(linkedObjectEvidence.bytes),
          loadRelevantRelocationsNormalized: linkedObjectEvidence.relocations,
        },
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
      finalPlacement: {
        romStart: auxiliary.romStart,
        romEndExclusive: auxiliary.romEndExclusive,
        vramStart: auxiliary.vramStart,
        vramEndExclusive: auxiliary.vramEndExclusive,
        bytes: auxiliary.bytes,
        entryBytes: auxiliary.entryBytes,
        trailingPaddingBytes: auxiliary.trailingPaddingBytes,
        ownerRowIndex: auxiliary.ownerRowIndex,
        ownerSection: auxiliary.outputSection,
        ownerSectionBytes: auxiliary.ownerSectionBytes,
        ownerSymbol: auxiliary.ownerSymbol,
        ownerSymbolVram: hex(auxiliary.ownerSymbolVram),
        ...(auxiliary.preservedInteriorBefore ? {
          retainedInteriorBefore: verifyInteriorArtifacts(target, auxiliary, output, canonicalBaserom, linkedElf),
        } : {}),
        ...(auxiliary.preservedPrefix ? {
          retainedPrefix: {
            inputSection: auxiliary.ownerPrefixSection,
            sectionType: 'SHT_PROGBITS',
            sectionFlags: ['SHF_ALLOC'],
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
      },
      linkedSha256: linkedComparison.linkedSha256,
      expectedLinkedSha256: auxiliary.expectedLinkedSha256,
      rawBytesExact: linkedComparison.rawBytesExact,
    };
  });
  const ancillary = allRelocations.filter((record) => !loadRelocationSections.has(record.section)
    && !(target.compilationGroup && target.compilationGroup.owners.some(owner => record.section === '.rel' + owner.sectionName))
    && !(compilationGroups.readonlyProducer(target.compilationGroup) && target.compilationGroup.auxiliary.sections.some(section => record.section === '.rel' + section.outputSection))
    && !(target.translationUnit && (target.translationUnit.owners.some(owner => record.section === '.rel' + owner.sectionName)
      || target.translationUnit.auxiliaries.some(entry => record.section === '.rel' + entry.inputSection)
      || (target.translationUnit.rodataOwners || []).some(owner => record.section === '.rel' + owner.sectionName)
      || (target.translationUnit.dataOwners || []).some(owner => record.section === '.rel' + owner.sectionName))));
  const basePermittedAdjustment = auxiliaryProofs.length === 0
    ? 'replace the sole .text directive with the accepted target section directive'
    : auxiliaryProofs.some((auxiliary) => Array.isArray(auxiliary.compilerOccurrences))
      ? 'assign each ordered .text region and repeated contracted .rodata occurrence to their accepted logical output sections'
      : 'assign the two .text regions and sole contracted .rodata region to their accepted output sections';
  const sourceObjectPrefixSelections = auxiliaryProofs.filter((auxiliary) => auxiliary.sourceObjectPrefix).length;
  const linkContext = sharedLinkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const proof = {
    ...textContract.recordsForTarget(target, output, linkContext),
    schemaVersion: 4,
    kind: 'ob64-source-to-object-load-evidence',
    target: {
      ...(target.auxiliaryProjection ? { auxiliaryProjection: target.auxiliaryProjection } : {}),
      ...(target.retainedLiteralReferences ? { retainedLiteralReferences: target.retainedLiteralReferences } : {}),
      symbol: target.symbol,
      sectionName: target.sectionName,
      ownerSections: targetTextOwners(target).map((owner) => owner.sectionName),
      source: target.source,
      sourceBytes: classification.sourceBytes,
      sourceSha256: target.sourceSha256,
      dependencies: classification.dependencies,
      compilationInput: classification.compilationInput,
      sourceClass: classification.class,
      sourcePolicyDigest: classification.digest,
      relocationContractSource: target.relocationContractSource,
    },
    toolchain: {
      compiler: proofCompilerRecord(phase8, target),
      preprocessor: classification.preprocessor,
      assembler: directObject ? null : phase8.toolchain.identity,
    },
    assemblyContract: {
      compilerAssemblyRewritten: false,
      permittedAdjustment: target.translationUnit
        ? (directObject
          ? 'direct compiler ELF object for translation unit; remove .mdebug and rename .text to the TU text section; split accepted member text owners; remove .reginfo and .options for linkage'
          : target.translationUnit.trailingNativeTextTail
            ? 'preserve native .text for trailing alignment (and assign contracted pure .rodata switch tables); split accepted member text owners without rewriting instructions'
            : 'assign translation-unit .text (and contracted .rodata switch tables) to TU sections; split accepted member text owners without rewriting instructions')
        : directObject ? 'direct compiler ELF object; remove .mdebug and rename .text to the accepted target section; remove .reginfo and .options for linkage'
        : auxiliaryProjection.contiguousSplitMode(target.auxiliaryProjection) ? 'assign native .text to the accepted target section; project one untouched native .rodata across contiguous accepted auxiliary owners'
        : auxiliaryProjection.occurrenceMode(target.auxiliaryProjection) ? 'assign native sections; project exact readonly occurrences with derived local anchors and paired symbol retargeting; preserve instruction and addend bytes'
        : target.auxiliaryProjection?.schemaVersion === 3 ? 'none in compiler assembly; project fixed read-only rows and omit authenticated unowned native terminal text alignment'
        : target.atomicText ? (target.auxiliaryProjection
          ? 'assign complete compiler text to one atomic owner union at alignment four; project authentic read-only occurrence bundles and their native alignment zeros to complete original rows; preserve non-function boundary markers'
          : 'assign complete compiler text to one atomic owner union at alignment four; preserve non-function boundary markers')
        : target.auxiliaryProjection ? 'assign native compiler occurrences to the first auxiliary anchor; project complete payload rows while retaining original ASM padding'
        : target.nativeTextTail || target.compilationGroup ? 'none; untouched native compiler assembly'
        : sourceObjectPrefixSelections > 0
          ? basePermittedAdjustment + '; authenticate the complete aligned auxiliary source-object section and select only its declared zero-offset prefix for linkage'
          : basePermittedAdjustment,
      ...(physicalInterface(target)?{physicalInterfaceDerivation:1}:{}),
      ...(multiOwnerPhysicalInterface(target) ? { multiOwnerPhysicalInterfaceDerivation: 'split-then-append' } : {}),
      auxiliarySectionCount: auxiliaryProofs.length,
      ...(target.auxiliaryProjection ? { auxiliaryProjection: true } : {}),
      ...(sourceObjectPrefixSelections > 0 ? { sourceObjectPrefixSelections } : {}),
      relocatableContainerSplit: Boolean(target.translationUnit) || Boolean(target.auxiliaryProjection) || Boolean(target.compilationGroup) || targetTextOwners(target).length > 1,
      splitInstructionBytesRewritten: false,
      classifiedBytesAreCompilerInput: true,
    },
    artifacts: {
      compilationInput: compilerInputArtifact,
      compilerAssembly: compilerArtifact,
      sectionAdjustedAssembly: sectionArtifact,
      ...(directObject ? { rawCompilerObject: rawCompilerObjectArtifact } : {}),
      assemblerObject: assemblerArtifact,
      object: objectArtifact,
      linkedObjectAfterAncillaryRemoval: linkedObjectArtifact,
    },
    finalObject: {
      sectionName: target.sectionName,
      textOwners: objectOwnerSections.map((record) => ({
        sectionName: record.owner.sectionName,
        logicalOffset: record.owner.logicalOffset,
        bytes: record.bytes.length,
        sha256: sha256Buffer(record.bytes),
      })),
      textBytes: objectText.length,
      textSha256: sha256Buffer(objectText),
      compilerTextFunctions: objectTextFunctions,
      loadRelevantRelocationsRaw: rawLoadRelevant,
      loadRelevantRelocationsNormalized: normalizedLoadRelevant,
      acceptedLoadRelevantRelocations: target.expectedRelocations,
      auxiliarySections: auxiliaryProofs,
      ancillaryDiscardedRelocations: ancillary,
      legacyPdrRelocationsRetired: target.legacyAncillaryRelocations,
      linkedAncillarySectionsRemoved: directObject ? ['.mdebug', '.reginfo', '.options'] : ['.reginfo', '.pdr', '.comment', '.note'],
    },
    finalTarget: {
      path: 'phase8.elf',
      sectionName: target.sectionName,
      textOwners: rawComparison.owners.map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        linkedSha256: owner.linkedSha256,
        expectedSha256: owner.expectedSha256,
        rawBytesExact: owner.rawBytesExact,
      })),
      romStart: target.romStart,
      romEndExclusive: target.romEndExclusive,
      vramStart: target.vramStart,
      bytes: target.bytes,
      linkedSha256: rawComparison.linkedTargetSha256,
      expectedSha256: rawComparison.expectedTargetSha256,
      rawBytesExact: rawComparison.rawBytesExact,
      compilerTextFunctions: linkedTextFunctions,
      auxiliarySections: auxiliaryProofs.map((auxiliary) => ({
        compilerSection: auxiliary.compilerSection,
        outputSection: auxiliary.outputSection,
        ...auxiliary.finalPlacement,
        linkedSha256: auxiliary.linkedSha256,
        expectedLinkedSha256: auxiliary.expectedLinkedSha256,
        rawBytesExact: auxiliary.rawBytesExact,
      })),
    },
  };
  const proofBytes = Buffer.from(`${JSON.stringify(proof, null, 2)}\n`, 'utf8');
  if (target.atomicText) atomic.registerProofContext(phase8,target,output,proof);
  compilationGroups.registerBundleProofContext(phase8, target, output, classification, canonicalBaserom, proof);
  if (!sharedLinkContext) textContract.finishLinkContext(linkContext);
  return { proof, proofBytes, rawComparison };
}

function writeSourceObjectProofs(phase8, options) {
  const output = path.resolve(options.output);
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, options.sourcePolicy, { verifiedPass });
  if (!(options.compiled instanceof Map) || options.compiled.size !== phase8.targets.length) {
    fail('compiled target census is missing before source-to-object proof generation');
  }
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofs = new Map();
  const nativeContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const proofOptions = { verifiedPass };
  for (const target of phase8.targets.filter(value => value.nativeTextTail && !value.translationUnit)) {
    textContract.recordsForTarget(target, output, nativeContext);
  }
  for (const target of phase8.targets) {
    const compiled = options.compiled.get(target.symbol);
    const classification = classificationBySymbol.get(target.symbol);
    if (!compiled || compiled.sourceClass !== classification.class || compiled.sourcePolicyDigest !== classification.digest) {
      fail('compiled target classification provenance drift: ' + target.symbol);
    }
    const derived = deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, nativeContext, proofOptions);
    const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
    const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
    textContract.validateRecords(derived.proof, { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence }, 'compile/proof equality');
    fs.writeFileSync(proofFile, derived.proofBytes);
    const record = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
    proofs.set(target.symbol, record);
    compiled.sourceObjectProofRelative = record.path;
    compiled.sourceObjectProofBytes = record.bytes;
    compiled.sourceObjectProofSha256 = record.sha256;
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(nativeContext);
  return proofs;
}

async function writeSourceObjectProofsAsync(phase8, options) {
  const output = path.resolve(options.output);
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, options.sourcePolicy, { verifiedPass });
  if (!(options.compiled instanceof Map) || options.compiled.size !== phase8.targets.length) {
    fail('compiled target census is missing before source-to-object proof generation');
  }
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const nativeContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  preparedLink.assertContext(nativeContext, output);
  if (nativeContext.elf !== linkedElf || nativeContext.canonicalBaserom !== canonicalBaserom) {
    fail('shared source proof link inputs differ');
  }
  const proofOptions = { verifiedPass };
  const targetSnapshots = phase8.targets.map((target) => ({
    target,
    symbol: target.symbol,
    source: target.source,
    sourceSha256: target.sourceSha256,
    textContractSha256: textContract.hash(textContract.resolveTextContract(target)),
  }));
  const eligibleItems = [];
  const ineligibleTargets = [];
  for (const { target } of targetSnapshots) {
    const compiled = options.compiled.get(target.symbol);
    const classification = classificationBySymbol.get(target.symbol);
    if (!compiled || compiled.sourceClass !== classification.class || compiled.sourcePolicyDigest !== classification.digest) {
      fail('compiled target classification provenance drift: ' + target.symbol);
    }
    if (isProofWorkerEligible(target)) {
      eligibleItems.push({
        target: cloneWorkerTarget(target),
        classification,
        compilationInputBytes: compilationInputBytes(classification),
        compiled: { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence },
      });
    } else {
      ineligibleTargets.push(target);
    }
  }
  const workerCount = defaultProofWorkerCount(eligibleItems.length, options);
  const useWorkers = eligibleItems.length > 0 && workerCount > 1 && (eligibleItems.length >= 8 || options.forceWorkers);
  const workerPromise = useWorkers
    ? runProofWorkers(
      'write-proofs',
      eligibleItems.map((item) => item.target.symbol),
      buildWorkerShards(eligibleItems, workerCount, 'items'),
      {
        output,
        phase8Meta: { config: { compiler: phase8.config.compiler }, toolchain: { identity: phase8.toolchain.identity } },
        baserom: canonicalBaserom,
        expectedRomSha256: sha256Buffer(canonicalBaserom),
        expectedElfSha256: nativeContext.elfSha256,
        expectedMapSha256: nativeContext.mapSha256,
      },
      options,
    )
    : Promise.resolve(new Map());
  workerPromise.catch(() => {});

  const mainResults = new Map();
  const mainTargets = useWorkers ? ineligibleTargets : phase8.targets;
  const { withCanonicalRoot } = require('../current_workflow');
  try {
    withCanonicalRoot(output, () => {
      for (const target of mainTargets) {
        const compiled = options.compiled.get(target.symbol);
        const classification = classificationBySymbol.get(target.symbol);
        const derived = deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, nativeContext, proofOptions);
        const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
        const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
        textContract.validateRecords(derived.proof, { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence }, 'compile/proof equality');
        fs.writeFileSync(proofFile, derived.proofBytes);
        mainResults.set(target.symbol, {
          symbol: target.symbol,
          record: { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) },
          representation: {
            textContract: derived.proof.textContract,
            objectEvidence: derived.proof.objectEvidence,
            linkEvidence: derived.proof.linkEvidence,
          },
        });
      }
    });
  } catch (error) {
    await workerPromise.catch(() => {});
    throw error;
  }

  const workerResults = await workerPromise;
  if (phase8.targets.length !== targetSnapshots.length) fail('source-to-object proof generation target census drift');
  const proofs = new Map();
  const representationsBySymbol = new Map();
  for (let i = 0; i < targetSnapshots.length; i += 1) {
    const snap = targetSnapshots[i];
    const currentTarget = phase8.targets[i];
    if (currentTarget !== snap.target || currentTarget.symbol !== snap.symbol
        || currentTarget.source !== snap.source || currentTarget.sourceSha256 !== snap.sourceSha256
        || textContract.hash(textContract.resolveTextContract(currentTarget)) !== snap.textContractSha256) {
      fail('source-to-object proof generation target mutated during execution: ' + snap.symbol);
    }
    const inMain = mainResults.has(snap.symbol);
    const inWorker = workerResults.has(snap.symbol);
    if (inMain === inWorker) fail('source-to-object proof generation target census drift: ' + snap.symbol);
    const entry = inMain ? mainResults.get(snap.symbol) : workerResults.get(snap.symbol);
    if (textContract.hash(entry.representation.textContract) !== snap.textContractSha256) {
      fail('source-to-object proof generation representation contract drift: ' + snap.symbol);
    }
    proofs.set(snap.symbol, entry.record);
    representationsBySymbol.set(snap.symbol, {
      target: snap.target,
      source: snap.source,
      sourceSha256: snap.sourceSha256,
      textContractSha256: snap.textContractSha256,
      representation: entry.representation,
    });
    const compiled = options.compiled.get(snap.symbol);
    compiled.sourceObjectProofRelative = entry.record.path;
    compiled.sourceObjectProofBytes = entry.record.bytes;
    compiled.sourceObjectProofSha256 = entry.record.sha256;
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (options.linkContext) {
    constructionRepresentations.set(proofs, {
      phase8,
      output,
      linkContext: nativeContext,
      bySymbol: representationsBySymbol,
    });
  } else {
    textContract.finishLinkContext(nativeContext);
  }
  return proofs;
}

function validateSourceObjectProofBytes(actualBytes, expectedBytes) {
  if (!Buffer.isBuffer(actualBytes) || !Buffer.isBuffer(expectedBytes)) fail('source-to-object proof validation requires byte buffers');
  let actual;
  try {
    actual = JSON.parse(actualBytes.toString('utf8'));
  } catch (_) {
    fail('source-to-object proof is not valid JSON');
  }
  if (!actual || actual.schemaVersion !== 4 || actual.kind !== 'ob64-source-to-object-load-evidence'
      || !actual.textContract || !actual.objectEvidence || !actual.linkEvidence
      || !actual.target || !actual.toolchain || !actual.assemblyContract || !actual.artifacts
      || !actual.finalObject || !actual.finalTarget || actual.assemblyContract.compilerAssemblyRewritten !== false
      || actual.assemblyContract.classifiedBytesAreCompilerInput !== true
      || !actual.target.compilationInput || !Array.isArray(actual.target.dependencies)
      || !actual.toolchain.preprocessor || !actual.artifacts.compilationInput
      || !Number.isInteger(actual.assemblyContract.auxiliarySectionCount)
      || typeof actual.assemblyContract.relocatableContainerSplit !== 'boolean'
      || actual.assemblyContract.splitInstructionBytesRewritten !== false
      || !Array.isArray(actual.target.ownerSections)
      || !Array.isArray(actual.finalObject.textOwners)
      || !Array.isArray(actual.finalTarget.textOwners)
      || !Array.isArray(actual.finalObject.auxiliarySections)
      || !Array.isArray(actual.finalTarget.auxiliarySections)
      || Object.prototype.hasOwnProperty.call(actual.assemblyContract, 'adapterApplied')) {
    fail('source-to-object proof schema drift');
  }
  compilationGroups.validateFunctionGroupProof(actual);
  compilationGroups.validateComposedProof(actual);

  atomic.validateProof(actual);
  literals.validateProof(actual);
  translationUnits.validateProof(actual);
  if (actual.objectEvidence.schemaVersion === 26 || actual.objectEvidence.assemblyMode === 'direct-compiler-object') {
    if (actual.objectEvidence.schemaVersion !== 26
        || actual.objectEvidence.assemblyMode !== 'direct-compiler-object'
        || actual.toolchain?.compiler?.pipeline !== 'ido-direct-object'
        || actual.artifacts.compilerAssembly !== null
        || actual.artifacts.sectionAdjustedAssembly !== null
        || !actual.artifacts.rawCompilerObject
        || !isDeepStrictEqual(actual.artifacts.rawCompilerObject, actual.objectEvidence.artifacts?.rawCompilerObject)) {
      fail('source-to-object direct-compiler-object proof schema drift');
    }
  }
  const projected = actual.target.auxiliaryProjection;
  const projectionEvidence = actual.objectEvidence.auxiliaryProjection;
  if (projected || projectionEvidence || actual.assemblyContract.auxiliaryProjection || [4, 6, 8, 17, 25].includes(actual.objectEvidence.schemaVersion)) {
    const occurrenceProjection = auxiliaryProjection.occurrenceMode(projected);
    const contiguousSplitProjection = auxiliaryProjection.contiguousSplitMode(projected);
    const bundleProjection = projected?.schemaVersion === 4;
    const paddedProjection = projected?.schemaVersion === 2 || bundleProjection;
    const nativeFunctionsProjection = projected?.schemaVersion === 3;
    const projectionKeys = ['schemaVersion', 'contract', 'retained', 'implementationSha256',
      'nativeSections', 'nativeSymbols', 'nativeRelocationSections', 'nativeObjectSha256',
      'projectedObjectSha256', 'nativeSectionSha256', 'nativeRelocations', 'references',
      'payloadBytes', 'checkOnlyBytes', ...(paddedProjection || contiguousSplitProjection ? ['payloadSlices'] : []), ...(nativeFunctionsProjection ? ['nativeText'] : []), ...(occurrenceProjection ? ['occurrence'] : [])];
    const projectionHashes = ['implementationSha256', 'nativeObjectSha256', 'projectedObjectSha256', 'nativeSectionSha256'];
    if (!projected || ![1, 2, 3, 4, 6, 7].includes(projected.schemaVersion) || actual.assemblyContract.auxiliaryProjection !== true
        || actual.objectEvidence.schemaVersion !== (contiguousSplitProjection ? 25 : occurrenceProjection ? 17 : bundleProjection ? 11 : nativeFunctionsProjection ? 8 : paddedProjection ? 6 : 4)
        || !textContract.exactKeys(projectionEvidence, projectionKeys) || projectionEvidence.schemaVersion !== projected.schemaVersion
        || projectionHashes.some(key => typeof projectionEvidence[key] !== 'string' || !/^[0-9A-F]{64}$/.test(projectionEvidence[key]))
        || !isDeepStrictEqual(projected, projectionEvidence.contract)
        || !Array.isArray(projectionEvidence.nativeRelocations) || !Array.isArray(projectionEvidence.references)
        || !Array.isArray(projectionEvidence.retained) || !Array.isArray(projectionEvidence.nativeSections)
        || !Array.isArray(projectionEvidence.nativeSymbols) || !Array.isArray(projectionEvidence.nativeRelocationSections)
        || !actual.artifacts.assemblerObject || !actual.artifacts.object || !actual.objectEvidence.artifacts
        || projectionEvidence.nativeObjectSha256 !== actual.artifacts.assemblerObject.sha256
        || projectionEvidence.projectedObjectSha256 !== actual.artifacts.object.sha256
        || projectionEvidence.nativeSectionSha256 !== projected.expectedObjectSha256
        || !isDeepStrictEqual(actual.artifacts.assemblerObject, actual.objectEvidence.artifacts.unsplitAssemblerObject)
        || !isDeepStrictEqual(actual.artifacts.object, actual.objectEvidence.artifacts.rawObject)
        || !Array.isArray(actual.linkEvidence.auxiliaryProjectionRetained)
        || actual.assemblyContract.relocatableContainerSplit !== true
        || projectionEvidence.payloadBytes !== actual.finalObject.auxiliarySections.reduce((sum, row) => sum + row.objectBytes, 0)
        || projectionEvidence.payloadBytes + projectionEvidence.checkOnlyBytes !== projected.bytes) {
      fail('source-to-object auxiliary projection evidence schema drift');
    }
    if(occurrenceProjection) auxiliaryProjection.validateOccurrenceProof(actual);
    auxiliaryProjection.validateRetainedProof(actual);
    if (nativeFunctionsProjection) {
      const native = projectionEvidence.nativeText;
      if (!textContract.exactKeys(native, ['bytes', 'alignment', 'outputAlignment', 'terminal', 'nativeSha256', 'projectedSha256', 'functions', 'tableAttribution'])
          || !isDeepStrictEqual({ bytes: native.bytes, alignment: native.alignment, outputAlignment: native.outputAlignment, terminal: native.terminal }, projected.nativeText)
          || !/^[A-F0-9]{64}$/.test(native.nativeSha256) || !/^[A-F0-9]{64}$/.test(native.projectedSha256)
          || native.projectedSha256 !== actual.finalObject.textSha256
          || !Array.isArray(native.functions)
          || !isDeepStrictEqual(native.functions.map(({ offsetNumber, ...fn }) => ({ ...fn, value: fn.offset })), actual.finalObject.compilerTextFunctions)
          || !isDeepStrictEqual(native.tableAttribution, projected.segments.filter(s => s.kind === 'payload').map(s => ({ outputSection: s.outputSection, dispatchSymbol: s.dispatchSymbol })))) fail('native text projection proof drift');
    }
    if (contiguousSplitProjection) {
      const rows = actual.finalObject.auxiliarySections;
      const tables = projected.segments;
      const slices = projectionEvidence.payloadSlices;
      if (!Array.isArray(slices) || slices.length !== tables.length || slices.length !== rows.length) fail('contiguous split projection slice census');
      for (const [index, slice] of slices.entries()) {
        const row = rows[index], table = tables[index];
        if (!textContract.exactKeys(slice, ['outputSection', 'offset', 'bytes', 'entryBytes', 'nativeSha256'])
            || slice.outputSection !== table.outputSection || slice.outputSection !== row.outputSection
            || slice.offset !== table.offset || slice.bytes !== table.bytes || slice.bytes !== row.objectBytes
            || !Number.isSafeInteger(slice.entryBytes) || slice.entryBytes < 0 || slice.entryBytes % 4
            || slice.entryBytes !== row.entryBytes || slice.nativeSha256 !== row.objectSha256) {
          fail('contiguous split projection slice proof drift');
        }
      }
    }
    if (paddedProjection) {
      const rows = actual.finalObject.auxiliarySections;
      const tables = projected.segments.filter(segment => segment.kind === 'payload');
      const slices = projectionEvidence.payloadSlices;
      if (!Array.isArray(slices) || slices.length !== tables.length || slices.length !== rows.length) fail('padded projection slice census');
      for (const [index, slice] of slices.entries()) {
        const row = rows[index], table = tables[index];
        if (!textContract.exactKeys(slice, ['outputSection', 'offset', 'bytes', 'entryBytes', 'paddingBytes', 'nativeSha256', 'paddingSha256'])
            || slice.outputSection !== table.outputSection || slice.outputSection !== row.outputSection
            || slice.offset !== table.offset || slice.bytes !== table.bytes || slice.bytes !== row.objectBytes
            || !Number.isSafeInteger(slice.entryBytes) || slice.entryBytes <= 0 || slice.entryBytes % 4
            || slice.entryBytes !== row.entryBytes || slice.paddingBytes !== row.trailingPaddingBytes
            || slice.bytes !== slice.entryBytes + slice.paddingBytes || !Number.isSafeInteger(slice.paddingBytes) || slice.paddingBytes < 0
            || slice.paddingBytes >= projected.alignment
            || (slice.paddingBytes && slice.paddingBytes !== (projected.alignment - slice.entryBytes % projected.alignment) % projected.alignment)
            || (!bundleProjection && index === slices.length - 1 && slice.paddingBytes !== 0)
            || slice.nativeSha256 !== row.objectSha256 || slice.nativeSha256 !== row.acceptedObjectSha256
            || !/^[0-9A-F]{64}$/.test(slice.nativeSha256)
            || slice.paddingSha256 !== sha256Buffer(Buffer.alloc(slice.paddingBytes))
            || slice.paddingSha256 !== row.trailingPaddingSha256 || slice.paddingSha256 !== row.acceptedTrailingPaddingSha256) fail('padded projection native slice binding');
      }
    }
  }
  const selectedAuxiliary = actual.finalObject.auxiliarySections.filter((record) => (
    record && Object.prototype.hasOwnProperty.call(record, 'sourceObjectPrefix')
  ));
  const hasSelectionCount = Object.prototype.hasOwnProperty.call(
    actual.assemblyContract,
    'sourceObjectPrefixSelections',
  );
  if ((selectedAuxiliary.length === 0 && hasSelectionCount)
      || (selectedAuxiliary.length > 0 && (
        !hasSelectionCount
        || actual.assemblyContract.sourceObjectPrefixSelections !== selectedAuxiliary.length
        || selectedAuxiliary.some((record) => (
          !record.sourceObjectPrefix
          || (Object.prototype.hasOwnProperty.call(record.sourceObjectPrefix, 'discardedTerminalAlignment')
            && record.sourceObjectPrefix.discardedTerminalAlignment !== true)
          || record.sourceObjectPrefix.prefixOffset !== '0x00000000'
          || record.sourceObjectPrefix.prefixBytes !== record.objectBytes
          || record.sourceObjectPrefix.trailingPaddingOffset
            !== `0x${record.objectBytes.toString(16).toUpperCase().padStart(8, '0')}`
          || record.sourceObjectPrefix.bytes
            !== record.objectBytes + record.sourceObjectPrefix.trailingPaddingBytes
          || record.sourceObjectPrefix.relocationsWithinPrefix !== true
          || !record.linkedObjectSection
          || record.linkedObjectSection.bytes !== record.objectBytes
          || record.linkedObjectSection.sha256 !== record.objectSha256
        ))
      ))) {
    fail('source-to-object proof prefix-selection schema drift');
  }
  if (!actualBytes.equals(expectedBytes)) fail('source-to-object proof differs from independent reconstruction');
  return actual;
}

function verifySourceObjectProofs(phase8, options) {
  const output = path.resolve(options.output);
  const sourcePolicy = options.sourcePolicy || classifyTargetSources(phase8.targets, { profile: options.profile });
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, sourcePolicy, { verifiedPass });
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofLinkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const records = [];
  const representations = new Map();
  const layout = readJson(path.join(output, 'layout.json'));
  const members = compilationGroups.manifestMembers(readJson(path.join(output, 'objects/manifest.json')).linkedObjects, phase8);
  const layoutTargetBySymbol = new Map();
  for (const record of layout.phase8MatchingCTargets || []) {
    if (!layoutTargetBySymbol.has(record.symbol)) layoutTargetBySymbol.set(record.symbol, record);
  }
  const memberBySymbol = new Map();
  for (const record of members) {
    if (record.ownerKind === 'matching-c-target' && !memberBySymbol.has(record.targetSymbol)) memberBySymbol.set(record.targetSymbol, record);
  }
  for (const target of phase8.targets) {
    const classification = classificationBySymbol.get(target.symbol);
    const derive = () => deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, proofLinkContext, { verifiedPass });
    const derived = options.profile ? options.profile.measure(targetStage('source-proof', target.symbol), derive) : derive();
    const representation = { textContract: derived.proof.textContract, objectEvidence: derived.proof.objectEvidence, linkEvidence: derived.proof.linkEvidence };
    textContract.validateRecords(layoutTargetBySymbol.get(target.symbol), representation, 'layout');
    textContract.validateRecords(memberBySymbol.get(target.symbol),
      { textContract: representation.textContract, objectEvidence: representation.objectEvidence }, 'manifest');
    representations.set(target.symbol, { representationSha256: textContract.representationDigest(representation),
      objectRepresentationSha256: textContract.representationDigest(representation, false) });
    const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
    const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
    if (!fs.existsSync(proofFile)) fail('source-to-object proof is missing: ' + target.symbol);
    const descriptor = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
    if (activeIndependentProof) fail('nested independent proof scope');
    activeIndependentProof = { phase8, target, output, classificationDigest: classification.digest, bytes: Buffer.from(derived.proofBytes) };
    try {
      textContract.withSourceObjectProof(output, target, { ...derived.proof.target, proof: descriptor }, (proof, bytes) => {
        validateSourceObjectProofBytes(bytes, derived.proofBytes);
        textContract.validateRecords(proof, representation, 'derived proof');
      });
    } finally { activeIndependentProof = null; }
    records.push({
      symbol: target.symbol,
      sourceClass: classification.class,
      sourcePolicyDigest: classification.digest,
      compilationInput: classification.compilationInput,
      dependencies: classification.dependencies,
      compilerAssemblyRewritten: false,
      auxiliarySections: derived.proof.finalObject.auxiliarySections.length,
      loadRelevantRelocations: derived.proof.finalObject.loadRelevantRelocationsNormalized.length
        + derived.proof.finalObject.auxiliarySections.reduce((sum, auxiliary) => (
          sum + auxiliary.loadRelevantRelocationsNormalized.length
        ), 0),
      relocationContractSource: target.relocationContractSource,
      ancillaryRelocations: derived.proof.finalObject.ancillaryDiscardedRelocations.length,
      retiredPdrRelocations: target.legacyAncillaryRelocations.length,
      proof: { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) },
    });
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(proofLinkContext);
  const result = {
    identity: phase8.toolchain.identity,
    sourcePolicy: {
      config: { path: normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH)), sha256: sha256File(POLICY_CONFIG_PATH) },
      preprocessor: sourcePolicy.preprocessor,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
    },
    counts: {
      proofTargets: records.length,
      pureTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.PURE_C).length,
      hybridTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.HYBRID_C).length,
      compilerAssemblyRewrites: 0,
      auxiliarySections: records.reduce((sum, record) => sum + record.auxiliarySections, 0),
      loadRelevantRelocations: records.reduce((sum, record) => sum + record.loadRelevantRelocations, 0),
      ancillaryRelocations: records.reduce((sum, record) => sum + record.ancillaryRelocations, 0),
      retiredPdrRelocations: records.reduce((sum, record) => sum + record.retiredPdrRelocations, 0),
    },
    targets: records,
  };
  verifiedSourceProofs.set(result, { phase8, output, representations });
  return result;
}

async function verifySourceObjectProofsAsync(phase8, options) {
  const output = path.resolve(options.output);
  const sourcePolicy = options.sourcePolicy || await classifyTargetSourcesAsync(phase8.targets, { profile: options.profile });
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, sourcePolicy, { verifiedPass });
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofLinkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  preparedLink.assertContext(proofLinkContext, output);
  if (proofLinkContext.elf !== linkedElf || proofLinkContext.canonicalBaserom !== canonicalBaserom) {
    fail('shared source proof link inputs differ');
  }
  const { withCanonicalRoot, confinedArtifactContents } = require('../current_workflow');

  const { layoutArtifact, manifestArtifact, layoutTargetBySymbol, memberBySymbol } = withCanonicalRoot(output, () => {
    const layoutArt = confinedArtifactContents(output, 'layout.json', 'Phase 8 layout');
    const manifestArt = confinedArtifactContents(output, 'objects/manifest.json', 'Phase 8 object manifest');
    const layout = JSON.parse(layoutArt.contents.toString('utf8'));
    const members = compilationGroups.manifestMembers(JSON.parse(manifestArt.contents.toString('utf8')).linkedObjects, phase8);
    const layoutMap = new Map();
    for (const record of layout.phase8MatchingCTargets || []) {
      if (!layoutMap.has(record.symbol)) layoutMap.set(record.symbol, record);
    }
    const memberMap = new Map();
    for (const record of members) {
      if (record.ownerKind === 'matching-c-target' && !memberMap.has(record.targetSymbol)) memberMap.set(record.targetSymbol, record);
    }
    return { layoutArtifact: layoutArt, manifestArtifact: manifestArt, layoutTargetBySymbol: layoutMap, memberBySymbol: memberMap };
  });

  const eligibleItems = [];
  const ineligibleTargets = [];
  for (const target of phase8.targets) {
    const classification = classificationBySymbol.get(target.symbol);
    if (isProofWorkerEligible(target)) {
      eligibleItems.push({
        target: cloneWorkerTarget(target),
        classification,
        compilationInputBytes: compilationInputBytes(classification),
      });
    } else {
      ineligibleTargets.push(target);
    }
  }
  const workerCount = defaultProofWorkerCount(eligibleItems.length, options);
  const useWorkers = eligibleItems.length > 0 && workerCount > 1 && (eligibleItems.length >= 8 || options.forceWorkers);
  const workerPromise = useWorkers
    ? runProofWorkers(
      'verify-proofs',
      eligibleItems.map((item) => item.target.symbol),
      buildWorkerShards(eligibleItems, workerCount, 'items'),
      {
        output,
        phase8Meta: { config: { compiler: phase8.config.compiler }, toolchain: { identity: phase8.toolchain.identity } },
        baserom: canonicalBaserom,
        expectedRomSha256: sha256Buffer(canonicalBaserom),
        expectedElfSha256: proofLinkContext.elfSha256,
        expectedMapSha256: proofLinkContext.mapSha256,
        expectedLayoutSha256: layoutArtifact.sha256,
        expectedManifestSha256: manifestArtifact.sha256,
      },
      options,
    )
    : Promise.resolve(new Map());
  workerPromise.catch(() => {});

  const mainResults = new Map();
  const mainTargets = useWorkers ? ineligibleTargets : phase8.targets;
  try {
    withCanonicalRoot(output, () => {
      for (const target of mainTargets) {
        const classification = classificationBySymbol.get(target.symbol);
        const derive = () => deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, proofLinkContext, { verifiedPass });
        const derived = options.profile ? options.profile.measure(targetStage('source-proof', target.symbol), derive) : derive();
        const representation = { textContract: derived.proof.textContract, objectEvidence: derived.proof.objectEvidence, linkEvidence: derived.proof.linkEvidence };
        textContract.validateRecords(layoutTargetBySymbol.get(target.symbol), representation, 'layout');
        textContract.validateRecords(memberBySymbol.get(target.symbol),
          { textContract: representation.textContract, objectEvidence: representation.objectEvidence }, 'manifest');
        const representationDigest = {
          representationSha256: textContract.representationDigest(representation),
          objectRepresentationSha256: textContract.representationDigest(representation, false),
        };
        const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
        const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
        if (!fs.existsSync(proofFile)) fail('source-to-object proof is missing: ' + target.symbol);
        const descriptor = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
        if (activeIndependentProof) fail('nested independent proof scope');
        activeIndependentProof = { phase8, target, output, classificationDigest: classification.digest, bytes: Buffer.from(derived.proofBytes) };
        try {
          textContract.withSourceObjectProof(output, target, { ...derived.proof.target, proof: descriptor }, (proof, bytes) => {
            validateSourceObjectProofBytes(bytes, derived.proofBytes);
            textContract.validateRecords(proof, representation, 'derived proof');
          });
        } finally { activeIndependentProof = null; }
        mainResults.set(target.symbol, {
          symbol: target.symbol,
          representation: representationDigest,
          record: {
            symbol: target.symbol,
            sourceClass: classification.class,
            sourcePolicyDigest: classification.digest,
            compilationInput: classification.compilationInput,
            dependencies: classification.dependencies,
            compilerAssemblyRewritten: false,
            auxiliarySections: derived.proof.finalObject.auxiliarySections.length,
            loadRelevantRelocations: derived.proof.finalObject.loadRelevantRelocationsNormalized.length
              + derived.proof.finalObject.auxiliarySections.reduce((sum, auxiliary) => (
                sum + auxiliary.loadRelevantRelocationsNormalized.length
              ), 0),
            relocationContractSource: target.relocationContractSource,
            ancillaryRelocations: derived.proof.finalObject.ancillaryDiscardedRelocations.length,
            retiredPdrRelocations: target.legacyAncillaryRelocations.length,
            proof: descriptor,
          },
        });
      }
    });
  } catch (error) {
    await workerPromise.catch(() => {});
    throw error;
  }

  const workerResults = await workerPromise;
  const records = [];
  const representations = new Map();
  for (const target of phase8.targets) {
    const inMain = mainResults.has(target.symbol);
    const inWorker = workerResults.has(target.symbol);
    if (inMain === inWorker) fail('verified source-to-object proof target census drift: ' + target.symbol);
    const entry = inMain ? mainResults.get(target.symbol) : workerResults.get(target.symbol);
    representations.set(target.symbol, entry.representation);
    records.push(entry.record);
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(proofLinkContext);
  const result = {
    identity: phase8.toolchain.identity,
    sourcePolicy: {
      config: { path: normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH)), sha256: sha256File(POLICY_CONFIG_PATH) },
      preprocessor: sourcePolicy.preprocessor,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
    },
    counts: {
      proofTargets: records.length,
      pureTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.PURE_C).length,
      hybridTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.HYBRID_C).length,
      compilerAssemblyRewrites: 0,
      auxiliarySections: records.reduce((sum, record) => sum + record.auxiliarySections, 0),
      loadRelevantRelocations: records.reduce((sum, record) => sum + record.loadRelevantRelocations, 0),
      ancillaryRelocations: records.reduce((sum, record) => sum + record.ancillaryRelocations, 0),
      retiredPdrRelocations: records.reduce((sum, record) => sum + record.retiredPdrRelocations, 0),
    },
    targets: records,
  };
  verifiedSourceProofs.set(result, { phase8, output, representations });
  return result;
}

module.exports = {
  deriveSourceObjectProof,
  deriveSourceObjectProofUncached,
  writeSourceObjectProofs,
  writeSourceObjectProofsAsync,
  validateSourceObjectProofBytes,
  verifySourceObjectProofs,
  verifySourceObjectProofsAsync,
};
