'use strict';

const fs = require('fs');
const path = require('path');
const { isDeepStrictEqual } = require('util');
const textContract = require('../text_contract');
const preparedLink = require('../prepared_link_view');
const compilationGroups = require('../compilation_groups');
const translationUnits = require('../translation_units');
const atomic = require('../atomic_owner_union');
const {
  projectInterior,
  interiorRecord,
  interiorRecords,
  verifyInteriorArtifacts,
} = require('../auxiliary_interior');
const { targetStage, measureAsync } = require('../verification_profile');
const {
  ROOT,
  elfSectionBytes,
  fail,
  normalizePath,
  parseElf32BigEndian,
  parseElfFile,
  readJson,
  run,
  sha256Buffer,
  sha256File,
  verifyElfAgainstModel,
  verifyMap,
  verifyRom,
} = require('../phase7_conventional');
const { auxiliaryInputSection, validateAuxiliaryOwnerGroups } = require('../active_targets');
const {
  DEFAULT_PROFILE_ID,
  isDirectObjectProfile,
  targetCompilerProfileId,
  verifyFinalIdoAncillarySectionsRemoved,
  verifyIdoTrailingZeroBytes,
} = require('../compiler_profiles');
const { POLICY_CONFIG_PATH, classifyTargetSourcesAsync } = require('../source_policy');
const {
  getElfIndex,
  sameJson,
  sameCompilerOccurrenceEvidence,
  resolveRelative,
  loadCanonicalBaserom,
  targetTextOwners,
  targetsByChunk,
  escapeRegex,
  verifiedSourceProofs,
} = require('./common');
const { relocationRecords } = require('./relocations');
const {
  edgeInterfaceSymbols,
  physicalInterface,
  edgePadding,
  sliceCustody,
  verifyEdgePhysicalOwner,
  targetRetainedAssemblySlices,
  primaryCompilerFunctionBytes,
  expectedCompilerTextFunctionEvidence,
  verifyCompilerTextFunctions,
  compareLinkedTargetBytes,
} = require('./physical_interface');
const {
  verifyAuxiliaryPaddingBytes,
  projectAuxiliarySourceObjectPrefix,
  expectedAuxiliarySourceObjectPrefixEvidence,
  verifyAuxiliarySourceObjectSection,
  verifyAuxiliaryLinkedObjectSection,
  verifyAuxiliaryCompilerOccurrences,
  compareLinkedAuxiliaryBytes,
  auxiliaryRetainedRelative,
  auxiliaryTailRelative,
  auxiliaryRetainedContract,
  validateAuxiliaryPrefixObject,
  validateAuxiliaryTailObject,
} = require('./auxiliary');
const { verifySourceObjectProofs, verifySourceObjectProofsAsync } = require('./proofs');
const {
  orderedAuxiliaryGroup,
  sharedAuxiliaryContributions,
  verifySharedAuxiliaryScript,
  verifyRecordedSharedAuxiliaryScript,
  verifyPhase8Layout,
  runTargetAsmDiffer,
} = require('./layout_link');

const verifiedOutputs = new WeakMap();

