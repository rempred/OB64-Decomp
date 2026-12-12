'use strict';

const {
  elfSectionBytes,
  fail,
  parseElf32BigEndian,
  sha256Buffer,
} = require('../phase7_conventional');
const { auxiliaryInputSection, isMixedAuxiliary, isRodataLiteralsAuxiliary, compilerOccurrencePaddingBytes } = require('../active_targets');
const { isDirectObjectProfile } = require('../compiler_profiles');
const { sameJson } = require('./common');
const { rawRelocationRecords, auxiliaryRelocationRecords } = require('./relocations');

function verifyAuxiliaryPaddingBytes(bytes, auxiliary, label) {
  if (auxiliary && Array.isArray(auxiliary.contiguousSplitOccurrences)) {
    if (!Buffer.isBuffer(bytes) || bytes.length !== auxiliary.bytes) {
      fail('contiguous split auxiliary bytes drift: ' + label);
    }
    if (!auxiliary.contiguousSplitMixed) {
      for (let off = 0; off < auxiliary.bytes; off += 4) {
        const inOcc = auxiliary.contiguousSplitOccurrences.some((occ) => off >= occ.offsetNumber && off + 4 <= occ.endOffsetNumber);
        if (!inOcc && bytes.readUInt32BE(off) !== 0) {
          fail('contiguous split auxiliary non-occurrence padding bytes drift: ' + label);
        }
      }
    }
    return {
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: 0,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
    };
  }
  if (isRodataLiteralsAuxiliary(auxiliary)) {
    if (!Buffer.isBuffer(bytes)
        || !Number.isInteger(auxiliary.bytes) || auxiliary.bytes < 16 || auxiliary.bytes % 16 !== 0
        || auxiliary.entryBytes !== 0
        || auxiliary.trailingPaddingBytes !== 0
        || bytes.length !== auxiliary.bytes
        || auxiliary.expectedTrailingPaddingSha256 !== sha256Buffer(Buffer.alloc(0))) {
      fail('rodata-literals auxiliary metadata is malformed: ' + label);
    }
    return {
      entryBytes: 0,
      trailingPaddingBytes: 0,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
    };
  }
  if (isMixedAuxiliary(auxiliary)) {
    if (!Buffer.isBuffer(bytes)
        || !Array.isArray(auxiliary.compilerOccurrences) || auxiliary.compilerOccurrences.length === 0
        || !Number.isInteger(auxiliary.bytes) || !Number.isInteger(auxiliary.entryBytes)
        || auxiliary.entryBytes <= 0 || auxiliary.entryBytes >= auxiliary.bytes
        || auxiliary.trailingPaddingBytes !== 0
        || bytes.length !== auxiliary.bytes
        || auxiliary.expectedTrailingPaddingSha256 !== sha256Buffer(Buffer.alloc(0))) {
      fail('mixed auxiliary metadata is malformed: ' + label);
    }
    let cursor = 0;
    for (const occurrence of auxiliary.compilerOccurrences) {
      if (occurrence.paddingBefore
          || !Number.isInteger(occurrence.offsetNumber)
          || !Number.isInteger(occurrence.endOffsetNumber)
          || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
          || occurrence.offsetNumber < cursor
          || occurrence.endOffsetNumber > auxiliary.bytes) {
        fail('mixed auxiliary compiler-occurrence bounds drift: ' + label);
      }
      cursor = occurrence.endOffsetNumber;
    }
    return {
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: 0,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
    };
  }
  let internalPaddingBytes = 0;
  if (auxiliary && Array.isArray(auxiliary.compilerOccurrences)) {
    let cursor = 0;
    for (const occurrence of auxiliary.compilerOccurrences) {
      const size = compilerOccurrencePaddingBytes(occurrence, cursor, label);
      if (size > 0 && (!Buffer.isBuffer(bytes)
          || !bytes.subarray(cursor, cursor + size).equals(Buffer.alloc(size))
          || sha256Buffer(bytes.subarray(cursor, cursor + size)) !== occurrence.paddingBefore.expectedSha256)) {
        fail('auxiliary internal alignment padding bytes drift: ' + label);
      }
      internalPaddingBytes += size;
      cursor += size + occurrence.bytes;
    }
    const requiredTrailing = (auxiliary.alignment - (cursor % auxiliary.alignment)) % auxiliary.alignment;
    if (cursor + auxiliary.trailingPaddingBytes !== auxiliary.bytes
        || (auxiliary.trailingPaddingBytes > 0 && auxiliary.trailingPaddingBytes !== requiredTrailing)) {
      fail('auxiliary compiler-occurrence padding coverage drift: ' + label);
    }
  }
  if (!Buffer.isBuffer(bytes)
      || !auxiliary
      || !Number.isInteger(auxiliary.bytes)
      || !Number.isInteger(auxiliary.entryBytes)
      || !Number.isInteger(auxiliary.trailingPaddingBytes)
      || auxiliary.entryBytes < 0
      || auxiliary.trailingPaddingBytes < 0
      || auxiliary.entryBytes + internalPaddingBytes + auxiliary.trailingPaddingBytes !== auxiliary.bytes
      || bytes.length !== auxiliary.bytes
      || typeof auxiliary.expectedTrailingPaddingSha256 !== 'string') {
    fail('auxiliary trailing-padding metadata is malformed: ' + label);
  }
  const padding = Buffer.from(bytes.subarray(auxiliary.bytes - auxiliary.trailingPaddingBytes));
  const expectedPadding = Buffer.alloc(auxiliary.trailingPaddingBytes);
  const paddingSha256 = sha256Buffer(padding);
  if (padding.length !== auxiliary.trailingPaddingBytes
      || !padding.equals(expectedPadding)
      || paddingSha256 !== auxiliary.expectedTrailingPaddingSha256) {
    fail('auxiliary trailing-padding bytes drift: ' + label);
  }
  return {
    entryBytes: auxiliary.entryBytes,
    trailingPaddingBytes: padding.length,
    trailingPaddingSha256: paddingSha256,
  };
}

