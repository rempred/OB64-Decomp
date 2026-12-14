'use strict';

const fs = require('fs');
const path = require('path');
const { isDeepStrictEqual } = require('util');
const textContract = require('../text_contract');
const preparedLink = require('../prepared_link_view');
const compilationGroups = require('../compilation_groups');
const atomic = require('../atomic_owner_union');
const { interiorRecord } = require('../auxiliary_interior');
const {
  SHIM_TEXT,
  OBJDUMP_SHIM_TEXT,
  elfStructuralReport,
  ensureDir,
  fail,
  hex,
  normalizePath,
  parseElfFile,
  readJson,
  renderLinkerScript,
  run,
  sha256Buffer,
  sha256File,
  writeJson,
} = require('../phase7_conventional');
const { auxiliaryInputSection, validateAuxiliaryOwnerGroups } = require('../active_targets');
const {
  parseNumber,
  sameJson,
  resolveRelative,
  loadCanonicalBaserom,
  targetTextOwners,
  targetsByChunk,
  parseJsonOutput,
  escapeRegex,
  constructionRepresentations,
} = require('./common');
const { edgePadding, sliceCustody, targetRetainedAssemblySlices, compareLinkedTargetBytes } = require('./physical_interface');
const {
  projectAuxiliarySourceObjectPrefix,
  auxiliaryRetainedRelative,
  auxiliaryTailRelative,
  auxiliaryRetainedContract,
} = require('./auxiliary');

const ACCEPTED_LAYOUT_SLICE_STRUCTURAL_FIELDS = [
  'sectionName',
  'romStart',
  'romEndExclusive',
  'vramStart',
  'vramEndExclusive',
  'placementKind',
  'overlayDescriptorId',
  'loadSlabId',
  'overlaySection',
  'executable',
  'executableRangeId',
  'nonExecutableRangeId',
  'retainedPaddingId',
];

function orderedAuxiliaryGroup(members) {
  return members.length > 1 || members.some(({ auxiliary }) => (
    auxiliary.preservedInteriorBefore || auxiliaryInputSection(auxiliary) !== auxiliary.outputSection
  ));
}

// Re-derived at rendering and verification; no persisted ownership certificate.

function sharedAuxiliaryContributions(members) {
  const auxiliary = members[0].auxiliary;
  const expected = [];
  const firstPrefix = auxiliaryRetainedContract(auxiliary, 'prefix');
  if (firstPrefix.bytes > 0) expected.push({ section: firstPrefix.inputSection, address: firstPrefix.vramStart,
    bytes: firstPrefix.bytes, owner: auxiliaryRetainedRelative(auxiliary.ownerChunkIndex, auxiliary.outputSection, 'prefix', 'o') });
  for (const member of members) {
    const interior = interiorRecord(member.target, member.auxiliary);
    if (interior) expected.push({ section: interior.inputSection, address: interior.vramStart,
      bytes: interior.bytes, owner: interior.objectRelative });
    expected.push({ section: auxiliaryInputSection(member.auxiliary), address: member.auxiliary.vramStartNumber,
      bytes: member.auxiliary.bytes, owner: compilationGroups.objectPath(member.target) });
  }
  const last = members[members.length - 1].auxiliary;
  const tail = auxiliaryRetainedContract(last, 'tail');
  if (tail.bytes > 0) expected.push({ section: tail.inputSection, address: tail.vramStart,
    bytes: tail.bytes, owner: auxiliaryTailRelative(last.ownerChunkIndex, last.outputSection, 'o') });
  return expected;
}

// Validate the finite language emitted by renderLinkerScript and this module.
// Arbitrary GNU ld input descriptions are not accepted: in particular a bare
// filename selects all of its sections without using a parenthesized selector.

function generatedLinkerSelectors(script) {
  const text = script.replace(/"(?:\\.|[^"\\])*"|\/\*[\s\S]*?\*\/|#[^\n]*/g,
    token => token.startsWith('"') ? token : token.replace(/[^\n]/g, ' '));
  const selectors = [];
  let depth = 0, pending = false, sections = false;
  const assignment = /^[A-Za-z_.$][A-Za-z0-9_.$]* = (?:0x[0-9A-F]{8}|\.(?: \+ 0x[0-9A-F]{8})?);$/;
  for (const raw of text.split(/\r?\n/)) {
    const line = raw.trim();
    if (!line) continue;
    if (pending) {
      if (line !== '{') fail('unsupported generated linker block');
      depth += 1; pending = false; continue;
    }
    if (line === '}') {
      if (depth === 0) fail('unbalanced generated linker block');
      depth -= 1; continue;
    }
    if (depth === 0) {
      if (!sections && line === 'SECTIONS') { sections = true; pending = true; continue; }
      if (!sections && (/^OUTPUT_FORMAT\("elf32-bigmips"\)$/.test(line)
          || /^OUTPUT_ARCH\(mips\)$/.test(line) || /^ENTRY\([A-Za-z_.$][A-Za-z0-9_.$]*\)$/.test(line))) continue;
      if (sections && assignment.test(line)) continue;
      fail('unsupported generated linker top-level statement');
    }
    if (depth === 1) {
      if (assignment.test(line)) continue;
      if (/^\.[A-Za-z_][A-Za-z0-9_.]* 0x[0-9A-F]{8}(?: \(NOLOAD\))? : AT\(0x[0-9A-F]{8}\)$/.test(line)
          || line === '/DISCARD/ :') { pending = true; continue; }
      if (line === '.bss 0 (NOLOAD) : {') { depth += 1; continue; }
      fail('unsupported generated linker output description');
    }
    if (assignment.test(line)) continue;
    const selector = /^(\*|objects\/[A-Za-z0-9_.$/\-]+)\s*\(\s*(\.[A-Za-z_][A-Za-z0-9_.]*)\s*\)$/.exec(line);
    if (!selector) fail('unsupported generated linker input description');
    selectors.push({ owner: selector[1], pattern: selector[2] });
  }
  if (!sections || depth !== 0 || pending) fail('incomplete generated linker script');
  return selectors;
}

function verifySharedAuxiliaryScript(phase8, script) {
  if (typeof script !== 'string') fail('shared auxiliary linker script is missing');
  const inputSelectors = generatedLinkerSelectors(script);
  const auxiliaryGroups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  const custody = sliceCustody(phase8.targets);
  for(const target of phase8.targets.filter(t=>edgePadding(t))){
    require('../active_targets').validateRetainedAuxiliaryComposition(target);
    for (const auxiliary of target.auxiliarySections) {
      // The full ordered block and selector census below prove these rows.
      if (orderedAuxiliaryGroup(auxiliaryGroups.get(auxiliary.outputSection))) continue;
      const owner = compilationGroups.objectPath(target), pattern = auxiliary.outputSection;
      if (!sameJson(inputSelectors.filter(s => s.pattern === pattern), [{owner, pattern}])) fail('retained auxiliary recorded selector drift');
    }
    for(const slice of target.row.slices){
      const claimed = custody.textBySection.get(slice.sectionName);
      const owner = claimed ? compilationGroups.objectPath(claimed.target) : 'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o';
      if(!sameJson(inputSelectors.filter(s=>s.pattern===slice.sectionName),[{owner,pattern:slice.sectionName}]))fail('retained padding recorded selector drift');
    }
  }
  for (const members of auxiliaryGroups.values()) {
    if (!orderedAuxiliaryGroup(members)) continue;
    const auxiliary = members[0].auxiliary;
    const name = auxiliary.outputSection;
    const stem = '__' + name.replace(/^\./, '').replace(/[^A-Za-z0-9_]/g, '_');
    const header = `  ${name} ${hex(auxiliary.ownerVramStartNumber)} : AT(${hex(auxiliary.ownerRomStartNumber)})`;
    const expected = [header, '  {', `    ${stem}_vram_start = .;`,
      ...(auxiliary.ownerSymbolInSlice === false
        ? []
        : [`    ${auxiliary.ownerSymbol} = . + ${hex(auxiliary.ownerSymbolVram - auxiliary.ownerVramStartNumber)};`]),
      ...sharedAuxiliaryContributions(members).map(record => `    ${record.owner}(${record.section})`),
      `    ${stem}_vram_end = .;`, '  }'].join('\n');
    const blocks = [...script.replace(/\r\n/g, '\n').matchAll(new RegExp(
      '^  ' + escapeRegex(name) + ' [^\\n]*\\n  \\{\\n[\\s\\S]*?^  \\}', 'gm'))];
    if (blocks.length !== 1 || blocks[0][0] !== expected) fail('shared auxiliary explicit linker selector drift: ' + name);
    const contributions = sharedAuxiliaryContributions(members);
    for (const section of new Set(contributions.map(record => record.section))) {
      if (section === '.rodata') continue;
      const selectors = inputSelectors.filter(selector => selector.pattern === section);
      const expectedSelectors = contributions.filter(record => record.section === section)
        .map(record => ({ owner: record.owner, pattern: section }));
      if (!sameJson(selectors, expectedSelectors)) {
        fail('shared auxiliary selector census drift: ' + name);
      }
    }
  }
  const allRodataExpected = [];
  for (const [, members] of [...auxiliaryGroups.entries()].sort(([, a], [, b]) => a[0].auxiliary.ownerRomStartNumber - b[0].auxiliary.ownerRomStartNumber)) {
    if (!orderedAuxiliaryGroup(members)) continue;
    for (const record of sharedAuxiliaryContributions(members)) {
      if (record.section === '.rodata') allRodataExpected.push({ owner: record.owner, pattern: '.rodata' });
    }
  }
  if (allRodataExpected.length > 0 || inputSelectors.some(selector => selector.pattern === '.rodata')) {
    const actualRodata = inputSelectors.filter(selector => selector.pattern === '.rodata');
    if (!sameJson(actualRodata, allRodataExpected)) {
      fail('shared auxiliary .rodata selector census drift');
    }
  }
}