function verifyEdgeMap(target, mapText, custody = null) {
  if(!edgePadding(target))return;
  const resolvedCustody = custody || (require('../active_targets').activeTargetsForModel(target?.model)
    ? sliceCustody(require('../active_targets').activeTargetsForModel(target.model)) : null);
  const view=typeof mapText==='string'?preparedLink.prepareMap(mapText):mapText;
  for(const slice of target.row.slices) {
    const block=preparedLink.mapBlock(view,slice.sectionName);
    if(!block||block.some(line=>/\*fill\*|\bfill\b/i.test(line)))fail('retained padding map fill/section');
    const records=block.map(line=>/^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+.*?\s(objects[\/][^\s(]+)/.exec(line)).filter(Boolean);
    const claimed = resolvedCustody?.textBySection?.get(slice.sectionName);
    const owner = claimed
      ? compilationGroups.objectPath(claimed.target)
      : (slice.retainedPaddingId ? 'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o' : compilationGroups.objectPath(target));
    if(records.length!==1||records[0][1]!==slice.sectionName||parseInt(records[0][2],16)!==slice.vramStart||parseInt(records[0][3],16)!==slice.bytes||records[0][4]!==owner)fail('retained padding map sole contribution');
  }
}

function verifyTargetMapOwner(target, mapText, allTargets = null) {
  const resolvedTargets = allTargets || require('../active_targets').activeTargetsForModel(target?.model);
  const custody = resolvedTargets ? sliceCustody(resolvedTargets) : null;
  verifyEdgeMap(target, mapText, custody);
  if (target.atomicText) return atomic.mapEvidence(target, mapText);
  const mapView = typeof mapText === 'string' ? preparedLink.prepareMap(mapText) : mapText;
  const expectedOwner = compilationGroups.objectPath(target);
  const owners = targetTextOwners(target).map((owner, ownerIndex) => {
    const block = preparedLink.mapBlock(mapView, owner.sectionName);
    if (!block) fail('target linker-map section is missing: ' + owner.sectionName);
    const contributionPattern = new RegExp('^\\s+' + escapeRegex(textContract.inputSection(target, owner.sectionName)) + '\\s+.*\\sobjects/');
    const symbolPattern = new RegExp('\\s' + escapeRegex(target.symbol) + '$');
    const contributions = block.filter((line) => contributionPattern.test(line));
    const forbiddenOwner = 'objects/assembly/chunk_' + String(owner.chunkIndex).padStart(3, '0') + '.o';
    if (contributions.length !== 1 || !contributions[0].includes(expectedOwner)
        || block.some((line) => line.includes(forbiddenOwner))) {
      fail('target linker-map owner is not the sole matching C object: ' + target.symbol + ' ' + owner.sectionName);
    }
    if (ownerIndex === 0 && !target.isLocalFunction
        && !block.some((line) => symbolPattern.test(line))) {
      fail('target linker-map symbol is missing: ' + target.symbol);
    }
    return {
      ownerIndex,
      rowIndex: owner.rowIndex,
      sectionName: owner.sectionName,
      contribution: contributions[0].trim(),
      linkedOwner: expectedOwner,
    };
  });
  const retainedAssemblySlices = targetRetainedAssemblySlices(target, allTargets).map((retained) => {
    const escaped = escapeRegex(retained.sectionName);
    const block = preparedLink.mapBlock(mapView, retained.sectionName);
    if (!block) fail('retained assembly linker-map section is missing: ' + retained.sectionName);
    const contributionPattern = new RegExp('^\\s+' + escaped + '\\s+.*\\sobjects/');
    const contributions = block.filter((line) => contributionPattern.test(line));
    const expectedAssemblyOwner = 'objects/assembly/chunk_' + String(retained.chunkIndex).padStart(3, '0') + '.o';
    if (contributions.length !== 1 || !contributions[0].includes(expectedAssemblyOwner)
        || contributions[0].includes(expectedOwner)
        || block.some((line) => line.includes(expectedOwner))) {
      fail('retained assembly slice linker-map owner drift: ' + target.symbol + ' ' + retained.sectionName);
    }
    return {
      rowIndex: retained.rowIndex,
      sectionName: retained.sectionName,
      contribution: contributions[0].trim(),
      linkedOwner: expectedAssemblyOwner,
    };
  });
  return {
    contribution: owners[0].contribution,
    linkedOwner: expectedOwner,
    owners,
    retainedAssemblySlices,
  };
}

function verifyAuxiliaryMapOwner(target, auxiliary, tail, mapText, prefix = null) {
  const escaped = escapeRegex(auxiliary.outputSection);
  const lines = mapText.split(/\r?\n/);
  const heading = lines.findIndex((line) => new RegExp('^' + escaped + '\\s').test(line));
  if (heading < 0) fail('auxiliary linker-map section is missing: ' + auxiliary.outputSection);
  let end = lines.length;
  for (let index = heading + 1; index < lines.length; index += 1) {
    if (/^\.ob64\.r\d{4}(?:\.s\d+)?\s/.test(lines[index])) {
      end = index;
      break;
    }
  }
  const block = lines.slice(heading, end);
  const expectedOwner = compilationGroups.objectPath(target);
  const contributionPattern = /^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(.+)$/;
  const contributions = block.map((line) => {
    const match = contributionPattern.exec(line);
    return match ? {
      line: line.trim(),
      inputSection: match[1],
      address: Number.parseInt(match[2], 16),
      bytes: Number.parseInt(match[3], 16),
      owner: match[4],
    } : null;
  }).filter(Boolean).filter((record) => /objects[\\/]/.test(record.owner));
  const cContributions = contributions.filter((record) => (
    record.inputSection === auxiliaryInputSection(auxiliary) && record.owner.includes(expectedOwner)
  ));
  if (cContributions.length !== 1
      || cContributions[0].address !== auxiliary.vramStartNumber
      || cContributions[0].bytes !== auxiliary.bytes) {
    fail('auxiliary linker-map owner is not the accepted matching C object: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const tableStart = auxiliary.vramStartNumber;
  const tableEnd = auxiliary.vramEndNumber;
  const collisions = contributions.filter((record) => (
    record !== cContributions[0]
    && record.bytes > 0
    && record.address < tableEnd
    && record.address + record.bytes > tableStart
  ));
  if (collisions.length > 0) {
    fail('auxiliary linker-map ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const prefixContract = auxiliaryRetainedContract(auxiliary, 'prefix');
  if (prefixContract.bytes > 0) {
    if (!prefix
        || prefix.inputSection !== prefixContract.inputSection
        || prefix.sectionType !== 'SHT_PROGBITS'
        || !sameJson(prefix.sectionFlags, ['SHF_ALLOC'])
        || prefix.alignment !== prefixContract.alignment
        || prefix.prefixBytes !== prefixContract.bytes
        || prefix.prefixSha256 !== prefixContract.sha256
        || prefix.romStart !== prefixContract.romStart
        || prefix.romEndExclusive !== prefixContract.romEndExclusive
        || prefix.vramStart !== prefixContract.vramStart
        || prefix.vramEndExclusive !== prefixContract.vramEndExclusive
        || prefix.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
        || prefix.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
      fail('auxiliary accepted assembly prefix contract drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const prefixContributions = contributions.filter((record) => (
      record.inputSection === prefix.inputSection
      && record.owner.includes(prefix.objectRelative)
    ));
    if (prefixContributions.length !== 1
        || prefixContributions[0].address !== prefixContract.vramStart
        || prefixContributions[0].bytes !== prefixContract.bytes) {
      fail('auxiliary accepted assembly prefix placement drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const prefixCollisions = contributions.filter((record) => (
      record !== prefixContributions[0]
      && record.bytes > 0
      && record.address < prefixContract.vramEndExclusive
      && record.address + record.bytes > prefixContract.vramStart
    ));
    if (prefixCollisions.length > 0) {
      fail('auxiliary preserved-prefix ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  } else if ((auxiliary.ownerFragmentIndex || 0) === 0
      && contributions.some((record) => record.inputSection === auxiliary.outputSection + '.prefix')) {
    fail('unexpected auxiliary prefix contribution: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  if (tail.tailBytes > 0) {
    if (tail.inputSection !== auxiliary.ownerTailSection
        || tail.sectionType !== 'SHT_PROGBITS'
        || !sameJson(tail.sectionFlags, ['SHF_ALLOC'])
        || tail.alignment !== auxiliary.ownerTailAlignment
        || tail.tailSha256 !== auxiliary.ownerTailSha256
        || tail.romStart !== auxiliary.ownerTailRomStartNumber
        || tail.romEndExclusive !== auxiliary.ownerTailRomEndNumber
        || tail.vramStart !== auxiliary.ownerTailVramStartNumber
        || tail.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
        || tail.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
        || tail.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
      fail('auxiliary accepted assembly tail contract drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const tailContributions = contributions.filter((record) => (
      record.inputSection === tail.inputSection
      && record.owner.includes(tail.objectRelative)
    ));
    if (tailContributions.length !== 1
        || tailContributions[0].address !== auxiliary.ownerTailVramStartNumber
        || tailContributions[0].bytes !== tail.tailBytes) {
      fail('auxiliary accepted assembly tail placement drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const tailCollisions = contributions.filter((record) => (
      record !== tailContributions[0]
      && record.bytes > 0
      && record.address < auxiliary.ownerTailVramEndNumber
      && record.address + record.bytes > auxiliary.ownerTailVramStartNumber
    ));
    if (tailCollisions.length > 0) {
      fail('auxiliary preserved-tail ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  } else if (contributions.some((record) => record.inputSection === auxiliary.ownerTailSection)) {
    fail('unexpected auxiliary tail contribution: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  if (contributions.some((record) => ['.data', '.bss'].includes(record.inputSection))) {
    fail('forbidden conventional data section contributed to auxiliary output: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  return {
    linkedOwner: expectedOwner,
    contribution: cContributions[0].line,
    prefixOwner: prefixContract.bytes > 0 ? prefix.objectRelative : null,
    prefixContribution: prefixContract.bytes > 0
      ? contributions.find((record) => record.inputSection === prefix.inputSection && record.owner.includes(prefix.objectRelative)).line
      : null,
    tailOwner: tail.objectRelative,
    tailContribution: tail.tailBytes > 0
      ? contributions.find((record) => record.inputSection === tail.inputSection && record.owner.includes(tail.objectRelative)).line
      : null,
  };
}

function verifyRecordedEdgePadding(phase8, output, verification, context = null) {
  if(!phase8.targets.some(t=>edgePadding(t)))return;
  const linked=context?.elf || parseElfFile(path.join(output,'phase8.elf'));
  const rom=context?.baserom || loadCanonicalBaserom(phase8);
  const map=fs.readFileSync(path.join(output,'phase8.map'),'utf8');
  const script=fs.readFileSync(path.join(output,'linker','phase8.ld'),'utf8');
  verifySharedAuxiliaryScript(phase8,script);
  const custody = sliceCustody(phase8.targets);
  for(const target of phase8.targets.filter(t=>edgePadding(t))){
    if(physicalInterface(target)) textContract.deriveObjectEvidence(target,output);
    const name='chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o';
    const fresh=verifyEdgePhysicalOwner(target,parseElfFile(path.join(output,'comparison/original',name)),parseElfFile(path.join(output,'objects/assembly',name)),
      parseElfFile(path.join(output,compilationGroups.objectPath(target))),linked,rom,edgeInterfaceSymbols(phase8),custody);
    verifyEdgeMap(target,map,custody);
    const recorded=verification?.targets?.filter(r=>r.symbol===target.symbol);
    if(recorded?.length!==1||!sameJson(recorded[0].physicalOwnerEvidence,fresh))fail('recorded retained padding physical proof drift');
  }
}

function verifyInteriorGroupMapOwners(phase8, mapText) {
  const lines = mapText.split(/\r?\n/);
  const custody = sliceCustody(phase8.targets);
  for (const members of validateAuxiliaryOwnerGroups(phase8.targets, phase8.model).values()) {
    const auxiliary = members[0].auxiliary;
    const ownerRow = phase8.model.rows.find((row) => row.index === auxiliary.ownerRowIndex);
    if (ownerRow && ownerRow.slices.length > 1) {
      const chunkRelative = 'objects/assembly/chunk_' + String(auxiliary.ownerChunkIndex).padStart(3, '0') + '.o';
      for (const sibling of ownerRow.slices) {
        if (sibling.sectionName === auxiliary.outputSection) continue;
        if (custody.auxBySection.has(sibling.sectionName)) continue;
        const sibClaimed = custody.textBySection.get(sibling.sectionName) || custody.dataBySection.get(sibling.sectionName);
        const expectedSiblingOwner = sibClaimed ? compilationGroups.objectPath(sibClaimed.target) : chunkRelative;
        const sibHeadings = lines.map((line, index) => (line.startsWith(sibling.sectionName + ' ') ? index : -1)).filter((i) => i >= 0);
        if (sibHeadings.length !== 1) fail('multi-slice auxiliary sibling map heading drift: ' + sibling.sectionName);
        const sibHead = new RegExp('^' + escapeRegex(sibling.sectionName)
          + '\\s+(?:0x)?([0-9A-Fa-f]+)\\s+(?:0x)?([0-9A-Fa-f]+)\\s').exec(lines[sibHeadings[0]]);
        if (!sibHead || parseInt(sibHead[1], 16) !== sibling.vramStart
            || parseInt(sibHead[2], 16) !== sibling.bytes) fail('multi-slice auxiliary sibling map placement drift: ' + sibling.sectionName);
        let sibEnd = sibHeadings[0] + 1;
        while (sibEnd < lines.length && !/^(?:\.[A-Za-z0-9_.]+|\/DISCARD\/)\s/.test(lines[sibEnd])) sibEnd += 1;
        const sibActual = lines.slice(sibHeadings[0] + 1, sibEnd).map((line) => {
          const match = /^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(.+)$/.exec(line);
          if (!match) return null;
          const owner = /^[0-9A-Fa-f]+\s+2\*\*\d+\s+elf32-bigmips\s+(\S+)\(overhead \d+ bytes\)$/.exec(match[4].trim());
          if (!owner) fail('multi-slice auxiliary sibling map contribution grammar drift: ' + sibling.sectionName);
          return { section: match[1], address: parseInt(match[2], 16), bytes: parseInt(match[3], 16),
            owner: owner[1].replace(/\\/g, '/') };
        }).filter(Boolean);
        if (!isDeepStrictEqual(sibActual, [{ section: sibling.sectionName, address: sibling.vramStart, bytes: sibling.bytes, owner: expectedSiblingOwner }])) {
          fail('multi-slice auxiliary sibling map owner drift: ' + sibling.sectionName);
        }
      }
    }
    if (!orderedAuxiliaryGroup(members)) continue;
    const expected = sharedAuxiliaryContributions(members);
    const headings = lines.map((line, index) => new RegExp(`^${escapeRegex(auxiliary.outputSection)}\\s`).test(line) ? index : -1)
      .filter((index) => index >= 0);
    if (headings.length !== 1) fail('retained interior row map heading census drift');
    const heading = new RegExp('^' + escapeRegex(auxiliary.outputSection)
      + '\\s+(?:0x)?([0-9A-Fa-f]+)\\s+(?:0x)?([0-9A-Fa-f]+)\\s').exec(lines[headings[0]]);
    if (!heading || parseInt(heading[1], 16) !== auxiliary.ownerVramStartNumber
        || parseInt(heading[2], 16) !== auxiliary.ownerSectionBytes) fail('shared auxiliary row map placement drift');
    let end = headings[0] + 1;
    while (end < lines.length && !/^(?:\.[A-Za-z0-9_.]+|\/DISCARD\/)\s/.test(lines[end])) end += 1;
    const actual = lines.slice(headings[0] + 1, end).map((line) => {
      const match = /^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(.+)$/.exec(line);
      if (!match) return null;
      const owner = /^[0-9A-Fa-f]+\s+2\*\*\d+\s+elf32-bigmips\s+(\S+)\(overhead \d+ bytes\)$/.exec(match[4].trim());
      if (!owner) fail('retained interior map contribution grammar drift');
      return { section: match[1], address: parseInt(match[2], 16), bytes: parseInt(match[3], 16),
        owner: owner[1].replace(/\\/g, '/') };
    }).filter(Boolean);
    if (!isDeepStrictEqual(actual, expected)) fail('retained interior row map has missing, duplicate, reordered or contradictory owners');
  }
}

function verifyObjectManifest(output, phase8, sourceProofs = null) {
  const manifestFile = path.join(output, 'objects', 'manifest.json');
  if (!fs.existsSync(manifestFile)) fail('Phase 8 object manifest is missing');
  const manifest = readJson(manifestFile);
  const memberObjects = compilationGroups.manifestMembers(manifest.linkedObjects, phase8);
  const proofScope = verifiedSourceProofs.get(sourceProofs);
  if (sourceProofs && (!proofScope || proofScope.phase8 !== phase8 || proofScope.output !== path.resolve(output))) fail('manifest source proof scope is foreign');
  for (const target of proofScope ? [] : phase8.targets) {
    const record = memberObjects.find((entry) => entry.targetSymbol === target.symbol && entry.ownerKind === 'matching-c-target');
    textContract.validateRecords(record, textContract.recordsForTarget(target, output), 'manifest');
  }
  const expectedPruned = new Set([...targetsByChunk(phase8).keys()]);
  if (manifest.schemaVersion !== 5
      || !Array.isArray(manifest.linkedObjects)
      || !Array.isArray(manifest.comparisonObjects)
      || !Array.isArray(manifest.targets)
      || !sameJson(manifest.targets, phase8.targets.map((target) => target.symbol))) {
    fail('Phase 8 object manifest schema drift');
  }
  for (const record of [...manifest.linkedObjects, ...manifest.comparisonObjects]) {
    const file = resolveRelative(output, record.path, 'Phase 8 manifest object');
    if (!fs.existsSync(file) || fs.statSync(file).size !== record.bytes || sha256File(file) !== record.sha256) {
      fail('Phase 8 object identity drift: ' + record.path);
    }
  }
  const cOwners = memberObjects.filter((record) => record.ownerKind === 'matching-c-target');
  const prunedOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-chunk-with-targets-removed');
  const auxiliaryPrefixOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-prefix');
  const auxiliaryTailOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-tail');
  const auxiliaryInteriorOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-interior');
  const expectedInteriors = interiorRecords(phase8.targets);
  if (auxiliaryInteriorOwners.length !== expectedInteriors.length) fail('retained interior manifest census drift');
  for (const expected of expectedInteriors) {
    const matches = auxiliaryInteriorOwners.filter((record) => record.targetSymbol === expected.symbol
      && record.retainedInterior?.outputSection === expected.outputSection);
    if (matches.length !== 1 || matches[0].path !== expected.objectRelative
        || manifest.linkedObjects.filter((record) => record.path === expected.objectRelative).length !== 1
        || !Object.entries(expected).every(([key, value]) => isDeepStrictEqual(matches[0].retainedInterior[key], value))
        || matches[0].retainedInterior.objectSha256 !== matches[0].sha256
        || matches[0].retainedInterior.binarySha256 !== expected.sha256) fail('retained interior manifest identity drift');
  }
  const expectedAuxiliaryPrefixes = phase8.targets.flatMap((target) => (
    target.auxiliarySections.filter((auxiliary) => (auxiliary.ownerPrefixBytes || 0) > 0)
  ));
  const expectedAuxiliaryTails = phase8.targets.flatMap((target) => (
    target.auxiliarySections.filter((auxiliary) => auxiliary.ownerTailBytes > 0)
  ));
  if (cOwners.length !== phase8.targets.length
      || prunedOwners.length !== expectedPruned.size
      || auxiliaryPrefixOwners.length !== expectedAuxiliaryPrefixes.length
      || auxiliaryTailOwners.length !== expectedAuxiliaryTails.length
      || manifest.comparisonObjects.length !== expectedPruned.size) {
    fail('Phase 8 target ownership census drift');
  }
  for (const target of phase8.targets) {
    const cOwner = cOwners.find((record) => record.targetSymbol === target.symbol);
    const expectedSourceObjectPrefixes = target.auxiliarySections
      .filter((auxiliary) => auxiliary.sourceObjectPrefix)
      .map((auxiliary) => ({
        outputSection: auxiliary.outputSection,
        sourceObject: compilationGroups.objectPath(target, '.source-object.o'),
        sourceObjectSha256: sha256File(path.join(output, compilationGroups.objectPath(target, '.source-object.o'))),
        linkedObject: compilationGroups.objectPath(target),
        linkedObjectSha256: sha256File(path.join(output, compilationGroups.objectPath(target))),
        ...projectAuxiliarySourceObjectPrefix(auxiliary),
      }));
    if (!cOwner || cOwner.targetSection !== target.sectionName
        || !sameJson(cOwner.targetSections, targetTextOwners(target).map((owner) => owner.sectionName))
        || !sameJson(cOwner.ownerRows, targetTextOwners(target).map((owner) => owner.rowIndex))
        || !sameJson(cOwner.auxiliarySections, target.auxiliarySections.map((auxiliary) => auxiliary.outputSection))
        || (expectedSourceObjectPrefixes.length === 0
          ? Object.prototype.hasOwnProperty.call(cOwner, 'auxiliarySourceObjectPrefixes')
          : !sameJson(cOwner.auxiliarySourceObjectPrefixes, expectedSourceObjectPrefixes))) {
      fail('Phase 8 matching C object ownership manifest drift: ' + target.symbol);
    }
    for (const auxiliary of target.auxiliarySections.filter((record) => (record.ownerPrefixBytes || 0) > 0)) {
      const prefixOwner = auxiliaryPrefixOwners.find((record) => (
        record.targetSymbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!prefixOwner
          || prefixOwner.inputSection !== auxiliary.ownerPrefixSection
          || prefixOwner.sectionType !== 'SHT_PROGBITS'
          || !sameJson(prefixOwner.sectionFlags, ['SHF_ALLOC'])
          || prefixOwner.alignment !== auxiliary.ownerPrefixAlignment
          || prefixOwner.prefixBytes !== auxiliary.ownerPrefixBytes
          || prefixOwner.prefixSha256 !== auxiliary.ownerPrefixSha256
          || prefixOwner.romStart !== auxiliary.ownerPrefixRomStartNumber
          || prefixOwner.romEndExclusive !== auxiliary.ownerPrefixRomEndNumber
          || prefixOwner.vramStart !== auxiliary.ownerPrefixVramStartNumber
          || prefixOwner.vramEndExclusive !== auxiliary.ownerPrefixVramEndNumber
          || prefixOwner.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || prefixOwner.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
        fail('Phase 8 auxiliary prefix ownership manifest drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
    for (const auxiliary of target.auxiliarySections.filter((record) => record.ownerTailBytes > 0)) {
      const tailOwner = auxiliaryTailOwners.find((record) => (
        record.targetSymbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!tailOwner
          || tailOwner.inputSection !== auxiliary.ownerTailSection
          || tailOwner.sectionType !== 'SHT_PROGBITS'
          || !sameJson(tailOwner.sectionFlags, ['SHF_ALLOC'])
          || tailOwner.alignment !== auxiliary.ownerTailAlignment
          || tailOwner.tailBytes !== auxiliary.ownerTailBytes
          || tailOwner.tailSha256 !== auxiliary.ownerTailSha256
          || tailOwner.romStart !== auxiliary.ownerTailRomStartNumber
          || tailOwner.romEndExclusive !== auxiliary.ownerTailRomEndNumber
          || tailOwner.vramStart !== auxiliary.ownerTailVramStartNumber
          || tailOwner.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
          || tailOwner.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || tailOwner.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
        fail('Phase 8 auxiliary tail ownership manifest drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
  }
  return { manifest, bytes: fs.statSync(manifestFile).size, sha256: sha256File(manifestFile) };
}

function phase8VerificationModel(phase8) {
  const custody = sliceCustody(phase8.targets);
  const replacedRows = new Set(phase8.targets.flatMap((target) => (
    targetTextOwners(target).map((owner) => owner.rowIndex)
  )));
  const writableDataSections = new Set();
  for (const target of phase8.targets) {
    if (!target.translationUnit || target.tuMemberIndex !== 0) continue;
    const tu = target.translationUnit;
    for (const owner of tu.rodataOwners || []) replacedRows.add(owner.rowIndex);
    for (const owner of tu.dataOwners || []) {
      replacedRows.add(owner.rowIndex);
      writableDataSections.add(owner.sectionName);
    }
  }
  const mixedRows = new Set(phase8.targets.flatMap((target) => (
    targetRetainedAssemblySlices(target, phase8.targets).map((slice) => slice.rowIndex)
  )));
  for (const row of phase8.model.rows) {
    if (!replacedRows.has(row.index) || row.slices.length <= 1) continue;
    if (row.slices.some((slice) => (
      custody.auxBySection.has(slice.sectionName)
      || (!custody.textBySection.has(slice.sectionName) && !custody.dataBySection.has(slice.sectionName))
    ))) {
      mixedRows.add(row.index);
    }
  }
  const decorateSlice = (slice) => (
    writableDataSections.has(slice.sectionName) ? { ...slice, writable: true } : slice
  );
  return {
    ...phase8.model,
    rows: phase8.model.rows.map((row) => {
      if (!replacedRows.has(row.index)) return row;
      return {
        ...row,
        inputKind: mixedRows.has(row.index) ? 'mixed-matching-c-and-assembly' : 'matching-c',
        ...(writableDataSections.size > 0 && row.slices.some((s) => writableDataSections.has(s.sectionName))
          ? { slices: row.slices.map(decorateSlice) }
          : {}),
      };
    }),
    ...(writableDataSections.size > 0 ? { slices: phase8.model.slices.map(decorateSlice) } : {}),
  };
}

function verifyPhase8Output(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => compilationGroups.withProducerEvidence(() => translationUnits.withTuEvidence(() => verifyPhase8OutputProfiled(phase8, options))));
}

async function verifyPhase8OutputAsync(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => compilationGroups.withProducerEvidence(() => translationUnits.withTuEvidence(async () => {
    const sourcePolicyPromise = options.sourcePolicy
      ? Promise.resolve(options.sourcePolicy)
      : measureAsync(options.profile, 'verify-classification', () => (
        classifyTargetSourcesAsync(phase8.targets, { profile: options.profile })
      ));
    sourcePolicyPromise.catch(() => {});
    let prelude;
    try {
      prelude = prepareVerifyPhase8Prelude(phase8, options);
    } catch (error) {
      await sourcePolicyPromise.catch(() => {});
      throw error;
    }
    const sourcePolicy = await sourcePolicyPromise;
    const sourceObjectEvidence = await measureAsync(options.profile, 'verify-source-object-proofs', () => verifySourceObjectProofsAsync(phase8, {
      output: prelude.output,
      linkedElf: prelude.elf,
      canonicalBaserom: prelude.canonicalBaserom,
      linkContext: prelude.textLinkContext,
      profile: options.profile,
      sourcePolicy,
      workerCount: options.workerCount,
      forceWorkers: options.forceWorkers,
      reverseShardOrder: options.reverseShardOrder,
    }));
    return require('../current_workflow').withCanonicalRoot(prelude.output, () => (
      finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence)
    ));
  })));
}
// Bind the actual linked file payload to the extracted image. Hashing an image
// alone cannot establish which ELF supplied it. Existing owner checks remain.

function verifyElfRomBinding(model, elf, rom) {
  if (!Buffer.isBuffer(rom) || rom.length !== model.config.rom.bytes) fail('ELF/ROM image size drift');
  let end = 0;
  const elfIdx = getElfIndex(elf);
  const slices = [...model.slices].sort((a, b) => a.romStart - b.romStart);
  if (elf.programHeaders.filter(header => header.type === 1 && header.fileSize > 0).length !== slices.length) fail('ELF/ROM unexpected load payload');
  for (const slice of slices) {
    if (slice.romStart !== end || !Number.isSafeInteger(slice.bytes) || slice.bytes <= 0) fail('ELF/ROM coverage gap or overlap');
    const sections = elfIdx.sectionsByName.get(slice.sectionName) || [];
    const loads = (elfIdx.loadHeadersByPaddr.get(slice.romStart) || []).filter(header => header.vaddr === slice.vramStart
      && header.fileSize === slice.bytes && header.memorySize === slice.bytes);
    if (sections.length !== 1 || loads.length !== 1) fail('ELF/ROM slice mapping is ambiguous');
    const section = sections[0], load = loads[0];
    if (section.type !== 1 || section.size !== slice.bytes || section.address !== slice.vramStart
        || !(section.flags & 2) || Boolean(section.flags & 1) !== Boolean(slice.writable)
        || Boolean(section.flags & 4) !== Boolean(slice.executable)
        || load.flags !== (slice.executable ? 5 : (slice.writable ? 6 : 4))
        || section.offset !== load.offset || section.offset < 0 || section.offset + section.size > elf.buffer.length
        || !elf.buffer.subarray(section.offset, section.offset + section.size).equals(rom.subarray(end, end + slice.bytes))) {
      fail('ELF/ROM payload differs: ' + slice.sectionName);
    }
    end += slice.bytes;
  }
  if (end !== rom.length) fail('ELF/ROM coverage is incomplete');
  return { schemaVersion: 1, status: 'pass', bytes: end, slices: slices.length };
}

function createChunkElfCache() {
  const entries = new Map();
  return {
    entries,
    parse(filePath) {
      const fullPath = path.resolve(filePath);
      const cached = entries.get(fullPath);
      if (cached) return cached.elf;
      const buffer = fs.readFileSync(fullPath);
      const sha256 = sha256Buffer(buffer);
      const elf = parseElf32BigEndian(buffer);
      entries.set(fullPath, { fullPath, elf, bytes: buffer.length, sha256 });
      return elf;
    },
    verifyFresh() {
      for (const entry of entries.values()) {
        const current = fs.readFileSync(entry.fullPath);
        if (current.length !== entry.bytes || sha256Buffer(current) !== entry.sha256) {
          fail('cached chunk ELF changed during verification: ' + entry.fullPath);
        }
      }
      return entries.size;
    },
  };
}

function prepareVerifyPhase8Prelude(phase8, options) {
  const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
  const output = path.resolve(options.output);
  const files = {
    elf: path.join(output, 'phase8.elf'),
    map: path.join(output, 'phase8.map'),
    rom: path.join(output, 'phase8.us_rev0.z64'),
    layout: path.join(output, 'layout.json'),
    elfReport: path.join(output, 'phase8.elf-report.json'),
  };
  for (const file of Object.values(files)) if (!fs.existsSync(file)) fail('Phase 8 output is missing: ' + file);

  const canonicalBaserom = loadCanonicalBaserom(phase8);
  const textLinkContext = measure('verify-prepare-linked-view', () => textContract.linkContext(output, canonicalBaserom));
  const elf = textLinkContext.elf;
  const verificationModel = phase8VerificationModel(phase8);
  const outputModel = atomic.outputModel(verificationModel, phase8.targets);
  const elfResult = verifyElfAgainstModel(outputModel, elf);
  const mapText = textLinkContext.mapText;
  verifyRecordedSharedAuxiliaryScript(phase8, output);
  verifyInteriorGroupMapOwners(phase8, mapText);
  const mapResult = verifyMap(outputModel, mapText);
  const romBytes = fs.readFileSync(files.rom);
  if (!romBytes.equals(canonicalBaserom)) fail('complete ROM bytes differ from canonical baserom');
  const elfRomBinding = measure('verify-elf-rom-binding', () => verifyElfRomBinding(outputModel, elf, romBytes));
  const romResult = measure('verify-rom', () => verifyRom(phase8.model, romBytes));
  return { output, files, canonicalBaserom, textLinkContext, elf, outputModel, elfResult, mapText, mapResult, elfRomBinding, romResult };
}

function verifyPhase8OutputProfiled(phase8, options) {
  return require('../current_workflow').withCanonicalRoot(path.resolve(options.output), () => {
    const prelude = prepareVerifyPhase8Prelude(phase8, options);
    const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
    const sourceObjectEvidence = measure('verify-source-object-proofs', () => verifySourceObjectProofs(phase8, {
      output: prelude.output,
      linkedElf: prelude.elf,
      canonicalBaserom: prelude.canonicalBaserom,
      linkContext: prelude.textLinkContext,
      profile: options.profile,
      sourcePolicy: options.sourcePolicy,
    }));
    return finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence);
  });
}

function finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence) {
  const { output, files, canonicalBaserom, textLinkContext, elf, outputModel, elfResult, mapText, mapResult, elfRomBinding, romResult } = prelude;
  const chunkElfCache = createChunkElfCache();
  const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
  const replacements = options.replacements || new Map([...targetsByChunk(phase8).entries()].map(([chunkIndex, chunkTargets]) => [chunkIndex, {
    linkedChunkRelative: 'objects/assembly/chunk_' + String(chunkIndex).padStart(3, '0') + '.o',
    fallbackRelative: 'comparison/original/chunk_' + String(chunkIndex).padStart(3, '0') + '.o',
    auxiliaryInteriors: interiorRecords(chunkTargets).filter((record) => {
      const target = chunkTargets.find((candidate) => candidate.symbol === record.symbol);
      return target.auxiliarySections.find((auxiliary) => auxiliary.outputSection === record.outputSection).ownerChunkIndex === chunkIndex;
    }),
    auxiliaryPrefixes: chunkTargets.flatMap((target) => target.auxiliarySections
      .filter((auxiliary) => auxiliary.ownerChunkIndex === chunkIndex)
      .map((auxiliary) => {
        const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
        return {
          symbol: target.symbol,
          outputSection: auxiliary.outputSection,
          inputSection: prefix.inputSection,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: prefix.alignment,
          prefixBytes: prefix.bytes,
          prefixSha256: prefix.sha256,
          romStart: prefix.romStart,
          romEndExclusive: prefix.romEndExclusive,
          vramStart: prefix.vramStart,
          vramEndExclusive: prefix.vramEndExclusive,
          ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: prefix.bytes > 0
            ? auxiliaryRetainedRelative(chunkIndex, auxiliary.outputSection, 'prefix', 'bin')
            : null,
          objectRelative: prefix.bytes > 0
            ? auxiliaryRetainedRelative(chunkIndex, auxiliary.outputSection, 'prefix', 'o')
            : null,
        };
      })),
    auxiliaryTails: chunkTargets.flatMap((target) => target.auxiliarySections
      .filter((auxiliary) => auxiliary.ownerChunkIndex === chunkIndex)
      .map((auxiliary) => ({
      symbol: target.symbol,
      outputSection: auxiliary.outputSection,
      inputSection: auxiliary.ownerTailSection,
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: auxiliary.ownerTailAlignment,
      tableBytes: auxiliary.bytes,
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: auxiliary.trailingPaddingBytes,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      tailBytes: auxiliary.ownerTailBytes,
      tailSha256: auxiliary.ownerTailSha256,
      romStart: auxiliary.ownerTailRomStartNumber,
      romEndExclusive: auxiliary.ownerTailRomEndNumber,
      vramStart: auxiliary.ownerTailVramStartNumber,
      vramEndExclusive: auxiliary.ownerTailVramEndNumber,
      ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
      ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
      binaryRelative: auxiliary.ownerTailBytes > 0
        ? auxiliaryTailRelative(chunkIndex, auxiliary.outputSection, 'bin')
        : null,
      objectRelative: auxiliary.ownerTailBytes > 0
        ? auxiliaryTailRelative(chunkIndex, auxiliary.outputSection, 'o')
        : null,
    }))),
  }]));
  const targetResults = [];
  const proofScope = verifiedSourceProofs.get(sourceObjectEvidence);
  if (!proofScope || proofScope.phase8 !== phase8 || proofScope.output !== output) fail('verified source proof scope missing');
  for (const target of phase8.targets) {
    const representation = proofScope.representations.get(target.symbol);
    const cObject = path.join(output, compilationGroups.objectPath(target));
    const ownerFiles = targetTextOwners(target).map((owner) => {
      const replacement = replacements.get(owner.chunkIndex);
      if (!replacement) fail('Phase 8 target replacement chunk is missing: ' + target.symbol + ' ' + owner.sectionName);
      return {
        owner,
        replacement,
        prunedObject: path.join(output, 'objects', 'assembly', 'chunk_' + String(owner.chunkIndex).padStart(3, '0') + '.o'),
        fallbackObject: path.join(output, replacement.fallbackRelative),
      };
    });
    for (const file of [cObject, ...ownerFiles.flatMap((record) => [record.prunedObject, record.fallbackObject])]) {
      if (!fs.existsSync(file)) fail('Phase 8 target output is missing: ' + file);
    }

    const mapOwner = verifyTargetMapOwner(target, textLinkContext.mapView, phase8.targets);
    const rawComparison = compareLinkedTargetBytes(target, elf, canonicalBaserom);
    if (!rawComparison.rawBytesExact) fail('linked target bytes differ from the accepted ROM reference: ' + target.symbol);
    const linkedText = rawComparison.linkedBytes;
    const elfIdx = getElfIndex(elf);
    const linkedTextSection = (elfIdx.sectionsByName.get(target.sectionName) || [])[0];
    const linkedTextFunctions = verifyCompilerTextFunctions(
      elf,
      target,
      linkedTextSection,
      true,
    );
    const expectedBinding = target.isLocalFunction ? 0 : 1;
    const linkedSymbols = (elfIdx.symbolsByName.get(target.symbol) || []).filter((symbol) => (
      symbol.sectionIndex !== 0
      && (!target.isLocalFunction || (linkedTextSection && symbol.sectionIndex === linkedTextSection.index))
    ));
    if (linkedSymbols.length !== 1
        || linkedSymbols[0].value !== target.vramStartNumber
        || linkedSymbols[0].size !== primaryCompilerFunctionBytes(target)
        || linkedSymbols[0].binding !== expectedBinding || linkedSymbols[0].symbolType !== 2
        || !elf.sections[linkedSymbols[0].sectionIndex]
        || elf.sections[linkedSymbols[0].sectionIndex].name !== target.sectionName) {
      fail('linked target symbol placement drift: ' + target.symbol);
    }
    for (const owner of (target.atomicText ? [] : targetTextOwners(target).slice(1))) {
      const boundarySymbols = elfIdx.symbolsByName.get(owner.symbol) || [];
      if (boundarySymbols.length !== 1
          || boundarySymbols[0].value !== owner.vramStartNumber
          || boundarySymbols[0].size !== 0
          || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
          || !elf.sections[boundarySymbols[0].sectionIndex]
          || elf.sections[boundarySymbols[0].sectionIndex].name !== owner.sectionName) {
        fail('linked target preserved boundary symbol drift: ' + target.symbol + ' ' + owner.symbol);
      }
    }

    const cElf = target.translationUnit ? chunkElfCache.parse(cObject) : parseElfFile(cObject);
    verifyFinalIdoAncillarySectionsRemoved(cElf, target);
    const sourceObjectPath = path.join(output, compilationGroups.objectPath(target, '.source-object.o'));
    const sourceObjectElf = target.translationUnit ? chunkElfCache.parse(sourceObjectPath) : parseElfFile(sourceObjectPath);
    const cSection = cElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
    if (!cSection) fail('recorded C object target section is missing: ' + target.symbol);
    verifyCompilerTextFunctions(cElf, target, cSection);
    if (target.compilerTextTrailingZeroBytes) {
      verifyIdoTrailingZeroBytes(cElf, target, cSection, relocationRecords(cElf, textContract.inputTarget(target)));
    }
    const ownerResults = ownerFiles.map((record, ownerIndex) => {
      const { owner } = record;
      const cSections = cElf.sections.filter((section) => section.name === textContract.inputSection(target, target.atomicText ? target.sectionName : owner.sectionName));
      if (cSections.length !== 1 || cSections[0].size !== (target.atomicText ? target.bytes : owner.bytes)) {
        fail('recorded C object target section shape drift: ' + target.symbol + ' ' + owner.sectionName);
      }
      const fallbackElf = chunkElfCache.parse(record.fallbackObject);
      const fallbackSections = fallbackElf.sections.filter((section) => section.name === owner.sectionName);
      if (fallbackSections.length !== 1 || fallbackSections[0].size !== owner.bytes
          || !Buffer.from(elfSectionBytes(fallbackElf, fallbackSections[0])).equals(rawComparison.owners[ownerIndex].linkedBytes)) {
        fail('original assembly comparison bytes drift: ' + target.symbol + ' ' + owner.sectionName);
      }
      const prunedElf = chunkElfCache.parse(record.prunedObject);
      if (prunedElf.sections.some((section) => section.name === owner.sectionName)
          || (owner.ownerSymbolInSlice !== false && (!edgePadding(target) || target.symbol === owner.symbol || Boolean(physicalInterface(target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.symbol))) {
        fail('original assembly fallback remains a linked target owner: ' + target.symbol + ' ' + owner.sectionName);
      }
      return {
        ownerIndex,
        rowIndex: owner.rowIndex,
        primaryId: owner.primaryId,
        chunkIndex: owner.chunkIndex,
        sectionName: owner.sectionName,
        logicalOffset: owner.logicalOffset,
        bytes: owner.bytes,
        romStart: owner.romStartNumber,
        romEndExclusive: owner.romEndNumber,
        vramStart: owner.vramStartNumber,
        vramEndExclusive: owner.vramEndNumber,
        originalAssemblyFallback: owner.originalAssembly,
        fallbackObject: record.replacement.fallbackRelative,
        linkedSha256: rawComparison.owners[ownerIndex].linkedSha256,
        expectedSha256: rawComparison.owners[ownerIndex].expectedSha256,
        rawBytesExact: rawComparison.owners[ownerIndex].rawBytesExact,
        mapContribution: mapOwner.owners[ownerIndex].contribution,
      };
    });
    const retainedAssemblyResults = targetRetainedAssemblySlices(target, phase8.targets).map((retained) => {
      const replacement = replacements.get(retained.chunkIndex);
      if (!replacement) fail('retained assembly slice replacement is missing: ' + target.symbol + ' ' + retained.sectionName);
      const fallbackElf = chunkElfCache.parse(path.join(output, replacement.fallbackRelative));
      const prunedElf = chunkElfCache.parse(path.join(output, replacement.linkedChunkRelative));
      const fallbackSections = fallbackElf.sections.filter((section) => section.name === retained.sectionName);
      const prunedSections = prunedElf.sections.filter((section) => section.name === retained.sectionName);
      const linkedSections = elf.sections.filter((section) => section.name === retained.sectionName);
      const cSections = cElf.sections.filter((section) => section.name === retained.sectionName);
      if (fallbackSections.length !== 1 || prunedSections.length !== 1
          || linkedSections.length !== 1 || cSections.length !== 0
          || fallbackSections[0].type !== 1 || fallbackSections[0].flags !== (retained.executable ? 6 : 2)
          || prunedSections[0].type !== 1 || prunedSections[0].flags !== (retained.executable ? 6 : 2)
          || fallbackSections[0].size !== retained.bytes || prunedSections[0].size !== retained.bytes) {
        fail('retained assembly slice object ownership drift: ' + target.symbol + ' ' + retained.sectionName);
      }
      const fallbackBytes = Buffer.from(elfSectionBytes(fallbackElf, fallbackSections[0]));
      const prunedBytes = Buffer.from(elfSectionBytes(prunedElf, prunedSections[0]));
      const linkedBytes = Buffer.from(elfSectionBytes(elf, linkedSections[0]));
      const expectedBytes = Buffer.from(canonicalBaserom.subarray(retained.romStartNumber, retained.romEndNumber));
      const expectedSha256 = sha256Buffer(expectedBytes);
      const mapRecord = mapOwner.retainedAssemblySlices.find((record) => (
        record.rowIndex === retained.rowIndex && record.sectionName === retained.sectionName
      ));
      if (!fallbackBytes.equals(prunedBytes)
          || !prunedBytes.equals(expectedBytes)
          || !linkedBytes.equals(expectedBytes)
          || !mapRecord
          || mapRecord.linkedOwner !== replacement.linkedChunkRelative) {
        fail('retained assembly slice bytes or linked ownership drift: ' + target.symbol + ' ' + retained.sectionName);
      }
      return {
        rowIndex: retained.rowIndex,
        primaryId: retained.primaryId,
        chunkIndex: retained.chunkIndex,
        sectionName: retained.sectionName,
        romStart: retained.romStartNumber,
        romEndExclusive: retained.romEndNumber,
        vramStart: retained.vramStartNumber,
        vramEndExclusive: retained.vramEndNumber,
        bytes: retained.bytes,
        executable: retained.executable,
        ...(retained.retainedPaddingId ? { retainedPaddingId: retained.retainedPaddingId } : {}),
        originalAssembly: retained.originalAssembly,
        originalAssemblySha256: retained.originalAssemblySha256,
        linkedOwner: mapRecord.linkedOwner,
        mapContribution: mapRecord.contribution,
        fallbackObject: replacement.fallbackRelative,
        linkedSha256: sha256Buffer(linkedBytes),
        expectedSha256,
        rawBytesExact: true,
      };
    });
    const relocations = relocationRecords(cElf, target);
    if (!sameJson(relocations, target.expectedRelocations)) fail('recorded C object relocation drift: ' + target.symbol);
    const auxiliaryResults = [];
    for (const auxiliary of target.auxiliarySections) {
      const auxiliaryReplacement = replacements.get(auxiliary.ownerChunkIndex);
      if (!auxiliaryReplacement) fail('auxiliary replacement chunk is missing: ' + target.symbol + ' ' + auxiliary.outputSection);
      const fallbackElf = chunkElfCache.parse(path.join(output, auxiliaryReplacement.fallbackRelative));
      const prunedElf = chunkElfCache.parse(path.join(
        output,
        'objects',
        'assembly',
        'chunk_' + String(auxiliary.ownerChunkIndex).padStart(3, '0') + '.o',
      ));
      const tail = auxiliaryReplacement.auxiliaryTails.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const prefix = auxiliaryReplacement.auxiliaryPrefixes.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!prefix || !tail) fail('auxiliary retained-fragment record is missing: ' + target.symbol + ' ' + auxiliary.outputSection);
      const linkedComparison = compareLinkedAuxiliaryBytes(target, auxiliary, elf, canonicalBaserom);
      if (!linkedComparison.rawBytesExact
          || linkedComparison.linkedSha256 !== auxiliary.expectedLinkedSha256
          || linkedComparison.expectedSha256 !== auxiliary.expectedLinkedSha256) {
        fail('linked auxiliary bytes differ from the accepted ROM reference: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const auxiliaryMapOwner = verifyAuxiliaryMapOwner(target, auxiliary, tail, mapText, prefix);
      const retainedInteriorBefore = verifyInteriorArtifacts(target, auxiliary, output, canonicalBaserom, elf);
      const recordedInteriors = auxiliaryReplacement.auxiliaryInteriors || [];
      const expectedInterior = interiorRecord(target, auxiliary);
      const matches = recordedInteriors.filter((record) => record.symbol === target.symbol && record.outputSection === auxiliary.outputSection);
      if (matches.length !== (expectedInterior ? 1 : 0) || (expectedInterior
          && !Object.entries(expectedInterior).every(([key, value]) => isDeepStrictEqual(matches[0][key], value)))) {
        fail('retained interior replacement record drift');
      }
      const sourceAuxiliaryEvidence = verifyAuxiliarySourceObjectSection(
        sourceObjectElf,
        target,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified source object',
      );
      const cAuxiliaryEvidence = verifyAuxiliaryLinkedObjectSection(
        cElf,
        target,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified C object',
      );
      const cAuxiliaryBytes = cAuxiliaryEvidence.bytes;
      const auxiliaryRelocations = cAuxiliaryEvidence.relocations;
      const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
        cAuxiliaryBytes,
        auxiliaryRelocations,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified C object',
        linkedComparison.linkedBytes,
      );
      if (!cAuxiliaryBytes.equals(sourceAuxiliaryEvidence.selectedBytes)
          || !sameJson(auxiliaryRelocations, sourceAuxiliaryEvidence.relocations)) {
        fail('recorded C object auxiliary evidence drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const fallbackAuxiliarySections = fallbackElf.sections.filter((section) => section.name === auxiliary.outputSection);
      const fallbackOffset = auxiliary.romStartNumber - auxiliary.ownerRomStartNumber;
      if (fallbackAuxiliarySections.length !== 1
          || fallbackAuxiliarySections[0].size !== auxiliary.ownerSectionBytes
          || sha256Buffer(Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0])).subarray(
            fallbackOffset,
            fallbackOffset + auxiliary.bytes,
          )) !== auxiliary.expectedLinkedSha256) {
        fail('original assembly auxiliary comparison bytes drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      verifyAuxiliaryPaddingBytes(
        Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0])).subarray(
          fallbackOffset,
          fallbackOffset + auxiliary.bytes,
        ),
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified fallback bytes',
      );
      if (prunedElf.sections.some((section) => section.name === auxiliary.outputSection)) {
        fail('original assembly auxiliary table remains a linked owner: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const fallbackOwnerBytes = Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0]));
      const prefixContract = auxiliaryRetainedContract(auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - auxiliary.ownerRomStartNumber;
      const expectedPrefixBytes = Buffer.from(fallbackOwnerBytes.subarray(
        prefixOffset,
        prefixOffset + prefixContract.bytes,
      ));
      if (prefix.prefixBytes !== expectedPrefixBytes.length
          || sha256Buffer(expectedPrefixBytes) !== prefixContract.sha256) {
        fail('accepted assembly auxiliary prefix size or bytes drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      let prefixBinarySha256 = null;
      let prefixObjectSha256 = null;
      if (prefix.prefixBytes > 0) {
        const prefixBinary = resolveRelative(output, prefix.binaryRelative, 'auxiliary preserved-prefix binary');
        const prefixObject = resolveRelative(output, prefix.objectRelative, 'auxiliary preserved-prefix object');
        if (!fs.existsSync(prefixBinary) || !fs.existsSync(prefixObject)) {
          fail('auxiliary preserved-prefix artifact is missing: ' + target.symbol);
        }
        const prefixBinaryBytes = fs.readFileSync(prefixBinary);
        prefixBinarySha256 = sha256Buffer(prefixBinaryBytes);
        prefixObjectSha256 = sha256File(prefixObject);
        if (!prefixBinaryBytes.equals(expectedPrefixBytes)
            || (prefix.binarySha256 && prefixBinarySha256 !== prefix.binarySha256)
            || (prefix.objectSha256 && prefixObjectSha256 !== prefix.objectSha256)) {
          fail('auxiliary preserved-prefix artifact identity drift: ' + target.symbol);
        }
        validateAuxiliaryPrefixObject(parseElfFile(prefixObject), auxiliary, expectedPrefixBytes);
      }
      const tailOffset = auxiliary.ownerTailRomStartNumber - auxiliary.ownerRomStartNumber;
      const expectedTailBytes = Buffer.from(fallbackOwnerBytes.subarray(
        tailOffset,
        tailOffset + auxiliary.ownerTailBytes,
      ));
      if (tail.tailBytes !== expectedTailBytes.length) {
        fail('accepted assembly auxiliary tail size drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      if (tail.tailBytes > 0) {
        const tailObject = resolveRelative(output, tail.objectRelative, 'auxiliary preserved-tail object');
        if (!fs.existsSync(tailObject)) fail('auxiliary preserved-tail object is missing: ' + target.symbol);
        const tailElf = parseElfFile(tailObject);
        validateAuxiliaryTailObject(tailElf, auxiliary, expectedTailBytes);
      }
      auxiliaryResults.push({
        retainedInteriorBefore,
        kind: auxiliary.kind,
        compilerSection: auxiliary.compilerSection,
        ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
        outputSection: auxiliary.outputSection,
        romStart: auxiliary.romStartNumber,
        romEndExclusive: auxiliary.romEndNumber,
        vramStart: auxiliary.vramStartNumber,
        vramEndExclusive: auxiliary.vramEndNumber,
        bytes: auxiliary.bytes,
        entryBytes: auxiliary.entryBytes,
        trailingPaddingBytes: auxiliary.trailingPaddingBytes,
        trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
        alignment: auxiliary.alignment,
        objectSha256: auxiliary.expectedObjectSha256,
        ...(sourceAuxiliaryEvidence.sourceObjectPrefix === null ? {} : {
          sourceObjectPrefix: sourceAuxiliaryEvidence.sourceObjectPrefix,
        }),
        linkedSha256: linkedComparison.linkedSha256,
        expectedLinkedSha256: auxiliary.expectedLinkedSha256,
        rawBytesExact: linkedComparison.rawBytesExact,
        ownerRowIndex: auxiliary.ownerRowIndex,
        linkedOwner: auxiliaryMapOwner.linkedOwner,
        mapContribution: auxiliaryMapOwner.contribution,
        acceptedAssemblyPrefixBytes: prefix.prefixBytes,
        acceptedAssemblyPrefixInputSection: prefix.inputSection,
        acceptedAssemblyPrefixSha256: prefix.prefixSha256,
        acceptedAssemblyPrefixRomStart: prefix.romStart,
        acceptedAssemblyPrefixRomEndExclusive: prefix.romEndExclusive,
        acceptedAssemblyPrefixVramStart: prefix.vramStart,
        acceptedAssemblyPrefixVramEndExclusive: prefix.vramEndExclusive,
        acceptedAssemblyPrefixOwner: auxiliaryMapOwner.prefixOwner,
        acceptedAssemblyPrefixMapContribution: auxiliaryMapOwner.prefixContribution,
        ...(prefix.prefixBytes > 0 ? {
          acceptedAssemblyPrefixBinary: prefix.binaryRelative,
          acceptedAssemblyPrefixBinarySha256: prefixBinarySha256,
          acceptedAssemblyPrefixObject: prefix.objectRelative,
          acceptedAssemblyPrefixObjectSha256: prefixObjectSha256,
        } : {}),
        acceptedAssemblyTailBytes: tail.tailBytes,
        acceptedAssemblyTailInputSection: tail.inputSection,
        acceptedAssemblyTailSha256: tail.tailSha256,
        acceptedAssemblyTailRomStart: tail.romStart,
        acceptedAssemblyTailRomEndExclusive: tail.romEndExclusive,
        acceptedAssemblyTailVramStart: tail.vramStart,
        acceptedAssemblyTailVramEndExclusive: tail.vramEndExclusive,
        acceptedAssemblyTailOwner: auxiliaryMapOwner.tailOwner,
        acceptedAssemblyTailMapContribution: auxiliaryMapOwner.tailContribution,
        relocations: auxiliary.expectedRelocations,
      });
    }
    const sourceObjectTarget = sourceObjectEvidence.targets.find((record) => record.symbol === target.symbol);
    if (!sourceObjectTarget) fail('verified source-to-object target record is missing: ' + target.symbol);

    targetResults.push({
      representationSha256: representation.representationSha256,
      symbol: target.symbol,
      source: target.source,
      originalAssemblyFallback: target.originalAssembly,
      rowIndex: target.rowIndex,
      primaryId: target.primaryId,
      sectionName: target.sectionName,
      romStart: target.romStartNumber,
      romEndExclusive: target.romEndNumber,
      vramStart: target.vramStartNumber,
      bytes: target.bytes,
      textSha256: sha256Buffer(linkedText),
      rawBytesExact: rawComparison.rawBytesExact,
      linkedTargetSha256: rawComparison.linkedTargetSha256,
      expectedTargetSha256: rawComparison.expectedTargetSha256,
      differingByteCount: rawComparison.differingByteCount,
      differingInstructionWordCount: rawComparison.differingInstructionWordCount,
      firstDifferenceOffset: rawComparison.firstDifferenceOffset,
      linkedSymbolValue: linkedTextFunctions[0].value,
      compilerTextFunctions: linkedTextFunctions,
      linkedOwner: mapOwner.linkedOwner,
      mapContribution: mapOwner.contribution,
      owners: ownerResults,
      retainedAssemblySlices: retainedAssemblyResults,
      ...(edgePadding(target) ? { physicalOwnerEvidence: verifyEdgePhysicalOwner(target, chunkElfCache.parse(ownerFiles[0].fallbackObject), chunkElfCache.parse(ownerFiles[0].prunedObject), cElf, elf, canonicalBaserom, edgeInterfaceSymbols(phase8), sliceCustody(phase8.targets)) } : {}),
      relocations,
      auxiliarySections: auxiliaryResults,
      sourceObjectEvidence: sourceObjectTarget,
    });
  }

  verifyTuDataOwnership(phase8, output, elf, canonicalBaserom, textLinkContext.mapView, replacements, chunkElfCache);
  const layout = readJson(files.layout);
  verifyPhase8Layout(phase8, layout, replacements);
  const objectManifest = verifyObjectManifest(output, phase8, sourceObjectEvidence);
  for (const target of phase8.targets.filter(t=>t.atomicText)) atomic.verifyInputReferences(target,
    readJson(path.join(output,'objects/manifest.json')).linkedObjects.map(record=>resolveRelative(output,record.path,'atomic verified input object')),
    path.join(output,compilationGroups.objectPath(target)));
  const asmDiffer = options.decodedDiagnostics === true ? phase8.targets.map((target) => measure(targetStage('verify-target', target.symbol), () => runTargetAsmDiffer(phase8, target, {
    output,
    asmDifferRoot: options.asmDifferRoot,
    python: options.splatPython,
    objdump: options.objdump,
    objcopy: options.objcopy,
    canonicalBaserom,
    linkContext: textLinkContext,
  }))) : null;
  const verification = {
    schemaVersion: 7,
    status: 'pass',
    counts: {
      primaryRows: phase8.model.rows.length,
      linkSlices: outputModel.slices.length,
      overlayReservations: phase8.model.overlays.length,
      representedBytes: elfResult.representedBytes,
      loadHeaders: elfResult.loadHeaderCount,
      symbols: elfResult.symbolCount,
      mapSections: mapResult.sectionMentions,
      matchingCOwners: phase8.targets.length,
      matchingCTextOwners: phase8.targets.reduce((sum, target) => sum + targetTextOwners(target).length, 0),
      auxiliarySectionOwners: sourceObjectEvidence.counts.auxiliarySections,
      originalAssemblyFallbacks: replacements.size,
      sourceObjectProofs: sourceObjectEvidence.counts.proofTargets,
      pureCTargets: sourceObjectEvidence.counts.pureTargets,
      hybridCTargets: sourceObjectEvidence.counts.hybridTargets,
      compilerAssemblyRewrites: sourceObjectEvidence.counts.compilerAssemblyRewrites,
      loadRelevantRelocations: sourceObjectEvidence.counts.loadRelevantRelocations,
      ancillaryRelocations: sourceObjectEvidence.counts.ancillaryRelocations,
      retiredPdrRelocations: sourceObjectEvidence.counts.retiredPdrRelocations,
    },
    outputs: {
      elf: { bytes: fs.statSync(files.elf).size, sha256: sha256File(files.elf) },
      map: { bytes: fs.statSync(files.map).size, sha256: sha256File(files.map) },
      rom: { bytes: romResult.bytes, sha256: romResult.romSha256 },
      codeRegionSha256: romResult.codeSha256,
      layout: { bytes: fs.statSync(files.layout).size, sha256: sha256File(files.layout) },
      elfReport: { bytes: fs.statSync(files.elfReport).size, sha256: sha256File(files.elfReport) },
      objectManifest: { bytes: objectManifest.bytes, sha256: objectManifest.sha256 },
    },
    sourceObjectEvidence,
    targets: targetResults,
    preservation: {
      fullRomExact: true,
      acceptedRowsPreserved: phase8.model.rows.length,
      acceptedSlicesPreserved: phase8.model.slices.length,
      overlayDescriptorsPreserved: phase8.model.overlays.length,
      originalAssemblyTargetsNotLinked: true,
      originalAssemblyAuxiliaryTablesNotLinked: true,
    },
    elfRomBinding,
    decodedDiagnostics: asmDiffer === null
      ? { status: 'not-run', reason: 'raw-exact-with-elf-rom-binding' }
      : { status: 'pass', targets: asmDiffer },
  };
  chunkElfCache.verifyFresh();
  measure('verify-linked-view-final-identity', () => textContract.finishLinkContext(textLinkContext));
  verifiedOutputs.set(verification, { output, proofScope });
  return verification;
}

function validateRecordedPhase8Build(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => validateRecordedPhase8BuildProfiled(phase8, options));
}

function validateRecordedPhase8BuildProfiled(phase8, options) {
  const output = path.resolve(options.output);
  const buildReport = options.buildReport;
  if (!sameJson(buildReport?.acceptedInputs?.logicalFunctionConfig, phase8.logicalFunctionConfigIdentity)) fail('recorded logical function registry drift');
  if (!sameJson(buildReport?.acceptedInputs?.compilationGroupConfig, phase8.groupConfigIdentity)) fail('recorded compilation group registry drift');
  if (!sameJson(buildReport?.acceptedInputs?.translationUnitsConfig, phase8.translationUnitsConfigIdentity)) fail('recorded translation units registry drift');
  const verification = options.verification;
  const construction = buildReport?.schemaVersion === 8 && buildReport.status === 'constructed';
  if (!(construction || buildReport?.schemaVersion === 7 && buildReport.status === 'pass'
      && buildReport.verification?.schemaVersion === 6 && buildReport.verification.status === 'pass')
      || construction && (buildReport.verification !== undefined || buildReport.sourceObjectEvidence !== undefined)) {
    fail('recorded Phase 8 build report did not pass');
  }
  if (!verification || verification.schemaVersion !== 7 || verification.status !== 'pass') {
    fail('current Phase 8 verification result did not pass');
  }
  verifyRecordedSharedAuxiliaryScript(phase8, output);
  verifyRecordedEdgePadding(phase8, output, verification);
  if (typeof options.compilerSha256 !== 'string' || buildReport.compiler.sha256 !== options.compilerSha256) {
    fail('recorded KMC compiler identity drift');
  }
  if (options.compiler && !sameJson(buildReport.compiler, { ...options.compiler, usedToBuildTarget: true })) fail('recorded compiler invocation contract drift');
  if (options.compilerProfiles) {
    if (!sameJson(buildReport.compilerProfiles, options.compilerProfiles)) {
      fail('recorded compiler profiles invocation contract drift');
    }
    if (!sameJson(buildReport.acceptedInputs?.compilerProfilesConfig, phase8.compilerProfilesConfigIdentity)) {
      fail('recorded compiler profiles config identity drift');
    }
    if (!sameJson(buildReport.acceptedInputs?.compilerProfileManifests, phase8.compilerProfileManifestIdentities)) {
      fail('recorded compiler profile manifest identity drift');
    }
  }
  if (options.runtime && !sameJson(buildReport.runtime, pathIndependentRuntime(options.runtime))) fail('recorded runtime identity drift');
  const recordedToolchain = buildReport.acceptedInputs && buildReport.acceptedInputs.gnuBinutils26;
  const recordedLinkage = buildReport.acceptedInputs && buildReport.acceptedInputs.linkageConfig;
  const recordedMultiOwner = buildReport.acceptedInputs && buildReport.acceptedInputs.multiOwnerConfig;
  const recordedPolicy = buildReport.acceptedInputs && buildReport.acceptedInputs.sourcePolicy;
  if (!recordedToolchain
      || recordedToolchain.manifestPath !== phase8.toolchain.identity.manifestPath
      || recordedToolchain.manifestSha256 !== phase8.toolchain.identity.manifestSha256
      || recordedToolchain.buildProvenancePath !== phase8.toolchain.identity.buildProvenancePath
      || recordedToolchain.buildProvenanceSha256 !== phase8.toolchain.identity.buildProvenanceSha256
      || !recordedLinkage
      || recordedLinkage.path !== phase8.linkageConfigIdentity.path
      || recordedLinkage.bytes !== phase8.linkageConfigIdentity.bytes
      || recordedLinkage.sha256 !== phase8.linkageConfigIdentity.sha256
      || !recordedMultiOwner
      || recordedMultiOwner.path !== phase8.multiOwnerConfigIdentity.path
      || recordedMultiOwner.bytes !== phase8.multiOwnerConfigIdentity.bytes
      || recordedMultiOwner.sha256 !== phase8.multiOwnerConfigIdentity.sha256
      || !recordedPolicy
      || recordedPolicy.path !== normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH))
      || recordedPolicy.bytes !== fs.statSync(POLICY_CONFIG_PATH).size
      || recordedPolicy.sha256 !== sha256File(POLICY_CONFIG_PATH)
      || !construction && JSON.stringify(buildReport.sourceObjectEvidence) !== JSON.stringify(verification.sourceObjectEvidence)) {
    fail('recorded toolchain, linkage contract, or source-to-object evidence drift');
  }
  const recordedSources = buildReport.acceptedInputs && buildReport.acceptedInputs.cSources;
  const recordedDependencies = buildReport.acceptedInputs && buildReport.acceptedInputs.cDependencies;
  const recordedTargets = buildReport.targetReplacements;
  const independent = verifiedOutputs.get(verification);
  if (!independent || independent.proofScope.phase8 !== phase8 || independent.output !== output) fail('recorded build requires independent verification from this invocation');
  if (!Array.isArray(recordedSources) || recordedSources.length !== phase8.targets.length
      || !Array.isArray(recordedDependencies)
      || !Array.isArray(recordedTargets) || recordedTargets.length !== phase8.targets.length) {
    fail('recorded Phase 8 source/object census drift');
  }
  const expectedDependencies = new Map();
  for (const record of verification.sourceObjectEvidence.targets) {
    for (const dependency of record.dependencies) expectedDependencies.set(dependency.path, dependency);
  }
  if (!sameJson(recordedDependencies, [...expectedDependencies.values()].sort((left, right) => left.path.localeCompare(right.path)))) {
    fail('recorded Phase 8 preprocessing dependency census drift');
  }
  const targetCount = phase8.targets.length;
  const recordedSourcesByPath = new Map();
  for (const record of recordedSources) {
    if (record && !recordedSourcesByPath.has(record.path)) recordedSourcesByPath.set(record.path, record);
  }
  const reportVerification = construction ? verification : buildReport.verification;
  const buildIndexes = textContract.createBuildRecordIndexes(buildReport, targetCount, reportVerification);
  const verifiedIndex = textContract.createReportIndex(verification.targets, targetCount);
  require('../current_workflow').withCanonicalRoot(output, () => {
  for (const target of phase8.targets) {
    const source = recordedSourcesByPath.get(target.source);
    const { replacement, verified: embeddedVerified } = textContract.buildTargetRecords(buildReport, target, targetCount,
      reportVerification, buildIndexes);
    const representation = independent.proofScope.representations.get(target.symbol);
    if (embeddedVerified.representationSha256 !== representation.representationSha256) fail('recorded independent representation digest drift');
    const verifiedTarget = textContract.uniqueReportTarget(verification.targets, target.symbol, targetCount, verifiedIndex);
    if (verifiedTarget.representationSha256 !== representation.representationSha256) fail('current independent representation digest drift');
    const directObject = isDirectObjectProfile(target.compilerProfile);
    const expectedProfileId = targetCompilerProfileId(target);
    if ((replacement.compilerProfile || DEFAULT_PROFILE_ID) !== expectedProfileId) {
      fail('recorded target compiler profile drift: ' + target.symbol);
    }
    textContract.withSourceObjectProof(output, target, verifiedTarget.sourceObjectEvidence, proof => {
      const checks = [
        ['sourceObject', 'sourceObjectSha256', proof.artifacts.object],
        ['cObject', 'cObjectSha256', proof.artifacts.linkedObjectAfterAncillaryRemoval],
        ...(directObject
          ? [['rawCompilerObject', 'rawCompilerObjectSha256', proof.artifacts.rawCompilerObject]]
          : [
            ['compilerAssembly', 'compilerAssemblySha256', proof.artifacts.compilerAssembly],
            ['linkedAssembly', 'linkedAssemblySha256', proof.artifacts.sectionAdjustedAssembly],
          ]),
      ];
      for (const [pathField, hashField, artifact] of checks) {
        if (!artifact || replacement[pathField] !== artifact.path || replacement[hashField] !== artifact.sha256) {
          fail('recorded producer artifact drift');
        }
      }
      if (directObject && (replacement.compilerAssembly !== null || replacement.compilerAssemblySha256 !== null
          || replacement.linkedAssembly !== null || replacement.linkedAssemblySha256 !== null)) {
        fail('recorded direct-object target unexpectedly carries assembly artifacts');
      }
      if (replacement.objectTextSha256 !== proof.finalObject.textSha256
          || !sameJson(replacement.objectTextOwners, proof.finalObject.textOwners)
          || !sameJson(replacement.relocations, proof.finalObject.loadRelevantRelocationsNormalized)
          || replacement.linkedTextSha256 !== verifiedTarget.textSha256) fail('recorded producer text or relocation drift');
    });
    const expectedInteriors = interiorRecords([target]).map((record) => ({ ...record,
      binarySha256: sha256File(path.join(output, record.binaryRelative)),
      objectSha256: sha256File(path.join(output, record.objectRelative)) }));
    if (!replacement || !isDeepStrictEqual(replacement.auxiliaryInteriors, expectedInteriors)) {
      fail('recorded Phase 8 retained interior artifact census or identity drift: ' + target.symbol);
    }
    if (!source || source.bytes !== fs.statSync(path.join(ROOT, ...target.source.split('/'))).size
        || source.sha256 !== target.sourceSha256 || !replacement || !verifiedTarget
        || replacement.source !== target.source || replacement.sourceSha256 !== target.sourceSha256
        || replacement.sourceClass !== verifiedTarget.sourceObjectEvidence.sourceClass
        || replacement.sourcePolicyDigest !== verifiedTarget.sourceObjectEvidence.sourcePolicyDigest
        || !sameJson(replacement.compilationInput, {
          path: target.source,
          ...verifiedTarget.sourceObjectEvidence.compilationInput,
        })
        || replacement.compilerAssemblyRewritten !== false
        || !sameJson(replacement.compilerTextFunctions, expectedCompilerTextFunctionEvidence(target))
        || !sameJson(verifiedTarget.compilerTextFunctions, expectedCompilerTextFunctionEvidence(target, true))
        || !Array.isArray(replacement.owners)
        || replacement.owners.length !== targetTextOwners(target).length
        || !Array.isArray(replacement.objectTextOwners)
        || replacement.objectTextOwners.length !== atomic.objectOwners(target).length
        || !Array.isArray(verifiedTarget.owners)
        || verifiedTarget.owners.length !== targetTextOwners(target).length
        || !Array.isArray(replacement.auxiliarySections)
        || !Array.isArray(replacement.auxiliaryTails)
        || !Array.isArray(verifiedTarget.auxiliarySections)
        || replacement.auxiliarySections.length !== target.auxiliarySections.length
        || replacement.auxiliaryTails.length !== target.auxiliarySections.length
        || verifiedTarget.auxiliarySections.length !== target.auxiliarySections.length
        || !replacement.sourceObjectProof
        || replacement.sourceObjectProof.path !== verifiedTarget.sourceObjectEvidence.proof.path
        || replacement.sourceObjectProof.bytes !== verifiedTarget.sourceObjectEvidence.proof.bytes
        || replacement.sourceObjectProof.sha256 !== verifiedTarget.sourceObjectEvidence.proof.sha256) {
      fail('recorded Phase 8 source-to-object provenance drift: ' + target.symbol);
    }
    for (const owner of targetTextOwners(target)) {
      const recordedOwner = replacement.owners.find((record) => record.rowIndex === owner.rowIndex);
      const verifiedOwner = verifiedTarget.owners.find((record) => record.rowIndex === owner.rowIndex);
      if (!recordedOwner || recordedOwner.sectionName !== owner.sectionName
          || recordedOwner.chunkIndex !== owner.chunkIndex
          || recordedOwner.logicalOffset !== owner.logicalOffset
          || recordedOwner.bytes !== owner.bytes
          || recordedOwner.originalAssemblyFallback !== owner.originalAssembly
          || recordedOwner.originalAssemblySha256 !== owner.originalAssemblySha256
          || !verifiedOwner || verifiedOwner.sectionName !== owner.sectionName
          || verifiedOwner.logicalOffset !== owner.logicalOffset
          || verifiedOwner.rawBytesExact !== true) {
        fail('recorded Phase 8 multi-owner provenance drift: ' + target.symbol + ' ' + owner.sectionName);
      }
    }
    for (const auxiliary of target.auxiliarySections) {
      const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
      const expectedCompiledOccurrences = auxiliary.compilerOccurrences && auxiliary.compilerOccurrences.map((occurrence) => ({
        label: occurrence.label,
        offset: occurrence.offset,
        bytes: occurrence.bytes,
        entries: occurrence.entries,
        alignment: occurrence.alignment,
        alignmentDirectives: occurrence.alignmentDirectives,
        ...(occurrence.paddingBefore ? { paddingBefore: { ...occurrence.paddingBefore } } : {}),
        objectSha256: occurrence.expectedObjectSha256,
        acceptedObjectSha256: occurrence.expectedObjectSha256,
        expectedLinkedSha256: occurrence.expectedLinkedSha256,
        loadRelevantRelocationsNormalized: occurrence.expectedRelocations,
      }));
      const expectedVerifiedOccurrences = expectedCompiledOccurrences && expectedCompiledOccurrences.map((occurrence) => ({
        ...occurrence,
        linkedSha256: occurrence.expectedLinkedSha256,
        rawLinkedBytesExact: true,
      }));
      const expectedCompiledPrefix = auxiliary.preservedPrefix ? {
        inputSection: prefix.inputSection,
        alignment: prefix.alignment,
        bytes: prefix.bytes,
        sha256: prefix.sha256,
        romStart: prefix.romStart,
        romEndExclusive: prefix.romEndExclusive,
        vramStart: prefix.vramStart,
        vramEndExclusive: prefix.vramEndExclusive,
        ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
      } : undefined;
      const expectedSourceObjectPrefix = expectedAuxiliarySourceObjectPrefixEvidence(auxiliary);
      const compiledAuxiliary = replacement.auxiliarySections.find((record) => record.outputSection === auxiliary.outputSection);
      const recordedTail = replacement.auxiliaryTails.find((record) => record.outputSection === auxiliary.outputSection);
      const verifiedAuxiliary = verifiedTarget.auxiliarySections.find((record) => record.outputSection === auxiliary.outputSection);
      if (!compiledAuxiliary
          || !isDeepStrictEqual(compiledAuxiliary.retainedInteriorBefore, projectInterior(auxiliary))
          || compiledAuxiliary.compilerSection !== auxiliary.compilerSection
          || compiledAuxiliary.bytes !== auxiliary.bytes
          || compiledAuxiliary.sha256 !== auxiliary.expectedObjectSha256
          || compiledAuxiliary.entryBytes !== auxiliary.entryBytes
          || compiledAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || compiledAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || compiledAuxiliary.alignment !== auxiliary.alignment
          || compiledAuxiliary.flags !== 2
          || !sameJson(compiledAuxiliary.relocations, auxiliary.expectedRelocations)
          || !sameCompilerOccurrenceEvidence(compiledAuxiliary.compilerOccurrences, expectedCompiledOccurrences)
          || !sameJson(compiledAuxiliary.preservedPrefix, expectedCompiledPrefix)
          || !sameJson(compiledAuxiliary.sourceObjectPrefix, expectedSourceObjectPrefix)
          || !recordedTail
          || recordedTail.symbol !== target.symbol
          || recordedTail.inputSection !== auxiliary.ownerTailSection
          || recordedTail.sectionType !== 'SHT_PROGBITS'
          || !sameJson(recordedTail.sectionFlags, ['SHF_ALLOC'])
          || recordedTail.alignment !== auxiliary.ownerTailAlignment
          || recordedTail.tableBytes !== auxiliary.bytes
          || recordedTail.entryBytes !== auxiliary.entryBytes
          || recordedTail.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || recordedTail.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || recordedTail.tailBytes !== auxiliary.ownerTailBytes
          || recordedTail.tailSha256 !== auxiliary.ownerTailSha256
          || recordedTail.romStart !== auxiliary.ownerTailRomStartNumber
          || recordedTail.romEndExclusive !== auxiliary.ownerTailRomEndNumber
          || recordedTail.vramStart !== auxiliary.ownerTailVramStartNumber
          || recordedTail.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
          || recordedTail.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || recordedTail.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256
          || !verifiedAuxiliary
          || verifiedAuxiliary.entryBytes !== auxiliary.entryBytes
          || verifiedAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || verifiedAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || verifiedAuxiliary.objectSha256 !== auxiliary.expectedObjectSha256
          || !sameCompilerOccurrenceEvidence(verifiedAuxiliary.compilerOccurrences, expectedVerifiedOccurrences)
          || !sameJson(verifiedAuxiliary.sourceObjectPrefix, expectedSourceObjectPrefix)
          || verifiedAuxiliary.acceptedAssemblyPrefixBytes !== prefix.bytes
          || verifiedAuxiliary.acceptedAssemblyPrefixInputSection !== prefix.inputSection
          || verifiedAuxiliary.acceptedAssemblyPrefixSha256 !== prefix.sha256
          || verifiedAuxiliary.acceptedAssemblyPrefixRomStart !== prefix.romStart
          || verifiedAuxiliary.acceptedAssemblyPrefixRomEndExclusive !== prefix.romEndExclusive
          || verifiedAuxiliary.acceptedAssemblyPrefixVramStart !== prefix.vramStart
          || verifiedAuxiliary.acceptedAssemblyPrefixVramEndExclusive !== prefix.vramEndExclusive
          || (prefix.bytes > 0 && (
            verifiedAuxiliary.acceptedAssemblyPrefixBinary !== auxiliaryRetainedRelative(
              auxiliary.ownerChunkIndex,
              auxiliary.outputSection,
              'prefix',
              'bin',
            )
            || verifiedAuxiliary.acceptedAssemblyPrefixObject !== auxiliaryRetainedRelative(
              auxiliary.ownerChunkIndex,
              auxiliary.outputSection,
              'prefix',
              'o',
            )
            || typeof verifiedAuxiliary.acceptedAssemblyPrefixBinarySha256 !== 'string'
            || typeof verifiedAuxiliary.acceptedAssemblyPrefixObjectSha256 !== 'string'
          ))
          || verifiedAuxiliary.linkedSha256 !== auxiliary.expectedLinkedSha256
          || verifiedAuxiliary.rawBytesExact !== true
          || verifiedAuxiliary.linkedOwner !== replacement.cObject) {
        fail('recorded Phase 8 auxiliary provenance drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      for (const [relative, expectedSha256, label] of [
        [recordedTail.binaryRelative, recordedTail.binarySha256, 'auxiliary tail binary'],
        [recordedTail.objectRelative, recordedTail.objectSha256, 'auxiliary tail object'],
      ]) {
        if (!relative && auxiliary.ownerTailBytes === 0) continue;
        const file = resolveRelative(output, relative, `recorded ${label}`);
        if (!fs.existsSync(file) || sha256File(file) !== expectedSha256) {
          fail(`recorded Phase 8 ${label} identity drift: ${target.symbol}`);
        }
      }
    }
    for (const [relative, expectedSha256, label] of [
      [replacement.cObject, replacement.cObjectSha256, 'object'],
      ...(replacement.assemblerObject ? [[replacement.assemblerObject, replacement.assemblerObjectSha256, 'unsplit assembler object']] : []),
      ...(directObject
        ? [[replacement.rawCompilerObject, replacement.rawCompilerObjectSha256, 'raw compiler object']]
        : [
          [replacement.compilerAssembly, replacement.compilerAssemblySha256, 'compiler assembly'],
          [replacement.linkedAssembly, replacement.linkedAssemblySha256, 'section-adjusted assembly'],
        ]),
      [replacement.compilationInput.path, replacement.compilationInput.sha256, 'KMC compilation input'],
      [replacement.sourceObjectProof.path, replacement.sourceObjectProof.sha256, 'source-to-object proof'],
    ]) {
      const file = resolveRelative(output, relative, `recorded ${label}`);
      if (!fs.existsSync(file) || sha256File(file) !== expectedSha256) {
        fail(`recorded Phase 8 ${label} identity drift: ${target.symbol}`);
      }
    }
  }
  textContract.verifyBuildRecordIndexes(buildIndexes);
  textContract.verifyReportIndex(verifiedIndex);
  });
  for (const name of ['elf', 'map', 'rom', 'layout', 'elfReport', 'objectManifest']) {
    const outputs = construction ? buildReport.outputs : buildReport.verification.outputs;
    if (!outputs[name] || outputs[name].sha256 !== verification.outputs[name].sha256
        || outputs[name].bytes !== verification.outputs[name].bytes) {
      fail(`recorded Phase 8 ${name} identity drift`);
    }
  }
  if (!construction && buildReport.verification.outputs.codeRegionSha256 !== verification.outputs.codeRegionSha256) {
    fail('recorded Phase 8 code-region identity drift');
  }
  if (!construction && JSON.stringify(buildReport.verification.targets) !== JSON.stringify(verification.targets)) {
    fail('recorded Phase 8 target proof drift');
  }
  return { schemaVersion: 7, status: 'pass' };
}

function pathIndependentRuntime(runtime) {
  return {
    tools: Object.fromEntries(Object.entries(runtime.tools).map(([name, record]) => [name, { bytes: record.bytes, sha256: record.sha256 }])),
    host: runtime.host,
    splat: runtime.splat,
    asmDiffer: runtime.asmDiffer,
  };
}

function verifyTuDataOwnership(phase8, output, elf, canonicalBaserom, mapView, replacements, chunkElfCache) {
  const elfIdx = getElfIndex(elf);
  const resolvedMapView = typeof mapView === 'string' ? preparedLink.prepareMap(mapView) : mapView;
  const parseObj = (filePath) => (chunkElfCache ? chunkElfCache.parse(filePath) : parseElfFile(filePath));
  for (const target of phase8.targets) {
    if (!target.translationUnit || target.tuMemberIndex !== 0) continue;
    const tu = target.translationUnit;
    const groups = [
      ['rodata', tu.rodataOwners || [], tu.rodataSymbols || [], 2],
      ['data', tu.dataOwners || [], tu.dataSymbols || [], 3],
    ].filter(([, owners]) => owners.length > 0);
    if (groups.length === 0 && !tu.bssContract) continue;
    const expectedOwner = compilationGroups.objectPath(target);
    const cElf = parseObj(path.join(output, expectedOwner));
    for (const [kind, owners, symbols, expectedFlags] of groups) {
      const linkedSectionsByName = new Map();
      for (const owner of owners) {
        const cSections = cElf.sections.filter((s) => s.name === owner.sectionName);
        if (cSections.length !== 1 || cSections[0].type !== 1 || cSections[0].flags !== expectedFlags || cSections[0].size !== owner.bytes) {
          fail(`recorded C TU ${kind} object section shape drift: ${tu.id} ${owner.sectionName}`);
        }
        const linkedSections = elfIdx.sectionsByName.get(owner.sectionName) || [];
        if (linkedSections.length !== 1 || linkedSections[0].type !== 1 || linkedSections[0].flags !== expectedFlags
            || linkedSections[0].address !== owner.vramStartNumber || linkedSections[0].size !== owner.bytes) {
          fail(`linked TU ${kind} section placement or shape drift: ${tu.id} ${owner.sectionName}`);
        }
        const linkedBytes = Buffer.from(elfSectionBytes(elf, linkedSections[0]));
        const expectedBytes = canonicalBaserom.subarray(owner.romStartNumber, owner.romEndNumber);
        if (!linkedBytes.equals(expectedBytes)) {
          fail(`linked TU ${kind} bytes differ from canonical baserom: ${tu.id} ${owner.sectionName}`);
        }
        linkedSectionsByName.set(owner.sectionName, linkedSections[0]);
        if (replacements) {
          const replacement = replacements.get(owner.chunkIndex);
          if (!replacement) fail(`TU ${kind} replacement chunk is missing: ${tu.id} ${owner.sectionName}`);
          const fallbackElf = parseObj(path.join(output, replacement.fallbackRelative));
          const prunedElf = parseObj(path.join(output, replacement.linkedChunkRelative));
          const fallbackSections = fallbackElf.sections.filter((s) => s.name === owner.sectionName);
          if (fallbackSections.length !== 1 || fallbackSections[0].size !== owner.bytes
              || !Buffer.from(elfSectionBytes(fallbackElf, fallbackSections[0])).equals(expectedBytes)) {
            fail(`original assembly TU ${kind} comparison bytes drift: ${tu.id} ${owner.sectionName}`);
          }
          if (prunedElf.sections.some((s) => s.name === owner.sectionName)
              || prunedElf.symbols.some((s) => s.name === owner.originalSymbol)) {
            fail(`original assembly TU ${kind} fallback remains a linked owner: ${tu.id} ${owner.sectionName}`);
          }
        }
        const block = preparedLink.mapBlock(resolvedMapView, owner.sectionName);
        if (!block) fail(`TU ${kind} linker-map section is missing: ${owner.sectionName}`);
        const contributionPattern = new RegExp('^\\s+' + escapeRegex(owner.sectionName) + '\\s+.*\\sobjects/');
        const contributions = block.filter((line) => contributionPattern.test(line));
        const forbiddenOwner = 'objects/assembly/chunk_' + String(owner.chunkIndex).padStart(3, '0') + '.o';
        if (contributions.length !== 1 || !contributions[0].includes(expectedOwner)
            || block.some((line) => line.includes(forbiddenOwner))) {
          fail(`TU ${kind} linker-map owner is not the sole matching C object: ${tu.id} ${owner.sectionName}`);
        }
      }
      for (const spec of symbols) {
        const owner = owners.find((o) => spec.offset >= o.tuOffset && spec.offset < o.tuEnd);
        const linkedSec = owner ? linkedSectionsByName.get(owner.sectionName) : null;
        const expectedBinding = spec.local ? 0 : 1;
        const expectedVram = owner ? owner.vramStartNumber + (spec.offset - owner.tuOffset) : -1;
        const matches = (elfIdx.symbolsByName.get(spec.symbol) || []).filter((sym) => (
          sym.sectionIndex !== 0 && (!spec.local || (linkedSec && sym.sectionIndex === linkedSec.index))
        ));
        if (!linkedSec || matches.length !== 1
            || matches[0].value !== expectedVram
            || matches[0].size !== spec.bytes
            || matches[0].binding !== expectedBinding
            || matches[0].symbolType !== 1
            || matches[0].sectionIndex !== linkedSec.index) {
          fail(`linked TU ${kind} symbol placement drift: ${tu.id} ${spec.symbol}`);
        }
      }
    }
    if (tu.bssContract) {
      if (cElf.sections.some((s) => s.name === '.bss' && s.size !== 0)
          || cElf.symbols.some((s) => [0xfff2, 0xff00, 0xff03].includes(s.sectionIndex))) {
        fail(`recorded C TU final object retained unprojected BSS/COMMON: ${tu.id}`);
      }
      if (tu.bssContract.staticBaseNumber !== null) {
        for (const spec of tu.bssContract.staticSymbols) {
          const expectedVram = (tu.bssContract.staticBaseNumber + spec.offset) >>> 0;
          const matches = (elfIdx.symbolsByName.get(spec.symbol) || []).filter((sym) => (
            sym.sectionIndex === 0xfff1 && sym.binding === 0 && sym.symbolType === 1
            && sym.value === expectedVram && sym.size === spec.bytes
          ));
          if (matches.length !== 1) {
            fail(`linked TU static BSS symbol placement drift: ${tu.id} ${spec.symbol}`);
          }
        }
      }
      for (const spec of tu.bssContract.commonSymbols) {
        const matches = (elfIdx.symbolsByName.get(spec.symbol) || []).filter((sym) => (
          sym.sectionIndex !== 0
        ));
        if (matches.length !== 1 || matches[0].sectionIndex !== 0xfff1
            || matches[0].binding !== 1 || matches[0].symbolType !== 1
            || matches[0].value !== spec.vramNumber || matches[0].size !== spec.bytes) {
          fail(`linked TU COMMON BSS symbol placement drift: ${tu.id} ${spec.symbol}`);
        }
      }
    }
  }
}

module.exports = {
  verifyEdgeMap,
  verifyTargetMapOwner,
  verifyAuxiliaryMapOwner,
  verifyTuDataOwnership,
  verifyRecordedEdgePadding,
  verifyInteriorGroupMapOwners,
  verifyObjectManifest,
  phase8VerificationModel,
  verifyPhase8Output,
  verifyPhase8OutputAsync,
  verifyElfRomBinding,
  createChunkElfCache,
  prepareVerifyPhase8Prelude,
  verifyPhase8OutputProfiled,
  finishVerifyPhase8Output,
  validateRecordedPhase8Build,
  validateRecordedPhase8BuildProfiled,
  pathIndependentRuntime,
};