function projectAuxiliarySourceObjectPrefix(auxiliary) {
  const selection = auxiliary && auxiliary.sourceObjectPrefix;
  if (!selection) return null;
  return {
    ...(selection.discardedTerminalAlignment === true ? { discardedTerminalAlignment: true } : {}),
    sectionType: selection.sectionType,
    sectionFlags: selection.sectionFlags,
    alignment: selection.alignment,
    bytes: selection.bytes,
    expectedSha256: selection.expectedSha256,
    prefixOffset: selection.prefixOffset,
    prefixBytes: selection.prefixBytes,
    expectedPrefixSha256: selection.expectedPrefixSha256,
    trailingPaddingOffset: selection.trailingPaddingOffset,
    trailingPaddingBytes: selection.trailingPaddingBytes,
    expectedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
  };
}

function expectedAuxiliarySourceObjectPrefixEvidence(auxiliary) {
  const selection = projectAuxiliarySourceObjectPrefix(auxiliary);
  if (!selection) return undefined;
  return {
    ...(selection.discardedTerminalAlignment === true ? { discardedTerminalAlignment: true } : {}),
    sectionType: selection.sectionType,
    sectionFlags: selection.sectionFlags,
    alignment: selection.alignment,
    bytes: selection.bytes,
    sha256: selection.expectedSha256,
    acceptedSha256: selection.expectedSha256,
    prefixOffset: selection.prefixOffset,
    prefixBytes: selection.prefixBytes,
    prefixSha256: selection.expectedPrefixSha256,
    acceptedPrefixSha256: selection.expectedPrefixSha256,
    trailingPaddingOffset: selection.trailingPaddingOffset,
    trailingPaddingBytes: selection.trailingPaddingBytes,
    trailingPaddingSha256: selection.expectedTrailingPaddingSha256,
    acceptedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
    relocationSection: '.rel' + auxiliaryInputSection(auxiliary),
    relocationCount: auxiliary.expectedRelocations.length,
    relocationsWithinPrefix: true,
  };
}

function auxiliaryRelocationSection(elf, section, auxiliary, label) {
  const expectedName = '.rel' + auxiliaryInputSection(auxiliary);
  const named = elf.sections.filter((candidate) => candidate.name === expectedName);
  const owners = elf.sections.filter((candidate) => candidate.type === 9 && candidate.info === section.index);
  if (auxiliary.expectedRelocations.length === 0 && named.length === 0 && owners.length === 0) {
    return null;
  }
  if (named.length !== 1 || owners.length !== 1 || named[0] !== owners[0]
      || named[0].type !== 9 || named[0].entrySize !== 8
      || named[0].size !== auxiliary.expectedRelocations.length * 8
      || named[0].link <= 0 || !elf.sections[named[0].link]
      || elf.sections[named[0].link].type !== 2) {
    fail('auxiliary relocation-section placement drift: ' + label);
  }
  const raw = rawRelocationRecords(elf).filter((record) => record.section === expectedName);
  if (raw.length !== auxiliary.expectedRelocations.length
      || raw.some((record, index) => record.offset !== auxiliary.expectedRelocations[index].offset)) {
    fail('auxiliary relocation-section order drift: ' + label);
  }
  return named[0];
}


// This stronger provenance check belongs only to the retained-text composition.
// It neither authorizes an ordinary auxiliary contract nor changes compiler bytes.

function retainedAuxiliaryContract(target, auxiliary = null) {
  if (!require('../logical_functions').isEdgePaddingTarget(target) || !(target.auxiliarySections || []).length) return null;
  require('../active_targets').validateRetainedAuxiliaryComposition(target);
  const bound = target.auxiliarySections[0];
  if (auxiliary !== null && auxiliary !== bound) fail('retained auxiliary contract identity');
  return bound;
}

function verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target) {
  const auxiliary = retainedAuxiliaryContract(target);
  if (!auxiliary) return;
  if (isDirectObjectProfile(target.compilerProfile) && isRodataLiteralsAuxiliary(auxiliary)) return;
  if (target.translationUnit) {
    require('./assembly').adjustTuAssembly(compilerBytes, target.translationUnit);
    return;
  }
  if (!Buffer.isBuffer(compilerBytes)) fail('retained auxiliary compiler buffer');
  const text = compilerBytes.toString('utf8');
  if (!Buffer.from(text, 'utf8').equals(compilerBytes)) fail('retained auxiliary compiler encoding');
  const sections = [...text.matchAll(/^[ \t]*\.section\b([^\r\n]*)(?:\r?)$/gm)];
  const texts = [...text.matchAll(/^[ \t]*\.text[ \t]*(?:\r?)$/gm)];
  const occurrences = Array.isArray(auxiliary.compilerOccurrences) && auxiliary.compilerOccurrences.length > 0
    ? auxiliary.compilerOccurrences
    : null;
  const expectedBlockCount = occurrences ? occurrences.length : 1;
  if (sections.length !== expectedBlockCount
      || texts.length !== expectedBlockCount + 1
      || sections.some((section, index) => !/^[ \t]+\.rodata[ \t]*$/.test(section[1])
        || !(texts[index].index < section.index && section.index < texts[index + 1].index))) {
    fail('retained auxiliary compiler block');
  }
  const definitions = [...text.matchAll(/^[ \t]*(\.L[0-9]+):[ \t]*(?:\r?)$/gm)];
  const declarations = name => definitions.filter(match => match[1] === name);
  const roRanges = sections.map((section, index) => [section.index, texts[index + 1].index]);
  for (let blockIndex = 0; blockIndex < expectedBlockCount; blockIndex += 1) {
    const start = sections[blockIndex].index + sections[blockIndex][0].length;
    const end = texts[blockIndex + 1].index;
    const lines = text.slice(start, end).split(/\r?\n/).map(line => line.trim())
      .filter(line => line && !line.startsWith('#'));
    let cursor = 0, alignment = 1;
    while (cursor < lines.length && /^\.align[ \t]+[234]$/.test(lines[cursor])) {
      alignment = Math.max(alignment, 2 ** Number(lines[cursor++].split(/\s+/)[1]));
    }
    const label = /^\.L[0-9]+:$/.test(lines[cursor] || '') ? lines[cursor++].slice(0, -1) : null;
    const words = lines.slice(cursor);
    const expectedEntries = occurrences ? occurrences[blockIndex].entries : auxiliary.entries;
    const expectedAlignment = occurrences ? occurrences[blockIndex].alignment : auxiliary.alignment;
    const expectedLabel = occurrences ? occurrences[blockIndex].label : null;
    if (!label || (expectedLabel && label !== expectedLabel)
        || alignment !== expectedAlignment || words.length !== expectedEntries
        || words.some(line => !/^\.word[ \t]+\.L[0-9]+$/.test(line))) fail('retained auxiliary native table grammar');
    if (declarations(label).length !== 1) fail('retained auxiliary table label');
    for (const word of words) {
      const matches = declarations(word.split(/\s+/)[1]);
      if (matches.length !== 1 || matches[0].index < texts[0].index
          || roRanges.some(([roStart, roEnd]) => matches[0].index >= roStart && matches[0].index < roEnd)) {
        fail('retained auxiliary destination label');
      }
    }
  }
}

function verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection) {
  if (!retainedAuxiliaryContract(target, auxiliary)) return;
  const isRodataLiterals = isRodataLiteralsAuxiliary(auxiliary);
  const isDirectObject = isDirectObjectProfile(target.compilerProfile);
  const occRanges = isRodataLiterals
    ? [[0, auxiliary.bytes]]
    : (Array.isArray(auxiliary.compilerOccurrences) && auxiliary.compilerOccurrences.length > 0
      ? auxiliary.compilerOccurrences.map(occ => [occ.offsetNumber, occ.offsetNumber + occ.bytes])
      : [[0, auxiliary.entryBytes]]);
  const inEntryRange = (start, size) => occRanges.some(([lo, hi]) => start >= lo && start + size <= hi);
  const validEntrySize = isDirectObject && isRodataLiterals
    ? (section.entrySize === 0 || section.entrySize === 1)
    : section.entrySize === 0;
  if (section.link !== 0 || section.info !== 0 || !validEntrySize
      || elf.symbols.some(symbol => symbol.sectionIndex === section.index
        && !(symbol.value === 0 && symbol.symbolType === 3 && (symbol.size === 0 || (isDirectObject && symbol.size === section.size)))
        && !inEntryRange(symbol.value, Math.max(symbol.size, 4)))) {
    fail('retained auxiliary alignment symbol or header');
  }
  // Resolve each serialized r_info against its own symbol table. Only references
  // to this auxiliary section receive the additional addend/type restrictions.
  for (const carrier of elf.sections.filter(value => value.type === 9 || value.type === 4)) {
    const width = carrier.type === 9 ? 8 : 12;
    const owner = elf.sections[carrier.info], symbols = elf.sections[carrier.link];
    if (!owner || !symbols || symbols.type !== 2 || carrier.entrySize !== width || carrier.size % width
        || carrier.offset + carrier.size > elf.buffer.length
        || (owner.index === section.index && carrier !== relocationSection)) {
      fail('retained auxiliary relocation carrier');
    }
    const pending = new Map();
    for (let offset = 0; offset < carrier.size; offset += width) {
      const place = elf.buffer.readUInt32BE(carrier.offset + offset);
      const info = elf.buffer.readUInt32BE(carrier.offset + offset + 4), index = info >>> 8, type = info & 255;
      const matches = elf.symbols.filter(symbol => symbol.symbolTableIndex === carrier.link && symbol.symbolIndex === index);
      if (matches.length !== 1 || place % 4 || place + 4 > owner.size
          || owner.type === 8 || owner.offset + place + 4 > elf.buffer.length) {
        fail('retained auxiliary relocation attribution');
      }
      const symbol = matches[0];
      if (symbol.sectionIndex !== section.index) continue;
      if (carrier.type !== 9) fail('retained auxiliary incoming RELA');
      const word = elf.buffer.readUInt32BE(owner.offset + place);
      const check = addend => {
        const destination = symbol.value + addend;
        if (!Number.isSafeInteger(destination) || destination < 0 || destination > 0xFFFFFFFF
            || destination % 4 || !inEntryRange(destination, 4)) {
          fail('retained auxiliary reference into alignment or outside entries');
        }
      };
      if (type === 2) {
        if (isRodataLiterals) fail('retained rodata-literals forbids R_MIPS_32');
        check(word);
      } else if (type === 4) {
        if (isRodataLiterals) fail('retained rodata-literals forbids R_MIPS_26');
        check((word & 0x03FFFFFF) * 4);
      } else if (type === 5) {
        if (!pending.has(index)) pending.set(index, []);
        pending.get(index).push(word & 0xFFFF);
      } else if (type === 6) {
        if (!pending.has(index)) fail('retained auxiliary unpaired LO16');
        for (const high of pending.get(index)) check(high * 65536 + (word << 16 >> 16));
        pending.delete(index);
      } else fail('retained auxiliary unsupported incoming relocation');
    }
    if (pending.size) fail('retained auxiliary unpaired HI16');
  }
}