function verifyRecordedSharedAuxiliaryScript(phase8, output) {
  const groups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  if ([...groups.values()].some(orderedAuxiliaryGroup) || phase8.targets.some(t=>edgePadding(t))) {
    verifySharedAuxiliaryScript(phase8, fs.readFileSync(path.join(output, 'linker', 'phase8.ld'), 'utf8'));
  }
}

function writeObjectManifest(output, linkedObjects, phase8, replacements, compiledBySymbol) {
  for (const target of phase8.targets.filter(value => value.nativeTextTail && !value.translationUnit)) {
    textContract.validateRecords(compiledBySymbol.get(target.symbol), textContract.recordsForTarget(target, output), 'native manifest');
  }
  const objects = [];
  const addedCTargets = new Set();
  const chunkTargets = targetsByChunk(phase8);
  for (const relative of linkedObjects) {
    const file = resolveRelative(output, relative, 'linked object');
    const replacement = [...replacements.values()].find((candidate) => candidate.linkedChunkRelative === relative);
    objects.push({
      path: relative,
      bytes: fs.statSync(file).size,
      sha256: sha256File(file),
      ownerKind: replacement ? 'accepted-assembly-chunk-with-targets-removed' : 'accepted-phase7-object',
    });
    if (replacement) {
      for (const target of chunkTargets.get(replacement.chunkIndex)) {
        if (addedCTargets.has(target.symbol)) continue;
        addedCTargets.add(target.symbol);
        const compiled = compiledBySymbol.get(target.symbol);
        const cFile = resolveRelative(output, compiled.objectRelative, 'matching C object');
        const cSha256 = sha256File(cFile);
        if (cSha256 !== compiled.objectSha256 || cSha256 !== compiled.objectEvidence?.artifacts?.strippedObject?.sha256) {
          fail('matching C object changed before manifest: ' + target.symbol);
        }
        objects.push({
          path: compiled.objectRelative,
          bytes: fs.statSync(cFile).size,
          sha256: cSha256,
          ownerKind: 'matching-c-target',
          textContract: compiled.textContract,
          objectEvidence: compiled.objectEvidence,
          targetSection: target.sectionName,
          targetSections: targetTextOwners(target).map((owner) => owner.sectionName),
          ownerRows: targetTextOwners(target).map((owner) => owner.rowIndex),
          targetSymbol: target.symbol,
          auxiliarySections: target.auxiliarySections.map((auxiliary) => auxiliary.outputSection),
          ...(target.auxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix) ? {
            auxiliarySourceObjectPrefixes: target.auxiliarySections
              .filter((auxiliary) => auxiliary.sourceObjectPrefix)
              .map((auxiliary) => ({
                outputSection: auxiliary.outputSection,
                sourceObject: compiled.proofObjectRelative,
                sourceObjectSha256: compiled.proofObjectSha256,
                linkedObject: compiled.objectRelative,
                linkedObjectSha256: compiled.objectSha256,
                ...projectAuxiliarySourceObjectPrefix(auxiliary),
              })),
          } : {}),
        });
      }
      for (const prefix of replacement.auxiliaryPrefixes || []) {
        if (!prefix.objectRelative) continue;
        const prefixFile = resolveRelative(output, prefix.objectRelative, 'auxiliary preserved-prefix object');
        objects.push({
          path: prefix.objectRelative,
          bytes: fs.statSync(prefixFile).size,
          sha256: sha256File(prefixFile),
          ownerKind: 'accepted-assembly-auxiliary-prefix',
          targetSymbol: prefix.symbol,
          outputSection: prefix.outputSection,
          inputSection: prefix.inputSection,
          sectionType: prefix.sectionType,
          sectionFlags: prefix.sectionFlags,
          alignment: prefix.alignment,
          prefixBytes: prefix.prefixBytes,
          prefixSha256: prefix.prefixSha256,
          romStart: prefix.romStart,
          romEndExclusive: prefix.romEndExclusive,
          vramStart: prefix.vramStart,
          vramEndExclusive: prefix.vramEndExclusive,
          ownerOriginalAssembly: prefix.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: prefix.ownerOriginalAssemblySha256,
        });
      }
      for (const interior of replacement.auxiliaryInteriors || []) {
        const file = resolveRelative(output, interior.objectRelative, 'retained interior object');
        objects.push({ path: interior.objectRelative, bytes: fs.statSync(file).size, sha256: sha256File(file),
          ownerKind: 'accepted-assembly-auxiliary-interior', targetSymbol: interior.symbol,
          retainedInterior: interior });
      }
      for (const tail of replacement.auxiliaryTails) {
        if (!tail.objectRelative) continue;
        const tailFile = resolveRelative(output, tail.objectRelative, 'auxiliary preserved-tail object');
        objects.push({
          path: tail.objectRelative,
          bytes: fs.statSync(tailFile).size,
          sha256: sha256File(tailFile),
          ownerKind: 'accepted-assembly-auxiliary-tail',
          targetSymbol: tail.symbol,
          outputSection: tail.outputSection,
          inputSection: tail.inputSection,
          sectionType: tail.sectionType,
          sectionFlags: tail.sectionFlags,
          alignment: tail.alignment,
          tailBytes: tail.tailBytes,
          tailSha256: tail.tailSha256,
          romStart: tail.romStart,
          romEndExclusive: tail.romEndExclusive,
          vramStart: tail.vramStart,
          vramEndExclusive: tail.vramEndExclusive,
          ownerOriginalAssembly: tail.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: tail.ownerOriginalAssemblySha256,
        });
      }
    }
  }
  const comparisonObjects = [...replacements.values()].map((replacement) => {
    const file = resolveRelative(output, replacement.fallbackRelative, 'fallback object');
    return {
      path: replacement.fallbackRelative,
      bytes: fs.statSync(file).size,
      sha256: replacement.fallbackSha256,
      ownerKind: 'original-assembly-fallback-and-comparison',
    };
  });
  const manifestFile = path.join(output, 'objects', 'manifest.json');
  const producerObjects = compilationGroups.collapseManifest(objects, phase8);
  writeJson(manifestFile, {
    schemaVersion: 5,
    generator: 'tools/build_phase8_matching_c.js',
    targets: phase8.targets.map((target) => target.symbol),
    linkedObjects: producerObjects,
    comparisonObjects,
  });
  return {
    file: manifestFile,
    linkedObjects: producerObjects,
    comparisonObjects,
    sha256: sha256File(manifestFile),
    bytes: fs.statSync(manifestFile).size,
  };
}

