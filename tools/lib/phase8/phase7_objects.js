'use strict';

const fs = require('fs');
const path = require('path');
const { buildInteriorObject } = require('../auxiliary_interior');
const {
  elfSectionBytes,
  ensureDir,
  fail,
  parseElfFile,
  readJson,
  renderLinkerScript,
  run,
  sha256Buffer,
  sha256File,
  verifyElfAgainstModel,
  verifyMap,
  verifyRom,
} = require('../phase7_conventional');
const { defaultConcurrency, mapConcurrent, runAsync } = require('../parallel');
const {
  safeRelative,
  resolveRelative,
  loadCanonicalBaserom,
  targetTextOwners,
  targetsByChunk,
} = require('./common');
const {
  edgeInterfaceSymbols,
  physicalInterface,
  edgePadding,
  verifyEdgeFallback,
} = require('./physical_interface');
const {
  verifyAuxiliaryPaddingBytes,
  auxiliaryRetainedRelative,
  auxiliaryTailRelative,
  auxiliaryRetainedContract,
  validateAuxiliaryPrefixObject,
  validateAuxiliaryTailObject,
} = require('./auxiliary');

function verifyPhase7Input(phase8, phase7Output) {
  const files = {
    elf: path.join(phase7Output, 'phase7.elf'),
    map: path.join(phase7Output, 'phase7.map'),
    rom: path.join(phase7Output, 'phase7.us_rev0.z64'),
    layout: path.join(phase7Output, 'layout.json'),
    report: path.join(phase7Output, 'build-report.json'),
    objectManifest: path.join(phase7Output, 'objects', 'manifest.json'),
    linkerScript: path.join(phase7Output, 'linker', 'phase7.ld'),
  };
  for (const file of Object.values(files)) if (!fs.existsSync(file)) fail('Phase 7 input is incomplete: ' + file);

  verifyElfAgainstModel(phase8.model, parseElfFile(files.elf));
  verifyMap(phase8.model, fs.readFileSync(files.map, 'utf8'));
  const romResult = verifyRom(phase8.model, fs.readFileSync(files.rom));
  const report = readJson(files.report);
  if (report.schemaVersion !== 1 || report.status !== 'pass') fail('Phase 7 input build report did not pass');
  const expectedOutputs = {
    elf: sha256File(files.elf),
    map: sha256File(files.map),
    rom: sha256File(files.rom),
    layout: sha256File(files.layout),
  };
  for (const [name, hash] of Object.entries(expectedOutputs)) {
    if (report.verification.outputs[name].sha256 !== hash) fail('Phase 7 recorded ' + name + ' identity drift');
  }
  const renderedLinker = Buffer.from(renderLinkerScript(phase8.model), 'utf8');
  if (!fs.readFileSync(files.linkerScript).equals(renderedLinker)) fail('Phase 7 linker script differs from the accepted model');

  const objectManifest = readJson(files.objectManifest);
  if (objectManifest.schemaVersion !== 1 || !Array.isArray(objectManifest.objects) || objectManifest.objects.length === 0) {
    fail('Phase 7 object manifest schema drift');
  }
  for (const record of objectManifest.objects) {
    const objectFile = resolveRelative(phase7Output, record.path, 'Phase 7 object path');
    if (!fs.existsSync(objectFile) || fs.statSync(objectFile).size !== record.bytes || sha256File(objectFile) !== record.sha256) {
      fail('Phase 7 object identity drift: ' + record.path);
    }
  }
  return {
    files,
    objectManifest,
    identity: {
      buildReportSha256: sha256File(files.report),
      objectManifestSha256: sha256File(files.objectManifest),
      linkerScriptSha256: sha256File(files.linkerScript),
      outputs: {
        elf: { bytes: fs.statSync(files.elf).size, sha256: expectedOutputs.elf },
        map: { bytes: fs.statSync(files.map).size, sha256: expectedOutputs.map },
        rom: { bytes: romResult.bytes, sha256: romResult.romSha256 },
        layout: { bytes: fs.statSync(files.layout).size, sha256: expectedOutputs.layout },
      },
    },
  };
}