function verifyAuxiliarySourceObjectSection(elf, target, auxiliary, label) {
  const selection = auxiliary.sourceObjectPrefix || null;
  const isMixed = isMixedAuxiliary(auxiliary);
  const expectedBytes = selection ? selection.bytes : auxiliary.bytes;
  const expectedFlags = selection && isMixed && sameJson(selection.sectionFlags, ['SHF_WRITE']) ? 1 : 2;
  const expectedAlignment = selection ? selection.alignment : auxiliary.alignment;
  const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== expectedFlags
      || sections[0].address !== 0
      || sections[0].alignment !== expectedAlignment
      || sections[0].size !== expectedBytes) {
    fail('KMC auxiliary source-object section shape drift: ' + label);
  }
  const section = sections[0];
  const sourceBytes = Buffer.from(elfSectionBytes(elf, section));
  const relocationSection = auxiliaryRelocationSection(elf, section, auxiliary, label);
  verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection);
  const relocations = auxiliaryRelocationRecords(elf, target, auxiliary);
  if (!sameJson(relocations, auxiliary.expectedRelocations)) {
    fail('KMC auxiliary source-object relocation contract drift: ' + label);
  }
  if (!selection) {
    const padding = verifyAuxiliaryPaddingBytes(sourceBytes, auxiliary, label);
    if (sha256Buffer(sourceBytes) !== auxiliary.expectedObjectSha256) {
      fail('KMC auxiliary source-object bytes drift: ' + label);
    }
    return {
      section,
      sourceBytes,
      selectedBytes: sourceBytes,
      relocations,
      relocationSection,
      padding,
      sourceObjectPrefix: null,
    };
  }
  const hasDiscardedAlignment = Object.prototype.hasOwnProperty.call(selection, 'discardedTerminalAlignment');
  const allowMixedSourceShape = isMixed && hasDiscardedAlignment && selection.discardedTerminalAlignment === true;
  const validSourceFlags = sameJson(selection.sectionFlags, auxiliary.sectionFlags)
    || (allowMixedSourceShape && sameJson(selection.sectionFlags, ['SHF_WRITE']));
  const validSourceAlignment = selection.alignment === auxiliary.alignment
    || (allowMixedSourceShape && Number.isInteger(selection.alignment)
      && selection.alignment >= auxiliary.alignment && selection.alignment <= 16
      && (selection.alignment & (selection.alignment - 1)) === 0);
  const allowMixedZeroPadding = allowMixedSourceShape
    && (selection.alignment > auxiliary.alignment || sameJson(selection.sectionFlags, ['SHF_WRITE']));
  const requiredSourcePadding = (selection.alignment - (auxiliary.bytes % selection.alignment)) % selection.alignment;
  if ((hasDiscardedAlignment && selection.discardedTerminalAlignment !== true)
      || selection.sectionType !== auxiliary.sectionType
      || !validSourceFlags
      || !validSourceAlignment
      || selection.prefixOffsetNumber !== 0
      || selection.prefixBytes !== auxiliary.bytes
      || selection.trailingPaddingOffsetNumber !== selection.prefixBytes
      || selection.bytes !== selection.prefixBytes + selection.trailingPaddingBytes
      || (allowMixedZeroPadding ? selection.trailingPaddingBytes < 0 : selection.trailingPaddingBytes <= 0)
      || selection.trailingPaddingBytes !== requiredSourcePadding
      || auxiliary.trailingPaddingBytes !== 0
      || selection.bytes % selection.alignment !== 0) {
    fail('auxiliary source-object prefix contract drift: ' + label);
  }
  const selectedBytes = Buffer.from(sourceBytes.subarray(
    selection.prefixOffsetNumber,
    selection.prefixOffsetNumber + selection.prefixBytes,
  ));
  const trailingPadding = Buffer.from(sourceBytes.subarray(selection.trailingPaddingOffsetNumber));
  if (hasDiscardedAlignment) {
    // Terminal assembler alignment has no linked owner. Reject every symbol
    // touching the discarded interval and every additional REL/RELA carrier;
    // the accepted table relocation census already confines all stores to the
    // prefix. The unchanged compiler grammar separately forbids explicit data,
    // labels or directives after the final contracted table word.
    if (section.link !== 0 || section.info !== 0 || section.entrySize !== 0
        || elf.symbols.some(symbol => symbol.sectionIndex === section.index
        && (symbol.value >= selection.prefixBytes
          || symbol.value + symbol.size > selection.prefixBytes))
        || elf.sections.some(candidate => [4, 9].includes(candidate.type)
          && candidate.info === section.index && candidate !== relocationSection)) {
      fail('discarded auxiliary alignment owns a symbol or relocation: ' + label);
    }
  }
  const padding = verifyAuxiliaryPaddingBytes(selectedBytes, auxiliary, label + ' linked prefix');
  if (sourceBytes.length !== selection.bytes
      || sha256Buffer(sourceBytes) !== selection.expectedSha256
      || selectedBytes.length !== selection.prefixBytes
      || sha256Buffer(selectedBytes) !== selection.expectedPrefixSha256
      || selection.expectedPrefixSha256 !== auxiliary.expectedObjectSha256
      || trailingPadding.length !== selection.trailingPaddingBytes
      || !trailingPadding.equals(Buffer.alloc(selection.trailingPaddingBytes))
      || sha256Buffer(trailingPadding) !== selection.expectedTrailingPaddingSha256
      || (!hasDiscardedAlignment && (auxiliary.ownerTailBytes !== selection.trailingPaddingBytes
        || auxiliary.ownerTailSha256 !== selection.expectedTrailingPaddingSha256))) {
    fail('auxiliary source-object prefix bytes drift: ' + label);
  }
  return {
    section,
    sourceBytes,
    selectedBytes,
    relocations,
    relocationSection,
    padding,
    sourceObjectPrefix: {
      ...(hasDiscardedAlignment ? { discardedTerminalAlignment: true } : {}),
      sectionType: selection.sectionType,
      sectionFlags: selection.sectionFlags,
      alignment: selection.alignment,
      bytes: sourceBytes.length,
      sha256: sha256Buffer(sourceBytes),
      acceptedSha256: selection.expectedSha256,
      prefixOffset: selection.prefixOffset,
      prefixBytes: selectedBytes.length,
      prefixSha256: sha256Buffer(selectedBytes),
      acceptedPrefixSha256: selection.expectedPrefixSha256,
      trailingPaddingOffset: selection.trailingPaddingOffset,
      trailingPaddingBytes: trailingPadding.length,
      trailingPaddingSha256: sha256Buffer(trailingPadding),
      acceptedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
      relocationSection: relocationSection.name,
      relocationCount: relocations.length,
      relocationsWithinPrefix: true,
    },
  };
}