function writeLayout(phase8, phase7, output, replacements, options = {}) {
  const layout = readJson(phase7.files.layout);
  const textLinkContext = options.linkContext || textContract.linkContext(output, loadCanonicalBaserom(phase8));
  preparedLink.assertContext(textLinkContext, output);
  const layoutOwnerByIndex = new Map();
  for (const item of layout.owners || []) {
    if (!layoutOwnerByIndex.has(item.index)) layoutOwnerByIndex.set(item.index, item);
  }
  const diagnosticSubset = options.diagnosticTargetSymbols instanceof Set ? options.diagnosticTargetSymbols : null;
  if (diagnosticSubset) {
    for (const target of phase8.targets) {
      if (!diagnosticSubset.has(target.symbol)) continue;
      const representation = textContract.recordsForTarget(target, output, textLinkContext);
      if (options.compiledBySymbol) {
        textContract.validateRecords(options.compiledBySymbol.get(target.symbol), {
          textContract: representation.textContract, objectEvidence: representation.objectEvidence,
        }, 'diff layout compiled artifacts');
      }
    }
    return;
  }
  let constructionHandoff = null;
  if (options.constructionProofs !== undefined) {
    constructionHandoff = constructionRepresentations.get(options.constructionProofs);
    if (!constructionHandoff || constructionHandoff.phase8 !== phase8
        || constructionHandoff.output !== path.resolve(output)
        || constructionHandoff.linkContext !== textLinkContext
        || constructionHandoff.bySymbol.size !== phase8.targets.length) {
      fail('construction representation handoff is foreign or inactive');
    }
  }
  const representations = new Map();
  const custody = sliceCustody(phase8.targets);
  const rowClaims = new Map();
  for (const target of phase8.targets) {
    let representation;
    if (constructionHandoff) {
      const bound = constructionHandoff.bySymbol.get(target.symbol);
      if (!bound || bound.target !== target || bound.source !== target.source
          || bound.sourceSha256 !== target.sourceSha256
          || bound.textContractSha256 !== textContract.hash(textContract.resolveTextContract(target))) {
        fail('construction representation target binding drift: ' + target.symbol);
      }
      representation = bound.representation;
    } else {
      representation = textContract.recordsForTarget(target, output, textLinkContext);
    }
    if (options.compiledBySymbol) {
      textContract.validateRecords(options.compiledBySymbol.get(target.symbol), {
        textContract: representation.textContract, objectEvidence: representation.objectEvidence,
      }, 'diff layout compiled artifacts');
    }
    representations.set(target, representation);
    const retainedAssemblySlices = targetRetainedAssemblySlices(target, phase8.targets);
    const textOwners = targetTextOwners(target);
    for (const textOwner of textOwners) {
      const ownerIndex = target.atomicText ? 0 : textOwners.findIndex((record) => record.sectionName === textOwner.sectionName);
      const ownerRepresentation = {
        textContract: representation.textContract.owners[ownerIndex],
        objectEvidence: {
          raw: representation.objectEvidence.rawOwners[ownerIndex],
          stripped: representation.objectEvidence.strippedOwners[ownerIndex],
        },
        linkEvidence: {
          owner: representation.linkEvidence.owners[ownerIndex],
          map: representation.linkEvidence.mapContributions[ownerIndex],
        },
      };
      if (!rowClaims.has(textOwner.rowIndex)) rowClaims.set(textOwner.rowIndex, { claims: [], retainedBySection: new Map() });
      const rowBucket = rowClaims.get(textOwner.rowIndex);
      rowBucket.claims.push({ target, textOwner, ownerRepresentation });
      for (const retained of retainedAssemblySlices.filter((slice) => slice.rowIndex === textOwner.rowIndex)) {
        rowBucket.retainedBySection.set(retained.sectionName, retained);
      }
    }
  }
  for (const [rowIndex, bucket] of rowClaims.entries()) {
    const owner = layoutOwnerByIndex.get(rowIndex);
    if (!owner || owner.inputKind !== 'tracked-assembly' || !Array.isArray(owner.slices)) {
      fail('Phase 7 target layout row drift: ' + bucket.claims[0].target.symbol + ' ' + bucket.claims[0].textOwner.sectionName);
    }
    const claimsBySection = new Map();
    for (const claim of bucket.claims) {
      const { target, textOwner } = claim;
      const matchingSlices = owner.slices.filter((slice) => slice.sectionName === textOwner.sectionName);
      if (owner.primaryId !== textOwner.primaryId
          || matchingSlices.length !== 1
          || matchingSlices[0].romStart !== textOwner.romStartNumber
          || matchingSlices[0].romEndExclusive !== textOwner.romEndNumber
          || matchingSlices[0].vramStart !== textOwner.vramStartNumber
          || matchingSlices[0].vramEndExclusive !== textOwner.vramEndNumber
          || matchingSlices[0].executable !== true
          || claimsBySection.has(textOwner.sectionName)) {
        fail('Phase 7 target layout row drift: ' + target.symbol + ' ' + textOwner.sectionName);
      }
      claimsBySection.set(textOwner.sectionName, claim);
    }
    const orderedClaims = owner.slices.map((s) => claimsBySection.get(s.sectionName)).filter(Boolean);
    const auxSlicesForRow = owner.slices.filter((s) => !claimsBySection.has(s.sectionName) && custody.auxBySection.has(s.sectionName));
    const retainedForRow = [...bucket.retainedBySection.values()];
    if (owner.slices.length !== orderedClaims.length + retainedForRow.length + auxSlicesForRow.length) {
      fail('Phase 7 target layout row drift: ' + orderedClaims[0].target.symbol + ' ' + orderedClaims[0].textOwner.sectionName);
    }
    const primaryClaim = orderedClaims[0];
    owner.textRepresentations = [...(owner.textRepresentations || []), ...orderedClaims.map((c) => c.ownerRepresentation)];
    owner.baseInputKind = owner.inputKind;
    const isMixed = retainedForRow.length > 0 || auxSlicesForRow.length > 0;
    owner.inputKind = isMixed ? 'mixed-matching-c-and-assembly' : 'matching-c';
    owner.source = primaryClaim.target.source;
    owner.originalAssemblyFallback = primaryClaim.textOwner.originalAssembly;
    owner.matchingCSymbol = primaryClaim.target.symbol;
    owner.matchingCLogicalOffset = primaryClaim.textOwner.logicalOffset;
    if (owner.slices.length === 1) {
      Object.assign(owner.slices[0], primaryClaim.ownerRepresentation);
    } else {
      owner.slices = owner.slices.map((slice) => {
        const claim = claimsBySection.get(slice.sectionName);
        if (claim) {
          return {
            ...slice,
            ...claim.ownerRepresentation,
            baseInputKind: 'tracked-assembly',
            inputKind: 'matching-c',
            source: claim.target.source,
            originalAssemblyFallback: claim.textOwner.originalAssembly,
            matchingCSymbol: claim.target.symbol,
            matchingCLogicalOffset: claim.textOwner.logicalOffset,
            linkedOwner: compilationGroups.objectPath(claim.target),
          };
        }
        const auxOwners = custody.auxBySection.get(slice.sectionName);
        if (auxOwners) {
          return {
            ...slice,
            baseInputKind: 'tracked-assembly',
            inputKind: 'matching-c-auxiliary',
            auxiliarySymbols: auxOwners.map((entry) => entry.target.symbol),
          };
        }
        const retained = bucket.retainedBySection.get(slice.sectionName);
        if (!retained) fail('Phase 8 mixed layout retained-slice census drift: ' + primaryClaim.target.symbol + ' ' + slice.sectionName);
        const replacement = replacements.get(retained.chunkIndex);
        if (!replacement) fail('Phase 8 target replacement is missing while writing mixed layout: ' + primaryClaim.target.symbol);
        return {
          ...slice,
          baseInputKind: 'tracked-assembly',
          inputKind: 'tracked-assembly',
          originalAssembly: retained.originalAssembly,
          originalAssemblySha256: retained.originalAssemblySha256,
          linkedOwner: replacement.linkedChunkRelative,
        };
      });
    }
  }
  const dataRowClaims = new Map();
  for (const target of phase8.targets.filter((entry) => entry.translationUnit && entry.tuMemberIndex === 0)) {
    const tu = target.translationUnit;
    const tuObjPath = compilationGroups.objectPath(target);
    for (const [kind, owner] of [
      ...(tu.rodataOwners || []).map((o) => ['rodata', o]),
      ...(tu.dataOwners || []).map((o) => ['data', o]),
    ]) {
      if (!dataRowClaims.has(owner.rowIndex)) dataRowClaims.set(owner.rowIndex, new Map());
      dataRowClaims.get(owner.rowIndex).set(owner.sectionName, { tu, tuObjPath, kind, owner });
    }
  }
  for (const [rowIndex, bySection] of dataRowClaims.entries()) {
    const layoutOwner = layoutOwnerByIndex.get(rowIndex);
    if (!layoutOwner || layoutOwner.inputKind !== 'tracked-assembly'
        || !Array.isArray(layoutOwner.slices) || layoutOwner.slices.length === 0) {
      fail('Phase 7 TU data layout row drift: row ' + rowIndex);
    }
    for (const [sectionName, claim] of bySection.entries()) {
      const { tu, owner } = claim;
      const matchingSlices = layoutOwner.slices.filter((slice) => slice.sectionName === sectionName);
      if (layoutOwner.primaryId !== owner.primaryId
          || matchingSlices.length !== 1
          || matchingSlices[0].romStart !== owner.romStartNumber
          || matchingSlices[0].romEndExclusive !== owner.romEndNumber
          || matchingSlices[0].vramStart !== owner.vramStartNumber
          || matchingSlices[0].vramEndExclusive !== owner.vramEndNumber
          || matchingSlices[0].executable !== false) {
        fail('Phase 7 TU data layout row drift: ' + tu.id + ' ' + owner.sectionName);
      }
    }
    const orderedClaims = layoutOwner.slices.map((s) => bySection.get(s.sectionName)).filter(Boolean);
    const firstClaim = orderedClaims[0];
    layoutOwner.baseInputKind = layoutOwner.inputKind;
    if (layoutOwner.slices.length === 1) {
      layoutOwner.inputKind = 'matching-c';
      layoutOwner.source = firstClaim.tu.source;
      layoutOwner.translationUnitId = firstClaim.tu.id;
      layoutOwner.matchingCDataKind = firstClaim.kind;
      layoutOwner.originalAssemblyFallback = firstClaim.owner.originalAssembly;
      layoutOwner.linkedOwner = firstClaim.tuObjPath;
    } else {
      const allMatchingC = layoutOwner.slices.every(
        (s) => bySection.has(s.sectionName) || custody.auxBySection.has(s.sectionName),
      );
      layoutOwner.inputKind = allMatchingC ? 'matching-c' : 'mixed-matching-c-and-assembly';
      layoutOwner.originalAssemblyFallback = firstClaim.owner.originalAssembly;
      const chunkReplacement = replacements.get(firstClaim.owner.chunkIndex);
      layoutOwner.slices = layoutOwner.slices.map((slice) => {
        const claim = bySection.get(slice.sectionName);
        if (claim) {
          return {
            ...slice,
            baseInputKind: 'tracked-assembly',
            inputKind: 'matching-c',
            source: claim.tu.source,
            translationUnitId: claim.tu.id,
            matchingCDataKind: claim.kind,
            originalAssemblyFallback: claim.owner.originalAssembly,
            linkedOwner: claim.tuObjPath,
          };
        }
        const auxOwners = custody.auxBySection.get(slice.sectionName);
        if (auxOwners) {
          return {
            ...slice,
            baseInputKind: 'tracked-assembly',
            inputKind: 'matching-c-auxiliary',
            auxiliarySymbols: auxOwners.map((entry) => entry.target.symbol),
          };
        }
        if (!chunkReplacement) fail('Phase 8 TU data retained-slice replacement missing: row ' + rowIndex);
        return {
          ...slice,
          baseInputKind: 'tracked-assembly',
          inputKind: 'tracked-assembly',
          originalAssembly: firstClaim.owner.originalAssembly,
          originalAssemblySha256: firstClaim.owner.originalAssemblySha256,
          linkedOwner: chunkReplacement.linkedChunkRelative,
        };
      });
    }
  }
  layout.schemaVersion = 2;
  layout.generator = 'tools/build_phase8_matching_c.js';
  layout.phase8MatchingCTargets = phase8.targets.map((target) => {
    return {
      ...representations.get(target),
      symbol: target.symbol,
      rowIndex: target.rowIndex,
      sectionName: target.sectionName,
      romStart: target.romStartNumber,
      romEndExclusive: target.romEndNumber,
      vramStart: target.vramStartNumber,
      bytes: target.bytes,
      owners: targetTextOwners(target).map((owner) => ({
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
        fallbackObject: replacements.get(owner.chunkIndex).fallbackRelative,
      })),
      auxiliarySections: target.auxiliarySections.map((auxiliary) => auxiliary.outputSection),
    };
  });
  layout.phase8AuxiliarySections = phase8.targets.flatMap((target) => target.auxiliarySections.map((auxiliary) => {
    const replacement = replacements.get(auxiliary.ownerChunkIndex);
    const prefix = replacement.auxiliaryPrefixes.find((record) => (
      record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
    ));
    const tail = replacement.auxiliaryTails.find((record) => (
      record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
    ));
    if (!prefix || !tail) fail('Phase 8 auxiliary retained-fragment record is missing: ' + target.symbol);
    return {
      symbol: target.symbol,
      compilerSection: auxiliary.compilerSection,
      ...(auxiliary.compilerOccurrences ? { compilerOccurrences: auxiliary.compilerOccurrences } : {}),
      retainedInteriorBefore: interiorRecord(target, auxiliary),
      ...(auxiliary.sourceObjectPrefix ? {
        sourceObjectPrefix: projectAuxiliarySourceObjectPrefix(auxiliary),
      } : {}),
      outputSection: auxiliary.outputSection,
      ownerRowIndex: auxiliary.ownerRowIndex,
      romStart: auxiliary.romStartNumber,
      romEndExclusive: auxiliary.romEndNumber,
      vramStart: auxiliary.vramStartNumber,
      vramEndExclusive: auxiliary.vramEndNumber,
      bytes: auxiliary.bytes,
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: auxiliary.trailingPaddingBytes,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      acceptedAssemblyPrefixBytes: prefix.prefixBytes,
      acceptedAssemblyPrefixObject: prefix.objectRelative,
      acceptedAssemblyPrefixInputSection: prefix.inputSection,
      acceptedAssemblyPrefixSha256: prefix.prefixSha256,
      acceptedAssemblyPrefixRomStart: prefix.romStart,
      acceptedAssemblyPrefixRomEndExclusive: prefix.romEndExclusive,
      acceptedAssemblyPrefixVramStart: prefix.vramStart,
      acceptedAssemblyPrefixVramEndExclusive: prefix.vramEndExclusive,
      acceptedAssemblyTailBytes: tail.tailBytes,
      acceptedAssemblyTailObject: tail.objectRelative,
      acceptedAssemblyTailInputSection: tail.inputSection,
      acceptedAssemblyTailSha256: tail.tailSha256,
      acceptedAssemblyTailRomStart: tail.romStart,
      acceptedAssemblyTailRomEndExclusive: tail.romEndExclusive,
      acceptedAssemblyTailVramStart: tail.vramStart,
      acceptedAssemblyTailVramEndExclusive: tail.vramEndExclusive,
    };
  }));
  if (!options.linkContext) textContract.finishLinkContext(textLinkContext);
  writeJson(path.join(output, 'layout.json'), layout);
}