function copyPhase7Objects(phase8, phase7, output, objcopy) {
  const linkedObjects = [];
  for (const record of phase7.objectManifest.objects) {
    const relative = safeRelative(record.path, 'Phase 7 object path');
    const source = resolveRelative(path.dirname(phase7.files.objectManifest), relative.replace(/^objects\//, ''), 'Phase 7 object source');
    const destination = resolveRelative(output, relative, 'Phase 8 object destination');
    ensureDir(path.dirname(destination));
    fs.copyFileSync(source, destination);
    if (fs.statSync(destination).size !== record.bytes || sha256File(destination) !== record.sha256) {
      fail('copied Phase 7 object drift: ' + relative);
    }
    linkedObjects.push(relative);
  }

  const replacements = new Map();
  for (const [chunkIndex, chunkTargets] of targetsByChunk(phase8)) {
    const chunkName = String(chunkIndex).padStart(3, '0');
    const chunkRelative = 'objects/assembly/chunk_' + chunkName + '.o';
    if (!linkedObjects.includes(chunkRelative)) fail('target Phase 7 chunk is absent: ' + chunkRelative);
    const linkedChunk = resolveRelative(output, chunkRelative, 'linked target chunk');
    const fallbackRelative = 'comparison/original/chunk_' + chunkName + '.o';
    const fallbackObject = resolveRelative(output, fallbackRelative, 'fallback object');
    ensureDir(path.dirname(fallbackObject));
    fs.copyFileSync(linkedChunk, fallbackObject);

    const originalElf = parseElfFile(fallbackObject);
    const originalTargets = [];
    const originalTuDataOwners = [];
    const auxiliaryGroups = new Map();
    for (const target of chunkTargets) {
      const chunkOwners = targetTextOwners(target).filter((owner) => owner.chunkIndex === chunkIndex);
      for (const textOwner of chunkOwners) {
        const matches = originalElf.sections.filter((section) => section.name === textOwner.sectionName);
        if (matches.length !== 1 || matches[0].size !== textOwner.bytes) {
          fail('original fallback target section drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
        if (sha256Buffer(originalBytes) !== textOwner.expectedTextSha256) {
          fail('original fallback target bytes drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const ownerSymbols = originalElf.symbols.filter((symbol) => symbol.name === textOwner.symbol);
        const expectedOwnerValue = (target.reviewedPhysicalEntryOffset && textOwner.ownerIndex === 0) ? (textOwner.symbolByteOffset || 0) : 0;
        if (edgePadding(target)) verifyEdgeFallback(target, originalElf, edgeInterfaceSymbols(phase8));
        if (!edgePadding(target) && textOwner.ownerSymbolInSlice !== false && (ownerSymbols.length !== 1 || ownerSymbols[0].value !== expectedOwnerValue || ownerSymbols[0].size !== 0
            || ownerSymbols[0].binding !== 1 || ownerSymbols[0].symbolType !== 2
            || ownerSymbols[0].sectionIndex !== matches[0].index)) {
          fail('original fallback target symbol drift: ' + target.symbol + ' ' + textOwner.symbol);
        }
        originalTargets.push({ target, textOwner, section: matches[0], bytes: originalBytes });
      }
      if (target.translationUnit && target.tuMemberIndex === 0) {
        const tu = target.translationUnit;
        for (const dataOwner of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])].filter((o) => o.chunkIndex === chunkIndex)) {
          const matches = originalElf.sections.filter((section) => section.name === dataOwner.sectionName);
          if (matches.length !== 1 || matches[0].type !== 1 || matches[0].flags !== 2 || matches[0].size !== dataOwner.bytes) {
            fail('original fallback TU data section drift: ' + tu.id + ' ' + dataOwner.sectionName);
          }
          const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
          if (dataOwner.expectedBytesSha256 && sha256Buffer(originalBytes) !== dataOwner.expectedBytesSha256) {
            fail('original fallback TU data bytes drift: ' + tu.id + ' ' + dataOwner.sectionName);
          }
          const symMatches = originalElf.symbols.filter((symbol) => symbol.name === dataOwner.originalSymbol);
          if (symMatches.length !== 1 || symMatches[0].binding !== 1 || symMatches[0].sectionIndex !== matches[0].index) {
            fail('original fallback TU data symbol drift: ' + tu.id + ' ' + dataOwner.originalSymbol);
          }
          originalTuDataOwners.push({ tu, dataOwner, section: matches[0], bytes: originalBytes });
        }
      }
      for (const auxiliary of (target.auxiliarySections || []).filter((candidate) => candidate.ownerChunkIndex === chunkIndex)) {
        if (!auxiliaryGroups.has(auxiliary.outputSection)) auxiliaryGroups.set(auxiliary.outputSection, []);
        auxiliaryGroups.get(auxiliary.outputSection).push({ target, auxiliary });
      }
    }
    const originalAuxiliaryOwners = [];
    for (const unorderedMembers of auxiliaryGroups.values()) {
      const members = [...unorderedMembers].sort((left, right) => (
        left.auxiliary.ownerFragmentIndex - right.auxiliary.ownerFragmentIndex
      ));
      const first = members[0];
      const auxiliaryMatches = originalElf.sections.filter((section) => section.name === first.auxiliary.outputSection);
      if (auxiliaryMatches.length !== 1
          || auxiliaryMatches[0].type !== 1
          || auxiliaryMatches[0].flags !== 2
          || auxiliaryMatches[0].size !== first.auxiliary.ownerSectionBytes) {
        fail('original fallback auxiliary section drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const ownerBytes = Buffer.from(elfSectionBytes(originalElf, auxiliaryMatches[0]));
      for (const member of members) {
        const offset = member.auxiliary.romStartNumber - member.auxiliary.ownerRomStartNumber;
        const tableBytes = Buffer.from(ownerBytes.subarray(offset, offset + member.auxiliary.bytes));
        verifyAuxiliaryPaddingBytes(
          tableBytes,
          member.auxiliary,
          member.target.symbol + ' ' + member.auxiliary.outputSection + ' original fallback bytes',
        );
        if (tableBytes.length !== member.auxiliary.bytes
            || sha256Buffer(tableBytes) !== member.auxiliary.expectedLinkedSha256) {
          fail('original fallback auxiliary bytes drift: ' + member.target.symbol + ' ' + member.auxiliary.outputSection);
        }
      }
      const prefixContract = auxiliaryRetainedContract(first.auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - first.auxiliary.ownerRomStartNumber;
      const prefixBytes = Buffer.from(ownerBytes.subarray(prefixOffset, prefixOffset + prefixContract.bytes));
      if (prefixBytes.length !== prefixContract.bytes
          || sha256Buffer(prefixBytes) !== prefixContract.sha256) {
        fail('original fallback shared auxiliary prefix drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const final = members[members.length - 1];
      const tailOffset = final.auxiliary.ownerTailRomStartNumber - final.auxiliary.ownerRomStartNumber;
      const tailBytes = Buffer.from(ownerBytes.subarray(tailOffset));
      if (tailBytes.length !== final.auxiliary.ownerTailBytes
          || sha256Buffer(tailBytes) !== final.auxiliary.ownerTailSha256) {
        fail('original fallback shared auxiliary tail drift: ' + final.target.symbol + ' ' + final.auxiliary.outputSection);
      }
      originalAuxiliaryOwners.push({
        members,
        target: final.target,
        auxiliary: final.auxiliary,
        section: auxiliaryMatches[0],
        ownerBytes,
        prefixTarget: first.target,
        prefixAuxiliary: first.auxiliary,
        prefixBytes,
        tailBytes,
      });
    }

    const objcopyArgs = [];
    for (const owner of originalTargets) {
      objcopyArgs.push('--remove-section=' + owner.textOwner.sectionName);
      if (owner.textOwner.ownerSymbolInSlice !== false && (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target)))) objcopyArgs.push('--strip-symbol=' + owner.textOwner.symbol);
    }
    for (const owner of originalTuDataOwners) {
      objcopyArgs.push('--remove-section=' + owner.dataOwner.sectionName);
      objcopyArgs.push('--strip-symbol=' + owner.dataOwner.originalSymbol);
    }
    for (const owner of originalAuxiliaryOwners) {
      objcopyArgs.push('--remove-section=' + owner.auxiliary.outputSection);
    }
    run(objcopy, [...objcopyArgs, linkedChunk]);
    const prunedElf = parseElfFile(linkedChunk);
    for (const owner of originalTargets) {
      if (prunedElf.sections.some((section) => section.name === owner.textOwner.sectionName)) {
        fail('target section survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.sectionName);
      }
      if (owner.textOwner.ownerSymbolInSlice !== false && (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.textOwner.symbol)) {
        fail('target symbol survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.symbol);
      }
    }
    for (const owner of originalTuDataOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.dataOwner.sectionName)) {
        fail('TU data section survived fallback pruning: ' + owner.tu.id + ' ' + owner.dataOwner.sectionName);
      }
      if (prunedElf.symbols.some((symbol) => symbol.name === owner.dataOwner.originalSymbol)) {
        fail('TU data symbol survived fallback pruning: ' + owner.tu.id + ' ' + owner.dataOwner.originalSymbol);
      }
    }
    for (const owner of originalAuxiliaryOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.auxiliary.outputSection)) {
        fail('auxiliary original owner survived fallback pruning: ' + owner.target.symbol + ' ' + owner.auxiliary.outputSection);
      }
    }

    const excludedSections = new Set([
      ...originalTargets.map((owner) => owner.textOwner.sectionName),
      ...originalTuDataOwners.map((owner) => owner.dataOwner.sectionName),
      ...originalAuxiliaryOwners.map((owner) => owner.auxiliary.outputSection),
    ]);
    const originalSections = originalElf.sections.filter((section) => (
      /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name) && !excludedSections.has(section.name)
    ));
    const prunedSections = prunedElf.sections.filter((section) => /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name));
    if (originalSections.length !== prunedSections.length) fail('fallback pruning changed another accepted owner section');
    const prunedByName = new Map(prunedSections.map((section) => [section.name, section]));
    for (const section of originalSections) {
      const candidate = prunedByName.get(section.name);
      if (!candidate || candidate.size !== section.size || !Buffer.from(elfSectionBytes(prunedElf, candidate)).equals(elfSectionBytes(originalElf, section))) {
        fail('fallback pruning changed accepted owner bytes: ' + section.name);
      }
    }

    const auxiliaryPrefixes = [];
    const auxiliaryTails = [];
    const auxiliaryInteriors = [];
    for (const owner of originalAuxiliaryOwners) {
      for (const member of owner.members.filter(({ auxiliary }) => auxiliary.preservedInteriorBefore)) {
        auxiliaryInteriors.push(buildInteriorObject(member.target, member.auxiliary, output,
          fallbackObject, objcopy, loadCanonicalBaserom(phase8)));
      }
      const firstMember = owner.members[0];
      const prefixContract = auxiliaryRetainedContract(firstMember.auxiliary, 'prefix');
      let prefixArtifacts = {
        inputSection: null,
        sectionType: 'SHT_PROGBITS',
        sectionFlags: ['SHF_ALLOC'],
        alignment: prefixContract.alignment,
        binaryRelative: null,
        binarySha256: null,
        objectRelative: null,
        objectSha256: null,
      };
      if (owner.prefixBytes.length > 0) {
        const retainedRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
        ensureDir(retainedRoot);
        const binaryRelative = auxiliaryRetainedRelative(
          chunkIndex,
          firstMember.auxiliary.outputSection,
          'prefix',
          'bin',
        );
        const objectRelative = auxiliaryRetainedRelative(
          chunkIndex,
          firstMember.auxiliary.outputSection,
          'prefix',
          'o',
        );
        const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-prefix binary');
        const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-prefix object');
        fs.writeFileSync(binaryFile, owner.prefixBytes);
        fs.copyFileSync(fallbackObject, objectFile);
        const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
        const seedRemovals = originalElf.sections
          .filter((section) => section.name && !retainedElfMetadata.has(section.name))
          .map((section) => '--remove-section=' + section.name);
        run(objcopy, [
          '--strip-all',
          ...seedRemovals,
          objectRelative,
        ], { cwd: output });
        run(objcopy, [
          '--add-section=' + prefixContract.inputSection + '=' + binaryRelative,
          '--set-section-flags=' + prefixContract.inputSection + '=alloc,load,readonly,data,contents',
          objectRelative,
        ], { cwd: output });
        const prefixElf = parseElfFile(objectFile);
        const prefixEvidence = validateAuxiliaryPrefixObject(prefixElf, firstMember.auxiliary, owner.prefixBytes);
        prefixArtifacts = {
          ...prefixEvidence,
          binaryRelative,
          binarySha256: sha256File(binaryFile),
          objectRelative,
          objectSha256: sha256File(objectFile),
        };
      }
      auxiliaryPrefixes.push({
        symbol: firstMember.target.symbol,
        outputSection: firstMember.auxiliary.outputSection,
        inputSection: prefixArtifacts.inputSection,
        sectionType: prefixArtifacts.sectionType,
        sectionFlags: prefixArtifacts.sectionFlags,
        alignment: prefixArtifacts.alignment,
        prefixBytes: owner.prefixBytes.length,
        prefixSha256: prefixContract.sha256,
        romStart: prefixContract.romStart,
        romEndExclusive: prefixContract.romEndExclusive,
        vramStart: prefixContract.vramStart,
        vramEndExclusive: prefixContract.vramEndExclusive,
        ownerOriginalAssembly: firstMember.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: firstMember.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative: prefixArtifacts.binaryRelative,
        binarySha256: prefixArtifacts.binarySha256,
        objectRelative: prefixArtifacts.objectRelative,
        objectSha256: prefixArtifacts.objectSha256,
      });
      for (const member of owner.members.slice(1)) {
        const emptyPrefix = auxiliaryRetainedContract(member.auxiliary, 'prefix');
        auxiliaryPrefixes.push({
          symbol: member.target.symbol,
          outputSection: member.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: emptyPrefix.alignment,
          prefixBytes: 0,
          prefixSha256: emptyPrefix.sha256,
          romStart: emptyPrefix.romStart,
          romEndExclusive: emptyPrefix.romEndExclusive,
          vramStart: emptyPrefix.vramStart,
          vramEndExclusive: emptyPrefix.vramEndExclusive,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
      }
      for (const member of owner.members.slice(0, -1)) {
        auxiliaryTails.push({
          symbol: member.target.symbol,
          outputSection: member.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: member.auxiliary.ownerTailAlignment,
          tableBytes: member.auxiliary.bytes,
          entryBytes: member.auxiliary.entryBytes,
          trailingPaddingBytes: member.auxiliary.trailingPaddingBytes,
          trailingPaddingSha256: member.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0,
          tailSha256: member.auxiliary.ownerTailSha256,
          romStart: member.auxiliary.ownerTailRomStartNumber,
          romEndExclusive: member.auxiliary.ownerTailRomEndNumber,
          vramStart: member.auxiliary.ownerTailVramStartNumber,
          vramEndExclusive: member.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
      }
      if (owner.tailBytes.length === 0) {
        auxiliaryTails.push({
          symbol: owner.target.symbol,
          outputSection: owner.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: owner.auxiliary.ownerTailAlignment,
          tableBytes: owner.auxiliary.bytes,
          entryBytes: owner.auxiliary.entryBytes,
          trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes,
          trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0,
          tailSha256: owner.auxiliary.ownerTailSha256,
          romStart: owner.auxiliary.ownerTailRomStartNumber,
          romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
          vramStart: owner.auxiliary.ownerTailVramStartNumber,
          vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
        continue;
      }
      const tailRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
      ensureDir(tailRoot);
      const binaryRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'bin');
      const objectRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'o');
      const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-tail binary');
      const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-tail object');
      fs.writeFileSync(binaryFile, owner.tailBytes);
      fs.copyFileSync(fallbackObject, objectFile);
      const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
      const seedRemovals = originalElf.sections
        .filter((section) => section.name && !retainedElfMetadata.has(section.name))
        .map((section) => '--remove-section=' + section.name);
      run(objcopy, [
        '--strip-all',
        ...seedRemovals,
        objectRelative,
      ], { cwd: output });
      run(objcopy, [
        '--add-section=' + owner.auxiliary.ownerTailSection + '=' + binaryRelative,
        '--set-section-flags=' + owner.auxiliary.ownerTailSection + '=alloc,load,readonly,data,contents',
        objectRelative,
      ], { cwd: output });
      const tailElf = parseElfFile(objectFile);
      const tailEvidence = validateAuxiliaryTailObject(tailElf, owner.auxiliary, owner.tailBytes);
      auxiliaryTails.push({
        symbol: owner.target.symbol,
        outputSection: owner.auxiliary.outputSection,
        inputSection: tailEvidence.inputSection,
        sectionType: tailEvidence.sectionType,
        sectionFlags: tailEvidence.sectionFlags,
        alignment: tailEvidence.alignment,
        tableBytes: owner.auxiliary.bytes,
        entryBytes: owner.auxiliary.entryBytes,
        trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes,
        trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
        tailBytes: owner.tailBytes.length,
        tailSha256: sha256Buffer(owner.tailBytes),
        romStart: owner.auxiliary.ownerTailRomStartNumber,
        romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
        vramStart: owner.auxiliary.ownerTailVramStartNumber,
        vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
        ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative,
        binarySha256: sha256File(binaryFile),
        objectRelative,
        objectSha256: sha256File(objectFile),
      });
    }

    const replacement = {
      chunkIndex,
      linkedChunkRelative: chunkRelative,
      fallbackRelative,
      fallbackSha256: sha256File(fallbackObject),
      prunedSha256: sha256File(linkedChunk),
      preservedTargetChunkSections: originalSections.length,
      targets: chunkTargets,
      auxiliaryPrefixes,
      auxiliaryTails,
      auxiliaryInteriors,
    };
    replacements.set(chunkIndex, replacement);
  }
  return { linkedObjects, replacements };
}

async function copyPhase7ObjectsAsync(phase8, phase7, output, objcopy, options = {}) {
  const concurrency = options.concurrency || defaultConcurrency();
  const linkedObjects = await mapConcurrent(phase7.objectManifest.objects, concurrency, async (record) => {
    const relative = safeRelative(record.path, 'Phase 7 object path');
    const source = resolveRelative(path.dirname(phase7.files.objectManifest), relative.replace(/^objects\//, ''), 'Phase 7 object source');
    const destination = resolveRelative(output, relative, 'Phase 8 object destination');
    ensureDir(path.dirname(destination));
    await fs.promises.copyFile(source, destination);
    const bytes = await fs.promises.readFile(destination);
    if (bytes.length !== record.bytes || sha256Buffer(bytes) !== record.sha256) {
      fail('copied Phase 7 object drift: ' + relative);
    }
    return relative;
  });
  const linkedSet = new Set(linkedObjects);
  const chunkEntries = [...targetsByChunk(phase8).entries()];
  const baserom = chunkEntries.some(([, ts]) => ts.some((t) => (t.auxiliarySections || []).some((a) => a.preservedInteriorBefore)))
    ? loadCanonicalBaserom(phase8) : null;
  const chunkResults = await mapConcurrent(chunkEntries, concurrency, async ([chunkIndex, chunkTargets]) => {
    const chunkName = String(chunkIndex).padStart(3, '0');
    const chunkRelative = 'objects/assembly/chunk_' + chunkName + '.o';
    if (!linkedSet.has(chunkRelative)) fail('target Phase 7 chunk is absent: ' + chunkRelative);
    const linkedChunk = resolveRelative(output, chunkRelative, 'linked target chunk');
    const fallbackRelative = 'comparison/original/chunk_' + chunkName + '.o';
    const fallbackObject = resolveRelative(output, fallbackRelative, 'fallback object');
    ensureDir(path.dirname(fallbackObject));
    await fs.promises.copyFile(linkedChunk, fallbackObject);

    const originalElf = parseElfFile(fallbackObject);
    const originalTargets = [];
    const originalTuDataOwners = [];
    const auxiliaryGroups = new Map();
    for (const target of chunkTargets) {
      const chunkOwners = targetTextOwners(target).filter((owner) => owner.chunkIndex === chunkIndex);
      for (const textOwner of chunkOwners) {
        const matches = originalElf.sections.filter((section) => section.name === textOwner.sectionName);
        if (matches.length !== 1 || matches[0].size !== textOwner.bytes) {
          fail('original fallback target section drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
        if (sha256Buffer(originalBytes) !== textOwner.expectedTextSha256) {
          fail('original fallback target bytes drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const ownerSymbols = originalElf.symbols.filter((symbol) => symbol.name === textOwner.symbol);
        const expectedOwnerValue = (target.reviewedPhysicalEntryOffset && textOwner.ownerIndex === 0) ? (textOwner.symbolByteOffset || 0) : 0;
        if (edgePadding(target)) verifyEdgeFallback(target, originalElf, edgeInterfaceSymbols(phase8));
        if (!edgePadding(target) && textOwner.ownerSymbolInSlice !== false && (ownerSymbols.length !== 1 || ownerSymbols[0].value !== expectedOwnerValue || ownerSymbols[0].size !== 0
            || ownerSymbols[0].binding !== 1 || ownerSymbols[0].symbolType !== 2
            || ownerSymbols[0].sectionIndex !== matches[0].index)) {
          fail('original fallback target symbol drift: ' + target.symbol + ' ' + textOwner.symbol);
        }
        originalTargets.push({ target, textOwner, section: matches[0], bytes: originalBytes });
      }
      if (target.translationUnit && target.tuMemberIndex === 0) {
        const tu = target.translationUnit;
        for (const dataOwner of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])].filter((o) => o.chunkIndex === chunkIndex)) {
          const matches = originalElf.sections.filter((section) => section.name === dataOwner.sectionName);
          if (matches.length !== 1 || matches[0].type !== 1 || matches[0].flags !== 2 || matches[0].size !== dataOwner.bytes) {
            fail('original fallback TU data section drift: ' + tu.id + ' ' + dataOwner.sectionName);
          }
          const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
          if (dataOwner.expectedBytesSha256 && sha256Buffer(originalBytes) !== dataOwner.expectedBytesSha256) {
            fail('original fallback TU data bytes drift: ' + tu.id + ' ' + dataOwner.sectionName);
          }
          const symMatches = originalElf.symbols.filter((symbol) => symbol.name === dataOwner.originalSymbol);
          if (symMatches.length !== 1 || symMatches[0].binding !== 1 || symMatches[0].sectionIndex !== matches[0].index) {
            fail('original fallback TU data symbol drift: ' + tu.id + ' ' + dataOwner.originalSymbol);
          }
          originalTuDataOwners.push({ tu, dataOwner, section: matches[0], bytes: originalBytes });
        }
      }
      for (const auxiliary of (target.auxiliarySections || []).filter((candidate) => candidate.ownerChunkIndex === chunkIndex)) {
        if (!auxiliaryGroups.has(auxiliary.outputSection)) auxiliaryGroups.set(auxiliary.outputSection, []);
        auxiliaryGroups.get(auxiliary.outputSection).push({ target, auxiliary });
      }
    }
    const originalAuxiliaryOwners = [];
    for (const unorderedMembers of auxiliaryGroups.values()) {
      const members = [...unorderedMembers].sort((left, right) => (
        left.auxiliary.ownerFragmentIndex - right.auxiliary.ownerFragmentIndex
      ));
      const first = members[0];
      const auxiliaryMatches = originalElf.sections.filter((section) => section.name === first.auxiliary.outputSection);
      if (auxiliaryMatches.length !== 1
          || auxiliaryMatches[0].type !== 1
          || auxiliaryMatches[0].flags !== 2
          || auxiliaryMatches[0].size !== first.auxiliary.ownerSectionBytes) {
        fail('original fallback auxiliary section drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const ownerBytes = Buffer.from(elfSectionBytes(originalElf, auxiliaryMatches[0]));
      for (const member of members) {
        const offset = member.auxiliary.romStartNumber - member.auxiliary.ownerRomStartNumber;
        const tableBytes = Buffer.from(ownerBytes.subarray(offset, offset + member.auxiliary.bytes));
        verifyAuxiliaryPaddingBytes(
          tableBytes,
          member.auxiliary,
          member.target.symbol + ' ' + member.auxiliary.outputSection + ' original fallback bytes',
        );
        if (tableBytes.length !== member.auxiliary.bytes
            || sha256Buffer(tableBytes) !== member.auxiliary.expectedLinkedSha256) {
          fail('original fallback auxiliary bytes drift: ' + member.target.symbol + ' ' + member.auxiliary.outputSection);
        }
      }
      const prefixContract = auxiliaryRetainedContract(first.auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - first.auxiliary.ownerRomStartNumber;
      const prefixBytes = Buffer.from(ownerBytes.subarray(prefixOffset, prefixOffset + prefixContract.bytes));
      if (prefixBytes.length !== prefixContract.bytes
          || sha256Buffer(prefixBytes) !== prefixContract.sha256) {
        fail('original fallback shared auxiliary prefix drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const final = members[members.length - 1];
      const tailOffset = final.auxiliary.ownerTailRomStartNumber - final.auxiliary.ownerRomStartNumber;
      const tailBytes = Buffer.from(ownerBytes.subarray(tailOffset));
      if (tailBytes.length !== final.auxiliary.ownerTailBytes
          || sha256Buffer(tailBytes) !== final.auxiliary.ownerTailSha256) {
        fail('original fallback shared auxiliary tail drift: ' + final.target.symbol + ' ' + final.auxiliary.outputSection);
      }
      originalAuxiliaryOwners.push({
        members, target: final.target, auxiliary: final.auxiliary, section: auxiliaryMatches[0],
        ownerBytes, prefixTarget: first.target, prefixAuxiliary: first.auxiliary, prefixBytes, tailBytes,
      });
    }

    const objcopyArgs = [];
    for (const owner of originalTargets) {
      objcopyArgs.push('--remove-section=' + owner.textOwner.sectionName);
      if (owner.textOwner.ownerSymbolInSlice !== false && (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target)))) objcopyArgs.push('--strip-symbol=' + owner.textOwner.symbol);
    }
    for (const owner of originalTuDataOwners) {
      objcopyArgs.push('--remove-section=' + owner.dataOwner.sectionName);
      objcopyArgs.push('--strip-symbol=' + owner.dataOwner.originalSymbol);
    }
    for (const owner of originalAuxiliaryOwners) {
      objcopyArgs.push('--remove-section=' + owner.auxiliary.outputSection);
    }
    await runAsync(objcopy, [...objcopyArgs, linkedChunk]);
    const prunedElf = parseElfFile(linkedChunk);
    for (const owner of originalTargets) {
      if (prunedElf.sections.some((section) => section.name === owner.textOwner.sectionName)) {
        fail('target section survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.sectionName);
      }
      if (owner.textOwner.ownerSymbolInSlice !== false && (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.textOwner.symbol)) {
        fail('target symbol survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.symbol);
      }
    }
    for (const owner of originalTuDataOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.dataOwner.sectionName)) {
        fail('TU data section survived fallback pruning: ' + owner.tu.id + ' ' + owner.dataOwner.sectionName);
      }
      if (prunedElf.symbols.some((symbol) => symbol.name === owner.dataOwner.originalSymbol)) {
        fail('TU data symbol survived fallback pruning: ' + owner.tu.id + ' ' + owner.dataOwner.originalSymbol);
      }
    }
    for (const owner of originalAuxiliaryOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.auxiliary.outputSection)) {
        fail('auxiliary original owner survived fallback pruning: ' + owner.target.symbol + ' ' + owner.auxiliary.outputSection);
      }
    }

    const excludedSections = new Set([
      ...originalTargets.map((owner) => owner.textOwner.sectionName),
      ...originalTuDataOwners.map((owner) => owner.dataOwner.sectionName),
      ...originalAuxiliaryOwners.map((owner) => owner.auxiliary.outputSection),
    ]);
    const originalSections = originalElf.sections.filter((section) => (
      /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name) && !excludedSections.has(section.name)
    ));
    const prunedSections = prunedElf.sections.filter((section) => /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name));
    if (originalSections.length !== prunedSections.length) fail('fallback pruning changed another accepted owner section');
    const prunedByName = new Map(prunedSections.map((section) => [section.name, section]));
    for (const section of originalSections) {
      const candidate = prunedByName.get(section.name);
      if (!candidate || candidate.size !== section.size || !Buffer.from(elfSectionBytes(prunedElf, candidate)).equals(elfSectionBytes(originalElf, section))) {
        fail('fallback pruning changed accepted owner bytes: ' + section.name);
      }
    }

    const auxiliaryPrefixes = [];
    const auxiliaryTails = [];
    const auxiliaryInteriors = [];
    for (const owner of originalAuxiliaryOwners) {
      for (const member of owner.members.filter(({ auxiliary }) => auxiliary.preservedInteriorBefore)) {
        auxiliaryInteriors.push(buildInteriorObject(member.target, member.auxiliary, output, fallbackObject, objcopy, baserom));
      }
      const firstMember = owner.members[0];
      const prefixContract = auxiliaryRetainedContract(firstMember.auxiliary, 'prefix');
      let prefixArtifacts = {
        inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: prefixContract.alignment,
        binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
      };
      if (owner.prefixBytes.length > 0) {
        const retainedRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
        ensureDir(retainedRoot);
        const binaryRelative = auxiliaryRetainedRelative(chunkIndex, firstMember.auxiliary.outputSection, 'prefix', 'bin');
        const objectRelative = auxiliaryRetainedRelative(chunkIndex, firstMember.auxiliary.outputSection, 'prefix', 'o');
        const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-prefix binary');
        const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-prefix object');
        await fs.promises.writeFile(binaryFile, owner.prefixBytes);
        await fs.promises.copyFile(fallbackObject, objectFile);
        const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
        const seedRemovals = originalElf.sections
          .filter((section) => section.name && !retainedElfMetadata.has(section.name))
          .map((section) => '--remove-section=' + section.name);
        await runAsync(objcopy, ['--strip-all', ...seedRemovals, objectRelative], { cwd: output });
        await runAsync(objcopy, [
          '--add-section=' + prefixContract.inputSection + '=' + binaryRelative,
          '--set-section-flags=' + prefixContract.inputSection + '=alloc,load,readonly,data,contents',
          objectRelative,
        ], { cwd: output });
        const prefixElf = parseElfFile(objectFile);
        const prefixEvidence = validateAuxiliaryPrefixObject(prefixElf, firstMember.auxiliary, owner.prefixBytes);
        prefixArtifacts = { ...prefixEvidence, binaryRelative, binarySha256: sha256File(binaryFile), objectRelative, objectSha256: sha256File(objectFile) };
      }
      auxiliaryPrefixes.push({
        symbol: firstMember.target.symbol, outputSection: firstMember.auxiliary.outputSection,
        inputSection: prefixArtifacts.inputSection, sectionType: prefixArtifacts.sectionType,
        sectionFlags: prefixArtifacts.sectionFlags, alignment: prefixArtifacts.alignment,
        prefixBytes: owner.prefixBytes.length, prefixSha256: prefixContract.sha256,
        romStart: prefixContract.romStart, romEndExclusive: prefixContract.romEndExclusive,
        vramStart: prefixContract.vramStart, vramEndExclusive: prefixContract.vramEndExclusive,
        ownerOriginalAssembly: firstMember.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: firstMember.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative: prefixArtifacts.binaryRelative, binarySha256: prefixArtifacts.binarySha256,
        objectRelative: prefixArtifacts.objectRelative, objectSha256: prefixArtifacts.objectSha256,
      });
      for (const member of owner.members.slice(1)) {
        const emptyPrefix = auxiliaryRetainedContract(member.auxiliary, 'prefix');
        auxiliaryPrefixes.push({
          symbol: member.target.symbol, outputSection: member.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: emptyPrefix.alignment,
          prefixBytes: 0, prefixSha256: emptyPrefix.sha256,
          romStart: emptyPrefix.romStart, romEndExclusive: emptyPrefix.romEndExclusive,
          vramStart: emptyPrefix.vramStart, vramEndExclusive: emptyPrefix.vramEndExclusive,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
      }
      for (const member of owner.members.slice(0, -1)) {
        auxiliaryTails.push({
          symbol: member.target.symbol, outputSection: member.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: member.auxiliary.ownerTailAlignment,
          tableBytes: member.auxiliary.bytes, entryBytes: member.auxiliary.entryBytes,
          trailingPaddingBytes: member.auxiliary.trailingPaddingBytes, trailingPaddingSha256: member.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0, tailSha256: member.auxiliary.ownerTailSha256,
          romStart: member.auxiliary.ownerTailRomStartNumber, romEndExclusive: member.auxiliary.ownerTailRomEndNumber,
          vramStart: member.auxiliary.ownerTailVramStartNumber, vramEndExclusive: member.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
      }
      if (owner.tailBytes.length === 0) {
        auxiliaryTails.push({
          symbol: owner.target.symbol, outputSection: owner.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: owner.auxiliary.ownerTailAlignment,
          tableBytes: owner.auxiliary.bytes, entryBytes: owner.auxiliary.entryBytes,
          trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes, trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0, tailSha256: owner.auxiliary.ownerTailSha256,
          romStart: owner.auxiliary.ownerTailRomStartNumber, romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
          vramStart: owner.auxiliary.ownerTailVramStartNumber, vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
        continue;
      }
      const tailRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
      ensureDir(tailRoot);
      const binaryRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'bin');
      const objectRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'o');
      const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-tail binary');
      const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-tail object');
      await fs.promises.writeFile(binaryFile, owner.tailBytes);
      await fs.promises.copyFile(fallbackObject, objectFile);
      const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
      const seedRemovals = originalElf.sections
        .filter((section) => section.name && !retainedElfMetadata.has(section.name))
        .map((section) => '--remove-section=' + section.name);
      await runAsync(objcopy, ['--strip-all', ...seedRemovals, objectRelative], { cwd: output });
      await runAsync(objcopy, [
        '--add-section=' + owner.auxiliary.ownerTailSection + '=' + binaryRelative,
        '--set-section-flags=' + owner.auxiliary.ownerTailSection + '=alloc,load,readonly,data,contents',
        objectRelative,
      ], { cwd: output });
      const tailElf = parseElfFile(objectFile);
      const tailEvidence = validateAuxiliaryTailObject(tailElf, owner.auxiliary, owner.tailBytes);
      auxiliaryTails.push({
        symbol: owner.target.symbol, outputSection: owner.auxiliary.outputSection,
        inputSection: tailEvidence.inputSection, sectionType: tailEvidence.sectionType,
        sectionFlags: tailEvidence.sectionFlags, alignment: tailEvidence.alignment,
        tableBytes: owner.auxiliary.bytes, entryBytes: owner.auxiliary.entryBytes,
        trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes, trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
        tailBytes: owner.tailBytes.length, tailSha256: sha256Buffer(owner.tailBytes),
        romStart: owner.auxiliary.ownerTailRomStartNumber, romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
        vramStart: owner.auxiliary.ownerTailVramStartNumber, vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
        ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative, binarySha256: sha256File(binaryFile),
        objectRelative, objectSha256: sha256File(objectFile),
      });
    }
    return [chunkIndex, {
      chunkIndex, linkedChunkRelative: chunkRelative, fallbackRelative,
      fallbackSha256: sha256File(fallbackObject), prunedSha256: sha256File(linkedChunk),
      preservedTargetChunkSections: originalSections.length,
      targets: chunkTargets, auxiliaryPrefixes, auxiliaryTails, auxiliaryInteriors,
    }];
  });
  const replacements = new Map(chunkResults);
  return { linkedObjects, replacements };
}

module.exports = {
  verifyPhase7Input,
  copyPhase7Objects,
  copyPhase7ObjectsAsync,
};