function verifyAuxiliaryLinkedObjectSection(elf, target, auxiliary, label) {
  const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== 2
      || sections[0].address !== 0
      || sections[0].alignment !== auxiliary.alignment
      || sections[0].size !== auxiliary.bytes) {
    fail('linked auxiliary object section shape drift: ' + label);
  }
  const section = sections[0];
  const bytes = Buffer.from(elfSectionBytes(elf, section));
  const relocationSection = auxiliaryRelocationSection(elf, section, auxiliary, label);
  verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection);
  const relocations = auxiliaryRelocationRecords(elf, target, auxiliary);
  const padding = verifyAuxiliaryPaddingBytes(bytes, auxiliary, label);
  if (sha256Buffer(bytes) !== auxiliary.expectedObjectSha256
      || !sameJson(relocations, auxiliary.expectedRelocations)) {
    fail('linked auxiliary object bytes or relocations drift: ' + label);
  }
  return { section, bytes, relocations, relocationSection, padding };
}

function selectAuxiliarySourceObjectPrefixes(input, target) {
  if (!Buffer.isBuffer(input) || !target || !Array.isArray(target.auxiliarySections)) {
    fail('auxiliary source-object prefix selection input is malformed');
  }
  const selected = target.auxiliarySections.filter((auxiliary) => auxiliary.sourceObjectPrefix);
  if (selected.length === 0) return { buffer: Buffer.from(input), selections: [] };
  const sourceElf = parseElf32BigEndian(input);
  if (sourceElf.header.type !== 1 || sourceElf.header.phnum !== 0 || sourceElf.header.phoff !== 0) {
    fail('auxiliary source-object prefix selection requires one relocatable ELF object');
  }
  const output = Buffer.from(input);
  const headers = new Set();
  const sourceEvidence = selected.map((auxiliary) => {
    const evidence = verifyAuxiliarySourceObjectSection(
      sourceElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' prefix-selection source',
    );
    if (headers.has(evidence.section.headerOffset)) {
      fail('auxiliary source-object prefix selection is ambiguous: ' + target.symbol);
    }
    headers.add(evidence.section.headerOffset);
    const sourceStart = evidence.section.offset;
    const sourceEnd = sourceStart + evidence.sourceBytes.length;
    const overlaps = sourceElf.sections.filter((section) => (
      section.index !== evidence.section.index
      && section.type !== 8
      && section.size > 0
      && section.offset < sourceEnd
      && section.offset + section.size > sourceStart
    ));
    if (overlaps.length !== 0) {
      fail('auxiliary source-object prefix selection overlaps another section: ' + target.symbol);
    }
    if (evidence.section.flags !== 2) {
      output.writeUInt32BE(2, evidence.section.headerOffset + 8);
    }
    output.writeUInt32BE(auxiliary.bytes, evidence.section.headerOffset + 20);
    if (evidence.section.alignment !== auxiliary.alignment) {
      output.writeUInt32BE(auxiliary.alignment, evidence.section.headerOffset + 32);
    }
    return { auxiliary, evidence };
  });
  const linkedElf = parseElf32BigEndian(output);
  const selections = sourceEvidence.map(({ auxiliary, evidence }) => {
    const linked = verifyAuxiliaryLinkedObjectSection(
      linkedElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' selected link object',
    );
    if (!linked.bytes.equals(evidence.selectedBytes)
        || !sameJson(linked.relocations, evidence.relocations)) {
      fail('auxiliary source-object prefix selection changed accepted prefix evidence: ' + target.symbol);
    }
    return {
      outputSection: auxiliary.outputSection,
      sourceObjectPrefix: evidence.sourceObjectPrefix,
      linkedBytes: linked.bytes.length,
      linkedSha256: sha256Buffer(linked.bytes),
      loadRelevantRelocationsNormalized: linked.relocations,
    };
  });
  return { buffer: output, selections };
}