function uniqueAcceptedRowSlice(row, sectionName) {
  if (!row || !Array.isArray(row.slices)) return null;
  const matches = row.slices.filter((slice) => slice.sectionName === sectionName);
  return matches.length === 1 ? matches[0] : null;
}

function sameAcceptedLayoutSliceStructure(layoutSlice, acceptedSlice, expectedInputKind) {
  if (!layoutSlice || !acceptedSlice || acceptedSlice.inputKind !== 'tracked-assembly'
      || layoutSlice.inputKind !== expectedInputKind
      || layoutSlice.baseInputKind !== acceptedSlice.inputKind) {
    return false;
  }
  return ACCEPTED_LAYOUT_SLICE_STRUCTURAL_FIELDS.every((field) => (
    sameJson(layoutSlice[field], acceptedSlice[field])
  ));
}

function verifyPhase8Layout(phase8, layout, replacements) {
  if (layout.schemaVersion !== 2
      || layout.rows !== phase8.model.rows.length
      || layout.slices !== phase8.model.slices.length
      || layout.representedBytes !== phase8.model.config.rom.bytes
      || !Array.isArray(layout.owners)
      || !Array.isArray(layout.phase8MatchingCTargets)
      || !Array.isArray(layout.phase8AuxiliarySections)
      || layout.phase8AuxiliarySections.length !== phase8.targets.reduce((sum, target) => sum + target.auxiliarySections.length, 0)
      || !sameJson(layout.phase8MatchingCTargets.map((target) => target.symbol), phase8.targets.map((target) => target.symbol))) {
    fail('Phase 8 external layout summary drift');
  }
  const expectedFixedOverlayNonExecutableRanges = phase8.model.fixedOverlayNonExecutableRanges.map((range) => ({
    id: range.id,
    overlayDescriptorId: range.overlayDescriptorId,
    overlaySection: range.overlaySection,
    romStart: range.romStart,
    romEndExclusive: range.romEndExclusive,
  }));
  if (!sameJson(layout.fixedOverlayNonExecutableRanges, expectedFixedOverlayNonExecutableRanges)) {
    fail('Phase 8 external fixed-overlay non-executable-range summary drift');
  }
  const layoutTargetBySymbol = new Map();
  for (const record of layout.phase8MatchingCTargets) {
    if (!layoutTargetBySymbol.has(record.symbol)) layoutTargetBySymbol.set(record.symbol, record);
  }
  const layoutOwnerByIndex = new Map();
  for (const owner of layout.owners) {
    if (!layoutOwnerByIndex.has(owner.index)) layoutOwnerByIndex.set(owner.index, owner);
  }
  const custody = sliceCustody(phase8.targets);
  const rowClaims = new Map();
  for (const target of phase8.targets) {
    const textOwners = targetTextOwners(target);
    const retainedAssemblySlices = targetRetainedAssemblySlices(target, phase8.targets);
    const layoutTarget = layoutTargetBySymbol.get(target.symbol);
    if (!layoutTarget || !Array.isArray(layoutTarget.owners)
        || layoutTarget.owners.length !== textOwners.length) {
      fail('Phase 8 external layout target owner census drift: ' + target.symbol);
    }
    for (const textOwner of textOwners) {
      const layoutOwner = layoutOwnerByIndex.get(textOwner.rowIndex);
      const layoutTargetOwner = layoutTarget.owners.find((owner) => owner.rowIndex === textOwner.rowIndex && owner.sectionName === textOwner.sectionName);
      if (!layoutOwner || !layoutTargetOwner
          || layoutTargetOwner.sectionName !== textOwner.sectionName
          || layoutTargetOwner.chunkIndex !== textOwner.chunkIndex
          || layoutTargetOwner.logicalOffset !== textOwner.logicalOffset
          || layoutTargetOwner.bytes !== textOwner.bytes
          || layoutTargetOwner.romStart !== textOwner.romStartNumber
          || layoutTargetOwner.romEndExclusive !== textOwner.romEndNumber
          || layoutTargetOwner.vramStart !== textOwner.vramStartNumber
          || layoutTargetOwner.vramEndExclusive !== textOwner.vramEndNumber
          || layoutTargetOwner.originalAssemblyFallback !== textOwner.originalAssembly
          || layoutTargetOwner.fallbackObject !== replacements.get(textOwner.chunkIndex).fallbackRelative) {
        fail('Phase 8 external layout target drift: ' + target.symbol + ' ' + textOwner.sectionName);
      }
      const ownerIndex = target.atomicText ? 0 : textOwners.findIndex(owner => owner.sectionName === textOwner.sectionName);
      const expectedRepresentation = { textContract: layoutTarget.textContract?.owners[ownerIndex],
        objectEvidence: { raw: layoutTarget.objectEvidence?.rawOwners[ownerIndex], stripped: layoutTarget.objectEvidence?.strippedOwners[ownerIndex] },
        linkEvidence: { owner: layoutTarget.linkEvidence?.owners[ownerIndex], map: layoutTarget.linkEvidence?.mapContributions[ownerIndex] } };
      textContract.validateRecords(layoutOwner.textRepresentations?.find(record => record.textContract?.outputSection === (target.atomicText ? target.sectionName : textOwner.sectionName)), expectedRepresentation, 'layout owner');
      textContract.validateRecords(layoutOwner.slices?.find(record => record.sectionName === textOwner.sectionName), expectedRepresentation, 'layout slice');
      if (!rowClaims.has(textOwner.rowIndex)) rowClaims.set(textOwner.rowIndex, { claims: [], retainedBySection: new Map() });
      const bucket = rowClaims.get(textOwner.rowIndex);
      bucket.claims.push({ target, textOwner });
      for (const retained of retainedAssemblySlices.filter((slice) => slice.rowIndex === textOwner.rowIndex)) {
        bucket.retainedBySection.set(retained.sectionName, retained);
      }
    }
    for (const auxiliary of target.auxiliarySections) {
      const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
      const replacement = replacements.get(auxiliary.ownerChunkIndex);
      const recordedPrefix = replacement && replacement.auxiliaryPrefixes.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const recordedTail = replacement && replacement.auxiliaryTails.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const layoutAuxiliary = layout.phase8AuxiliarySections.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!layoutAuxiliary || !recordedPrefix || !recordedTail
          || !isDeepStrictEqual(layoutAuxiliary.retainedInteriorBefore, interiorRecord(target, auxiliary))
          || layoutAuxiliary.compilerSection !== auxiliary.compilerSection
          || !sameJson(layoutAuxiliary.compilerOccurrences, auxiliary.compilerOccurrences)
          || !sameJson(layoutAuxiliary.sourceObjectPrefix,
            auxiliary.sourceObjectPrefix ? projectAuxiliarySourceObjectPrefix(auxiliary) : undefined)
          || layoutAuxiliary.ownerRowIndex !== auxiliary.ownerRowIndex
          || layoutAuxiliary.romStart !== auxiliary.romStartNumber
          || layoutAuxiliary.romEndExclusive !== auxiliary.romEndNumber
          || layoutAuxiliary.vramStart !== auxiliary.vramStartNumber
          || layoutAuxiliary.vramEndExclusive !== auxiliary.vramEndNumber
          || layoutAuxiliary.bytes !== auxiliary.bytes
          || layoutAuxiliary.entryBytes !== auxiliary.entryBytes
          || layoutAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || layoutAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || layoutAuxiliary.acceptedAssemblyPrefixBytes !== prefix.bytes
          || layoutAuxiliary.acceptedAssemblyPrefixObject !== recordedPrefix.objectRelative
          || layoutAuxiliary.acceptedAssemblyPrefixInputSection !== prefix.inputSection
          || layoutAuxiliary.acceptedAssemblyPrefixSha256 !== prefix.sha256
          || layoutAuxiliary.acceptedAssemblyPrefixRomStart !== prefix.romStart
          || layoutAuxiliary.acceptedAssemblyPrefixRomEndExclusive !== prefix.romEndExclusive
          || layoutAuxiliary.acceptedAssemblyPrefixVramStart !== prefix.vramStart
          || layoutAuxiliary.acceptedAssemblyPrefixVramEndExclusive !== prefix.vramEndExclusive
          || layoutAuxiliary.acceptedAssemblyTailBytes !== auxiliary.ownerTailBytes
          || layoutAuxiliary.acceptedAssemblyTailObject !== recordedTail.objectRelative
          || layoutAuxiliary.acceptedAssemblyTailInputSection !== auxiliary.ownerTailSection
          || layoutAuxiliary.acceptedAssemblyTailSha256 !== auxiliary.ownerTailSha256
          || layoutAuxiliary.acceptedAssemblyTailRomStart !== auxiliary.ownerTailRomStartNumber
          || layoutAuxiliary.acceptedAssemblyTailRomEndExclusive !== auxiliary.ownerTailRomEndNumber
          || layoutAuxiliary.acceptedAssemblyTailVramStart !== auxiliary.ownerTailVramStartNumber
          || layoutAuxiliary.acceptedAssemblyTailVramEndExclusive !== auxiliary.ownerTailVramEndNumber) {
        fail('Phase 8 external layout auxiliary drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
  }
  for (const [rowIndex, bucket] of rowClaims.entries()) {
    const layoutOwner = layoutOwnerByIndex.get(rowIndex);
    const acceptedRow = phase8.model.rows.find((row) => row.index === rowIndex);
    if (!layoutOwner || !acceptedRow || !Array.isArray(layoutOwner.slices)
        || layoutOwner.slices.length !== acceptedRow.slices.length) {
      fail('Phase 8 external layout row census drift: row ' + rowIndex);
    }
    const claimsBySection = new Map(bucket.claims.map((c) => [c.textOwner.sectionName, c]));
    const orderedClaims = acceptedRow.slices.map((s) => claimsBySection.get(s.sectionName)).filter(Boolean);
    const auxSlicesForRow = acceptedRow.slices.filter((s) => !claimsBySection.has(s.sectionName) && custody.auxBySection.has(s.sectionName));
    const retainedForRow = [...bucket.retainedBySection.values()];
    if (acceptedRow.slices.length !== orderedClaims.length + retainedForRow.length + auxSlicesForRow.length) {
      fail('Phase 8 external mixed layout slice census drift: ' + orderedClaims[0].target.symbol);
    }
    const primaryClaim = orderedClaims[0];
    const expectedInputKind = (retainedForRow.length > 0 || auxSlicesForRow.length > 0)
      ? 'mixed-matching-c-and-assembly'
      : 'matching-c';
    if (layoutOwner.inputKind !== expectedInputKind
        || layoutOwner.baseInputKind !== 'tracked-assembly'
        || layoutOwner.source !== primaryClaim.target.source
        || layoutOwner.matchingCSymbol !== primaryClaim.target.symbol
        || layoutOwner.matchingCLogicalOffset !== primaryClaim.textOwner.logicalOffset
        || layoutOwner.originalAssemblyFallback !== primaryClaim.textOwner.originalAssembly) {
      fail('Phase 8 external layout target drift: ' + primaryClaim.target.symbol + ' ' + primaryClaim.textOwner.sectionName);
    }
    if (acceptedRow.slices.length > 1) {
      for (const claim of orderedClaims) {
        const acceptedMatchingSlice = uniqueAcceptedRowSlice(acceptedRow, claim.textOwner.sectionName);
        const matchingSlice = layoutOwner.slices.find((slice) => slice.sectionName === claim.textOwner.sectionName);
        if (!sameAcceptedLayoutSliceStructure(matchingSlice, acceptedMatchingSlice, 'matching-c')
            || matchingSlice.source !== claim.target.source
            || matchingSlice.originalAssemblyFallback !== claim.textOwner.originalAssembly
            || matchingSlice.matchingCSymbol !== claim.target.symbol
            || matchingSlice.matchingCLogicalOffset !== claim.textOwner.logicalOffset
            || matchingSlice.linkedOwner !== compilationGroups.objectPath(claim.target)) {
          fail('Phase 8 external mixed layout C-slice drift: ' + claim.target.symbol + ' ' + claim.textOwner.sectionName);
        }
      }
      for (const auxSlice of auxSlicesForRow) {
        const acceptedAuxSlice = uniqueAcceptedRowSlice(acceptedRow, auxSlice.sectionName);
        const layoutAuxSlice = layoutOwner.slices.find((slice) => slice.sectionName === auxSlice.sectionName);
        const expectedAuxSymbols = custody.auxBySection.get(auxSlice.sectionName).map((e) => e.target.symbol);
        if (!sameAcceptedLayoutSliceStructure(layoutAuxSlice, acceptedAuxSlice, 'matching-c-auxiliary')
            || !sameJson(layoutAuxSlice.auxiliarySymbols, expectedAuxSymbols)) {
          fail('Phase 8 external mixed layout auxiliary-slice drift: ' + auxSlice.sectionName);
        }
      }
      for (const retained of retainedForRow) {
        const acceptedRetainedSlice = uniqueAcceptedRowSlice(retained.row, retained.sectionName);
        const retainedSlice = layoutOwner.slices.find((slice) => slice.sectionName === retained.sectionName);
        if (!sameAcceptedLayoutSliceStructure(retainedSlice, acceptedRetainedSlice, acceptedRetainedSlice && acceptedRetainedSlice.inputKind)
            || retainedSlice.originalAssembly !== retained.originalAssembly
            || retainedSlice.originalAssemblySha256 !== retained.originalAssemblySha256
            || retainedSlice.linkedOwner !== replacements.get(retained.chunkIndex).linkedChunkRelative) {
          fail('Phase 8 external mixed layout retained-slice drift: ' + primaryClaim.target.symbol + ' ' + retained.sectionName);
        }
      }
    }
  }
  const dataRowClaims = new Map();
  for (const target of phase8.targets.filter((entry) => entry.translationUnit && entry.tuMemberIndex === 0)) {
    const tu = target.translationUnit;
    const tuObjPath = compilationGroups.objectPath(target);
    for (const [kind, owner] of [
      ...(tu.rodataOwners || []).map((o) => ['rodata', o]),
      ...(tu.dataOwners || []).map((o) => ['data', o]),
    ]) {
      if (!dataRowClaims.has(owner.rowIndex)) dataRowClaims.set(owner.rowIndex, new Map());
      dataRowClaims.get(owner.rowIndex).set(owner.sectionName, { tu, tuObjPath, kind, owner });
    }
  }
  for (const [rowIndex, bySection] of dataRowClaims.entries()) {
    const layoutOwner = layoutOwnerByIndex.get(rowIndex);
    const acceptedRow = phase8.model.rows.find((row) => row.index === rowIndex);
    if (!layoutOwner || !acceptedRow || !Array.isArray(layoutOwner.slices)
        || layoutOwner.slices.length !== acceptedRow.slices.length) {
      fail('Phase 8 external layout TU data row census drift: row ' + rowIndex);
    }
    const orderedClaims = acceptedRow.slices.map((s) => bySection.get(s.sectionName)).filter(Boolean);
    const firstClaim = orderedClaims[0];
    if (acceptedRow.slices.length === 1) {
      if (layoutOwner.inputKind !== 'matching-c'
          || layoutOwner.baseInputKind !== 'tracked-assembly'
          || layoutOwner.source !== firstClaim.tu.source
          || layoutOwner.translationUnitId !== firstClaim.tu.id
          || layoutOwner.matchingCDataKind !== firstClaim.kind
          || layoutOwner.originalAssemblyFallback !== firstClaim.owner.originalAssembly
          || layoutOwner.linkedOwner !== firstClaim.tuObjPath) {
        fail('Phase 8 external layout TU data drift: ' + firstClaim.tu.id + ' ' + firstClaim.owner.sectionName);
      }
    } else {
      const expectedInputKind = acceptedRow.slices.every(
        (s) => bySection.has(s.sectionName) || custody.auxBySection.has(s.sectionName),
      )
        ? 'matching-c'
        : 'mixed-matching-c-and-assembly';
      if (layoutOwner.inputKind !== expectedInputKind
          || layoutOwner.baseInputKind !== 'tracked-assembly'
          || layoutOwner.originalAssemblyFallback !== firstClaim.owner.originalAssembly) {
        fail('Phase 8 external layout multi-slice TU data drift: row ' + rowIndex);
      }
      for (const acceptedSlice of acceptedRow.slices) {
        const layoutSlice = layoutOwner.slices.find((slice) => slice.sectionName === acceptedSlice.sectionName);
        const claim = bySection.get(acceptedSlice.sectionName);
        if (claim) {
          if (!sameAcceptedLayoutSliceStructure(layoutSlice, acceptedSlice, 'matching-c')
              || layoutSlice.source !== claim.tu.source
              || layoutSlice.translationUnitId !== claim.tu.id
              || layoutSlice.matchingCDataKind !== claim.kind
              || layoutSlice.originalAssemblyFallback !== claim.owner.originalAssembly
              || layoutSlice.linkedOwner !== claim.tuObjPath) {
            fail('Phase 8 external layout TU data slice drift: ' + claim.tu.id + ' ' + acceptedSlice.sectionName);
          }
          continue;
        }
        const auxOwners = custody.auxBySection.get(acceptedSlice.sectionName);
        if (auxOwners) {
          const expectedAuxSymbols = auxOwners.map((e) => e.target.symbol);
          if (!sameAcceptedLayoutSliceStructure(layoutSlice, acceptedSlice, 'matching-c-auxiliary')
              || !sameJson(layoutSlice.auxiliarySymbols, expectedAuxSymbols)) {
            fail('Phase 8 external layout TU data auxiliary slice drift: ' + acceptedSlice.sectionName);
          }
          continue;
        }
        const chunkReplacement = replacements.get(firstClaim.owner.chunkIndex);
        if (!sameAcceptedLayoutSliceStructure(layoutSlice, acceptedSlice, acceptedSlice.inputKind)
            || layoutSlice.originalAssembly !== firstClaim.owner.originalAssembly
            || layoutSlice.originalAssemblySha256 !== firstClaim.owner.originalAssemblySha256
            || layoutSlice.linkedOwner !== chunkReplacement?.linkedChunkRelative) {
          fail('Phase 8 external layout TU data retained slice drift: ' + acceptedSlice.sectionName);
        }
      }
    }
  }
  return layout;
}

function renderPhase8LinkerScript(phase8, objectManifest) {
  if (!phase8 || !Array.isArray(phase8.targets)
      || !objectManifest || !Array.isArray(objectManifest.linkedObjects)) {
    fail('Phase 8 linker input contract is malformed');
  }
  const auxiliaryGroups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  const aliases = new Map();
  for (const [symbol, value] of Object.entries(phase8.linkSymbols || {})) {
    if (!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(symbol)) fail('unsafe Phase 8 link alias: ' + symbol);
    const numericValue = parseNumber(value, 'link alias ' + symbol);
    if (aliases.has(symbol) && aliases.get(symbol) !== numericValue) fail('Phase 8 link alias value drift: ' + symbol);
    const providers = phase8.targets.filter(target => compilationGroups.functionOwners(target.compilationGroup)
      && target.compilerTextFunctions.some(fn => fn.symbol === symbol && fn.binding === 'GLOBAL'));
    if (providers.length) {
      if (providers.length !== 1) fail('duplicate native fixed alias provider');
      const target = providers[0]; compilationGroups.authenticateFunctions(target.compilationGroup);
      const binding = target.compilationGroup.fixedBindings.find(record => record.symbol === symbol);
      if (!binding || binding.kind !== 'native-global' || binding.address !== numericValue
          || binding.ownerRowIndex !== target.rowIndex) fail('native fixed alias does not bind its provider');
      continue;
    }
    aliases.set(symbol, numericValue);
  }
  for (const target of phase8.targets) {
    for (const owner of targetTextOwners(target).slice(1)) {
      if (!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(owner.symbol)
          || owner.symbol.toLowerCase() === target.symbol.toLowerCase()
          || aliases.has(owner.symbol)) {
        fail('multi-owner preserved boundary symbol is ambiguous: ' + target.symbol + ' ' + owner.sectionName);
      }
    }
  }
  const aliasText = [...aliases.entries()].sort((left, right) => left[0].localeCompare(right[0])).map(([symbol, value]) => symbol + ' = ' + hex(value) + ';');
  let linkerText = renderLinkerScript(atomic.outputModel(phase8.model, phase8.targets));
  for (const target of phase8.targets.filter(t => t.atomicText)) {
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('atomic output selector census');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + target.sectionName + ')');
  }
  for (const target of phase8.targets.filter((entry) => entry.nativeTextTail && !entry.translationUnit)) {
    textContract.resolveTextContract(target);
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('native input selector is ambiguous');
    linkerText = linkerText.replace(selector, '    objects/c/' + target.symbol + '.o(.text)');
  }
  for (const target of phase8.targets.filter(entry => entry.compilationGroup)) {
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('group input selector is ambiguous');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + target.sectionName + ')');
  }
  const edgePaddingSections = new Set(phase8.targets.filter(t => edgePadding(t)).flatMap(t => t.row.slices.map(s => s.sectionName)));
  for (const target of phase8.targets.filter(entry => entry.translationUnit && !edgePadding(entry))) {
    for (const owner of targetTextOwners(target)) {
      if (edgePaddingSections.has(owner.sectionName)) continue;
      const selector = '    *(' + owner.sectionName + ')';
      if (linkerText.split(selector).length !== 2) fail('translation-unit input selector is ambiguous: ' + owner.sectionName);
      linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + owner.sectionName + ')');
    }
  }
  for (const target of phase8.targets.filter(entry => entry.translationUnit && entry.tuMemberIndex === 0)) {
    const tu = target.translationUnit;
    for (const owner of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
      const selector = '    *(' + owner.sectionName + ')';
      if (linkerText.split(selector).length !== 2) fail('translation-unit data input selector is ambiguous: ' + owner.sectionName);
      linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + owner.sectionName + ')');
    }
  }
  if (phase8.targets.some(target => (target.nativeTextTail && !target.translationUnit) || target.compilationGroup)) {
    // GNU 2.6 otherwise places the empty native BSS orphan after the final overlay BSS.
    // Native object validation requires this input to contain no bytes.
    const emptyBss = [...new Set(phase8.targets.filter(target => (target.nativeTextTail && !target.translationUnit) || target.compilationGroup)
      .map(target => '    ' + compilationGroups.objectPath(target) + '(.bss)'))].join('\n');
    linkerText = linkerText.replace('  /DISCARD/ :', '  .bss 0 (NOLOAD) : {\n' + emptyBss + '\n  }\n  /DISCARD/ :');
  }
  const assignedAuxiliaryOwners = new Set();
  for (const target of phase8.targets) {
    for (const auxiliary of target.auxiliarySections) {
      if (assignedAuxiliaryOwners.has(auxiliary.outputSection)) continue;
      assignedAuxiliaryOwners.add(auxiliary.outputSection);
      if (auxiliary.ownerSymbolInSlice === false) continue;
      const selector = `    *(${auxiliary.outputSection})`;
      const occurrences = linkerText.split(selector).length - 1;
      const symbolOffset = auxiliary.ownerSymbolVram - auxiliary.ownerVramStartNumber;
      if (occurrences !== 1
          || !/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(auxiliary.ownerSymbol)
          || !Number.isInteger(symbolOffset) || symbolOffset < 0 || symbolOffset >= auxiliary.ownerSectionBytes) {
        fail('auxiliary accepted owner-symbol linker assignment drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      linkerText = linkerText.replace(
        selector,
        `    ${auxiliary.ownerSymbol} = . + ${hex(symbolOffset)};\n${selector}`,
      );
    }
  }
  for (const prefix of objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-prefix')) {
    const selector = `    *(${prefix.outputSection})`;
    const occurrences = linkerText.split(selector).length - 1;
    if (occurrences !== 1
        || prefix.inputSection !== prefix.outputSection + '.prefix'
        || ['.data', '.bss'].includes(prefix.inputSection)
        || prefix.sectionType !== 'SHT_PROGBITS'
        || !sameJson(prefix.sectionFlags, ['SHF_ALLOC'])) {
      fail('auxiliary preserved-prefix linker selector drift: ' + prefix.targetSymbol + ' ' + prefix.outputSection);
    }
    linkerText = linkerText.replace(selector, `    ${prefix.path}(${prefix.inputSection})\n${selector}`);
  }
  for (const tail of objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-tail')) {
    const selector = `    *(${tail.outputSection})`;
    const occurrences = linkerText.split(selector).length - 1;
    if (occurrences !== 1
        || tail.inputSection !== tail.outputSection + '.tail'
        || ['.data', '.bss'].includes(tail.inputSection)
        || tail.sectionType !== 'SHT_PROGBITS'
        || !sameJson(tail.sectionFlags, ['SHF_ALLOC'])) {
      fail('auxiliary preserved-tail linker selector drift: ' + tail.targetSymbol + ' ' + tail.outputSection);
    }
    linkerText = linkerText.replace(selector, `${selector}\n    ${tail.path}(${tail.inputSection})`);
  }
  for (const members of auxiliaryGroups.values()) {
    if (!orderedAuxiliaryGroup(members)) continue;
    const manifestMembers = compilationGroups.manifestMembers(objectManifest.linkedObjects, phase8);
    for (const { target } of members) {
      const owners = manifestMembers.filter(record => record.ownerKind === 'matching-c-target' && record.targetSymbol === target.symbol);
      if (owners.length !== 1 || owners[0].path !== compilationGroups.objectPath(target)) fail('shared auxiliary C linker ownership drift');
    }
    const selector = `    *(${members[0].auxiliary.outputSection})`;
    const inputs = [];
    for (const { target, auxiliary } of members) {
      const expected = interiorRecord(target, auxiliary);
      if (expected) {
        const owners = objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-interior'
          && record.targetSymbol === target.symbol && record.retainedInterior?.outputSection === auxiliary.outputSection);
        if (owners.length !== 1 || owners[0].path !== expected.objectRelative
            || !Object.entries(expected).every(([key, value]) => isDeepStrictEqual(owners[0].retainedInterior[key], value))) {
          fail('retained interior linker ownership drift');
        }
        inputs.push(`    ${expected.objectRelative}(${expected.inputSection})`);
      }
      inputs.push(`    ${compilationGroups.objectPath(target)}(${auxiliaryInputSection(auxiliary)})`);
    }
    if (linkerText.split(selector).length !== 2) fail('retained interior linker selector drift');
    linkerText = linkerText.replace(selector, inputs.join('\n'));
  }
  const custody = sliceCustody(phase8.targets);
  for (const target of phase8.targets.filter(t=>edgePadding(t))) {
    for(const slice of target.row.slices){
      const selector='    *('+slice.sectionName+')';
      if(linkerText.split(selector).length!==2)fail('retained padding linker selector census');
      const claimed = custody.textBySection.get(slice.sectionName);
      const owner = claimed ? compilationGroups.objectPath(claimed.target) : 'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o';
      linkerText=linkerText.replace(selector,'    '+owner+'('+slice.sectionName+')');
    }
  }
  for (const target of phase8.targets.filter(t => edgePadding(t) && t.auxiliarySections.length)) {
    require('../active_targets').validateRetainedAuxiliaryComposition(target);
    const auxiliary = target.auxiliarySections[0];
    // Ordered rows were rendered above from their complete validated membership.
    if (orderedAuxiliaryGroup(auxiliaryGroups.get(auxiliary.outputSection))) continue;
    const section = auxiliary.outputSection;
    const selector = '    *(' + section + ')';
    if (linkerText.split(selector).length !== 2) fail('retained auxiliary linker selector census');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + section + ')');
  }
  verifySharedAuxiliaryScript(phase8, linkerText);
  return linkerText + (aliasText.length ? '\n' + aliasText.join('\n') + '\n' : '');
}

function linkPhase8(phase8, output, objectManifest, tools) {
  for (const target of phase8.targets.filter(t=>t.atomicText)) atomic.verifyInputReferences(target,
    objectManifest.linkedObjects.map(record=>resolveRelative(output,record.path,'atomic input object')),
    path.join(output,compilationGroups.objectPath(target)));
  const linkerRoot = path.join(output, 'linker');
  ensureDir(linkerRoot);
  const linkerScript = path.join(linkerRoot, 'phase8.ld');
  const responseFile = path.join(linkerRoot, 'objects.rsp');
  fs.writeFileSync(linkerScript, renderPhase8LinkerScript(phase8, objectManifest));
  fs.writeFileSync(responseFile, objectManifest.linkedObjects.map((record) => record.path).join('\n') + '\n');
  const elfFile = path.join(output, 'phase8.elf');
  const mapFile = path.join(output, 'phase8.map');
  const romFile = path.join(output, 'phase8.us_rev0.z64');
  run(tools['mips-kmc-elf-ld.exe'].path, [
    ...phase8.model.config.binutils.linkerFlags,
    '-Map=' + normalizePath(path.relative(output, mapFile)),
    '-T',
    normalizePath(path.relative(output, linkerScript)),
    '-o',
    normalizePath(path.relative(output, elfFile)),
    '@' + normalizePath(path.relative(output, responseFile)),
  ], { cwd: output, maxBuffer: 256 * 1024 * 1024 });
  run(tools['mips-kmc-elf-objcopy.exe'].path, [
    '-O',
    'binary',
    ...phase8.model.overlays
      .filter((overlay) => overlay.bss_end_exclusive > overlay.bss_start)
      .map((overlay) => '--remove-section=.ob64.overlay' + String(overlay.descriptor_id).padStart(2, '0') + '.bss'),
    '--remove-section=.text',
    '--remove-section=.data',
    '--remove-section=.bss',
    normalizePath(path.relative(output, elfFile)),
    normalizePath(path.relative(output, romFile)),
  ], { cwd: output });
  const elfReportFile = path.join(output, 'phase8.elf-report.json');
  writeJson(elfReportFile, elfStructuralReport(parseElfFile(elfFile)));
  return { elfFile, elfReportFile, linkerScript, mapFile, responseFile, romFile };
}