function verifyAuxiliaryCompilerOccurrences(bytes, relocations, auxiliary, label, linkedBytes = null) {
  if (auxiliary.compilerOccurrences === undefined) return null;
  const isMixed = isMixedAuxiliary(auxiliary);
  const minimumCompilerOccurrences = isMixed || auxiliary.sourceObjectPrefix ? 1 : 2;
  if (!Buffer.isBuffer(bytes) || bytes.length !== auxiliary.bytes
      || !Array.isArray(relocations)
      || (linkedBytes !== null && (!Buffer.isBuffer(linkedBytes) || linkedBytes.length !== auxiliary.bytes))
      || !Array.isArray(auxiliary.compilerOccurrences)
      || auxiliary.compilerOccurrences.length < minimumCompilerOccurrences) {
    fail('auxiliary compiler-occurrence metadata is malformed: ' + label);
  }
  let cursor = 0;
  let entryCount = 0;
  const labels = new Set();
  verifyAuxiliaryPaddingBytes(bytes, auxiliary, label);
  if (linkedBytes !== null) verifyAuxiliaryPaddingBytes(linkedBytes, auxiliary, label + ' linked');
  const evidence = auxiliary.compilerOccurrences.map((occurrence, occurrenceIndex) => {
    const paddingBytes = isMixed ? 0 : compilerOccurrencePaddingBytes(occurrence, cursor, label);
    if (!occurrence || typeof occurrence.label !== 'string' || !/^\.L[0-9]+$/.test(occurrence.label)
        || labels.has(occurrence.label)
        || (isMixed ? (Boolean(occurrence.paddingBefore) || occurrence.offsetNumber < cursor || occurrence.endOffsetNumber > auxiliary.bytes)
          : occurrence.offsetNumber !== cursor + paddingBytes)
        || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
        || occurrence.offsetNumber % occurrence.alignment !== 0
        || occurrence.bytes !== occurrence.entries * 4
        || !Array.isArray(occurrence.expectedRelocations)) {
      fail(`auxiliary compiler occurrence ${occurrenceIndex} contract drift: ${label}`);
    }
    const occurrenceBytes = Buffer.from(bytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
    const linkedOccurrenceBytes = linkedBytes === null
      ? null
      : Buffer.from(linkedBytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
    const occurrenceRelocations = relocations.filter((relocation) => {
      const offset = Number.parseInt(relocation.offset.slice(2), 16);
      return offset >= occurrence.offsetNumber && offset < occurrence.endOffsetNumber;
    });
    if (occurrenceBytes.length !== occurrence.bytes
        || sha256Buffer(occurrenceBytes) !== occurrence.expectedObjectSha256
        || (linkedOccurrenceBytes !== null && (
          linkedOccurrenceBytes.length !== occurrence.bytes
          || sha256Buffer(linkedOccurrenceBytes) !== occurrence.expectedLinkedSha256
        ))
        || occurrenceRelocations.length !== occurrence.entries
        || !sameJson(occurrenceRelocations, occurrence.expectedRelocations)) {
      fail(`auxiliary compiler occurrence ${occurrence.label} bytes or relocations drift: ${label}`);
    }
    labels.add(occurrence.label);
    cursor = occurrence.endOffsetNumber;
    entryCount += occurrence.entries;
    return {
      label: occurrence.label,
      offset: occurrence.offset,
      bytes: occurrence.bytes,
      entries: occurrence.entries,
      alignment: occurrence.alignment,
      alignmentDirectives: occurrence.alignmentDirectives,
      ...(occurrence.paddingBefore ? { paddingBefore: { ...occurrence.paddingBefore } } : {}),
      objectSha256: sha256Buffer(occurrenceBytes),
      acceptedObjectSha256: occurrence.expectedObjectSha256,
      expectedLinkedSha256: occurrence.expectedLinkedSha256,
      ...(linkedOccurrenceBytes === null ? {} : {
        linkedSha256: sha256Buffer(linkedOccurrenceBytes),
        rawLinkedBytesExact: true,
      }),
      loadRelevantRelocationsNormalized: occurrenceRelocations,
    };
  });
  if ((!isMixed && cursor + auxiliary.trailingPaddingBytes !== auxiliary.bytes)
      || entryCount !== auxiliary.entries || relocations.length !== entryCount) {
    fail('auxiliary compiler occurrences do not exactly cover the logical section: ' + label);
  }
  return evidence;
}

function compareLinkedAuxiliaryBytes(target, auxiliary, linkedElf, canonicalBaserom) {
  if (!auxiliary || (auxiliary.kind !== 'switch-table' && !isMixedAuxiliary(auxiliary) && !isRodataLiteralsAuxiliary(auxiliary))
      || !Number.isInteger(auxiliary.ownerSectionBytes)
      || !Number.isInteger(auxiliary.ownerRomStartNumber)
      || !Number.isInteger(auxiliary.ownerVramStartNumber)
      || !Buffer.isBuffer(canonicalBaserom)) {
    fail('raw linked-auxiliary comparison metadata is malformed: ' + target.symbol);
  }
  const sections = linkedElf.sections.filter((section) => section && section.name === auxiliary.outputSection);
  if (sections.length !== 1) fail('raw linked-auxiliary section count drift: ' + target.symbol);
  const section = sections[0];
  const expectedLinkedAlignment = auxiliary.ownerGroupAlignment || auxiliary.alignment;
  if (section.type !== 1
      || section.flags !== 2
      || section.address !== auxiliary.ownerVramStartNumber
      || section.size !== auxiliary.ownerSectionBytes
      || section.alignment !== expectedLinkedAlignment
      || !Number.isInteger(section.offset) || section.offset < 0) {
    fail('raw linked-auxiliary section shape drift: ' + target.symbol);
  }
  // Overlays may share VRAM; retain conflicting ROM/file identities as failures.
  const loads = linkedElf.programHeaders.filter((header) => header && header.type === 1 && (
    header.paddr === auxiliary.ownerRomStartNumber
    || header.offset === section.offset
  ));
  if (loads.length !== 1) fail('raw linked-auxiliary load-header count drift: ' + target.symbol);
  const load = loads[0];
  if (load.offset !== section.offset
      || load.vaddr !== auxiliary.ownerVramStartNumber
      || load.paddr !== auxiliary.ownerRomStartNumber
      || load.fileSize !== auxiliary.ownerSectionBytes
      || load.memorySize !== auxiliary.ownerSectionBytes
      || load.flags !== 4) {
    fail('raw linked-auxiliary load placement drift: ' + target.symbol);
  }
  const ownerSymbols = linkedElf.symbols.filter((symbol) => (
    symbol.name === auxiliary.ownerSymbol && symbol.sectionIndex !== 0
  ));
  const ownerSymbolSection = auxiliary.ownerSymbolSection
    ? linkedElf.sections.find((candidate) => candidate.name === auxiliary.ownerSymbolSection)
    : section;
  if (ownerSymbols.length !== 1
      || ownerSymbols[0].value !== auxiliary.ownerSymbolVram
      || ownerSymbols[0].binding !== 1
      || (auxiliary.ownerMultiSlice && (!ownerSymbolSection || ownerSymbols[0].sectionIndex !== ownerSymbolSection.index))) {
    fail('raw linked-auxiliary owner symbol drift: ' + target.symbol);
  }
  const ownerBytes = Buffer.from(elfSectionBytes(linkedElf, section));
  const offsetInOwner = auxiliary.vramStartNumber - auxiliary.ownerVramStartNumber;
  if (offsetInOwner < 0 || offsetInOwner + auxiliary.bytes > ownerBytes.length) {
    fail('raw linked-auxiliary owner range drift: ' + target.symbol);
  }
  const linkedBytes = Buffer.from(ownerBytes.subarray(offsetInOwner, offsetInOwner + auxiliary.bytes));
  const expectedBytes = Buffer.from(canonicalBaserom.subarray(auxiliary.romStartNumber, auxiliary.romEndNumber));
  const linkedPadding = verifyAuxiliaryPaddingBytes(
    linkedBytes,
    auxiliary,
    target.symbol + ' ' + auxiliary.outputSection + ' linked bytes',
  );
  verifyAuxiliaryPaddingBytes(
    expectedBytes,
    auxiliary,
    target.symbol + ' ' + auxiliary.outputSection + ' retail bytes',
  );
  const linkedSha256 = sha256Buffer(linkedBytes);
  const expectedSha256 = sha256Buffer(expectedBytes);
  return {
    rawBytesExact: linkedBytes.equals(expectedBytes),
    linkedSha256,
    expectedSha256,
    linkedBytes,
    expectedBytes,
    ownerSectionBytes: ownerBytes.length,
    ownerSectionSha256: sha256Buffer(ownerBytes),
    ownerSymbol: auxiliary.ownerSymbol,
    ownerSymbolValue: ownerSymbols[0].value,
    ...linkedPadding,
  };
}

function auxiliaryRetainedRelative(chunkIndex, outputSection, kind, extension) {
  if (!['prefix', 'tail'].includes(kind)) fail('auxiliary retained-fragment kind is malformed');
  const chunkName = String(chunkIndex).padStart(3, '0');
  const suffix = outputSection.replace(/^\.ob64\./, '').replace(/\./g, '_');
  return 'objects/assembly/auxiliary/chunk_' + chunkName + '_' + suffix + '_' + kind + '.' + extension;
}

function auxiliaryTailRelative(chunkIndex, outputSection, extension) {
  return auxiliaryRetainedRelative(chunkIndex, outputSection, 'tail', extension);
}

function auxiliaryRetainedContract(auxiliary, kind) {
  if (!auxiliary || !['prefix', 'tail'].includes(kind)) {
    fail('auxiliary retained-fragment contract is malformed');
  }
  const capitalized = kind[0].toUpperCase() + kind.slice(1);
  const bytes = auxiliary[`owner${capitalized}Bytes`] || 0;
  const boundaryRom = kind === 'prefix' ? auxiliary.romStartNumber : auxiliary.romEndNumber;
  const boundaryVram = kind === 'prefix' ? auxiliary.vramStartNumber : auxiliary.vramEndNumber;
  return {
    kind,
    inputSection: bytes > 0 ? auxiliary[`owner${capitalized}Section`] : null,
    alignment: bytes > 0 ? auxiliary[`owner${capitalized}Alignment`] : 1,
    bytes,
    sha256: bytes > 0 ? auxiliary[`owner${capitalized}Sha256`] : sha256Buffer(Buffer.alloc(0)),
    romStart: bytes > 0 ? auxiliary[`owner${capitalized}RomStartNumber`] : boundaryRom,
    romEndExclusive: bytes > 0 ? auxiliary[`owner${capitalized}RomEndNumber`] : boundaryRom,
    vramStart: bytes > 0 ? auxiliary[`owner${capitalized}VramStartNumber`] : boundaryVram,
    vramEndExclusive: bytes > 0 ? auxiliary[`owner${capitalized}VramEndNumber`] : boundaryVram,
  };
}

function validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, kind) {
  const retained = auxiliaryRetainedContract(auxiliary, kind);
  if (!Buffer.isBuffer(expectedBytes)
      || retained.bytes <= 0
      || expectedBytes.length !== retained.bytes
      || sha256Buffer(expectedBytes) !== retained.sha256
      || retained.inputSection !== auxiliary.outputSection + '.' + kind
      || ['.data', '.bss', '.text', '.rodata'].includes(retained.inputSection)) {
    fail(`auxiliary preserved-${kind} contract drift: ` + auxiliary.outputSection);
  }
  if (elf.sections.some((section) => ['.data', '.bss'].includes(section.name))) {
    fail(`auxiliary preserved-${kind} object contains a forbidden conventional data section: ` + auxiliary.outputSection);
  }
  const sections = elf.sections.filter((section) => section.name === retained.inputSection);
  const unexpectedAllocated = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && section.name !== retained.inputSection
  ));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== 2
      || sections[0].alignment !== retained.alignment
      || sections[0].size !== retained.bytes
      || unexpectedAllocated.length !== 0) {
    fail(`auxiliary preserved-${kind} object shape drift: ` + auxiliary.outputSection);
  }
  const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
  if (!bytes.equals(expectedBytes) || sha256Buffer(bytes) !== retained.sha256) {
    fail(`auxiliary preserved-${kind} object bytes drift: ` + auxiliary.outputSection);
  }
  return {
    inputSection: retained.inputSection,
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: sections[0].alignment,
    bytes: bytes.length,
    sha256: sha256Buffer(bytes),
  };
}

function validateAuxiliaryPrefixObject(elf, auxiliary, expectedBytes) {
  return validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, 'prefix');
}

function validateAuxiliaryTailObject(elf, auxiliary, expectedBytes) {
  return validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, 'tail');
}

module.exports = {
  verifyAuxiliaryPaddingBytes,
  projectAuxiliarySourceObjectPrefix,
  expectedAuxiliarySourceObjectPrefixEvidence,
  auxiliaryRelocationSection,
  retainedAuxiliaryContract,
  verifyRetainedAuxiliaryCompilerAssembly,
  verifyRetainedAuxiliaryObject,
  verifyAuxiliarySourceObjectSection,
  verifyAuxiliaryLinkedObjectSection,
  selectAuxiliarySourceObjectPrefixes,
  verifyAuxiliaryCompilerOccurrences,
  compareLinkedAuxiliaryBytes,
  auxiliaryRetainedRelative,
  auxiliaryTailRelative,
  auxiliaryRetainedContract,
  validateAuxiliaryRetainedObject,
  validateAuxiliaryPrefixObject,
  validateAuxiliaryTailObject,
};