function summarizeTargetComparison(json, rawComparison, label) {
  if (!json || !Array.isArray(json.rows) || json.rows.length === 0
      || json.rows.some((row) => !row || typeof row !== 'object' || Array.isArray(row))
      || !Number.isInteger(json.max_score) || json.max_score <= 0
      || !Number.isInteger(json.current_score) || json.current_score < 0
      || json.current_score > json.max_score) {
    fail(label + ' is missing a valid nonempty asm-differ score');
  }
  if (!rawComparison
      || typeof rawComparison.rawBytesExact !== 'boolean'
      || typeof rawComparison.linkedTargetSha256 !== 'string' || !/^[0-9A-F]{64}$/.test(rawComparison.linkedTargetSha256)
      || typeof rawComparison.expectedTargetSha256 !== 'string' || !/^[0-9A-F]{64}$/.test(rawComparison.expectedTargetSha256)
      || !Number.isInteger(rawComparison.differingByteCount) || rawComparison.differingByteCount < 0
      || !Number.isInteger(rawComparison.differingInstructionWordCount) || rawComparison.differingInstructionWordCount < 0
      || !(rawComparison.firstDifferenceOffset === null || (Number.isInteger(rawComparison.firstDifferenceOffset) && rawComparison.firstDifferenceOffset >= 0))
      || (rawComparison.rawBytesExact && (rawComparison.differingByteCount !== 0
        || rawComparison.differingInstructionWordCount !== 0
        || rawComparison.firstDifferenceOffset !== null
        || rawComparison.linkedTargetSha256 !== rawComparison.expectedTargetSha256))
      || (!rawComparison.rawBytesExact && (rawComparison.differingByteCount === 0
        || rawComparison.differingInstructionWordCount === 0
        || rawComparison.firstDifferenceOffset === null
        || rawComparison.linkedTargetSha256 === rawComparison.expectedTargetSha256))) {
    fail(label + ' is missing a valid raw linked-target comparison');
  }
  const asmDifferScoreZero = json.current_score === 0;
  const firstBaseLine = json.rows[0] && json.rows[0].base && json.rows[0].base.line;
  const firstCurrentLine = json.rows[0] && json.rows[0].current && json.rows[0].current.line;
  const asmDifferPairwiseExact = Number.isInteger(firstBaseLine) && Number.isInteger(firstCurrentLine)
    && json.rows.every((row) => row.base && row.current
      && typeof row.base.mnemonic === 'string' && row.base.mnemonic.length > 0
      && row.base.mnemonic === row.current.mnemonic
      && Number.isInteger(row.base.line) && Number.isInteger(row.current.line)
      && row.base.line - firstBaseLine === row.current.line - firstCurrentLine);
  return {
    rows: json.rows.length,
    maxScore: json.max_score,
    currentScore: json.current_score,
    asmDifferScoreZero,
    asmDifferPairwiseExact,
    rawBytesExact: rawComparison.rawBytesExact,
    linkedTargetSha256: rawComparison.linkedTargetSha256,
    expectedTargetSha256: rawComparison.expectedTargetSha256,
    differingByteCount: rawComparison.differingByteCount,
    differingInstructionWordCount: rawComparison.differingInstructionWordCount,
    firstDifferenceOffset: rawComparison.firstDifferenceOffset,
    exact: asmDifferPairwiseExact && rawComparison.rawBytesExact,
  };
}

function targetAsmDifferMaxLines(target) {
  if (!target || !Number.isInteger(target.bytes) || target.bytes <= 0 || target.bytes % 4 !== 0) {
    fail('asm-differ target byte extent is malformed');
  }
  return target.bytes / 4;
}

function runTargetAsmDiffer(phase8, target, options) {
  const output = path.resolve(options.output);
  const proofRoot = path.join(output, 'asm-differ-proof');
  ensureDir(proofRoot);
  const shim = path.join(proofRoot, 'watchdog.py');
  fs.writeFileSync(shim, SHIM_TEXT);
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const linkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom);
  preparedLink.assertContext(linkContext, output);
  const linkedElf = linkContext.elf;
  const rawComparison = compareLinkedTargetBytes(target, linkedElf, canonicalBaserom);
  const ownerComparisons = targetTextOwners(target).map((owner, ownerIndex) => {
    const runRoot = path.join(proofRoot, 'target-elf-' + target.symbol + '-owner-' + ownerIndex);
    ensureDir(runRoot);
    fs.copyFileSync(shim, path.join(runRoot, 'watchdog.py'));
    fs.writeFileSync(path.join(runRoot, 'sitecustomize.py'), OBJDUMP_SHIM_TEXT);
    const chunkName = String(owner.chunkIndex).padStart(3, '0');
    // An atomic ELF has no separate continuation output section. Compare exact
    // owner intervals as binaries; these bytes were just extracted and checked
    // against the authenticated ROM, without relocation or instruction edits.
    if (target.atomicText) {
      fs.writeFileSync(path.join(runRoot,'retail-owner.bin'),rawComparison.owners[ownerIndex].expectedBytes);
      fs.writeFileSync(path.join(runRoot,'linked-owner.bin'),rawComparison.owners[ownerIndex].linkedBytes);
    }
    const settings = [
      'def apply(config, args):',
      '    config["objdump_executable"] = ' + JSON.stringify(options.objdump),
      '    config["arch"] = "mips"',
      '    config["map_format"] = "gnu"',
      '    config["show_line_numbers_default"] = False',
      '    config["baseimg"] = ' + JSON.stringify(target.atomicText ? 'retail-owner.bin' : '../../comparison/original/chunk_' + chunkName + '.o'),
      '    config["myimg"] = ' + JSON.stringify(target.atomicText ? 'linked-owner.bin' : '../../phase8.elf'),
      '    config["mapfile"] = "../../phase8.map"',
      '',
    ].join('\n');
    fs.writeFileSync(path.join(runRoot, 'diff_settings.py'), settings);
    const env = { ...process.env, PYTHONPATH: runRoot, PYTHONDONTWRITEBYTECODE: '1' };
    const result = run(options.python, [
      path.join(options.asmDifferRoot, 'diff.py'),
      ...(target.atomicText ? [hex(0),hex(owner.bytes)] : [hex((target.reviewedPhysicalEntryOffset && ownerIndex === 0) || owner.ownerSymbolInSlice === false ? 0 : (owner.row && owner.row.part ? owner.row.part.symbolByteOffset : 0)),
      '-e', ownerIndex === 0 ? target.symbol : owner.symbol, '-j', owner.sectionName]),
      '--format',
      'json',
      '--algorithm',
      'difflib',
      '--no-line-numbers',
      '--max-lines',
      String(targetAsmDifferMaxLines(owner)),
    ], { cwd: runRoot, env });
    const json = parseJsonOutput(result.stdout, 'asm-differ target owner proof for ' + target.symbol + ' ' + owner.sectionName);
    const comparison = summarizeTargetComparison(
      json,
      rawComparison.owners[ownerIndex],
      'target owner comparison for ' + target.symbol + ' ' + owner.sectionName,
    );
    const jsonFile = path.join(proofRoot, target.symbol + '.owner-' + ownerIndex + '.json');
    writeJson(jsonFile, json);
    return {
      ownerIndex,
      rowIndex: owner.rowIndex,
      sectionName: owner.sectionName,
      chunkIndex: owner.chunkIndex,
      symbol: ownerIndex === 0 ? target.symbol : owner.symbol,
      logicalOffset: owner.logicalOffset,
      bytes: owner.bytes,
      ...comparison,
      outputSha256: sha256File(jsonFile),
    };
  });
  const comparison = {
    rows: ownerComparisons.reduce((sum, owner) => sum + owner.rows, 0),
    maxScore: ownerComparisons.reduce((sum, owner) => sum + owner.maxScore, 0),
    currentScore: ownerComparisons.reduce((sum, owner) => sum + owner.currentScore, 0),
    asmDifferScoreZero: ownerComparisons.every((owner) => owner.asmDifferScoreZero),
    asmDifferPairwiseExact: ownerComparisons.every((owner) => owner.asmDifferPairwiseExact),
    rawBytesExact: rawComparison.rawBytesExact,
    linkedTargetSha256: rawComparison.linkedTargetSha256,
    expectedTargetSha256: rawComparison.expectedTargetSha256,
    differingByteCount: rawComparison.differingByteCount,
    differingInstructionWordCount: rawComparison.differingInstructionWordCount,
    firstDifferenceOffset: rawComparison.firstDifferenceOffset,
    exact: ownerComparisons.every((owner) => owner.asmDifferPairwiseExact) && rawComparison.rawBytesExact,
  };
  if (options.requireExact !== false && !comparison.exact) {
    if (!comparison.asmDifferPairwiseExact) fail('asm-differ did not prove an exact decoded target match: ' + target.symbol);
    fail('asm-differ decoded rows match but raw linked-target bytes differ: ' + target.symbol);
  }
  const jsonFile = path.join(proofRoot, target.symbol + '.json');
  writeJson(jsonFile, { schemaVersion: 1, symbol: target.symbol, owners: ownerComparisons });
  if (!options.linkContext) textContract.finishLinkContext(linkContext);
  return {
    symbol: target.symbol,
    sectionName: target.sectionName,
    ...comparison,
    owners: ownerComparisons,
    outputSha256: sha256File(jsonFile),
    shimSha256: sha256File(shim),
    objdumpCompatibilityShimSha256: sha256Buffer(Buffer.from(OBJDUMP_SHIM_TEXT)),
    linkedElfSha256: linkContext.elfSha256,
  };
}

module.exports = {
  orderedAuxiliaryGroup,
  sharedAuxiliaryContributions,
  generatedLinkerSelectors,
  verifySharedAuxiliaryScript,
  verifyRecordedSharedAuxiliaryScript,
  writeObjectManifest,
  writeLayout,
  uniqueAcceptedRowSlice,
  sameAcceptedLayoutSliceStructure,
  verifyPhase8Layout,
  renderPhase8LinkerScript,
  linkPhase8,
  summarizeTargetComparison,
  targetAsmDifferMaxLines,
  runTargetAsmDiffer,
};
