'use strict';
const auxiliaryProjection = require('./auxiliary_projection');
const literals = require('./retained_literal_references');
const { decodeLinkageTarget, decodeLinkageUnit } = require('./linkage_format');
const bootData = require('./boot_initialized_data');
const inputSet = require('./matching/input_set');
const compilerProfiles = require('./compiler_profiles');

const fs = require('fs');
const path = require('path');
const { normalizeInterior, resolveInterior } = require('./auxiliary_interior');
const { normalizeNativeTextTail, resolveTextContract, validateResearchNativeTextMetadata } = require('./text_contract');
const {
  ROOT,
  fail,
  loadAcceptedModel,
  validateNonDescriptorLoadSlabs,
  readJson,
  sha256Buffer,
  sha256File,
} = require('./phase7_conventional');
const CONFIG_PATH = path.join(ROOT, 'config', 'matching-c-targets.json');
const LINKAGE_CONFIG_PATH = path.join(ROOT, 'config', 'matching-c-linkage.json');
const MULTI_OWNER_CONFIG_PATH = path.join(ROOT, 'config', 'matching-c-multi-owner.json');
const LEGACY_CONFIG_PATH = path.join(ROOT, 'config', 'phase8', 'matching-c.json');
const TOOLCHAIN_CONFIG_PATH = path.join(ROOT, 'config', 'toolchain.json');
const TOOLCHAIN_BUILD_PATH = path.join(ROOT, 'config', 'gnu-binutils-2.6-build.json');
const SAFE_LINK_SYMBOL = /^[A-Za-z_.$][A-Za-z0-9_.$]*$/;
const LOAD_RELOCATION_TYPES = new Set(['R_MIPS_26', 'R_MIPS_HI16', 'R_MIPS_LO16']);
const AUXILIARY_OUTPUT_SECTION = /^\.ob64\.r[0-9]+(?:\.s[0-9]+)?$/;
const AUXILIARY_PREFIX_SECTION = /^\.ob64\.r[0-9]+(?:\.s[0-9]+)?\.prefix$/;
const AUXILIARY_TAIL_SECTION = /^\.ob64\.r[0-9]+(?:\.s[0-9]+)?\.tail$/;
const SHA256 = /^[0-9A-F]{64}$/;
const LOCAL_COMPILER_LABEL = /^\.L[0-9]+$/;
const COMPILER_TEXT_ENTRY_EVIDENCE = new Set(['owner', 'internal-call-only', 'fixed-address-call', 'reviewed-local-body']);
const COMPILER_TEXT_ENTRY_BINDINGS = new Set(['GLOBAL', 'LOCAL']);

function parseNumber(value, label) {
  if (Number.isInteger(value)) return value;
  if (typeof value === 'string' && /^0x[0-9a-f]+$/i.test(value)) return Number.parseInt(value.slice(2), 16);
  fail(`${label} is not an integer or hexadecimal string`);
}

function sameJson(left, right) {
  return JSON.stringify(left) === JSON.stringify(right);
}

function exactKeys(value, expected) {
  return value && typeof value === 'object' && !Array.isArray(value)
    && sameJson(Object.keys(value).sort(), [...expected].sort());
}

function normalizeRelocationRecords(records, targetSymbol, label, literalContract = null) {
  if (!Array.isArray(records)) fail(`${label} is not an array`);
  const offsets = new Set();
  let previousOffset = -1;
  return records.map((record, index) => {
    const hasAddend = Boolean(record && Object.prototype.hasOwnProperty.call(record, 'addend'));
    const allowedKeys = hasAddend
      ? ['offset', 'type', 'symbol', 'addend', 'section']
      : ['offset', 'type', 'symbol', 'section'];
    if (!exactKeys(record, allowedKeys)
        || typeof record.offset !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.offset)
        || Number.parseInt(record.offset.slice(2), 16) % 4 !== 0
        || !LOAD_RELOCATION_TYPES.has(record.type)
        || typeof record.symbol !== 'string' || (!SAFE_LINK_SYMBOL.test(record.symbol) && !(literalContract && record.symbol === '' && ['R_MIPS_HI16','R_MIPS_LO16'].includes(record.type)))
        || record.section !== '.rel.text'
        || (hasAddend && (record.type !== 'R_MIPS_26' || record.symbol !== '.text'
          || typeof record.addend !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.addend)
          || Number.parseInt(record.addend.slice(2), 16) % 4 !== 0))) {
      fail(`${label} record ${index} is malformed`);
    }
    if (offsets.has(record.offset)) fail(`${label} contains duplicate relocation offset ${record.offset}`);
    const numericOffset = Number.parseInt(record.offset.slice(2), 16);
    if (numericOffset < previousOffset) fail(`${label} relocation offsets are not ordered`);
    offsets.add(record.offset);
    previousOffset = numericOffset;
    return {
      offset: record.offset,
      type: record.type,
      symbol: record.symbol.toLowerCase() === targetSymbol.toLowerCase() ? '.text' : record.symbol,
      ...(hasAddend ? { addend: record.addend } : {}),
      section: record.section,
    };
  });
}

function normalizeAuxiliaryRelocationRecords(records, label) {
  if (!Array.isArray(records)) fail(`${label} is not an array`);
  const offsets = new Set();
  let previousOffset = -1;
  return records.map((record, index) => {
    if (!exactKeys(record, ['offset', 'type', 'symbol', 'addend', 'section'])
        || typeof record.offset !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.offset)
        || Number.parseInt(record.offset.slice(2), 16) % 4 !== 0
        || record.type !== 'R_MIPS_32'
        || record.symbol !== '.text'
        || typeof record.addend !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.addend)
        || Number.parseInt(record.addend.slice(2), 16) % 4 !== 0
        || record.section !== '.rel.rodata') {
      fail(`${label} record ${index} is malformed`);
    }
    if (offsets.has(record.offset)) fail(`${label} contains duplicate relocation offset ${record.offset}`);
    const numericOffset = Number.parseInt(record.offset.slice(2), 16);
    if (numericOffset < previousOffset) fail(`${label} relocation offsets are not ordered`);
    offsets.add(record.offset);
    previousOffset = numericOffset;
    return { ...record };
  });
}

function normalizeCompilerTextFunctions(records, targetSymbol, label) {
  if (records === undefined) return [];
  if (!Array.isArray(records) || records.length < 2) fail(`${label} is not a multi-function array`);
  const symbols = new Set();
  let previousOffset = -1;
  return records.map((record, index) => {
    const recordLabel = `${label} record ${index}`;
    if (!exactKeys(record, ['symbol', 'offset', 'bytes', 'binding', 'entryEvidence'])
        || typeof record.symbol !== 'string' || !SAFE_LINK_SYMBOL.test(record.symbol)
        || typeof record.offset !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.offset)
        || !Number.isInteger(record.bytes) || record.bytes <= 0 || record.bytes % 4 !== 0
        || !COMPILER_TEXT_ENTRY_BINDINGS.has(record.binding)
        || !COMPILER_TEXT_ENTRY_EVIDENCE.has(record.entryEvidence)) {
      fail(`${recordLabel} is malformed`);
    }
    const offsetNumber = Number.parseInt(record.offset.slice(2), 16);
    if (offsetNumber % 4 !== 0 || offsetNumber <= previousOffset || symbols.has(record.symbol)) {
      fail(`${label} is not uniquely ordered`);
    }
    if (index === 0) {
      if (record.symbol !== targetSymbol || offsetNumber !== 0
          || record.binding !== 'GLOBAL' || record.entryEvidence !== 'owner') {
        fail(`${label} primary owner entry is malformed`);
      }
    } else if (record.entryEvidence === 'owner'
        || (record.binding !== 'LOCAL' && !(record.binding === 'GLOBAL' && record.entryEvidence === 'fixed-address-call'))) {
      fail(`${recordLabel} invents an exported or duplicate owner entry`);
    }
    symbols.add(record.symbol);
    previousOffset = offsetNumber;
    return { ...record, offsetNumber };
  });
}

// A gap is permitted only when the compiler's alignment directives require it.
// It is not a switch-table entry and must never acquire a relocation.
function compilerOccurrencePaddingBytes(occurrence, cursor, label) {
  if (!occurrence || !Number.isInteger(cursor) || cursor < 0
      || !Array.isArray(occurrence.alignmentDirectives) || occurrence.alignmentDirectives.length === 0
      || occurrence.alignmentDirectives.some((power) => !Number.isInteger(power) || power < 0 || power > 4)
      || 2 ** Math.max(...occurrence.alignmentDirectives) !== occurrence.alignment) {
    fail(`${label} compiler alignment metadata is malformed`);
  }
  let aligned = cursor;
  for (const power of occurrence.alignmentDirectives) {
    const alignment = 2 ** power;
    aligned += (alignment - (aligned % alignment)) % alignment;
  }
  const bytes = aligned - cursor;
  const padding = occurrence.paddingBefore;
  if (bytes === 0) {
    if (Object.prototype.hasOwnProperty.call(occurrence, 'paddingBefore')) {
      fail(`${label} has unneeded internal alignment padding`);
    }
  } else if (!exactKeys(padding, ['offset', 'bytes', 'expectedSha256'])
      || padding.offset !== `0x${cursor.toString(16).toUpperCase().padStart(8, '0')}`
      || padding.bytes !== bytes || bytes % 4 !== 0
      || padding.expectedSha256 !== sha256Buffer(Buffer.alloc(bytes))) {
    fail(`${label} internal alignment padding is malformed`);
  }
  if (occurrence.offset !== `0x${aligned.toString(16).toUpperCase().padStart(8, '0')}`) {
    fail(`${label} compiler occurrences have a gap, overlap, or alignment drift`);
  }
  return bytes;
}

function isMixedAuxiliary(auxiliary) {
  return Boolean(auxiliary && auxiliary.kind === 'switch-table-with-literals');
}

function isRodataLiteralsAuxiliary(auxiliary) {
  return Boolean(auxiliary && auxiliary.kind === 'rodata-literals');
}

function auxiliaryInputSection(auxiliary) {
  if (auxiliary && typeof auxiliary.tuInputSection === 'string') return auxiliary.tuInputSection;
  return (isMixedAuxiliary(auxiliary) && !Array.isArray(auxiliary.contiguousSplitOccurrences))
    || isRodataLiteralsAuxiliary(auxiliary)
    ? auxiliary.compilerSection
    : auxiliary.outputSection;
}

function normalizeAuxiliarySectionContracts(contracts, targetSymbol, label, projection = null, composedGroup = null) {
  if (composedGroup !== null) {
    auxiliaryProjection.groupContract(composedGroup);
    const declared = composedGroup.auxiliary.sections.map(({ memberSymbol, ...section }) => section);
    if (targetSymbol !== composedGroup.id || !sameJson(projection, composedGroup.auxiliary.projection)
        || !sameJson(contracts, declared)) fail('composed auxiliary normalization context drift');
  }
  if (contracts === undefined) return [];
  if (!Array.isArray(contracts) || contracts.length === 0) fail(`${label} is not a nonempty array`);
  const compilerSections = new Set();
  const outputSections = new Set();
  return contracts.map((contract, index) => {
    const contractLabel = `${label} record ${index}`;
    const baseKeys = [
      'kind',
      'compilerSection',
      'outputSection',
      'sectionType',
      'sectionFlags',
      'alignment',
      'romStart',
      'romEndExclusive',
      'vramStart',
      'vramEndExclusive',
      'bytes',
      'entries',
      'expectedObjectSha256',
      'expectedLinkedSha256',
      'preservedTail',
      'expectedRelocations',
    ];
    const hasPreservedPrefix = Object.prototype.hasOwnProperty.call(contract, 'preservedPrefix');
    const hasInterior = Object.prototype.hasOwnProperty.call(contract, 'preservedInteriorBefore');
    const bundleRow = auxiliaryProjection.bundle(composedGroup) ? projection.segments.find(row => row.kind === 'payload' && row.outputSection === contract.outputSection) : null;
    const hasCompilerOccurrences = Object.prototype.hasOwnProperty.call(contract, 'compilerOccurrences');
    const hasSourceObjectPrefix = Object.prototype.hasOwnProperty.call(contract, 'sourceObjectPrefix');
    const hasTrailingPaddingBytes = Object.prototype.hasOwnProperty.call(contract, 'trailingPaddingBytes');
    const hasTrailingPaddingHash = Object.prototype.hasOwnProperty.call(contract, 'expectedTrailingPaddingSha256');
    const contractKeys = [
      ...baseKeys,
      ...(hasPreservedPrefix ? ['preservedPrefix'] : []),
      ...(hasInterior ? ['preservedInteriorBefore'] : []),
      ...(hasCompilerOccurrences ? ['compilerOccurrences'] : []),
      ...(hasSourceObjectPrefix ? ['sourceObjectPrefix'] : []),
      ...(hasTrailingPaddingBytes && hasTrailingPaddingHash
        ? ['trailingPaddingBytes', 'expectedTrailingPaddingSha256']
        : []),
    ];
    const isMixed = contract.kind === 'switch-table-with-literals';
    const isRodataLiterals = contract.kind === 'rodata-literals';
    const isContiguousSplit = auxiliaryProjection.contiguousSplitMode(projection);
    const contiguousSplitSegment = isContiguousSplit
      ? (projection.segments || []).find((seg) => seg && seg.outputSection === contract.outputSection) || null
      : null;
    const contiguousSplitOccurrences = isContiguousSplit && contiguousSplitSegment
      ? auxiliaryProjection.contiguousSplitOccurrencesForSegment(projection, contiguousSplitSegment)
      : null;
    if (hasTrailingPaddingBytes !== hasTrailingPaddingHash
        || !exactKeys(contract, contractKeys)
        || (contract.kind !== 'switch-table' && !isMixed && !isRodataLiterals)
        || (isMixed && ((!isContiguousSplit && !hasCompilerOccurrences) || hasTrailingPaddingBytes))
        || (isRodataLiterals && (hasCompilerOccurrences || hasSourceObjectPrefix || hasTrailingPaddingBytes
          || hasPreservedPrefix || isContiguousSplit || bundleRow !== null
          || contract.alignment !== 16 || contract.bytes < 16 || contract.bytes % 16 !== 0
          || contract.entries !== 0 || contract.expectedObjectSha256 !== contract.expectedLinkedSha256))
        || contract.compilerSection !== '.rodata'
        || typeof contract.outputSection !== 'string' || !AUXILIARY_OUTPUT_SECTION.test(contract.outputSection)
        || contract.sectionType !== 'SHT_PROGBITS'
        || !sameJson(contract.sectionFlags, ['SHF_ALLOC'])
        || !Number.isInteger(contract.alignment) || contract.alignment < 4
        || contract.alignment > 16 || (contract.alignment & (contract.alignment - 1)) !== 0
        || typeof contract.romStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.romStart)
        || typeof contract.romEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.romEndExclusive)
        || typeof contract.vramStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.vramStart)
        || typeof contract.vramEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.vramEndExclusive)
        || !Number.isInteger(contract.bytes) || contract.bytes <= 0 || contract.bytes % 4 !== 0
        || !Number.isInteger(contract.entries) || (isRodataLiterals ? contract.entries !== 0 : (isContiguousSplit && isMixed ? contract.entries < 0 : contract.entries <= 0))
        || (isMixed && contract.entries * 4 >= contract.bytes)
        || typeof contract.expectedObjectSha256 !== 'string' || !SHA256.test(contract.expectedObjectSha256)
        || typeof contract.expectedLinkedSha256 !== 'string' || !SHA256.test(contract.expectedLinkedSha256)) {
      fail(`${contractLabel} is malformed`);
    }
    const entryBytes = contract.entries * 4;
    const trailingPaddingBytes = hasTrailingPaddingBytes ? contract.trailingPaddingBytes : 0;
    const expectedTrailingPaddingSha256 = hasTrailingPaddingHash
      ? contract.expectedTrailingPaddingSha256
      : sha256Buffer(Buffer.alloc(0));
    const alignmentPaddingBytes = (contract.alignment - (entryBytes % contract.alignment)) % contract.alignment;
    if (!Number.isInteger(trailingPaddingBytes)
        || (hasTrailingPaddingBytes && trailingPaddingBytes <= 0)
        || trailingPaddingBytes % 4 !== 0
        || (hasTrailingPaddingBytes && !hasCompilerOccurrences && trailingPaddingBytes !== alignmentPaddingBytes)
        || (!isRodataLiterals && !hasCompilerOccurrences && !bundleRow && !isContiguousSplit && contract.bytes !== entryBytes + trailingPaddingBytes)
        || typeof expectedTrailingPaddingSha256 !== 'string'
        || !SHA256.test(expectedTrailingPaddingSha256)) {
      fail(`${contractLabel} trailing alignment padding is malformed`);
    }
    if (sha256Buffer(Buffer.alloc(trailingPaddingBytes)) !== expectedTrailingPaddingSha256) {
      fail(`${contractLabel} trailing alignment padding is malformed`);
    }
    const prefix = hasPreservedPrefix ? contract.preservedPrefix : null;
    const interior = hasInterior ? normalizeInterior(contract.preservedInteriorBefore, contract) : null;
    if (interior && prefix !== null) fail(`${contractLabel} has contradictory prefix and interior owners`);
    if (hasPreservedPrefix && (!exactKeys(prefix, [
      'inputSection',
      'sectionType',
      'sectionFlags',
      'alignment',
      'romStart',
      'romEndExclusive',
      'vramStart',
      'vramEndExclusive',
      'bytes',
      'expectedSha256',
      'ownerOriginalAssembly',
      'ownerOriginalAssemblySha256',
    ])
        || prefix.inputSection !== `${contract.outputSection}.prefix`
        || !AUXILIARY_PREFIX_SECTION.test(prefix.inputSection)
        || ['.data', '.bss', '.text', '.rodata'].includes(prefix.inputSection)
        || prefix.sectionType !== 'SHT_PROGBITS'
        || !sameJson(prefix.sectionFlags, ['SHF_ALLOC'])
        || !Number.isInteger(prefix.alignment) || prefix.alignment < 1
        || prefix.alignment > 16 || (prefix.alignment & (prefix.alignment - 1)) !== 0
        || typeof prefix.romStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(prefix.romStart)
        || typeof prefix.romEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(prefix.romEndExclusive)
        || typeof prefix.vramStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(prefix.vramStart)
        || typeof prefix.vramEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(prefix.vramEndExclusive)
        || !Number.isInteger(prefix.bytes) || prefix.bytes <= 0
        || typeof prefix.expectedSha256 !== 'string' || !SHA256.test(prefix.expectedSha256)
        || typeof prefix.ownerOriginalAssembly !== 'string' || path.isAbsolute(prefix.ownerOriginalAssembly)
        || prefix.ownerOriginalAssembly.split('/').includes('..')
        || typeof prefix.ownerOriginalAssemblySha256 !== 'string'
        || !SHA256.test(prefix.ownerOriginalAssemblySha256))) {
      fail(`${contractLabel} preserved prefix is malformed`);
    }
    const tail = contract.preservedTail;
    if (tail !== null && (!exactKeys(tail, [
      'inputSection',
      'sectionType',
      'sectionFlags',
      'alignment',
      'romStart',
      'romEndExclusive',
      'vramStart',
      'vramEndExclusive',
      'bytes',
      'expectedSha256',
      'ownerOriginalAssembly',
      'ownerOriginalAssemblySha256',
    ])
        || tail.inputSection !== `${contract.outputSection}.tail`
        || !AUXILIARY_TAIL_SECTION.test(tail.inputSection)
        || ['.data', '.bss', '.text', '.rodata'].includes(tail.inputSection)
        || tail.sectionType !== 'SHT_PROGBITS'
        || !sameJson(tail.sectionFlags, ['SHF_ALLOC'])
        || !Number.isInteger(tail.alignment) || tail.alignment < 1
        || tail.alignment > 16 || (tail.alignment & (tail.alignment - 1)) !== 0
        || typeof tail.romStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(tail.romStart)
        || typeof tail.romEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(tail.romEndExclusive)
        || typeof tail.vramStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(tail.vramStart)
        || typeof tail.vramEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(tail.vramEndExclusive)
        || !Number.isInteger(tail.bytes) || tail.bytes <= 0
        || typeof tail.expectedSha256 !== 'string' || !SHA256.test(tail.expectedSha256)
        || typeof tail.ownerOriginalAssembly !== 'string' || path.isAbsolute(tail.ownerOriginalAssembly)
        || tail.ownerOriginalAssembly.split('/').includes('..')
        || typeof tail.ownerOriginalAssemblySha256 !== 'string'
        || !SHA256.test(tail.ownerOriginalAssemblySha256))) {
      fail(`${contractLabel} preserved tail is malformed`);
    }
    let sourceObjectPrefix;
    if (hasSourceObjectPrefix) {
      if (!hasCompilerOccurrences) {
        fail(`${contractLabel} source-object prefix compiler grammar is missing`);
      }
      const selection = contract.sourceObjectPrefix;
      const hasDiscardedAlignment = selection && Object.prototype.hasOwnProperty.call(selection, 'discardedTerminalAlignment');
      const allowMixedSourceShape = Boolean(selection) && isMixed && hasDiscardedAlignment && selection.discardedTerminalAlignment === true;
      const validSourceFlags = Boolean(selection) && (sameJson(selection.sectionFlags, contract.sectionFlags)
        || (allowMixedSourceShape && sameJson(selection.sectionFlags, ['SHF_WRITE'])));
      const validSourceAlignment = Boolean(selection) && (selection.alignment === contract.alignment
        || (allowMixedSourceShape && Number.isInteger(selection.alignment)
          && selection.alignment >= contract.alignment && selection.alignment <= 16
          && (selection.alignment & (selection.alignment - 1)) === 0));
      const allowMixedZeroPadding = allowMixedSourceShape
        && (selection.alignment > contract.alignment || sameJson(selection.sectionFlags, ['SHF_WRITE']));
      if (!exactKeys(selection, [
        'sectionType',
        'sectionFlags',
        'alignment',
        'bytes',
        'expectedSha256',
        'prefixOffset',
        'prefixBytes',
        'expectedPrefixSha256',
        'trailingPaddingOffset',
        'trailingPaddingBytes',
        'expectedTrailingPaddingSha256',
        ...(hasDiscardedAlignment ? ['discardedTerminalAlignment'] : []),
      ])
          || (hasDiscardedAlignment && selection.discardedTerminalAlignment !== true)
          || selection.sectionType !== contract.sectionType
          || !validSourceFlags
          || !validSourceAlignment
          || !Number.isInteger(selection.bytes)
          || (allowMixedZeroPadding ? selection.bytes < contract.bytes : selection.bytes <= contract.bytes)
          || typeof selection.expectedSha256 !== 'string' || !SHA256.test(selection.expectedSha256)
          || typeof selection.prefixOffset !== 'string' || !/^0x[0-9A-F]{8}$/.test(selection.prefixOffset)
          || !Number.isInteger(selection.prefixBytes) || selection.prefixBytes <= 0
          || typeof selection.expectedPrefixSha256 !== 'string' || !SHA256.test(selection.expectedPrefixSha256)
          || typeof selection.trailingPaddingOffset !== 'string'
          || !/^0x[0-9A-F]{8}$/.test(selection.trailingPaddingOffset)
          || !Number.isInteger(selection.trailingPaddingBytes)
          || (allowMixedZeroPadding ? selection.trailingPaddingBytes < 0 : selection.trailingPaddingBytes <= 0)
          || typeof selection.expectedTrailingPaddingSha256 !== 'string'
          || !SHA256.test(selection.expectedTrailingPaddingSha256)) {
        fail(`${contractLabel} source-object prefix is malformed`);
      }
      const prefixOffsetNumber = parseNumber(selection.prefixOffset, `${contractLabel} source-object prefix offset`);
      const trailingPaddingOffsetNumber = parseNumber(
        selection.trailingPaddingOffset,
        `${contractLabel} source-object trailing-padding offset`,
      );
      const requiredSourcePadding = (selection.alignment - (contract.bytes % selection.alignment)) % selection.alignment;
      // Legacy selection authenticates the same terminal zeros as retained ASM.
      // Explicit discard instead authenticates native alignment only; independent
      // retail prefix/interior/tail contracts still conserve the complete row.
      if (prefixOffsetNumber !== 0
          || selection.prefixBytes !== contract.bytes
          || selection.expectedPrefixSha256 !== contract.expectedObjectSha256
          || trailingPaddingOffsetNumber !== selection.prefixBytes
          || selection.trailingPaddingBytes !== requiredSourcePadding
          || selection.bytes !== selection.prefixBytes + selection.trailingPaddingBytes
          || selection.bytes % selection.alignment !== 0
          || trailingPaddingBytes !== 0
          || (!hasDiscardedAlignment && (tail === null
            || tail.bytes !== selection.trailingPaddingBytes
            || tail.expectedSha256 !== selection.expectedTrailingPaddingSha256))
          || sha256Buffer(Buffer.alloc(selection.trailingPaddingBytes))
            !== selection.expectedTrailingPaddingSha256) {
        fail(`${contractLabel} source-object prefix does not describe exact terminal alignment padding`);
      }
      sourceObjectPrefix = {
        ...selection,
        prefixOffsetNumber,
        trailingPaddingOffsetNumber,
      };
    }
    const romStart = parseNumber(contract.romStart, `${contractLabel} ROM start`);
    const romEndExclusive = parseNumber(contract.romEndExclusive, `${contractLabel} ROM end`);
    const vramStart = parseNumber(contract.vramStart, `${contractLabel} VMA start`);
    const vramEndExclusive = parseNumber(contract.vramEndExclusive, `${contractLabel} VMA end`);
    const prefixRomStart = prefix === null ? romStart : parseNumber(prefix.romStart, `${contractLabel} prefix ROM start`);
    const prefixRomEndExclusive = prefix === null ? romStart : parseNumber(prefix.romEndExclusive, `${contractLabel} prefix ROM end`);
    const prefixVramStart = prefix === null ? vramStart : parseNumber(prefix.vramStart, `${contractLabel} prefix VMA start`);
    const prefixVramEndExclusive = prefix === null ? vramStart : parseNumber(prefix.vramEndExclusive, `${contractLabel} prefix VMA end`);
    const tailRomStart = tail === null ? romEndExclusive : parseNumber(tail.romStart, `${contractLabel} tail ROM start`);
    const tailRomEndExclusive = tail === null ? romEndExclusive : parseNumber(tail.romEndExclusive, `${contractLabel} tail ROM end`);
    const tailVramStart = tail === null ? vramEndExclusive : parseNumber(tail.vramStart, `${contractLabel} tail VMA start`);
    const tailVramEndExclusive = tail === null ? vramEndExclusive : parseNumber(tail.vramEndExclusive, `${contractLabel} tail VMA end`);
    if (romEndExclusive - romStart !== contract.bytes
        || vramEndExclusive - vramStart !== contract.bytes
        || romStart % contract.alignment !== 0
        || vramStart % contract.alignment !== 0
        || (prefix !== null && (
          prefixRomEndExclusive - prefixRomStart !== prefix.bytes
          || prefixVramEndExclusive - prefixVramStart !== prefix.bytes
          || prefixRomStart % prefix.alignment !== 0
          || prefixVramStart % prefix.alignment !== 0
          || prefixRomEndExclusive !== romStart
          || prefixVramEndExclusive !== vramStart
        ))
        || (tail !== null && (
          tailRomEndExclusive - tailRomStart !== tail.bytes
          || tailVramEndExclusive - tailVramStart !== tail.bytes
          || tailRomStart % tail.alignment !== 0
          || tailVramStart % tail.alignment !== 0
          || romEndExclusive !== tailRomStart
          || vramEndExclusive !== tailVramStart
        ))) {
      fail(`${contractLabel} placement or alignment is malformed`);
    }
    const expectedRelocations = normalizeAuxiliaryRelocationRecords(
      contract.expectedRelocations,
      `${contractLabel} relocations`,
    );
    if (expectedRelocations.length !== contract.entries
        || (!hasCompilerOccurrences && !bundleRow && !isContiguousSplit && expectedRelocations.some((record, relocationIndex) => (
          Number.parseInt(record.offset.slice(2), 16) !== relocationIndex * 4
        )))) {
      fail(`${contractLabel} switch-table entry census is malformed`);
    }
    let compilerOccurrences;
    if (bundleRow) {
      if (hasCompilerOccurrences || prefix || interior || tail || trailingPaddingBytes || hasSourceObjectPrefix) fail('bundle legacy row combination');
      const hex=value => '0x'+value.toString(16).toUpperCase().padStart(8,'0');
      let end=0;
      compilerOccurrences = bundleRow.occurrences.map(o => {
        const offsetNumber=o.offset-bundleRow.offset, endOffsetNumber=offsetNumber+o.bytes;
        const rels=expectedRelocations.filter(r=>Number(r.offset)>=offsetNumber&&Number(r.offset)<endOffsetNumber);
        if(rels.length!==o.bytes/4 || rels.some((r,i)=>Number(r.offset)!==offsetNumber+i*4)) fail('bundle occurrence relocation census');
        const bytes=Buffer.alloc(o.bytes), linked=Buffer.alloc(o.bytes);
        rels.forEach((r,i)=>{ bytes.writeUInt32BE(Number(r.addend),i*4); linked.writeUInt32BE(((composedGroup.vramStart||0)+Number(r.addend))>>>0,i*4); });
        const value={label:o.label,offset:hex(offsetNumber),offsetNumber,endOffsetNumber,bytes:o.bytes,entries:o.bytes/4,
          alignment:contract.alignment,alignmentDirectives:o.alignmentDirectives,expectedObjectSha256:sha256Buffer(bytes),
          expectedLinkedSha256:sha256Buffer(linked),expectedRelocations:rels,
          ...(offsetNumber>end?{paddingBefore:{offset:hex(end),bytes:offsetNumber-end,expectedSha256:sha256Buffer(Buffer.alloc(offsetNumber-end))}}:{})};
        end=endOffsetNumber;return value;
      });
      if(compilerOccurrences.reduce((n,o)=>n+o.entries,0)!==contract.entries || end!==contract.bytes) fail('bundle occurrence coverage');
    }
    if (hasCompilerOccurrences) {
      const minimumCompilerOccurrences = isMixed || hasSourceObjectPrefix || composedGroup !== null ? 1 : 2;
      if (!Array.isArray(contract.compilerOccurrences)
          || contract.compilerOccurrences.length < minimumCompilerOccurrences
          || ((isMixed || hasSourceObjectPrefix) && trailingPaddingBytes !== 0)) {
        fail(`${contractLabel} compiler occurrences are malformed`);
      }
      const labels = new Set();
      let occurrenceCursor = 0;
      let occurrenceEntries = 0;
      compilerOccurrences = contract.compilerOccurrences.map((occurrence, occurrenceIndex) => {
        const occurrenceLabel = `${contractLabel} compiler occurrence ${occurrenceIndex}`;
        if (!exactKeys(occurrence, [
          'label',
          'offset',
          'bytes',
          'entries',
          'alignment',
          'alignmentDirectives',
          'expectedObjectSha256',
          'expectedLinkedSha256',
          ...(Object.prototype.hasOwnProperty.call(occurrence, 'paddingBefore') ? ['paddingBefore'] : []),
        ])
            || typeof occurrence.label !== 'string' || !LOCAL_COMPILER_LABEL.test(occurrence.label)
            || labels.has(occurrence.label)
            || typeof occurrence.offset !== 'string' || !/^0x[0-9A-F]{8}$/.test(occurrence.offset)
            || !Number.isInteger(occurrence.bytes) || occurrence.bytes <= 0 || occurrence.bytes % 4 !== 0
            || !Number.isInteger(occurrence.entries) || occurrence.entries <= 0
            || occurrence.bytes !== occurrence.entries * 4
            || !Number.isInteger(occurrence.alignment) || occurrence.alignment < 4
            || occurrence.alignment > 16 || (occurrence.alignment & (occurrence.alignment - 1)) !== 0
            || !Array.isArray(occurrence.alignmentDirectives) || occurrence.alignmentDirectives.length === 0
            || occurrence.alignmentDirectives.some((power) => !Number.isInteger(power) || power < 0 || power > 4)
            || 2 ** Math.max(...occurrence.alignmentDirectives) !== occurrence.alignment
            || typeof occurrence.expectedObjectSha256 !== 'string' || !SHA256.test(occurrence.expectedObjectSha256)
            || typeof occurrence.expectedLinkedSha256 !== 'string' || !SHA256.test(occurrence.expectedLinkedSha256)) {
          fail(`${occurrenceLabel} is malformed`);
        }
        const offsetNumber = parseNumber(occurrence.offset, `${occurrenceLabel} offset`);
        const endOffsetNumber = offsetNumber + occurrence.bytes;
        if (isMixed) {
          if (Object.prototype.hasOwnProperty.call(occurrence, 'paddingBefore')
              || offsetNumber < occurrenceCursor
              || offsetNumber % occurrence.alignment !== 0
              || endOffsetNumber > contract.bytes) {
            fail(`${contractLabel} compiler occurrences have a gap, overlap, or alignment drift`);
          }
        } else {
          const paddingBytes = compilerOccurrencePaddingBytes(occurrence, occurrenceCursor, occurrenceLabel);
          if (offsetNumber !== occurrenceCursor + paddingBytes
              || offsetNumber % occurrence.alignment !== 0
              || endOffsetNumber > contract.bytes) {
            fail(`${contractLabel} compiler occurrences have a gap, overlap, or alignment drift`);
          }
        }
        const occurrenceRelocations = expectedRelocations.filter((relocation) => {
          const offset = Number.parseInt(relocation.offset.slice(2), 16);
          return offset >= offsetNumber && offset < endOffsetNumber;
        });
        if (occurrenceRelocations.length !== occurrence.entries
            || occurrenceRelocations.some((relocation, relocationIndex) => (
              Number.parseInt(relocation.offset.slice(2), 16) !== offsetNumber + relocationIndex * 4
            ))) {
          fail(`${contractLabel} compiler occurrence relocation census is malformed`);
        }
        labels.add(occurrence.label);
        occurrenceCursor = endOffsetNumber;
        occurrenceEntries += occurrence.entries;
        return {
          ...occurrence,
          offsetNumber,
          endOffsetNumber,
          expectedRelocations: occurrenceRelocations,
        };
      });
      const maxOccurrenceAlignment = Math.max(...compilerOccurrences.map((occurrence) => occurrence.alignment));
      const requiredOccurrenceTrailingPadding = (contract.alignment - (occurrenceCursor % contract.alignment)) % contract.alignment;
      if (isMixed
          ? (occurrenceEntries !== contract.entries || expectedRelocations.length !== occurrenceEntries
            || maxOccurrenceAlignment > contract.alignment)
          : ((trailingPaddingBytes > 0 && trailingPaddingBytes !== requiredOccurrenceTrailingPadding)
            || occurrenceCursor + trailingPaddingBytes !== contract.bytes
            || occurrenceEntries !== contract.entries
            || maxOccurrenceAlignment !== contract.alignment)) {
        fail(`${contractLabel} compiler occurrences do not exactly cover the logical auxiliary section`);
      }
    }
    if (!projection && compilerSections.has(contract.compilerSection)) {
      fail(`${label} repeats compiler section ${contract.compilerSection}`);
    }
    if (outputSections.has(contract.outputSection)) {
      fail(`${label} repeats output section ${contract.outputSection}`);
    }
    compilerSections.add(contract.compilerSection);
    outputSections.add(contract.outputSection);
    return {
      ...contract,
      ...(contiguousSplitOccurrences ? { contiguousSplitOccurrences, contiguousSplitMixed: Boolean(projection.mixed) } : {}),
      ...(interior ? { preservedInteriorBefore: interior } : {}),
      entryBytes,
      trailingPaddingBytes,
      expectedTrailingPaddingSha256,
      romStartNumber: romStart,
      romEndNumber: romEndExclusive,
      vramStartNumber: vramStart,
      vramEndNumber: vramEndExclusive,
      ...(hasPreservedPrefix ? {
        preservedPrefix: {
          ...prefix,
          romStartNumber: prefixRomStart,
          romEndNumber: prefixRomEndExclusive,
          vramStartNumber: prefixVramStart,
          vramEndNumber: prefixVramEndExclusive,
        },
      } : {}),
      ...(compilerOccurrences ? { compilerOccurrences } : {}),
      ...(hasSourceObjectPrefix ? { sourceObjectPrefix } : {}),
      preservedTail: tail === null ? null : {
        ...tail,
        romStartNumber: tailRomStart,
        romEndNumber: tailRomEndExclusive,
        vramStartNumber: tailVramStart,
        vramEndNumber: tailVramEndExclusive,
      },
      expectedRelocations,
    };
  });
}

const TU_SECTION_RELOC_SYMBOLS = new Set(['.text', '.rodata', '.data', '.bss']);

function normalizeTuDataRelocationRecords(records, expectedSection, label) {
  if (!Array.isArray(records)) fail(`${label} is not an array`);
  const offsets = new Set();
  let previousOffset = -1;
  return records.map((record, index) => {
    const hasAddend = Boolean(record && Object.prototype.hasOwnProperty.call(record, 'addend'));
    const isSectionSym = Boolean(record && TU_SECTION_RELOC_SYMBOLS.has(record.symbol));
    const allowedKeys = hasAddend
      ? ['offset', 'type', 'symbol', 'addend', 'section']
      : ['offset', 'type', 'symbol', 'section'];
    if (!exactKeys(record, allowedKeys)
        || typeof record.offset !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.offset)
        || Number.parseInt(record.offset.slice(2), 16) % 4 !== 0
        || record.type !== 'R_MIPS_32'
        || typeof record.symbol !== 'string' || !SAFE_LINK_SYMBOL.test(record.symbol)
        || record.section !== expectedSection
        || hasAddend !== isSectionSym
        || (hasAddend && (typeof record.addend !== 'string' || !/^0x[0-9A-F]{8}$/.test(record.addend)))) {
      fail(`${label} record ${index} is malformed`);
    }
    if (offsets.has(record.offset)) fail(`${label} contains duplicate relocation offset ${record.offset}`);
    const numericOffset = Number.parseInt(record.offset.slice(2), 16);
    if (numericOffset < previousOffset) fail(`${label} relocation offsets are not ordered`);
    offsets.add(record.offset);
    previousOffset = numericOffset;
    return { ...record };
  });
}

function validateLinkageConfig(linkage, expectedProfile) {
  const hasUnits = Boolean(linkage && Object.prototype.hasOwnProperty.call(linkage, 'units'));
  if (!exactKeys(linkage, ['schemaVersion', 'profile', 'symbols', 'targets', ...(hasUnits ? ['units'] : [])])
      || (linkage.schemaVersion !== 4 && linkage.schemaVersion !== 5) || linkage.profile !== expectedProfile
      || !Array.isArray(linkage.symbols) || !Array.isArray(linkage.targets)) {
    fail('matching-C linkage configuration schema or profile drift');
  }
  const isCompact = linkage.schemaVersion === 5;
  const linkSymbols = {};
  for (const [index, entry] of linkage.symbols.entries()) {
    if (!exactKeys(entry, ['name', 'address'])
        || typeof entry.name !== 'string' || !SAFE_LINK_SYMBOL.test(entry.name)
        || typeof entry.address !== 'string' || !/^0x[0-9A-F]{8}$/.test(entry.address)) {
      fail(`matching-C linkage symbol ${index} is malformed`);
    }
    if (Object.prototype.hasOwnProperty.call(linkSymbols, entry.name)) {
      fail(`matching-C linkage symbol is duplicated: ${entry.name}`);
    }
    linkSymbols[entry.name] = entry.address;
  }
  const targets = new Map();
  const decodedTargets = [];
  for (const [index, entry] of linkage.targets.entries()) {
    const expectedKeys = [
      'symbol',
      'expectedRelocations',
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'compilerTextFunctions') ? ['compilerTextFunctions'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'compilerTextTrailingZeroBytes') ? ['compilerTextTrailingZeroBytes'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'auxiliarySections') ? ['auxiliarySections'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'nativeTextTail') ? ['nativeTextTail'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'retainedLiteralReferences') ? ['retainedLiteralReferences'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'auxiliaryProjection') ? ['auxiliaryProjection'] : []),
      ...(entry && Object.prototype.hasOwnProperty.call(entry, 'atomicText') ? ['atomicText'] : []),
    ];
    if (!exactKeys(entry, expectedKeys)
        || typeof entry.symbol !== 'string' || !SAFE_LINK_SYMBOL.test(entry.symbol)) {
      fail(`matching-C linkage target ${index} is malformed`);
    }
    if (isCompact) {
      if (typeof entry.expectedRelocations !== 'string') {
        fail(`matching-C linkage target ${entry.symbol} expectedRelocations must be a compact string under schemaVersion 5`);
      }
      if (Array.isArray(entry.auxiliarySections)
          && entry.auxiliarySections.some((aux) => !aux || typeof aux !== 'object' || typeof aux.expectedRelocations !== 'string')) {
        fail(`matching-C linkage target ${entry.symbol} auxiliary expectedRelocations must be a compact string under schemaVersion 5`);
      }
    } else {
      if (!Array.isArray(entry.expectedRelocations)) {
        fail(`matching-C linkage target ${entry.symbol} expectedRelocations must be an array under schemaVersion 4`);
      }
      if (Array.isArray(entry.auxiliarySections)
          && entry.auxiliarySections.some((aux) => !aux || typeof aux !== 'object' || !Array.isArray(aux.expectedRelocations))) {
        fail(`matching-C linkage target ${entry.symbol} auxiliary expectedRelocations must be an array under schemaVersion 4`);
      }
    }
    const decodedEntry = isCompact
      ? decodeLinkageTarget(entry, `matching-C linkage target ${entry.symbol}`)
      : entry;
    const key = entry.symbol.toLowerCase();
    if (targets.has(key)) fail(`matching-C linkage target is duplicated: ${entry.symbol}`);
    const literalContract = literals.normalize(decodedEntry.retainedLiteralReferences);
    const nativeTextTail = normalizeNativeTextTail(decodedEntry.nativeTextTail, decodedEntry.symbol);
    const atomicText = require('./atomic_owner_union').normalize(decodedEntry.atomicText);
    if (nativeTextTail && (decodedEntry.compilerTextFunctions !== undefined || decodedEntry.auxiliarySections !== undefined)) {
      fail('native text cannot combine auxiliary or multi-function contracts');
    }
    const projectedAuxiliaries = normalizeAuxiliarySectionContracts(decodedEntry.auxiliarySections, decodedEntry.symbol,
      `matching-C linkage target ${decodedEntry.symbol} auxiliary sections`, decodedEntry.auxiliaryProjection);
    const projection = auxiliaryProjection.normalize(decodedEntry.auxiliaryProjection, projectedAuxiliaries);
    if ((projection?.schemaVersion === 4 && !atomicText)
        || (atomicText && projection && projection.schemaVersion !== 4)
        || (atomicText && (nativeTextTail || decodedEntry.compilerTextFunctions !== undefined
          || (!projection && decodedEntry.auxiliarySections !== undefined)))) fail('atomic projection admission');
    if (projection && (nativeTextTail || (projection.schemaVersion !== 3 && decodedEntry.compilerTextFunctions !== undefined)
        || (projection.schemaVersion === 3 && !Array.isArray(decodedEntry.compilerTextFunctions)))) fail('auxiliary projection incompatible text contract');
    const compilerTextTrailingZeroBytes = Object.prototype.hasOwnProperty.call(decodedEntry, 'compilerTextTrailingZeroBytes')
      ? decodedEntry.compilerTextTrailingZeroBytes
      : null;
    if (compilerTextTrailingZeroBytes !== null && ![4, 8, 12].includes(compilerTextTrailingZeroBytes)) {
      fail(`matching-C linkage target ${decodedEntry.symbol} compilerTextTrailingZeroBytes is invalid`);
    }
    if (compilerTextTrailingZeroBytes !== null && (nativeTextTail || atomicText || projection || literalContract || decodedEntry.compilerTextFunctions !== undefined)) {
      fail(`matching-C linkage target ${decodedEntry.symbol} compilerTextTrailingZeroBytes is incompatible with producer mode`);
    }
    targets.set(key, {
      ...(projection ? { auxiliaryProjection: projection } : {}),
      ...(atomicText ? { atomicText } : {}),
      symbol: decodedEntry.symbol,
      ...(literalContract ? { retainedLiteralReferences: literalContract } : {}),
      ...(compilerTextTrailingZeroBytes !== null ? { compilerTextTrailingZeroBytes } : {}),
      nativeTextTail,
      expectedRelocations: normalizeRelocationRecords(
        decodedEntry.expectedRelocations,
        decodedEntry.symbol,
        `matching-C linkage target ${decodedEntry.symbol}`,
        literalContract,
      ),
      compilerTextFunctions: normalizeCompilerTextFunctions(
        decodedEntry.compilerTextFunctions,
        decodedEntry.symbol,
        `matching-C linkage target ${decodedEntry.symbol} compiler text functions`,
      ),
      auxiliarySections: projectedAuxiliaries,
    });
    decodedTargets.push(decodedEntry);
  }
  const units = new Map();
  let decodedUnits;
  if (hasUnits) {
    if (!linkage.units || typeof linkage.units !== 'object' || Array.isArray(linkage.units)) {
      fail('matching-C linkage units map is malformed');
    }
    const SAFE_TU_ID = /^[a-z][a-z0-9_]{0,63}$/;
    decodedUnits = {};
    for (const [tuId, unitEntry] of Object.entries(linkage.units)) {
      if (!SAFE_TU_ID.test(tuId) || !unitEntry || typeof unitEntry !== 'object' || Array.isArray(unitEntry)) {
        fail(`matching-C linkage unit ${tuId} is malformed`);
      }
      const hasRo = Object.prototype.hasOwnProperty.call(unitEntry, 'rodataRelocations');
      const hasData = Object.prototype.hasOwnProperty.call(unitEntry, 'dataRelocations');
      const allowedUnitKeys = [...(hasRo ? ['rodataRelocations'] : []), ...(hasData ? ['dataRelocations'] : [])];
      if (allowedUnitKeys.length === 0 || !exactKeys(unitEntry, allowedUnitKeys)) {
        fail(`matching-C linkage unit ${tuId} keys are malformed`);
      }
      if (isCompact) {
        if ((hasRo && typeof unitEntry.rodataRelocations !== 'string')
            || (hasData && typeof unitEntry.dataRelocations !== 'string')) {
          fail(`matching-C linkage unit ${tuId} relocations must be compact strings under schemaVersion 5`);
        }
      } else if ((hasRo && !Array.isArray(unitEntry.rodataRelocations))
          || (hasData && !Array.isArray(unitEntry.dataRelocations))) {
        fail(`matching-C linkage unit ${tuId} relocations must be arrays under schemaVersion 4`);
      }
      const decodedUnit = isCompact ? decodeLinkageUnit(unitEntry, `matching-C linkage unit ${tuId}`) : unitEntry;
      const normalizedUnit = {
        ...(hasRo ? { rodataRelocations: normalizeTuDataRelocationRecords(decodedUnit.rodataRelocations, '.rel.rodata', `matching-C linkage unit ${tuId} rodata relocations`) } : {}),
        ...(hasData ? { dataRelocations: normalizeTuDataRelocationRecords(decodedUnit.dataRelocations, '.rel.data', `matching-C linkage unit ${tuId} data relocations`) } : {}),
      };
      units.set(tuId, normalizedUnit);
      decodedUnits[tuId] = normalizedUnit;
    }
  }
  const decodedConfig = isCompact
    ? { schemaVersion: 4, profile: linkage.profile, symbols: linkage.symbols, targets: decodedTargets, ...(decodedUnits !== undefined ? { units: decodedUnits } : {}) }
    : linkage;
  return { config: decodedConfig, linkSymbols, targets, units };
}

function validateActiveTargetEntry(authoredEntry, targetIndex, compilationGroups = [], profileRegistry = null, translationUnits = []) {
  const groupReference = authoredEntry?.compilationGroup;
  const group = groupReference && compilationGroups.find(candidate => candidate.id === groupReference);
  if (groupReference && (!group || !exactKeys(authoredEntry, ['symbol', 'compilationGroup']))) fail('invalid compilation group producer reference');
  const entry = group ? { symbol: authoredEntry.symbol, source: group.source } : authoredEntry;
  const hasOwnerSymbol = Boolean(entry && Object.prototype.hasOwnProperty.call(entry, 'ownerSymbol'));
  const hasReviewedEntryOffset = Boolean(entry && Object.prototype.hasOwnProperty.call(entry, 'reviewedPhysicalEntryOffset'));
  const hasCompilerProfile = Boolean(entry && Object.prototype.hasOwnProperty.call(entry, 'compilerProfile'));
  const hasTranslationUnit = Boolean(entry && Object.prototype.hasOwnProperty.call(entry, 'translationUnit'));
  if (!entry || typeof entry.symbol !== 'string' || typeof entry.source !== 'string'
      || Object.keys(entry).some((key) => !['symbol', 'source', 'ownerSymbol', 'reviewedPhysicalEntryOffset', 'compilerProfile', 'translationUnit'].includes(key))) {
    fail(`active target entry ${targetIndex} is not minimal symbol/source metadata`);
  }
  if (hasReviewedEntryOffset && (entry.reviewedPhysicalEntryOffset !== true || hasOwnerSymbol || group || hasCompilerProfile || hasTranslationUnit)) {
    fail(`active target reviewedPhysicalEntryOffset is invalid: ${entry.symbol}`);
  }
  let compilerProfileId = compilerProfiles.DEFAULT_PROFILE_ID;
  if (hasCompilerProfile) {
    if (group || typeof entry.compilerProfile !== 'string' || !entry.compilerProfile
        || entry.compilerProfile === compilerProfiles.DEFAULT_PROFILE_ID) {
      fail(`active target compilerProfile is invalid or redundant: ${entry.symbol}`);
    }
    if (profileRegistry && !profileRegistry.profilesById.has(entry.compilerProfile)) {
      fail(`active target compilerProfile is unknown: ${entry.symbol} (${entry.compilerProfile})`);
    }
    compilerProfileId = entry.compilerProfile;
  }
  let translationUnit = null;
  if (hasTranslationUnit) {
    if (group || typeof entry.translationUnit !== 'string' || !entry.translationUnit) {
      fail(`active target translationUnit is invalid: ${entry.symbol}`);
    }
    translationUnit = translationUnits.find((candidate) => candidate.id === entry.translationUnit) || null;
    if (!translationUnit || entry.source !== translationUnit.source
        || compilerProfileId !== translationUnit.compilerProfileId
        || !translationUnit.members.some((member) => member.symbol === entry.symbol)) {
      fail(`active target translationUnit reference drift: ${entry.symbol} (${entry.translationUnit})`);
    }
  }
  if (hasOwnerSymbol) {
    if (typeof entry.ownerSymbol !== 'string' || !SAFE_LINK_SYMBOL.test(entry.ownerSymbol)
        || entry.ownerSymbol.toLowerCase() === entry.symbol.toLowerCase()) {
      fail(`active target ownerSymbol is invalid or redundant: ${entry.symbol}`);
    }
    if (!SAFE_LINK_SYMBOL.test(entry.symbol)) {
      fail(`renamed active target symbol is invalid: ${entry.symbol}`);
    }
  }
  return {
    group: group || null,
    translationUnit,
    entry,
    hasOwnerSymbol,
    compilerProfileId,
    ownerKey: hasOwnerSymbol ? entry.ownerSymbol : entry.symbol,
  };
}

function validateOwnerSymbolProducerMode(entry, row, multiOwnerContract, relocationContract) {
  const unsupportedNativeTextTail = Boolean(
    relocationContract.nativeTextTail && relocationContract.nativeTextTail.schemaVersion !== 2,
  );
  if (row.retainedPadding || multiOwnerContract || unsupportedNativeTextTail
      || relocationContract.atomicText || relocationContract.auxiliaryProjection) {
    fail(`ownerSymbol rename is unsupported for coupled producer mode: ${entry.symbol}`);
  }
}

function validateNoActiveLinkSymbolShadows(targets, linkSymbols, assemblySource = null, translationUnits = []) {
  const groups = require('./compilation_groups'), defined = new Map();
  for (const target of targets) {
    if (target.ownerSymbol && Object.prototype.hasOwnProperty.call(linkSymbols, target.ownerSymbol)) {
      fail('shared absolute link symbol shadows renamed active target owner: ' + target.ownerSymbol);
    }
    const functions = (target.compilerTextFunctions && target.compilerTextFunctions.length)
      ? target.compilerTextFunctions
      : [{ symbol: target.symbol, binding: target.isLocalFunction ? 'LOCAL' : 'GLOBAL', offsetNumber: 0 }];
    for (const fn of functions.filter(fn => fn.binding === 'GLOBAL')) {
      if (defined.has(fn.symbol)) fail('duplicate active GLOBAL function definition: ' + fn.symbol);
      defined.set(fn.symbol, target);
      if (!Object.prototype.hasOwnProperty.call(linkSymbols, fn.symbol)) continue;
      if (!(groups.functionOwners(target.compilationGroup)||groups.literalRun(target.compilationGroup))) fail('shared absolute link symbol shadows active target: ' + fn.symbol);
      groups.authenticateFunctions(target.compilationGroup, assemblySource);
      const record = target.compilationGroup.fixedBindings.find(r => r.symbol === fn.symbol);
      if (!record || record.kind !== 'native-global' || record.ownerRowIndex !== target.rowIndex
          || record.address !== target.vramStartNumber + fn.offsetNumber
          || record.address !== parseNumber(linkSymbols[fn.symbol], 'fixed native binding')) fail('fixed GLOBAL definition mapping drift');
    }
  }
  for (const tu of translationUnits || []) {
    for (const sym of [...(tu.rodataSymbols || []), ...(tu.dataSymbols || []), ...(tu.bssContract?.commonSymbols || [])]) {
      if (sym.local) continue;
      if (defined.has(sym.symbol)) fail('duplicate active GLOBAL definition: ' + sym.symbol);
      defined.set(sym.symbol, tu);
      if (Object.prototype.hasOwnProperty.call(linkSymbols, sym.symbol)) {
        fail('shared absolute link symbol shadows active TU data symbol: ' + sym.symbol);
      }
    }
  }
}

function selectRelocationContract(symbol, canonicalTarget, legacyTarget, allowMissing = false) {
  const legacyRelocations = legacyTarget ? normalizeRelocationRecords(
    (legacyTarget.expectedRelocations || []).filter((record) => record.section !== '.rel.pdr'),
    legacyTarget.symbol || symbol,
    `legacy relocation contract ${symbol}`,
  ) : null;
  if (canonicalTarget) {
    // Current source may replace hand-encoded hybrid addresses with real relocations.
    // The explicit canonical contract is checked against freshly emitted objects;
    // the frozen legacy list remains fallback evidence, not a second current contract.
    return {
      expectedRelocations: canonicalTarget.expectedRelocations,
      ...(canonicalTarget.retainedLiteralReferences ? { retainedLiteralReferences: canonicalTarget.retainedLiteralReferences } : {}),
      ...(canonicalTarget.compilerTextTrailingZeroBytes ? { compilerTextTrailingZeroBytes: canonicalTarget.compilerTextTrailingZeroBytes } : {}),
      compilerTextFunctions: canonicalTarget.compilerTextFunctions,
      nativeTextTail: canonicalTarget.nativeTextTail,
      auxiliarySections: canonicalTarget.auxiliarySections,
      ...(canonicalTarget.auxiliaryProjection ? { auxiliaryProjection: canonicalTarget.auxiliaryProjection } : {}),
      ...(canonicalTarget.atomicText ? { atomicText: canonicalTarget.atomicText } : {}),
      source: 'canonical',
      canonicalLegacyEquivalent: legacyRelocations ? sameJson(canonicalTarget.expectedRelocations, legacyRelocations) : null,
    };
  }
  if (legacyRelocations) {
    return {
      expectedRelocations: legacyRelocations,
      compilerTextFunctions: [],
      auxiliarySections: [],
      source: 'legacy-compatibility',
      canonicalLegacyEquivalent: null,
    };
  }
  if (allowMissing) {
    return {
      expectedRelocations: [],
      compilerTextFunctions: [],
      auxiliarySections: [],
      source: 'missing-diff-only',
      canonicalLegacyEquivalent: null,
    };
  }
  fail(`reviewed relocation contract is missing: ${symbol}`);
}

function safeRelative(relative, label) {
  const normalized = relative.replace(/\\/g, '/');
  if (!normalized || path.isAbsolute(relative) || normalized === '..' || normalized.startsWith('../') || normalized.includes('/../')) {
    fail(`${label} is not a safe relative path: ${relative}`);
  }
  return normalized;
}

function resolveRelative(root, relative, label) {
  return path.join(root, ...safeRelative(relative, label).split('/'));
}

function cachedAssemblyText(row, cache) {
  if (!(cache instanceof Map) || !row.part || typeof row.part.file !== 'string'
      || !Number.isInteger(row.part.textBytes) || row.part.textBytes <= 0
      || typeof row.part.sha256 !== 'string' || !SHA256.test(row.part.sha256)) {
    fail('accepted row symbol-source cache input is malformed');
  }
  const file = resolveRelative(ROOT, row.part.file, 'accepted row symbol source');
  const key = row.part.file;
  const existing = cache.get(key);
  if (existing) {
    if (existing.file !== file || existing.bytes !== row.part.textBytes
        || existing.sha256 !== row.part.sha256) {
      fail(`accepted row symbol-source cache identity drift: ${row.part.file}`);
    }
    return existing.text;
  }
  if (!fs.existsSync(file) || !fs.statSync(file).isFile()) {
    fail(`accepted row symbol source is missing: ${row.part.file}`);
  }
  const bytes = fs.readFileSync(file);
  const sha256 = sha256Buffer(bytes);
  if (bytes.length !== row.part.textBytes || sha256 !== row.part.sha256) {
    fail(`accepted row symbol source identity drift: ${row.part.file}`);
  }
  const record = Object.freeze({
    file,
    bytes: bytes.length,
    sha256,
    text: bytes.toString('utf8'),
  });
  cache.set(key, record);
  return record.text;
}

function verifyRowSymbolSourceCache(cache) {
  if (!(cache instanceof Map)) fail('accepted row symbol-source cache is malformed');
  for (const [relative, record] of cache.entries()) {
    const expectedFile = resolveRelative(ROOT, relative, 'accepted row symbol source');
    let status = null;
    if (record && record.file === expectedFile) {
      try { status = fs.statSync(record.file); }
      catch (error) { if (error.code !== 'ENOENT') throw error; }
    }
    if (!status || !status.isFile() || status.size !== record.bytes || sha256File(record.file) !== record.sha256) {
      fail(`accepted row symbol source changed during target resolution: ${relative}`);
    }
  }
  return true;
}

const canonicalLoaderAuth = new WeakMap();
function hasCanonicalLoaderProvenance(model, rom, inputs) {
  const auth = model && canonicalLoaderAuth.get(model);
  return Boolean(auth && auth.baserom === rom && auth.inputs === inputs
    && Buffer.isBuffer(rom) && sha256Buffer(rom) === model?.config?.rom?.sha256);
}
const preparedModelSources = new WeakMap();
const workbenchViews = new WeakMap();
function workbenchView(phase8) {
  const view = workbenchViews.get(phase8);
  if (!view || view.model !== phase8.model) fail("workbench model identity drift");
  return view;
}
// One-shot binding permission is created only after canonical model validation.
// Exported consumers can check it, but cannot register cloned or rebuilt models.
const multiOwnerInterfaceOrigins = new WeakMap();
function consumeMultiOwnerInterfaceBindingOrigin(phase8) {
  const state = multiOwnerInterfaceOrigins.get(phase8);
  if (!state || state.targets !== phase8.targets || state.model !== phase8.model
      || state.contracts !== phase8.multiOwnerContracts || state.identity !== phase8.multiOwnerConfigIdentity
      || state.linkSymbols !== phase8.linkSymbols) fail('multi-owner interface canonical loader authority missing');
  multiOwnerInterfaceOrigins.delete(phase8);
}
const fixedEntryBindingOrigins = new WeakMap();
function consumeFixedEntryBindingOrigin(phase8, registry) {
  const state = fixedEntryBindingOrigins.get(phase8);
  if (!state || state.registry !== registry || state.targets !== phase8.targets
      || state.model !== phase8.model || state.linkSymbols !== phase8.linkSymbols) {
    fail('fixed entry canonical loader authority missing');
  }
  fixedEntryBindingOrigins.delete(phase8);
}
const rowSymbolIndexes = new WeakMap();
function completeAssemblySourceCensus(model, cache) {
  if (!(cache instanceof Map) || !Array.isArray(model.parts) || !Array.isArray(model.rows)) fail('accepted assembly source census is malformed');
  const fromParts = new Map(), fromRows = new Map();
  function add(map, part) {
    if (!part || typeof part.file !== 'string' || !Number.isInteger(part.textBytes) || part.textBytes <= 0 || !SHA256.test(part.sha256)) fail('accepted assembly part identity is malformed');
    const identity = { bytes: part.textBytes, sha256: part.sha256 };
    if (map.has(part.file) && !sameJson(map.get(part.file), identity)) fail('duplicate assembly file has conflicting identities');
    map.set(part.file, identity);
  }
  for (const part of model.parts) add(fromParts, part);
  for (const row of model.rows) if (row.inputKind === 'tracked-assembly') add(fromRows, row.part);
  if (fromParts.size !== fromRows.size || cache.size !== fromRows.size) fail('accepted assembly source census is incomplete');
  for (const [file, identity] of fromRows) {
    const record = cache.get(file);
    if (!sameJson(fromParts.get(file), identity) || !record || record.file !== resolveRelative(ROOT, file, 'accepted assembly source')
        || record.bytes !== identity.bytes || record.sha256 !== identity.sha256) fail('accepted assembly source census identity drift');
  }
  return [...fromRows].map(([file, identity]) => ({ path: file, sha256: identity.sha256 })).sort((a, b) => a.path.localeCompare(b.path));
}
function indexRowSymbols(model, cache) {
  const address = new Map(), names = new Map(), labels = new Map();
  const append = (map, key, row) => { if (!map.has(key)) map.set(key, []); if (!map.get(key).includes(row)) map.get(key).push(row); };
  for (const row of model.rows) {
    append(address, row.romStart, row);
    if (!row.part || !row.part.file) continue;
    append(names, String(row.part.name || '').toLowerCase(), row);
    for (const symbol of assemblySymbolNames(cachedAssemblyText(row, cache))) append(labels, symbol, row);
  }
  rowSymbolIndexes.set(model, { address, names, labels, cache });
}
function assemblySymbolNames(text) {
  // The old matcher is case-sensitive for actual labels/globals, and permits
  // whitespace (including newlines) after .globl. Keep both details exact.
  const pattern = /(?:^|\n)\s*(?:\.globl\s+([A-Za-z_.$][A-Za-z0-9_.$]*)\s*(?:\r?\n)|([A-Za-z_.$][A-Za-z0-9_.$]*):)/gm;
  return [...new Set([...text.matchAll(pattern)].map(match => match[1] || match[2]))];
}
function finishActiveTargetModelSources(phase8) {
  const state = preparedModelSources.get(phase8);
  if (!state) fail('active model source bracket is missing or already finished');
  preparedModelSources.delete(phase8);
  rowSymbolIndexes.delete(state.model);
  if (phase8.model !== state.model || sha256Buffer(Buffer.from(JSON.stringify(state.model))) !== state.modelSha256) fail('accepted model changed during source bracket');
  const identities = completeAssemblySourceCensus(state.model, state.cache);
  if (!inputSet.isResearch(inputSet.context(phase8))) verifyRowSymbolSourceCache(state.cache);
  state.cache.clear();
  return identities;
}

function rowContainsSymbol(row, symbol, sourceCache = null) {
  if (!row.part || !row.part.file) return false;
  if (String(row.part.name || '').toLowerCase() === symbol.toLowerCase()) return true;
  const escaped = symbol.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  let text;
  if (sourceCache) {
    text = cachedAssemblyText(row, sourceCache);
  } else {
    const file = path.join(ROOT, ...row.part.file.split('/'));
    if (!fs.existsSync(file)) return false;
    text = fs.readFileSync(file, 'utf8');
  }
  return new RegExp(`(?:^|\\n)\\s*(?:\\.globl\\s+${escaped}\\s*(?:\\r?\\n)|${escaped}:)`, 'm').test(text);
}

function resolveAcceptedRow(model, symbol, sourceCache = null) {
  const index = rowSymbolIndexes.get(model);
  if (index && SAFE_LINK_SYMBOL.test(symbol)) {
    const match = /^func_([0-9a-f]{8})$/i.exec(symbol);
    let candidates = match ? index.address.get(Number.parseInt(match[1], 16)) || [] : [];
    if (candidates.length !== 1) candidates = [...new Set([...(index.names.get(symbol.toLowerCase()) || []), ...(index.labels.get(symbol) || [])])];
    if (candidates.length !== 1) fail(`active target does not resolve to one accepted structural owner: ${symbol}`);
    return candidates[0];
  }
  let candidates = [];
  const addressMatch = /^func_([0-9a-f]{8})$/i.exec(symbol);
  if (addressMatch) {
    const romStart = Number.parseInt(addressMatch[1], 16);
    candidates = model.rows.filter((row) => row.romStart === romStart);
  }
  if (candidates.length !== 1) candidates = model.rows.filter((row) => rowContainsSymbol(row, symbol, sourceCache));
  if (candidates.length !== 1) fail(`active target does not resolve to one accepted structural owner: ${symbol}`);
  return candidates[0];
}

function resolveCompilerTextFunctions(target, records) {
  if (!Array.isArray(records)) fail(`compiler text-function contract is malformed: ${target.symbol}`);
  if (target.nativeTextTail) {
    if (inputSet.isResearch(inputSet.context(target.model))) validateResearchNativeTextMetadata(target);
    else resolveTextContract(target);
    if (records.length !== 0) fail('native text cannot have additional compiler functions');
    return [{ symbol: target.symbol, offset: '0x00000000', offsetNumber: 0,
      bytes: target.nativeTextTail.functionBytes, binding: 'GLOBAL', entryEvidence: 'owner' }];
  }
  if (target.compilerTextTrailingZeroBytes) {
    const pad = target.compilerTextTrailingZeroBytes;
    const alignedSpan = target.translationUnit ? target.translationUnit.bytes : target.bytes;
    const checkAligned = !target.translationUnitId || Boolean(target.translationUnit);
    if (!compilerProfiles.isDirectObjectProfile(target.compilerProfile)
        || ![4, 8, 12].includes(pad) || (checkAligned && alignedSpan % 16 !== 0)
        || target.bytes - pad <= 0 || records.length !== 0) {
      fail(`compilerTextTrailingZeroBytes contract is malformed: ${target.symbol}`);
    }
    return [{
      symbol: target.symbol,
      offset: '0x00000000',
      offsetNumber: 0,
      bytes: target.bytes - pad,
      binding: 'GLOBAL',
      entryEvidence: 'owner',
    }];
  }
  const resolved = records.length === 0 ? [{
    symbol: target.symbol,
    offset: '0x00000000',
    offsetNumber: 0,
    bytes: target.bytes,
    binding: 'GLOBAL',
    entryEvidence: 'owner',
  }] : records.map((record) => ({ ...record }));
  let cursor = 0;
  for (const [index, record] of resolved.entries()) {
    if (record.offsetNumber !== cursor || record.offsetNumber + record.bytes > target.bytes) {
      fail(`compiler text functions do not exactly partition accepted owner: ${target.symbol}`);
    }
    if (index === 0 && (record.symbol !== target.symbol || record.bytes >= target.bytes)) {
      if (records.length !== 0) fail(`compiler text-function owner entry drift: ${target.symbol}`);
    }
    cursor += record.bytes;
  }
  if (cursor !== target.bytes) fail(`compiler text functions do not cover accepted owner: ${target.symbol}`);
  return resolved;
}

function validateMultiOwnerConfig(config, expectedProfile, model, baserom, sourceCache = null, logicalRegistry = null) {
  if (!exactKeys(config, ['schemaVersion', 'profile', 'targets'])
      || config.schemaVersion !== 1 || config.profile !== expectedProfile
      || !Array.isArray(config.targets)) {
    fail('matching-C multi-owner configuration schema or profile drift');
  }
  const contracts = new Map();
  for (const [contractIndex, contract] of config.targets.entries()) {
    const label = `matching-C multi-owner contract ${contractIndex}`;
    const hasReviewedEntryOffset = Boolean(contract && Object.prototype.hasOwnProperty.call(contract, 'reviewedPhysicalEntryOffset'));
    const hasOwnerSlices = Boolean(contract && Object.prototype.hasOwnProperty.call(contract, 'ownerSlices'));
    const allowedContractKeys = [
      'symbol',
      'ownerRows',
      ...(hasOwnerSlices ? ['ownerSlices'] : []),
      'romStart',
      'romEndExclusive',
      'vramStart',
      'vramEndExclusive',
      'expectedTextSha256',
      ...(hasReviewedEntryOffset ? ['reviewedPhysicalEntryOffset'] : []),
    ];
    if (!exactKeys(contract, allowedContractKeys)
        || (hasReviewedEntryOffset && (contract.reviewedPhysicalEntryOffset !== true || hasOwnerSlices))
        || typeof contract.symbol !== 'string' || !SAFE_LINK_SYMBOL.test(contract.symbol)
        || !Array.isArray(contract.ownerRows) || contract.ownerRows.length < 2
        || contract.ownerRows.some((rowIndex) => !Number.isInteger(rowIndex) || rowIndex < 0)
        || new Set(contract.ownerRows).size !== contract.ownerRows.length
        || (hasOwnerSlices && (!Array.isArray(contract.ownerSlices)
          || contract.ownerSlices.length !== contract.ownerRows.length
          || contract.ownerSlices.some((name) => typeof name !== 'string' || !/^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(name))
          || !contract.ownerSlices.some((name) => /\.s\d+$/.test(name))
          || new Set(contract.ownerSlices).size !== contract.ownerSlices.length))
        || typeof contract.romStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.romStart)
        || typeof contract.romEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.romEndExclusive)
        || typeof contract.vramStart !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.vramStart)
        || typeof contract.vramEndExclusive !== 'string' || !/^0x[0-9A-F]{8}$/.test(contract.vramEndExclusive)
        || typeof contract.expectedTextSha256 !== 'string' || !SHA256.test(contract.expectedTextSha256)) {
      fail(`${label} is malformed`);
    }
    const key = contract.symbol.toLowerCase();
    if (contracts.has(key)) fail(`matching-C multi-owner target is duplicated: ${contract.symbol}`);
    const rows = contract.ownerRows.map((rowIndex) => model.rows.find((row) => row.index === rowIndex));
    if (rows.some((row) => !row)) fail(`${label} references a missing accepted owner row`);
    if (!hasOwnerSlices) {
      const firstResolved = resolveAcceptedRow(model, contract.symbol, sourceCache);
      if (firstResolved.index !== rows[0].index) fail(`${label} does not begin with the symbol's accepted owner`);
      if (hasReviewedEntryOffset && rows[0].part.symbolByteOffset === 0) {
        fail(`${label} reviewedPhysicalEntryOffset is redundant when symbolByteOffset is 0`);
      }
    }
    const selectedSlices = [];
    let previousWasOriginalAsmTail = false;
    for (const [ownerIndex, row] of rows.entries()) {
      const slice = hasOwnerSlices
        ? (row.slices || []).find((candidate) => candidate.sectionName === contract.ownerSlices[ownerIndex])
        : (row.slices && row.slices[0]);
      const allowReviewedOffset = hasReviewedEntryOffset && ownerIndex === 0
        && row.part && Number.isInteger(row.part.symbolByteOffset)
        && row.part.symbolByteOffset > 0 && row.part.symbolByteOffset < row.bytes
        && row.part.symbolByteOffset % 4 === 0
        && baserom.subarray(row.romStart, row.romStart + row.part.symbolByteOffset).some((byte) => byte !== 0);
      let sliceAllowed = row.slices.length === 1 && slice && slice.bytes === row.bytes
        && row.romStart === slice.romStart && row.romEndExclusive === slice.romEndExclusive;
      let isCurrentOriginalAsmTail = false;
      if (!sliceAllowed && hasOwnerSlices && slice && row.slices.length > 1 && row.retainedPadding) {
        const edge = require('./phase7_conventional').retainedPaddingSlices(row);
        const isTailSlice = Boolean(edge.tailRecord && slice.retainedPaddingId === edge.tailRecord.id);
        const isBodyAfterTail = ownerIndex > 0 && previousWasOriginalAsmTail && slice.sectionName === edge.body.sectionName;
        if ((ownerIndex === 0 && isTailSlice) || isBodyAfterTail) {
          sliceAllowed = true;
          isCurrentOriginalAsmTail = isTailSlice;
        }
      }
      const symbolRom = row.part ? row.romStart + row.part.symbolByteOffset : -1;
      const symbolInSlice = Boolean(slice && symbolRom >= slice.romStart && symbolRom < slice.romEndExclusive);
      if (row.inputKind !== 'tracked-assembly' || row.ownerKind !== 'tracked-assembly-part'
          || row.primaryClass !== 'code' || row.ambiguous !== false || !row.part
          || !sliceAllowed || !slice || !slice.executable
          || slice.bytes <= 0 || slice.bytes % 4 !== 0
          || row.part.romStartNumber !== row.romStart || row.part.romEndNumber !== row.romEndExclusive
          || row.part.bytes !== row.bytes
          || (ownerIndex > 0 && (!symbolInSlice || symbolRom !== slice.romStart || row.part.symbolByteOffset !== 0
            || row.part.name.toLowerCase() === contract.symbol.toLowerCase()))
          || (ownerIndex === 0 && symbolInSlice && row.part.symbolByteOffset !== 0 && !allowReviewedOffset)) {
        fail(`${label} owner ${ownerIndex} is not one unambiguous accepted executable assembly row`);
      }
      if (ownerIndex > 0) {
        const previous = rows[ownerIndex - 1];
        const previousSlice = selectedSlices[ownerIndex - 1];
        if (row.index !== previous.index + 1
            || slice.romStart !== previousSlice.romEndExclusive
            || slice.vramStart !== previousSlice.vramEndExclusive
            || slice.ordinal !== previousSlice.ordinal + 1
            || slice.placementKind !== previousSlice.placementKind
            || slice.overlayDescriptorId !== previousSlice.overlayDescriptorId
            || slice.loadSlabId !== previousSlice.loadSlabId
            || slice.overlaySection !== previousSlice.overlaySection) {
          fail(`${label} owners are missing, extra, reordered, overlapping, noncontiguous, or placement-incompatible`);
        }
      }
      selectedSlices.push(slice);
      previousWasOriginalAsmTail = isCurrentOriginalAsmTail;
    }
    const firstSlice = selectedSlices[0];
    const lastSlice = selectedSlices[selectedSlices.length - 1];
    if (hasOwnerSlices && logicalRegistry) {
      const logicalBody = logicalRegistry.aliases.get(key);
      if (!logicalBody || logicalBody.symbol !== contract.symbol
          || logicalBody.romStart !== firstSlice.romStart
          || logicalBody.romEndExclusive !== lastSlice.romEndExclusive
          || logicalBody.fragments.length !== selectedSlices.length
          || logicalBody.fragments.some((frag, i) => frag.rowIndex !== rows[i].index || frag.sectionName !== selectedSlices[i].sectionName)) {
        fail(`${label} ownerSlices do not match one complete registered logical body`);
      }
    }
    const romStart = parseNumber(contract.romStart, `${label} ROM start`);
    const romEndExclusive = parseNumber(contract.romEndExclusive, `${label} ROM end`);
    const vramStart = parseNumber(contract.vramStart, `${label} VMA start`);
    const vramEndExclusive = parseNumber(contract.vramEndExclusive, `${label} VMA end`);
    const bytes = selectedSlices.reduce((sum, slice) => sum + slice.bytes, 0);
    const expectedBytes = Buffer.from(baserom.subarray(romStart, romEndExclusive));
    if (romStart !== firstSlice.romStart || romEndExclusive !== lastSlice.romEndExclusive
        || vramStart !== firstSlice.vramStart || vramEndExclusive !== lastSlice.vramEndExclusive
        || romEndExclusive - romStart !== bytes || vramEndExclusive - vramStart !== bytes
        || expectedBytes.length !== bytes || sha256Buffer(expectedBytes) !== contract.expectedTextSha256) {
      fail(`${label} logical extent or accepted text identity drift`);
    }
    let logicalOffset = 0;
    const owners = rows.map((row, ownerIndex) => {
      const slice = selectedSlices[ownerIndex];
      const ownerFile = resolveRelative(ROOT, row.part.file, 'multi-owner original assembly');
      if (sourceCache) cachedAssemblyText(row, sourceCache);
      else if (!fs.existsSync(ownerFile) || !fs.statSync(ownerFile).isFile()
          || sha256File(ownerFile) !== row.part.sha256) {
        fail(`${label} accepted original assembly identity drift`);
      }
      const symbolRom = row.romStart + row.part.symbolByteOffset;
      const ownerSymbolInSlice = symbolRom >= slice.romStart && symbolRom < slice.romEndExclusive;
      const owner = {
        logicalOffset,
        logicalEnd: logicalOffset + slice.bytes,
        primaryId: row.primaryId,
        rowIndex: row.index,
        chunkIndex: row.part.chunkIndex,
        sectionName: slice.sectionName,
        symbol: row.part.name,
        symbolByteOffset: row.part.symbolByteOffset,
        ...(ownerSymbolInSlice ? {} : { ownerSymbolInSlice: false }),
        originalAssembly: row.part.file,
        originalAssemblySha256: row.part.sha256,
        romStartNumber: slice.romStart,
        romEndNumber: slice.romEndExclusive,
        vramStartNumber: slice.vramStart,
        vramEndNumber: slice.vramEndExclusive,
        bytes: slice.bytes,
        expectedTextSha256: sha256Buffer(baserom.subarray(slice.romStart, slice.romEndExclusive)),
        row,
      };
      logicalOffset += slice.bytes;
      return owner;
    }).map((owner, ownerIndex) => ({ ...owner, ownerIndex }));
    contracts.set(key, {
      ...contract,
      romStartNumber: romStart,
      romEndNumber: romEndExclusive,
      vramStartNumber: vramStart,
      vramEndNumber: vramEndExclusive,
      bytes,
      rows,
      owners,
    });
  }
  return contracts;
}

function resolveAcceptedRows(model, symbol, multiOwnerContracts = new Map(), sourceCache = null, logicalRegistry = null) {
  const contract = multiOwnerContracts.get(symbol.toLowerCase()) || null;
  if (contract) return { rows: contract.rows, owners: contract.owners, contract };
  const logicalBody = logicalRegistry?.aliases.get(symbol.toLowerCase());
  const registeredRow = logicalBody?.fragments.length === 1
    ? model.rows.find((candidate) => {
      if (candidate.index !== logicalBody.fragments[0].rowIndex) return false;
      if (candidate.retainedPadding) return true;
      const execSlices = Array.isArray(candidate.slices) ? candidate.slices.filter((s) => s.executable) : [];
      return candidate.slices.length > 1 && execSlices.length === 1
        && execSlices[0].sectionName === logicalBody.fragments[0].sectionName
        && execSlices[0].romStart === logicalBody.romStart;
    })
    : null;
  const row = registeredRow || resolveAcceptedRow(model, symbol, sourceCache);
  const edge = row.retainedPadding ? require('./logical_functions').assertRetainedPaddingProducer(logicalRegistry, row, symbol) : null;
  const symbolRomAddress = row.part ? row.romStart + row.part.symbolByteOffset : row.romStart;
  const executableSlices = Array.isArray(row.slices) ? row.slices.filter((slice) => slice.executable) : [];
  const symbolSlices = executableSlices.filter((slice) => (
    symbolRomAddress >= slice.romStart && symbolRomAddress < slice.romEndExclusive
  ));
  const registeredExecSlice = !edge && registeredRow && executableSlices.length === 1
    && executableSlices[0].sectionName === logicalBody.fragments[0].sectionName
    && executableSlices[0].romStart === logicalBody.romStart
    ? executableSlices[0] : null;
  const slice = edge ? edge.body : registeredExecSlice || (symbolSlices.length === 1 && executableSlices.length === 1 ? symbolSlices[0] : null);
  if (!edge && !registeredExecSlice && row.slices.length !== 1 && (!slice || symbolRomAddress !== slice.romStart)) {
    fail(`active target does not resolve to one complete executable slice: ${symbol}`);
  }
  const containingContracts = [...multiOwnerContracts.values()].filter((candidate) => (
    slice ? candidate.owners.some((owner) => owner.sectionName === slice.sectionName)
      : candidate.rows.some((owner) => owner.index === row.index)
  ));
  if (containingContracts.length !== 0) {
    fail(`active target selects only part of accepted logical multi-owner target: ${symbol}`);
  }
  const ownerSymbolInSlice = slice ? (symbolRomAddress >= slice.romStart && symbolRomAddress < slice.romEndExclusive) : true;
  return {
    rows: [row],
    owners: slice ? [{
      ownerIndex: 0,
      logicalOffset: 0,
      logicalEnd: slice.bytes,
      primaryId: row.primaryId,
      rowIndex: row.index,
      chunkIndex: row.part && row.part.chunkIndex,
      sectionName: slice.sectionName,
      symbol: row.part && row.part.name,
      symbolByteOffset: row.part ? row.part.symbolByteOffset : 0,
      ...(ownerSymbolInSlice ? {} : { ownerSymbolInSlice: false }),
      originalAssembly: row.part && row.part.file,
      originalAssemblySha256: row.part && row.part.sha256,
      romStartNumber: slice.romStart,
      romEndNumber: slice.romEndExclusive,
      vramStartNumber: slice.vramStart,
      vramEndNumber: slice.vramEndExclusive,
      bytes: slice.bytes,
      row,
    }] : [],
    contract: null,
  };
}

// Keep per-target pairing and shared-row admission on the same placement rule.
function auxiliaryPlacementPair(model, targetSlice, auxiliarySlice) {
  return Boolean(targetSlice && auxiliarySlice && (
    (targetSlice.placementKind === 'overlay'
      && auxiliarySlice.placementKind === 'overlay'
      && auxiliarySlice.overlaySection === 'data-rodata'
      && auxiliarySlice.overlayDescriptorId !== null
      && auxiliarySlice.overlayDescriptorId === targetSlice.overlayDescriptorId)
    || (targetSlice.placementKind === 'non-descriptor-load-slab'
      && auxiliarySlice.placementKind === 'non-descriptor-load-slab'
      && auxiliarySlice.loadSlabId !== null
      && auxiliarySlice.loadSlabId === targetSlice.loadSlabId
      && !(model.nonDescriptorLoadSlabs || []).some(slab => slab.id === auxiliarySlice.loadSlabId
        && slab.kind === 'boot-initialized-data'))
    || bootData.isAuxiliaryPair(model, targetSlice, auxiliarySlice)
  ));
}

function resolveAuxiliarySectionContracts(model, baserom, target, contracts) {
  if (!Array.isArray(contracts)) fail(`auxiliary-section contract census is malformed: ${target.symbol}`);
  const singleFragment = auxiliaryProjection.singleFragment(target.compilationGroup);
  const fragment = auxiliaryProjection.fragmentMode(target.compilationGroup) || auxiliaryProjection.mixedMode(target.compilationGroup) || singleFragment;
  const group = auxiliaryProjection.composed(target.compilationGroup) || fragment ? target.compilationGroup : null;
  const tu = target.translationUnit || null;
  const attribution = group && group.functions.find(value => value.symbol === (fragment ? contracts[0]?.functionSymbol : target.symbol));
  if (fragment) { auxiliaryProjection.groupContract(group); if (contracts.length !== 1 || contracts[0].memberSymbol !== target.symbol || (singleFragment ? contracts[0].functionSymbol !== target.symbol : !group.members.find(m=>m.symbol===target.symbol)?.functionSymbols.includes(contracts[0].functionSymbol))) fail("fragment resolver attribution"); }
  if (group && (!attribution || (!auxiliaryProjection.bundle(group) && contracts.some(contract => contract.memberSymbol !== target.symbol)))) fail('group auxiliary attribution mismatch');
  const referenceStart = group ? attribution.offset : (tu ? target.tuOffset : 0);
  const referenceEnd = group ? attribution.offset + attribution.bytes : (tu ? target.tuOffset + target.bytes : target.bytes);
  const referenceBase = group ? group.vramStart : (tu ? tu.vramStart : target.vramStartNumber);
  return contracts.map((contract) => {
    const rows = model.rows.filter((row) => (
      Array.isArray(row.slices)
      && row.slices.some((slice) => slice.sectionName === contract.outputSection)
    ));
    if (rows.length !== 1) {
      fail(`auxiliary output section does not resolve to one accepted owner: ${target.symbol} ${contract.outputSection}`);
    }
    const row = rows[0];
    const slices = row.slices.filter((slice) => slice.sectionName === contract.outputSection);
    const targetOwner = Array.isArray(target.textOwners) && target.textOwners.length > 0
      ? target.textOwners[0]
      : null;
    const targetModelSlices = model.rows.flatMap((candidate) => (
      Array.isArray(candidate.slices)
        ? candidate.slices.filter((slice) => slice.sectionName === target.sectionName)
        : []
    ));
    const targetSlice = targetOwner && targetOwner.row && Array.isArray(targetOwner.row.slices)
      ? targetOwner.row.slices.find((slice) => slice.sectionName === targetOwner.sectionName)
      : target.row && Array.isArray(target.row.slices)
        ? target.row.slices.find((slice) => slice.sectionName === target.sectionName)
        : targetModelSlices.length === 1 ? targetModelSlices[0] : null;
    const auxiliarySlice = slices[0];
    const isMultiSliceDataRow = row.slices.length > 1;
    const auxSymbolRom = row.part ? row.romStart + row.part.symbolByteOffset : -1;
    const allowedDataCutProjection = Boolean(row.dataRowCut) && !row.retainedPadding
      && Boolean(target.auxiliaryProjection && target.auxiliaryProjection.schemaVersion === 7);
    const allowedMultiSliceOverlay = !group && (!target.auxiliaryProjection || allowedDataCutProjection) && contract.kind === 'switch-table'
      && !row.slices.some((candidate) => candidate.executable)
      && auxiliarySlice.placementKind === 'overlay'
      && auxiliarySlice.overlaySection === 'data-rodata';
    const allowedMultiSliceLoader = !group && !target.auxiliaryProjection
      && (contract.kind === 'switch-table' || contract.kind === 'switch-table-with-literals')
      && auxiliarySlice.placementKind === 'non-descriptor-load-slab'
      && auxiliarySlice.loadSlabId !== null
      && model.nonDescriptorLoadSlabs.filter((slab) => slab.id === auxiliarySlice.loadSlabId && slab.kind === 'loader-dma').length === 1
      && (
        (auxSymbolRom >= auxiliarySlice.romStart && auxSymbolRom < auxiliarySlice.romEndExclusive)
        || (contract.kind === 'switch-table' && Boolean(row.dataRowCut) && !row.retainedPadding && !row.slices.some((c) => c.executable))
      );
    if (row.inputKind !== 'tracked-assembly'
        || row.primaryClass !== 'data'
        || !row.part
        || slices.length !== 1
        || slices[0].executable
        || (isMultiSliceDataRow && !allowedMultiSliceOverlay && !allowedMultiSliceLoader)
        || !auxiliaryPlacementPair(model, targetSlice, auxiliarySlice)) {
      fail(`auxiliary output section is not one accepted read-only data owner: ${target.symbol} ${contract.outputSection}`);
    }
    const slice = slices[0];
    if (auxiliaryProjection.bundle(group)) {
      const contributors=[];
      for(const name of new Set(auxiliaryProjection.groupOccurrences(group).filter(o=>o.outputSection===contract.outputSection).map(o=>o.memberSymbol))) {
        const owner=group.owners.find(o=>o.symbol===name);
        const accepted=model.rows.find(r=>r.index===owner?.rowIndex);
        const textSlice=accepted?.slices?.find(s=>s.sectionName===owner?.sectionName);
        if(!owner||!accepted||accepted.inputKind!=='tracked-assembly'||!accepted.part||!textSlice||!textSlice.executable
          || owner.originalAssembly!==accepted.part.file||owner.originalAssemblySha256!==accepted.part.sha256||owner.chunkIndex!==accepted.part.chunkIndex
          || owner.romStartNumber!==textSlice.romStart||owner.romEndNumber!==textSlice.romEndExclusive
          || owner.vramStartNumber!==textSlice.vramStart||owner.vramEndNumber!==textSlice.vramEndExclusive
          || !auxiliaryPlacementPair(model,textSlice,slice)) fail('bundle contributor accepted identity/placement');
        contributors.push({owner,slice:textSlice});
      }
      if(new Set(contributors.map(c=>c.owner.chunkIndex)).size>1) {
        const slabs=validateNonDescriptorLoadSlabs(model.config,model.overlays);
        if(!sameJson(slabs,model.nonDescriptorLoadSlabs)) fail('bundle cross-chunk model/config drift');
        const all=[...contributors.map(c=>c.slice),slice],matches=slabs.filter(s=>s.id===slice.loadSlabId);
        if(matches.length!==1||matches[0].kind!=='loader-dma') fail('bundle cross-chunk loader slab required');
        const slab=matches[0];
        if(all.some(s=>s.placementKind!=='non-descriptor-load-slab'||s.loadSlabId!==slab.id||s.overlayDescriptorId!==null||s.overlaySection!==null
          || s.romStart<slab.romStart||s.romEndExclusive>slab.romEndExclusive||s.bytes!==s.romEndExclusive-s.romStart
          ||s.bytes!==s.vramEndExclusive-s.vramStart||s.vramStart!==slab.vramStart+s.romStart-slab.romStart
          ||s.vramEndExclusive!==slab.vramStart+s.romEndExclusive-slab.romStart)) fail('bundle cross-chunk placement equations');
      }
    }
    if (contract.preservedInteriorBefore) resolveInterior(contract.preservedInteriorBefore, row, slice, baserom);
    if (contract.outputSection === target.sectionName
        || contract.romStartNumber < slice.romStart
        || contract.vramStartNumber < slice.vramStart
        || contract.romEndNumber > slice.romEndExclusive
        || contract.vramEndNumber > slice.vramEndExclusive
        || contract.vramStartNumber - slice.vramStart !== contract.romStartNumber - slice.romStart
        || slice.romEndExclusive - slice.romStart !== slice.vramEndExclusive - slice.vramStart) {
      fail(`auxiliary output section placement drift: ${target.symbol} ${contract.outputSection}`);
    }
    const ownerFile = resolveRelative(ROOT, row.part.file, 'auxiliary original assembly');
    const sourceCache = rowSymbolIndexes.get(model)?.cache;
    if (sourceCache) cachedAssemblyText(row, sourceCache);
    else if (!fs.existsSync(ownerFile) || !fs.statSync(ownerFile).isFile() || sha256File(ownerFile) !== row.part.sha256) {
      fail(`accepted auxiliary original assembly identity drift: ${target.symbol} ${contract.outputSection}`);
    }
    const prefix = contract.preservedPrefix || null;
    const tail = contract.preservedTail;
    if (contract.romStartNumber < 0 || contract.romEndNumber > baserom.length
        || (prefix !== null && (
          prefix.romStartNumber < 0
          || prefix.romEndNumber !== contract.romStartNumber
          || prefix.vramEndNumber !== contract.vramStartNumber
          || prefix.romStartNumber !== slice.romStart
          || prefix.vramStartNumber !== slice.vramStart
          || prefix.ownerOriginalAssembly !== row.part.file
          || prefix.ownerOriginalAssemblySha256 !== row.part.sha256
        ))
        || (tail !== null && (
          tail.romEndNumber > baserom.length
          || tail.romEndNumber !== slice.romEndExclusive
          || tail.vramEndNumber !== slice.vramEndExclusive
          || tail.ownerOriginalAssembly !== row.part.file
          || tail.ownerOriginalAssemblySha256 !== row.part.sha256
        ))) {
      fail(`auxiliary baserom range is malformed: ${target.symbol} ${contract.outputSection}`);
    }
    const retailBytes = Buffer.from(baserom.subarray(contract.romStartNumber, contract.romEndNumber));
    const preserveNonRelocRetail = isMixedAuxiliary(contract) || isRodataLiteralsAuxiliary(contract) || Boolean(contract.contiguousSplitMixed);
    if (isRodataLiteralsAuxiliary(contract) && !compilerProfiles.isDirectObjectProfile(target.compilerProfile)) {
      fail(`rodata-literals auxiliary contract requires an IDO direct-object compilerProfile: ${target.symbol}`);
    }
    const objectBytes = preserveNonRelocRetail ? Buffer.from(retailBytes) : Buffer.alloc(contract.bytes);
    const relocatedBytes = preserveNonRelocRetail ? Buffer.from(retailBytes) : Buffer.alloc(contract.bytes);
    for (const [index, relocation] of contract.expectedRelocations.entries()) {
      const offset = Number.parseInt(relocation.offset.slice(2), 16);
      const addend = Number.parseInt(relocation.addend.slice(2), 16);
      const isEntry = contract.contiguousSplitOccurrences
        ? contract.contiguousSplitOccurrences.some((occurrence) => offset >= occurrence.offsetNumber
          && offset + 4 <= occurrence.endOffsetNumber && offset % 4 === 0)
        : contract.compilerOccurrences
          ? contract.compilerOccurrences.some((occurrence) => offset >= occurrence.offsetNumber
            && offset + 4 <= occurrence.endOffsetNumber && offset % 4 === 0)
          : offset === index * 4 && offset + 4 <= contract.entryBytes;
      const occurrence=auxiliaryProjection.bundle(group) && auxiliaryProjection.groupOccurrences(group).find(o=>o.outputSection===contract.outputSection
        && offset>=o.rowOffset && offset+4<=o.rowOffset+o.bytes);
      const attributed=occurrence && group.functions.find(f=>f.symbol===occurrence.memberSymbol);
      if (!isEntry || ((auxiliaryProjection.bundle(group) || fragment || tu) && addend % 4) || addend < (attributed ? attributed.offset : referenceStart) || addend + 4 > (attributed ? attributed.offset+attributed.bytes : referenceEnd)) {
        fail(`auxiliary local-label relocation is outside its accepted text owner: ${target.symbol} ${contract.outputSection}`);
      }
      objectBytes.writeUInt32BE(addend >>> 0, offset);
      relocatedBytes.writeUInt32BE((referenceBase + addend) >>> 0, offset);
    }
    const retailPrefixBytes = prefix === null
      ? Buffer.alloc(0)
      : Buffer.from(baserom.subarray(prefix.romStartNumber, prefix.romEndNumber));
    const retailTailBytes = tail === null
      ? Buffer.alloc(0)
      : Buffer.from(baserom.subarray(tail.romStartNumber, tail.romEndNumber));
    const expectedZeroPadding = Buffer.alloc(contract.trailingPaddingBytes);
    const trailingPaddingOffset = contract.bytes - contract.trailingPaddingBytes;
    const objectPadding = Buffer.from(objectBytes.subarray(trailingPaddingOffset));
    const linkedPadding = Buffer.from(relocatedBytes.subarray(trailingPaddingOffset));
    const retailPadding = Buffer.from(retailBytes.subarray(trailingPaddingOffset));
    const sourceObjectBytes = contract.sourceObjectPrefix
      ? Buffer.concat([objectBytes, Buffer.alloc(contract.sourceObjectPrefix.trailingPaddingBytes)])
      : objectBytes;
    const sourceObjectPrefixBytes = contract.sourceObjectPrefix
      ? Buffer.from(sourceObjectBytes.subarray(
        contract.sourceObjectPrefix.prefixOffsetNumber,
        contract.sourceObjectPrefix.prefixOffsetNumber + contract.sourceObjectPrefix.prefixBytes,
      ))
      : objectBytes;
    const sourceObjectTrailingPadding = contract.sourceObjectPrefix
      ? Buffer.from(sourceObjectBytes.subarray(contract.sourceObjectPrefix.trailingPaddingOffsetNumber))
      : Buffer.alloc(0);
    if (objectPadding.length !== contract.trailingPaddingBytes
        || linkedPadding.length !== contract.trailingPaddingBytes
        || retailPadding.length !== contract.trailingPaddingBytes
        || !objectPadding.equals(expectedZeroPadding)
        || !linkedPadding.equals(expectedZeroPadding)
        || !retailPadding.equals(expectedZeroPadding)
        || sha256Buffer(objectPadding) !== contract.expectedTrailingPaddingSha256
        || sha256Buffer(linkedPadding) !== contract.expectedTrailingPaddingSha256
        || sha256Buffer(retailPadding) !== contract.expectedTrailingPaddingSha256
        || sha256Buffer(objectBytes) !== contract.expectedObjectSha256
        || (contract.sourceObjectPrefix && (
          sourceObjectBytes.length !== contract.sourceObjectPrefix.bytes
          || sha256Buffer(sourceObjectBytes) !== contract.sourceObjectPrefix.expectedSha256
          || sourceObjectPrefixBytes.length !== contract.sourceObjectPrefix.prefixBytes
          || !sourceObjectPrefixBytes.equals(objectBytes)
          || sha256Buffer(sourceObjectPrefixBytes) !== contract.sourceObjectPrefix.expectedPrefixSha256
          || sourceObjectTrailingPadding.length !== contract.sourceObjectPrefix.trailingPaddingBytes
          || !sourceObjectTrailingPadding.equals(Buffer.alloc(contract.sourceObjectPrefix.trailingPaddingBytes))
          || sha256Buffer(sourceObjectTrailingPadding)
            !== contract.sourceObjectPrefix.expectedTrailingPaddingSha256
          || (contract.sourceObjectPrefix.discardedTerminalAlignment !== true
            && !sourceObjectTrailingPadding.equals(retailTailBytes))
        ))
        || sha256Buffer(relocatedBytes) !== contract.expectedLinkedSha256
        || sha256Buffer(retailBytes) !== contract.expectedLinkedSha256
        || !relocatedBytes.equals(retailBytes)
        || (prefix !== null && (
          retailPrefixBytes.length !== prefix.bytes
          || sha256Buffer(retailPrefixBytes) !== prefix.expectedSha256
        ))
        || (tail !== null && (
          retailTailBytes.length !== tail.bytes
          || sha256Buffer(retailTailBytes) !== tail.expectedSha256
        ))) {
      fail(`auxiliary switch-table bytes or relocation semantics drift: ${target.symbol} ${contract.outputSection}`);
    }
    const compilerOccurrences = contract.compilerOccurrences && contract.compilerOccurrences.map((occurrence) => {
      if (occurrence.paddingBefore) {
        const padding = occurrence.paddingBefore;
        const offset = parseNumber(padding.offset, 'internal padding offset');
        for (const bytes of [objectBytes, relocatedBytes, retailBytes]) {
          const actual = bytes.subarray(offset, offset + padding.bytes);
          if (!actual.equals(Buffer.alloc(padding.bytes)) || sha256Buffer(actual) !== padding.expectedSha256) {
            fail(`auxiliary internal alignment padding drift: ${target.symbol} ${contract.outputSection}`);
          }
        }
      }
      const objectOccurrence = Buffer.from(objectBytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
      const linkedOccurrence = Buffer.from(relocatedBytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
      const retailOccurrence = Buffer.from(retailBytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
      if (objectOccurrence.length !== occurrence.bytes
          || linkedOccurrence.length !== occurrence.bytes
          || retailOccurrence.length !== occurrence.bytes
          || sha256Buffer(objectOccurrence) !== occurrence.expectedObjectSha256
          || sha256Buffer(linkedOccurrence) !== occurrence.expectedLinkedSha256
          || !linkedOccurrence.equals(retailOccurrence)) {
        fail(`auxiliary compiler occurrence bytes drift: ${target.symbol} ${contract.outputSection} ${occurrence.label}`);
      }
      return { ...occurrence };
    });
    const isDataCutNonFirstSlice = Boolean(row.dataRowCut) && slice.sliceIndex > 0;
    const symbolRom = row.romStart + row.part.symbolByteOffset;
    const symbolSlice = isDataCutNonFirstSlice
      ? slice
      : row.slices.find((candidate) => symbolRom >= candidate.romStart && symbolRom < candidate.romEndExclusive);
    if (!symbolSlice) fail(`auxiliary owner symbol falls outside accepted slices: ${target.symbol} ${contract.outputSection}`);
    const ownerSymbol = isDataCutNonFirstSlice
      ? `__ob64_row_${String(row.index).padStart(4, '0')}_slice_${slice.sliceIndex}`
      : row.part.name;
    const ownerSymbolVram = isDataCutNonFirstSlice
      ? slice.vramStart
      : symbolSlice.vramStart + (symbolRom - symbolSlice.romStart);
    return {
      ...contract,
      ...(compilerOccurrences ? { compilerOccurrences } : {}),
      ownerRowIndex: row.index,
      ownerPrimaryId: row.primaryId,
      ownerChunkIndex: row.part.chunkIndex,
      ownerSectionBytes: slice.bytes,
      ownerRomStartNumber: slice.romStart,
      ownerRomEndNumber: slice.romEndExclusive,
      ownerVramStartNumber: slice.vramStart,
      ownerVramEndNumber: slice.vramEndExclusive,
      ownerOriginalAssembly: row.part.file,
      ownerOriginalAssemblySha256: row.part.sha256,
      ownerSymbol,
      ownerSymbolVram,
      ownerSymbolInSlice: symbolSlice.sectionName === slice.sectionName,
      ownerSymbolSection: symbolSlice.sectionName,
      ownerMultiSlice: isMultiSliceDataRow,
      ...(prefix === null ? {} : {
        ownerPrefixSection: prefix.inputSection,
        ownerPrefixAlignment: prefix.alignment,
        ownerPrefixBytes: prefix.bytes,
        ownerPrefixSha256: prefix.expectedSha256,
        ownerPrefixRomStartNumber: prefix.romStartNumber,
        ownerPrefixRomEndNumber: prefix.romEndNumber,
        ownerPrefixVramStartNumber: prefix.vramStartNumber,
        ownerPrefixVramEndNumber: prefix.vramEndNumber,
      }),
      ownerTailSection: tail === null ? null : tail.inputSection,
      ownerTailAlignment: tail === null ? 1 : tail.alignment,
      ownerTailBytes: tail === null ? 0 : tail.bytes,
      ownerTailSha256: tail === null ? sha256Buffer(Buffer.alloc(0)) : tail.expectedSha256,
      ownerTailRomStartNumber: tail === null ? contract.romEndNumber : tail.romStartNumber,
      ownerTailRomEndNumber: tail === null ? contract.romEndNumber : tail.romEndNumber,
      ownerTailVramStartNumber: tail === null ? contract.vramEndNumber : tail.vramStartNumber,
      ownerTailVramEndNumber: tail === null ? contract.vramEndNumber : tail.vramEndNumber,
    };
  });
}

// Compose two existing custody proofs only for a complete sole GLOBAL body and
// one ordinary readonly fragment. Original terminal ASM never becomes compiler bytes.
// The resolver and complete shared-row ledger separately prove retained neighbors.
function validateRetainedLoaderAuxiliary(target, table, slice) {
  const model = target.model, row = target.row, auxiliary = target.auxiliarySections[0];
  if (!model.config || typeof model.config !== 'object' || Array.isArray(model.config)
      || !Array.isArray(model.overlays) || model.overlays.some(value => !value || typeof value !== 'object'
        || Array.isArray(value) || !Number.isSafeInteger(value.descriptor_id) || value.descriptor_id < 0
        || !Number.isSafeInteger(value.rom_start) || !Number.isSafeInteger(value.rom_end_exclusive)
        || value.rom_start < 0 || value.rom_end_exclusive <= value.rom_start
        || value.rom_end_exclusive > model.config.rom?.bytes)
      || !Array.isArray(model.rows) || model.rows.some(value => !value || typeof value !== 'object')
      || !Array.isArray(model.nonDescriptorLoadSlabs)) fail('retained auxiliary loader model is malformed');
  const textRows = model.rows.filter(value => value.index === row.index);
  const tableRows = model.rows.filter(value => value.index === auxiliary.ownerRowIndex);
  if (textRows.length !== 1 || textRows[0] !== row || tableRows.length !== 1 || tableRows[0] !== table
      || row === table || !row.part || !table.part
      || row.index !== target.rowIndex || row.primaryId !== target.primaryId
      || row.part.name !== target.symbol || row.part.file !== target.originalAssembly
      || row.part.sha256 !== target.originalAssemblySha256 || row.part.chunkIndex !== target.chunkIndex
      || table.primaryId !== auxiliary.ownerPrimaryId || table.part.chunkIndex !== auxiliary.ownerChunkIndex
      || table.part.name !== auxiliary.ownerSymbol || table.part.file !== auxiliary.ownerOriginalAssembly
      || table.part.sha256 !== auxiliary.ownerOriginalAssemblySha256
      || table.bytes !== auxiliary.ownerSectionBytes || table.romStart !== auxiliary.ownerRomStartNumber
      || table.romEndExclusive !== auxiliary.ownerRomEndNumber
      || slice.vramStart !== auxiliary.ownerVramStartNumber || slice.vramEndExclusive !== auxiliary.ownerVramEndNumber
      || slice.vramStart + table.part.symbolByteOffset !== auxiliary.ownerSymbolVram) {
    fail('retained auxiliary loader accepted owner binding');
  }
  // Recompute authority on every invocation; a shared ID is only a pairing hint.
  const slabs = validateNonDescriptorLoadSlabs(model.config, model.overlays);
  if (!sameJson(slabs, model.nonDescriptorLoadSlabs)) fail('retained auxiliary loader model/config drift');
  const matches = slabs.filter(slab => slab.id === slice.loadSlabId);
  if (matches.length !== 1 || matches[0].kind !== 'loader-dma') fail('retained auxiliary loader slab is unsupported');
  const slab = matches[0];
  for (const [owner, executable] of [[row, true], [table, false]]) {
    if (!Number.isSafeInteger(owner.bytes) || owner.bytes <= 0
        || owner.bytes !== owner.romEndExclusive - owner.romStart) fail('retained auxiliary loader owner extent');
    let cursor = owner.romStart;
    for (const part of owner.slices) {
      if (['romStart', 'romEndExclusive', 'vramStart', 'vramEndExclusive', 'bytes']
          .some(key => !Number.isSafeInteger(part[key]))
          || part.bytes <= 0 || part.romStart !== cursor
          || part.bytes !== part.romEndExclusive - part.romStart
          || part.bytes !== part.vramEndExclusive - part.vramStart
          || part.placementKind !== 'non-descriptor-load-slab' || part.loadSlabId !== slab.id
          || part.overlayDescriptorId !== null || part.overlaySection !== null || part.executable !== executable
          || part.romStart < slab.romStart || part.romEndExclusive > slab.romEndExclusive
          || part.vramStart < slab.vramStart || part.vramEndExclusive > slab.vramEndExclusive
          || part.vramStart !== slab.vramStart + part.romStart - slab.romStart
          || part.vramEndExclusive !== slab.vramStart + part.romEndExclusive - slab.romStart) {
        fail('retained auxiliary loader complete owner coverage/placement');
      }
      cursor = part.romEndExclusive;
    }
    if (cursor !== owner.romEndExclusive) fail('retained auxiliary loader incomplete owner');
  }
}

function validateRetainedAuxiliaryComposition(target) {
  if (!require('./logical_functions').isEdgePaddingTarget(target) || !target.auxiliarySections.length) return;
  if (!target.model || !Array.isArray(target.model.rows)
      || target.model.rows.some(row => !row || typeof row !== 'object')) fail('retained auxiliary model rows are malformed');
  const edge = require('./phase7_conventional').retainedPaddingSlices(target.row);
  const functions = target.compilerTextFunctions;
  const auxiliary = target.auxiliarySections[0];
  const table = target.model.rows.find(row => row.index === auxiliary.ownerRowIndex);
  const slice = table?.slices?.find(s => s.sectionName === auxiliary.outputSection);
  const hasOccurrences = auxiliary.compilerOccurrences !== undefined && auxiliary.compilerOccurrences !== null;
  const isRodataLiterals = isRodataLiteralsAuxiliary(auxiliary);
  const trailingZero = target.compilerTextTrailingZeroBytes || 0;
  const destBase = target.translationUnit ? target.tuOffset : 0;
  const expectedPrimaryBinding = target.isLocalFunction ? 'LOCAL' : 'GLOBAL';
  let relocOffsetsValid = false;
  if (isRodataLiterals) {
    relocOffsetsValid = compilerProfiles.isDirectObjectProfile(target.compilerProfile)
      && !hasOccurrences
      && auxiliary.alignment === 16
      && auxiliary.bytes >= 16 && auxiliary.bytes % 16 === 0
      && auxiliary.entries === 0
      && auxiliary.entryBytes === 0
      && auxiliary.trailingPaddingBytes === 0
      && auxiliary.expectedRelocations.length === 0;
  } else if (hasOccurrences) {
    let cursor = 0;
    const expectedSlotOffsets = [];
    let occOk = Array.isArray(auxiliary.compilerOccurrences) && auxiliary.compilerOccurrences.length > 0 && auxiliary.kind === 'switch-table';
    for (const occ of (Array.isArray(auxiliary.compilerOccurrences) ? auxiliary.compilerOccurrences : [])) {
      const padBefore = occ.paddingBefore ? occ.paddingBefore.bytes : 0;
      if (!Number.isInteger(occ.offsetNumber) || occ.offsetNumber !== cursor + padBefore
          || !Number.isInteger(occ.bytes) || occ.bytes <= 0 || occ.bytes !== occ.entries * 4) {
        occOk = false;
        break;
      }
      for (let off = occ.offsetNumber; off < occ.offsetNumber + occ.bytes; off += 4) expectedSlotOffsets.push(off);
      cursor = occ.offsetNumber + occ.bytes;
    }
    const expectedTrail = (auxiliary.alignment - (cursor % auxiliary.alignment)) % auxiliary.alignment;
    relocOffsetsValid = occOk
      && auxiliary.trailingPaddingBytes === expectedTrail
      && cursor + auxiliary.trailingPaddingBytes === auxiliary.bytes
      && expectedSlotOffsets.length === auxiliary.entries
      && auxiliary.expectedRelocations.length === expectedSlotOffsets.length
      && auxiliary.expectedRelocations.every((r, i) => r.type === 'R_MIPS_32'
        && parseNumber(r.offset, 'table offset') === expectedSlotOffsets[i]
        && parseNumber(r.addend, 'table destination') % 4 === 0
        && parseNumber(r.addend, 'table destination') >= destBase
        && parseNumber(r.addend, 'table destination') + 4 <= destBase + target.bytes);
  } else {
    relocOffsetsValid = auxiliary.kind === 'switch-table'
      && auxiliary.entryBytes === auxiliary.entries * 4
      && auxiliary.trailingPaddingBytes === (auxiliary.alignment - auxiliary.entryBytes % auxiliary.alignment) % auxiliary.alignment
      && auxiliary.bytes === auxiliary.entryBytes + auxiliary.trailingPaddingBytes
      && auxiliary.expectedRelocations.length * 4 === auxiliary.entryBytes
      && auxiliary.expectedRelocations.every((r, i) => r.type === 'R_MIPS_32'
        && parseNumber(r.offset, 'table offset') === i * 4
        && parseNumber(r.addend, 'table destination') % 4 === 0
        && parseNumber(r.addend, 'table destination') >= destBase
        && parseNumber(r.addend, 'table destination') + 4 <= destBase + target.bytes);
  }
  if (target.compilationGroup || target.compilationGroupId || target.multiOwner || target.multiOwnerContract
      || target.atomicText || target.nativeTextTail || target.auxiliaryProjection
      || edge.record.edge !== 'terminal' || target.symbol !== target.row.part.name
      || functions.length !== 1 || functions[0].symbol !== target.symbol
      || functions[0].binding !== expectedPrimaryBinding || functions[0].offsetNumber !== 0
      || (trailingZero !== 0 && (!compilerProfiles.isDirectObjectProfile(target.compilerProfile)
        || ![4, 8, 12].includes(trailingZero)
        || (target.translationUnit ? target.translationUnit.bytes : edge.body.bytes) % 16 !== 0))
      || functions[0].bytes !== edge.body.bytes - trailingZero || target.bytes !== edge.body.bytes
      || target.auxiliarySections.length !== 1 || !table || table.slices.length !== 1
      || !slice
      || auxiliary.romStartNumber < table.romStart || auxiliary.romEndNumber > table.romEndExclusive
      || auxiliary.vramStartNumber !== slice.vramStart + auxiliary.romStartNumber - table.romStart
      || auxiliary.vramEndNumber !== slice.vramStart + auxiliary.romEndNumber - table.romStart
      || auxiliary.bytes !== auxiliary.romEndNumber - auxiliary.romStartNumber
      || auxiliary.bytes !== auxiliary.vramEndNumber - auxiliary.vramStartNumber
      || auxiliary.vramStartNumber % auxiliary.alignment !== 0
      || auxiliary.sourceObjectPrefix
      || (!isRodataLiterals && (!Number.isInteger(auxiliary.entries) || auxiliary.entries <= 0))
      || !relocOffsetsValid) {
    fail('retained padding ordinary auxiliary composition drift');
  }
  if (edge.body.placementKind === 'overlay' && slice.placementKind === 'overlay') {
    if (edge.body.overlayDescriptorId === null || slice.overlayDescriptorId !== edge.body.overlayDescriptorId
        || !auxiliaryPlacementPair(target.model, edge.body, slice)) fail('retained padding ordinary auxiliary composition drift');
  } else if (isRodataLiterals && bootData.isAuxiliaryPair(target.model, edge.body, slice)) {
    // Verified boot-initialized-data pair for IDO direct-object rodata-literals.
  } else {
    validateRetainedLoaderAuxiliary(target, table, slice);
  }
}

// Only ordinary cross-chunk overlay groups need this authority. Construct it
// once per validator invocation; never cache trust in a mutable caller model.
function sharedAuxiliaryOverlayAuthority(model) {
  const inputs = inputSet.context(model);
  const config = readJson(path.join(ROOT, 'config/phase7/conventional-build.json'), inputs);
  if (config.schemaVersion !== 1 || config.profile !== 'us-rev0'
      || !sameJson(config, model.config)) fail('shared auxiliary overlay configuration identity');
  const authenticatedJson = relative => {
    const bytes = inputSet.read(inputs, path.join(ROOT, relative));
    if (!SHA256.test(config.acceptedInputSha256?.[relative] || '')
        || sha256Buffer(bytes) !== config.acceptedInputSha256[relative]) {
      fail('shared auxiliary overlay accepted input identity: ' + relative);
    }
    return JSON.parse(bytes.toString('utf8'));
  };
  const overlayConfig = authenticatedJson('config/overlays/us_rev0.json');
  const linker = authenticatedJson('config/splat/us_rev0.overlay-linker-inputs.json');
  if (overlayConfig.schemaVersion !== 1 || linker.schemaVersion !== 1
      || linker.phase4OverlayConfigSha256 !== config.acceptedInputSha256['config/overlays/us_rev0.json']
      || !sameJson(linker.overlayReservations, model.overlays)
      || !sameJson(linker.overlayReservations, model.linkerInputs?.overlayReservations)) {
    fail('shared auxiliary overlay reservation model/config identity');
  }
  if (inputs) {
    for (const relative of ['tools/lib/overlay_config.js', 'tools/lib/rom.js']) {
      inputs.sharedImplementation(path.join(ROOT, relative));
    }
  }
  const parser = require('./overlay_config');
  const rom = inputSet.read(inputs, path.join(ROOT, 'build/baserom.us_rev0.z64'));
  if (rom.length !== 41943040 || config.rom.bytes !== rom.length
      || config.rom.sha256 !== parser.CANONICAL_ROM_SHA256
      || sha256Buffer(rom) !== parser.CANONICAL_ROM_SHA256) fail('shared auxiliary overlay canonical ROM identity');
  const descriptors = parser.parseDescriptors(rom);
  if (!Array.isArray(overlayConfig.descriptors) || overlayConfig.descriptors.length !== descriptors.length
      || !Array.isArray(model.overlays) || model.overlays.length !== descriptors.length) {
    fail('shared auxiliary overlay descriptor census');
  }
  const authority = new Map();
  for (const descriptor of descriptors) {
    const configured = overlayConfig.descriptors.filter(item => item.id === descriptor.id);
    const reservations = model.overlays.filter(item => item.descriptor_id === descriptor.id);
    if (configured.length !== 1 || reservations.length !== 1) fail('shared auxiliary overlay descriptor is missing or ambiguous');
    const entry = configured[0], reservation = reservations[0];
    const f = Object.fromEntries(Object.entries(descriptor.fields).map(([key, value]) => [key, parseNumber(value, 'parsed overlay field')]));
    if (!sameJson(entry.source, descriptor.source) || entry.rawSha256 !== descriptor.rawSha256
        || !sameJson(entry.rawWords, descriptor.rawWords) || !sameJson(entry.sizes, descriptor.sizes)
        || !sameJson(Object.keys(entry.fields).sort(), Object.keys(f).sort())
        || Object.keys(f).some(key => parseNumber(entry.fields[key], 'overlay descriptor field') !== f[key])) {
      fail('shared auxiliary overlay raw descriptor/config drift');
    }
    const expected = {
      raw_sha256: descriptor.rawSha256,
      source_record_start: parseNumber(descriptor.source.start, 'descriptor source'),
      source_record_end_exclusive: parseNumber(descriptor.source.endExclusive, 'descriptor source end'),
      rom_start: f.romStart, rom_end_exclusive: f.romEnd,
      vram_start: f.vramStart, vram_end_exclusive: f.vramEnd,
      text_start: f.textStart, text_end_exclusive: f.textEnd,
      text_rom_start: f.romStart + f.textStart - f.vramStart,
      text_rom_end_exclusive: f.romStart + f.textEnd - f.vramStart,
      data_rodata_start: f.dataRodataStart, data_rodata_end_exclusive: f.dataRodataEnd,
      data_rodata_rom_start: f.romStart + f.dataRodataStart - f.vramStart,
      data_rodata_rom_end_exclusive: f.romStart + f.dataRodataEnd - f.vramStart,
      bss_start: f.bssStart, bss_end_exclusive: f.bssEnd,
    };
    if (Object.entries(expected).some(([key, value]) => reservation[key] !== value)) {
      fail('shared auxiliary overlay descriptor/reservation geometry');
    }
    authority.set(descriptor.id, f);
  }
  return authority;
}

function validateSharedAuxiliaryOverlay(members, model, rowsByIndex, ownerSlices, authority) {
  const id = ownerSlices.get(members[0].auxiliary)?.overlayDescriptorId;
  const descriptor = authority.get(id);
  if (!descriptor || members.some(({ target, auxiliary }) => target.compilationGroup
      || target.compilationGroupId
      || (target.auxiliaryProjection && !(
        target.auxiliaryProjection.schemaVersion === 7
        && Boolean(rowsByIndex.get(auxiliary.ownerRowIndex)?.dataRowCut)
      )))) {
    fail('shared auxiliary overlay requires ordinary contributors');
  }
  const checkSlice = (slice, section) => {
    const start = section === 'text' ? descriptor.textStart : descriptor.dataRodataStart;
    const end = section === 'text' ? descriptor.textEnd : descriptor.dataRodataEnd;
    const romStart = descriptor.romStart + start - descriptor.vramStart;
    const romEnd = descriptor.romStart + end - descriptor.vramStart;
    if (!slice || ['romStart', 'romEndExclusive', 'vramStart', 'vramEndExclusive', 'bytes']
      .some(key => !Number.isSafeInteger(slice[key]))
      || slice.bytes <= 0 || slice.bytes !== slice.romEndExclusive - slice.romStart
      || slice.bytes !== slice.vramEndExclusive - slice.vramStart
      || slice.placementKind !== 'overlay' || slice.overlayDescriptorId !== id || slice.loadSlabId !== null
      || slice.overlaySection !== section || slice.executable !== (section === 'text')
      || slice.romStart < romStart || slice.romEndExclusive > romEnd
      || slice.vramStart < start || slice.vramEndExclusive > end
      || slice.vramStart !== descriptor.vramStart + slice.romStart - descriptor.romStart
      || slice.vramEndExclusive !== descriptor.vramStart + slice.romEndExclusive - descriptor.romStart) {
      fail('shared auxiliary overlay complete slice containment/equations');
    }
    // Overlapping VRAM reservations are normal for overlays. ROM custody is not.
    for (const [otherId, other] of authority) {
      if (otherId !== id && slice.romStart < other.romEnd && slice.romEndExclusive > other.romStart) {
        fail('shared auxiliary overlay competing ROM ownership');
      }
    }
  };
  for (const { target, auxiliary } of members) {
    for (const owner of target.textOwners) {
      const row = rowsByIndex.get(owner.rowIndex);
      if (!row || !Number.isSafeInteger(row.bytes) || row.bytes <= 0
          || row.bytes !== row.romEndExclusive - row.romStart) fail('shared auxiliary overlay physical owner extent');
      if (row.retainedPadding) {
        require('./phase7_conventional').retainedPaddingSlices(row);
        if (target.model !== model || target.row !== row) fail('shared auxiliary overlay retained owner context');
        if (!target.translationUnitId) validateRetainedAuxiliaryComposition(target);
      }
      let cursor = row.romStart;
      for (const slice of row.slices) {
        if (slice.romStart !== cursor) fail('shared auxiliary overlay physical owner coverage');
        checkSlice(slice, 'text');
        cursor = slice.romEndExclusive;
      }
      if (cursor !== row.romEndExclusive) fail('shared auxiliary overlay incomplete physical owner');
    }
    checkSlice(ownerSlices.get(auxiliary), 'data-rodata');
  }
}

function validateAuxiliaryOwnerGroups(targets, model) {
  if (!model || !Array.isArray(model.rows) || !model.config
      || !Array.isArray(model.nonDescriptorLoadSlabs)) fail('shared auxiliary accepted model is required');
  const rowsByIndex = new Map();
  const slicesBySection = new Map();
  for (const row of model.rows) {
    if (rowsByIndex.has(row.index)) fail('shared auxiliary accepted row is ambiguous');
    rowsByIndex.set(row.index, row);
    for (const slice of row.slices || []) {
      if (slicesBySection.has(slice.sectionName)) fail('shared auxiliary accepted section is ambiguous');
      slicesBySection.set(slice.sectionName, { row, slice });
    }
  }
  const textSlices = new Map();
  const ownerSlices = new Map();
  for (const target of targets.filter(value => value.auxiliarySections.length)) {
    if (!Array.isArray(target.textOwners) || !target.textOwners.length) fail('shared auxiliary text owner census is missing');
    let bytes = 0;
    const sections = new Set();
    const acceptedSlices = target.textOwners.map(owner => {
      const accepted = slicesBySection.get(owner.sectionName);
      if (!accepted || sections.has(owner.sectionName)) fail('shared auxiliary text owner is missing or duplicate');
      sections.add(owner.sectionName);
      const { row, slice } = accepted;
      const expected = {
        rowIndex: row.index, primaryId: row.primaryId, chunkIndex: row.part?.chunkIndex,
        originalAssembly: row.part?.file, originalAssemblySha256: row.part?.sha256,
        symbol: row.part?.name, romStartNumber: slice.romStart, romEndNumber: slice.romEndExclusive,
        vramStartNumber: slice.vramStart, vramEndNumber: slice.vramEndExclusive, bytes: slice.bytes,
        logicalOffset: bytes, logicalEnd: bytes + slice.bytes,
      };
      if (row.inputKind !== 'tracked-assembly' || !row.part || !slice.executable
          || !Object.entries(expected).every(([key, value]) => owner[key] === value)
          || (owner.row && !sameJson(owner.row, row))) fail('shared auxiliary accepted text identity drift');
      bytes += slice.bytes;
      return slice;
    });
    const first = target.textOwners[0];
    if (target.chunkIndex !== first.chunkIndex || target.sectionName !== first.sectionName
        || target.vramStartNumber !== first.vramStartNumber || target.bytes !== bytes
        || (target.rows && !sameJson(target.rows.map(row => row.index), target.textOwners.map(owner => owner.rowIndex)))) {
      fail('shared auxiliary contributor identity drift');
    }
    // Fixtures may omit redundant top-level fields; the complete textOwners census is mandatory.
    for (const key of ['rowIndex', 'primaryId', 'originalAssembly', 'originalAssemblySha256', 'romStartNumber']) {
      if (target[key] !== undefined && target[key] !== first[key]) fail('shared auxiliary contributor identity drift');
    }
    textSlices.set(target, acceptedSlices);
    for (const auxiliary of target.auxiliarySections) {
      const accepted = slicesBySection.get(auxiliary.outputSection);
      if (!accepted) fail('shared auxiliary accepted data owner is missing');
      const { row, slice } = accepted;
      const isDataCutNonFirstSlice = Boolean(row.dataRowCut) && slice.sliceIndex > 0;
      const symbolRom = row.part ? row.romStart + row.part.symbolByteOffset : -1;
      const symbolSlice = isDataCutNonFirstSlice
        ? slice
        : row.slices.find((candidate) => symbolRom >= candidate.romStart && symbolRom < candidate.romEndExclusive);
      const isMultiSliceDataRow = row.slices.length > 1;
      const expected = {
        ownerRowIndex: row.index, ownerPrimaryId: row.primaryId, ownerChunkIndex: row.part?.chunkIndex,
        ownerSectionBytes: slice.bytes, ownerRomStartNumber: slice.romStart, ownerRomEndNumber: slice.romEndExclusive,
        ownerVramStartNumber: slice.vramStart, ownerVramEndNumber: slice.vramEndExclusive,
        ownerOriginalAssembly: row.part?.file, ownerOriginalAssemblySha256: row.part?.sha256,
        ownerSymbol: isDataCutNonFirstSlice
          ? `__ob64_row_${String(row.index).padStart(4, '0')}_slice_${slice.sliceIndex}`
          : row.part?.name,
        ownerSymbolVram: isDataCutNonFirstSlice
          ? slice.vramStart
          : (symbolSlice ? symbolSlice.vramStart + (symbolRom - symbolSlice.romStart) : -1),
        ownerSymbolInSlice: symbolSlice ? symbolSlice.sectionName === slice.sectionName : false,
        ownerSymbolSection: symbolSlice ? symbolSlice.sectionName : null,
      };
      const allowedDataCutProjection = Boolean(row.dataRowCut) && !row.retainedPadding
        && Boolean(target.auxiliaryProjection && target.auxiliaryProjection.schemaVersion === 7);
      const allowedMultiSliceOverlay = !target.compilationGroup && !target.compilationGroupId
        && (!target.auxiliaryProjection || allowedDataCutProjection)
        && auxiliary.kind === 'switch-table'
        && !row.slices.some((candidate) => candidate.executable)
        && slice.placementKind === 'overlay' && slice.overlaySection === 'data-rodata';
      const allowedMultiSliceLoader = !target.compilationGroup && !target.compilationGroupId && !target.auxiliaryProjection
        && (auxiliary.kind === 'switch-table' || auxiliary.kind === 'switch-table-with-literals')
        && slice.placementKind === 'non-descriptor-load-slab' && slice.loadSlabId !== null
        && model.nonDescriptorLoadSlabs.filter((slab) => slab.id === slice.loadSlabId && slab.kind === 'loader-dma').length === 1
        && (
          (symbolRom >= slice.romStart && symbolRom < slice.romEndExclusive)
          || (auxiliary.kind === 'switch-table' && Boolean(row.dataRowCut) && !row.retainedPadding && !row.slices.some((c) => c.executable))
        );
      if (row.inputKind !== 'tracked-assembly' || row.primaryClass !== 'data' || !row.part || !symbolSlice
          || slice.executable || slice.bytes !== slice.romEndExclusive - slice.romStart
          || (isMultiSliceDataRow
            ? ((!allowedMultiSliceOverlay && !allowedMultiSliceLoader)
              || slice.romStart < row.romStart || slice.romEndExclusive > row.romEndExclusive)
            : (slice.bytes !== row.bytes || slice.romStart !== row.romStart || slice.romEndExclusive !== row.romEndExclusive))
          || Boolean(auxiliary.ownerMultiSlice) !== isMultiSliceDataRow
          || !Object.entries(expected).every(([key, value]) => auxiliary[key] === value)
          || acceptedSlices.some(text => !auxiliaryPlacementPair(model, text, slice))) {
        fail('shared auxiliary accepted data identity or placement drift');
      }
      ownerSlices.set(auxiliary, slice);
    }
  }
  const textSections = new Set(targets.flatMap((target) => (
    (target.textOwners || [{ sectionName: target.sectionName }]).map((owner) => owner.sectionName)
  )));
  const groups = new Map();
  for (const target of targets) {
    for (const auxiliary of target.auxiliarySections) {
      if (textSections.has(auxiliary.outputSection)) {
        fail(`active auxiliary-section ownership collision: ${target.symbol} ${auxiliary.outputSection}`);
      }
      if (!groups.has(auxiliary.outputSection)) groups.set(auxiliary.outputSection, []);
      groups.get(auxiliary.outputSection).push({ target, auxiliary });
    }
  }
  const outputOwners = new Map();
  let overlayAuthority;
  for (const members of groups.values()) {
    const first = members[0].auxiliary;
    if (outputOwners.has(first.outputSection) && outputOwners.get(first.outputSection) !== first.ownerRowIndex) {
      fail(`active auxiliary output section resolves to multiple accepted owners: ${first.outputSection}`);
    }
    outputOwners.set(first.outputSection, first.ownerRowIndex);
    const chunks = new Set(members.flatMap(({ target }) => target.textOwners.map(owner => owner.chunkIndex)));
    const isMultiSliceGroup = (rowsByIndex.get(first.ownerRowIndex)?.slices?.length || 0) > 1;
    if (chunks.size > 1 || isMultiSliceGroup) {
      // Keep archive identities immutable. The accepted overlay, loader-DMA,
      // or boot image must prove every contribution; equal addresses do not.
      const slabs = validateNonDescriptorLoadSlabs(model.config, model.overlays);
      if (!sameJson(slabs, model.nonDescriptorLoadSlabs)) fail('shared auxiliary load-slab model/config drift');
      const allSlices = members.flatMap(({ target, auxiliary }) => [...textSlices.get(target), ownerSlices.get(auxiliary)]);
      const bootMatches = slabs.filter(slab => slab.id === ownerSlices.get(first)?.loadSlabId);
      const bootPair = bootMatches.length === 1 && bootMatches[0].kind === 'boot-initialized-data'
        && members.every(({target,auxiliary}) => textSlices.get(target).every(text => bootData.isAuxiliaryPair(model,text,ownerSlices.get(auxiliary))));
      const overlayCandidate = allSlices.some(slice => slice.placementKind === 'overlay'
        || slice.overlayDescriptorId !== null);
      if (overlayCandidate) {
        if (!overlayAuthority) overlayAuthority = sharedAuxiliaryOverlayAuthority(model);
        validateSharedAuxiliaryOverlay(members, model, rowsByIndex, ownerSlices, overlayAuthority);
      } else if (!bootPair) {
      const matches = slabs.filter(slab => slab.id === allSlices[0].loadSlabId);
      if (matches.length !== 1 || matches[0].kind !== 'loader-dma') fail('shared auxiliary cross-chunk load slab is unsupported');
      const slab = matches[0];
      if (allSlices.some(slice => slice.placementKind !== 'non-descriptor-load-slab'
          || slice.loadSlabId !== slab.id || slice.overlayDescriptorId !== null || slice.overlaySection !== null
          || slice.romStart < slab.romStart || slice.romEndExclusive > slab.romEndExclusive
          || slice.bytes !== slice.romEndExclusive - slice.romStart
          || slice.bytes !== slice.vramEndExclusive - slice.vramStart
          || slice.vramStart !== slab.vramStart + slice.romStart - slab.romStart
          || slice.vramEndExclusive !== slab.vramStart + slice.romEndExclusive - slab.romStart)) {
        fail('shared auxiliary cross-chunk placement drift');
      }
      }
    }
    if (members.some(({ auxiliary }) => (
      auxiliary.outputSection !== first.outputSection
      || auxiliary.ownerPrimaryId !== first.ownerPrimaryId
      || auxiliary.ownerChunkIndex !== first.ownerChunkIndex
      || auxiliary.ownerSymbol !== first.ownerSymbol
      || auxiliary.ownerSymbolVram !== first.ownerSymbolVram
      || auxiliary.ownerSymbolInSlice !== first.ownerSymbolInSlice
      || auxiliary.ownerSymbolSection !== first.ownerSymbolSection
      || Boolean(auxiliary.ownerMultiSlice) !== Boolean(first.ownerMultiSlice)
      || auxiliary.ownerRowIndex !== first.ownerRowIndex
      || auxiliary.ownerSectionBytes !== first.ownerSectionBytes
      || auxiliary.ownerRomStartNumber !== first.ownerRomStartNumber
      || auxiliary.ownerRomEndNumber !== first.ownerRomEndNumber
      || auxiliary.ownerVramStartNumber !== first.ownerVramStartNumber
      || auxiliary.ownerVramEndNumber !== first.ownerVramEndNumber
      || auxiliary.ownerOriginalAssembly !== first.ownerOriginalAssembly
      || auxiliary.ownerOriginalAssemblySha256 !== first.ownerOriginalAssemblySha256
      || (auxiliary.alignment !== first.alignment && !(
        (isRodataLiteralsAuxiliary(auxiliary) || isRodataLiteralsAuxiliary(first))
        && [8, 16].includes(auxiliary.alignment) && [8, 16].includes(first.alignment)
      ))
      || (isRodataLiteralsAuxiliary(auxiliary) && (auxiliary.alignment !== 16 || auxiliary.vramStartNumber % 16 !== 0))
    ))) {
      fail(`shared auxiliary accepted-owner identity drift: ${first.outputSection}`);
    }
    const ownerGroupAlignment = Math.max(...members.map(({ auxiliary }) => auxiliary.alignment));
    members.sort((left, right) => (
      left.auxiliary.romStartNumber - right.auxiliary.romStartNumber
      || left.target.symbol.localeCompare(right.target.symbol)
    ));
    let romCursor = first.ownerRomStartNumber;
    let vramCursor = first.ownerVramStartNumber;
    const interiorSections = new Set();
    for (const [index, member] of members.entries()) {
      const { auxiliary } = member;
      const interior = auxiliary.preservedInteriorBefore;
      if (interior) {
        if (index === 0 || interiorSections.has(interior.inputSection)
            || interior.romStartNumber !== romCursor || interior.vramStartNumber !== vramCursor
            || interior.romEndNumber !== auxiliary.romStartNumber
            || interior.vramEndNumber !== auxiliary.vramStartNumber) {
          fail(`retained interior assembly coverage or ownership drift: ${first.outputSection}`);
        }
        interiorSections.add(interior.inputSection);
        romCursor = interior.romEndNumber;
        vramCursor = interior.vramEndNumber;
      }
      const prefixBytes = auxiliary.ownerPrefixBytes || 0;
      if (index === 0) {
        const prefixRomStart = prefixBytes > 0 ? auxiliary.ownerPrefixRomStartNumber : auxiliary.romStartNumber;
        const prefixRomEnd = prefixBytes > 0 ? auxiliary.ownerPrefixRomEndNumber : auxiliary.romStartNumber;
        const prefixVramStart = prefixBytes > 0 ? auxiliary.ownerPrefixVramStartNumber : auxiliary.vramStartNumber;
        const prefixVramEnd = prefixBytes > 0 ? auxiliary.ownerPrefixVramEndNumber : auxiliary.vramStartNumber;
        if (prefixRomStart !== romCursor || prefixVramStart !== vramCursor
            || prefixRomEnd - prefixRomStart !== prefixBytes
            || prefixVramEnd - prefixVramStart !== prefixBytes) {
          fail(`shared auxiliary retained prefix does not begin the accepted owner: ${first.outputSection}`);
        }
        romCursor = prefixRomEnd;
        vramCursor = prefixVramEnd;
      } else if (prefixBytes !== 0 || auxiliary.ownerPrefixSection) {
        fail(`noninitial shared auxiliary fragment owns an assembly prefix: ${first.outputSection}`);
      }
      if (auxiliary.romStartNumber !== romCursor || auxiliary.vramStartNumber !== vramCursor) {
        fail(`shared auxiliary fragments have a gap or overlap: ${first.outputSection}`);
      }
      if (index + 1 < members.length && auxiliary.ownerTailBytes !== 0) {
        fail(`nonfinal shared auxiliary fragment owns an assembly tail: ${first.outputSection}`);
      }
      auxiliary.ownerFragmentIndex = index;
      auxiliary.ownerFragmentCount = members.length;
      auxiliary.ownerGroupAlignment = ownerGroupAlignment;
      romCursor = auxiliary.romEndNumber;
      vramCursor = auxiliary.vramEndNumber;
    }
    const final = members[members.length - 1].auxiliary;
    if (final.ownerTailRomStartNumber !== romCursor
        || final.ownerTailVramStartNumber !== vramCursor
        || final.ownerTailRomEndNumber !== first.ownerRomEndNumber
        || final.ownerTailVramEndNumber !== first.ownerVramEndNumber
        || final.ownerTailBytes !== first.ownerRomEndNumber - romCursor) {
      fail(`shared auxiliary fragments and tail do not exactly cover accepted owner: ${first.outputSection}`);
    }
  }
  require("./compilation_groups").finishFragmentBindings(targets);
  require("./compilation_groups").finishSingleFragmentBindings(targets);
  return groups;
}

function assertEquivalent(symbol, field, derived, legacy) {
  const equivalent = sameJson(derived, legacy);
  if (!equivalent) fail(`active-target legacy-contract mismatch for ${symbol} field ${field}`);
  return { field, derived, legacy, equivalent };
}

// Compare a registered terminal composition with its frozen complete owner.
// The target itself remains the C body used by all compilation/link checks.
function legacyComparisonView(target, legacy, registry, baserom, assemblySource) {
  // Historical split-body records keep their original strict comparisons.
  // They never enter (or fall back from) this unsplit whole-owner path.
  if (!legacy || !target.row.retainedPadding || /[.]s[0-9]+$/.test(legacy.sectionName)) return { target, composition: null };
  const bad = message => fail('legacy retained-padding composition: ' + message);
  if (target.model.rows.find(row => row.index === target.row.index) !== target.row
      || target.rows.length !== 1 || target.rows[0] !== target.row || target.textOwners.length !== 1
      || target.multiOwner || target.multiOwnerContract || target.compilationGroupId || target.compilationGroup
      || target.relocationContractSource !== 'canonical' || target.auxiliarySections.length
      || target.auxiliaryProjection || target.atomicText || target.nativeTextTail) bad('unsupported producer mode');
  const bound = require('./logical_functions').assertRetainedPaddingProducer(
    registry, target.row, target.symbol, target.compilerTextFunctions);
  if (!bound || bound.record.edge !== 'terminal' || !sameJson(bound.registryIdentity, registry.identity)) bad('terminal registry authority');
  const row = target.row, body = bound.body, retained = bound.retained;
  // This is the unsplit branch of phase7_conventional.sectionName; baseline
  // tests bind it to every actual unsplit row instead of trusting legacy text.
  const sectionName = '.ob64.r' + String(row.index).padStart(4, '0');
  if (legacy.sectionName !== sectionName) bad('legacy owner is not unsplit');
  if (target.romStartNumber !== body.romStart || target.romEndNumber !== body.romEndExclusive
      || target.vramStartNumber !== body.vramStart || target.vramEndNumber !== body.vramEndExclusive
      || target.bytes !== body.bytes || target.sectionName !== body.sectionName
      || target.expectedTextSha256 !== sha256Buffer(baserom.subarray(body.romStart, body.romEndExclusive))) bad('selected body drift');
  const source = assemblySource(row.part.file, row.part.sha256);
  if (sha256Buffer(Buffer.from(source)) !== row.part.sha256) bad('original source identity');
  const words = source.split(/\r?\n/).filter(line => /^\s*\/\*\s*0x[0-9a-f]{8}\s+0x[0-9a-f]{8}\s+0x[0-9a-f]{8}\s*\*\/\s*\.word\s+/i.test(line))
    .map(line => Number(/\.word\s+(0x[0-9a-f]+)/i.exec(line)?.[1]));
  if (words.length * 4 !== row.bytes || words.some(word => !Number.isInteger(word))) bad('original word census');
  const original = Buffer.alloc(row.bytes); words.forEach((word, i) => original.writeUInt32BE(word >>> 0, i * 4));
  if (!original.equals(baserom.subarray(row.romStart, row.romEndExclusive))) bad('original whole-owner bytes');
  const interval = slice => ({ romStart: slice.romStart, romEndExclusive: slice.romEndExclusive,
    vramStart: slice.vramStart, vramEndExclusive: slice.vramEndExclusive, bytes: slice.bytes,
    sectionName: slice.sectionName, expectedSha256: sha256Buffer(baserom.subarray(slice.romStart, slice.romEndExclusive)) });
  const view = { ...target, romStartNumber: row.romStart, romEndNumber: row.romEndExclusive,
    vramStartNumber: body.vramStart, vramEndNumber: retained.vramEndExclusive,
    bytes: row.bytes, sectionName, expectedTextSha256: sha256Buffer(original) };
  return { target: view, composition: { kind: 'registered-terminal-complete-owner',
    registryIdentity: { ...bound.registryIdentity }, cutId: bound.record.id,
    originalOwner: { ...interval({ ...body, romStart: row.romStart, romEndExclusive: row.romEndExclusive,
      vramEndExclusive: retained.vramEndExclusive, bytes: row.bytes, sectionName }),
      originalAssembly: row.part.file, originalAssemblySha256: row.part.sha256 },
    body: interval(body), retainedAssembly: interval(retained) } };
}

function validateToolchainPin(pin, inputs) {
  if (!pin || typeof pin !== 'object' || Array.isArray(pin)
      || !sameJson(Object.keys(pin).sort(), ['buildProvenance', 'buildProvenanceSha256', 'manifest', 'manifestSha256'])
      || pin.manifest !== 'config/toolchain.json'
      || pin.buildProvenance !== 'config/gnu-binutils-2.6-build.json'
      || !/^[0-9A-F]{64}$/.test(pin.manifestSha256)
      || !/^[0-9A-F]{64}$/.test(pin.buildProvenanceSha256)
      || pin.manifestSha256 !== sha256File(TOOLCHAIN_CONFIG_PATH, inputs)
      || pin.buildProvenanceSha256 !== sha256File(TOOLCHAIN_BUILD_PATH, inputs)) {
    fail('GNU Binutils 2.6 toolchain pin drift');
  }
  return pin;
}

function loadActiveTargetModelInternal(options, deferFinish) {
  const inputs = options.inputs;
  const readJson = file => require('./phase7_conventional').readJson(file, inputs);
  const sha256File = file => require('./phase7_conventional').sha256File(file, inputs);
  const readPath = file => inputSet.resolve(inputs, file);
  const rowSymbolSourceCache = new Map();
  const model = loadAcceptedModel({ inputs, onAssemblySource(record) {
    const prior = rowSymbolSourceCache.get(record.relative);
    if (prior && (prior.file !== record.file || prior.bytes !== record.bytes || prior.sha256 !== record.sha256 || prior.text !== record.text)) fail('duplicate assembly observer identity drift');
    rowSymbolSourceCache.set(record.relative, record);
  } });
  completeAssemblySourceCensus(model, rowSymbolSourceCache);
  indexRowSymbols(model, rowSymbolSourceCache);
  const assemblySource = (relative, expectedSha256) => {
    const record = rowSymbolSourceCache.get(relative);
    if (!record || record.file !== resolveRelative(ROOT, relative, 'assembly source') || record.sha256 !== expectedSha256) fail('assembly source callback identity drift');
    return record.text;
  };
  const minimal = readJson(CONFIG_PATH);
  const linkage = readJson(LINKAGE_CONFIG_PATH);
  const multiOwnerConfig = readJson(MULTI_OWNER_CONFIG_PATH);
  const groupSupport = require('./compilation_groups');
  const groupConfig = readJson(groupSupport.CONFIG_PATH);
  const compilationGroups = groupSupport.registry(groupConfig, model.config.profile);
  for (const group of compilationGroups) inputSet.bind(group, inputs);
  const legacy = readJson(LEGACY_CONFIG_PATH);
  if (minimal.schemaVersion !== 3 || minimal.profile !== model.config.profile || !Array.isArray(minimal.targets) || minimal.targets.length === 0
      || !minimal.toolchain || typeof minimal.toolchain !== 'object') {
    fail('active target configuration schema or profile drift');
  }
  if (legacy.schemaVersion !== 2 || legacy.profile !== minimal.profile || !Array.isArray(legacy.targets)) {
    fail('legacy target compatibility configuration schema drift');
  }
  const reviewedLinkage = validateLinkageConfig(linkage, minimal.profile);
  const allowMissing = new Set((options.allowMissingRelocationContracts || []).map((symbol) => {
    if (typeof symbol !== 'string' || !SAFE_LINK_SYMBOL.test(symbol)) fail('invalid diff-only relocation-contract allowance');
    return symbol.toLowerCase();
  }));

  const phase6ManifestFile = resolveRelative(ROOT, legacy.compiler.manifest, 'compiler manifest');
  if (!fs.existsSync(readPath(phase6ManifestFile)) || sha256File(phase6ManifestFile) !== legacy.compiler.manifestSha256) {
    fail('accepted compiler manifest drift');
  }
  const phase6Manifest = readJson(phase6ManifestFile);
  if (phase6Manifest.schemaVersion !== 1
      || phase6Manifest.compiler.executableSha256 !== legacy.compiler.executableSha256
      || !sameJson(phase6Manifest.compiler.compileFlags, legacy.compiler.compileFlags)) {
    fail('matching compiler contract differs from the accepted reproduction contract');
  }
  const loadedCompilerProfiles = compilerProfiles.loadCompilerProfiles(legacy.compiler, {
    inputs,
    expectedProfile: minimal.profile,
  });
  const tuSupport = require('./translation_units');
  const tuConfig = readJson(tuSupport.CONFIG_PATH);
  const translationUnits = tuSupport.registry(tuConfig, model.config.profile, loadedCompilerProfiles);
  for (const unit of translationUnits) inputSet.bind(unit, inputs);

  const toolchainPin = validateToolchainPin(minimal.toolchain, inputs);
  const toolchainConfig = readJson(TOOLCHAIN_CONFIG_PATH);
  const toolchainBuild = readJson(TOOLCHAIN_BUILD_PATH);
  if (toolchainConfig.schemaVersion !== 2
      || toolchainConfig.sourceCommit !== '54514ded39ceb32165a125ddba04ca5b551773a2'
      || toolchainBuild.schemaVersion !== 1
      || toolchainBuild.source.commit !== toolchainConfig.sourceCommit
      || !sameJson(toolchainConfig.baselineAssemblerFlags, model.config.binutils.assemblerFlags)
      || !sameJson(toolchainConfig.compilerAssemblerFlags, model.config.binutils.compilerAssemblerFlags)
      || !sameJson(toolchainConfig.linkerFlags, model.config.binutils.linkerFlags)) {
    fail('GNU Binutils 2.6 production configuration drift');
  }
  const toolchain = {
    compilerManifestSha256: legacy.compiler.manifestSha256,
    compilerExecutableSha256: legacy.compiler.executableSha256,
    compileFlags: legacy.compiler.compileFlags,
    identity: {
      id: toolchainConfig.id,
      sourceCommit: toolchainConfig.sourceCommit,
      manifestPath: toolchainPin.manifest,
      manifestSha256: toolchainPin.manifestSha256,
      buildProvenancePath: toolchainPin.buildProvenance,
      buildProvenanceSha256: toolchainPin.buildProvenanceSha256,
      assemblerExecutableSha256: model.config.binutils.tools['mips-kmc-elf-as.exe'],
      assemblerFlags: model.config.binutils.compilerAssemblerFlags,
    },
  };

  const baseromFile = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
  if (!fs.existsSync(baseromFile) || fs.statSync(baseromFile).size !== model.config.rom.bytes || sha256File(baseromFile) !== model.config.rom.sha256) {
    fail('canonical normalized baserom is missing or has drifted; run node tools/verify_baserom.js');
  }
  const baserom = inputSet.read(inputs, baseromFile);
  const logicalSupport = require('./logical_functions');
  const logicalRegistry = logicalSupport.loadRegistry(model, baserom, undefined, assemblySource);
  const multiOwnerContracts = validateMultiOwnerConfig(
    multiOwnerConfig,
    minimal.profile,
    model,
    baserom,
    rowSymbolSourceCache,
    logicalRegistry,
  );
  const overlayConfig = readJson(path.join(ROOT, 'config', 'overlays', 'us_rev0.json'));
  const compatibility = [];
  const usedCanonicalContracts = new Set();
  const rawTuAuxiliaryContracts = new Map();
  const targets = minimal.targets.map((authoredEntry, targetIndex) => {
    const { group, translationUnit, entry, hasOwnerSymbol, compilerProfileId, ownerKey } = validateActiveTargetEntry(authoredEntry, targetIndex, compilationGroups, loadedCompilerProfiles, translationUnits);
    const compilerProfile = loadedCompilerProfiles.profilesById.get(compilerProfileId);
    if (!compilerProfile) fail(`active target compilerProfile could not be resolved: ${entry.symbol}`);
    const isNonDefaultProfile = compilerProfileId !== compilerProfiles.DEFAULT_PROFILE_ID;
    const legacyMatches = legacy.targets.filter((target) => target.symbol.toLowerCase() === ownerKey.toLowerCase());
    if (legacyMatches.length > 1) fail(`legacy compatibility target is ambiguous: ${entry.symbol}`);
    const legacyTarget = legacyMatches[0] || null;
    const canonicalTarget = reviewedLinkage.targets.get(entry.symbol.toLowerCase()) || null;
    if (canonicalTarget) usedCanonicalContracts.add(entry.symbol.toLowerCase());
    if (group && canonicalTarget) fail('group member cannot combine standalone linkage contracts');
    const relocationContract = group ? { expectedRelocations: [], compilerTextFunctions: [], auxiliarySections: [],
      source: 'compilation-group', canonicalLegacyEquivalent: null } : selectRelocationContract(
      entry.symbol,
      canonicalTarget,
      legacyTarget,
      allowMissing.has(entry.symbol.toLowerCase()),
    );
    const acceptedOwners = resolveAcceptedRows(model, ownerKey, multiOwnerContracts, rowSymbolSourceCache, logicalRegistry);
    const rows = acceptedOwners.rows;
    const row = rows[0];
    const owners = acceptedOwners.owners;
    if (rows.length === 0 || acceptedOwners.owners.length !== rows.length
        || rows.some((owner) => owner.inputKind !== 'tracked-assembly' || !owner.part
          || !Array.isArray(owner.slices))
        || owners.some((owner) => {
          const ownerSlice = owner.row.slices.find((candidate) => candidate.sectionName === owner.sectionName);
          return !ownerSlice || !ownerSlice.executable || ownerSlice.bytes !== owner.bytes
            || ownerSlice.romStart !== owner.romStartNumber || ownerSlice.romEndExclusive !== owner.romEndNumber
            || ownerSlice.vramStart !== owner.vramStartNumber || ownerSlice.vramEndExclusive !== owner.vramEndNumber;
        })) {
      fail(`active target is not an accepted executable assembly owner census: ${entry.symbol}`);
    }
    if (hasOwnerSymbol && entry.ownerSymbol !== row.part.name) {
      fail(`active target ownerSymbol must exactly match accepted owner part name: ${entry.symbol}`);
    }
    if (hasOwnerSymbol) {
      validateOwnerSymbolProducerMode(entry, row, acceptedOwners.contract, relocationContract);
    }
    if (row.retainedPadding && !acceptedOwners.contract && (group || relocationContract.nativeTextTail || relocationContract.atomicText
        || relocationContract.auxiliaryProjection)) fail('retained padding incompatible producer mode');
    if (isNonDefaultProfile && (group || acceptedOwners.contract || relocationContract.nativeTextTail
        || relocationContract.atomicText || relocationContract.auxiliaryProjection
        || relocationContract.retainedLiteralReferences)) {
      fail(`non-default compilerProfile is incompatible with coupled producer mode: ${entry.symbol}`);
    }
    if (relocationContract.compilerTextTrailingZeroBytes && !compilerProfiles.isDirectObjectProfile(compilerProfile)) {
      fail(`compilerTextTrailingZeroBytes requires an IDO direct-object compilerProfile: ${entry.symbol}`);
    }
    if (entry.reviewedPhysicalEntryOffset === true) {
      if (acceptedOwners.contract || row.retainedPadding || row.slices.length !== 1 || group
          || relocationContract.nativeTextTail || relocationContract.atomicText || relocationContract.auxiliaryProjection
          || !Number.isInteger(row.part.symbolByteOffset) || row.part.symbolByteOffset <= 0
          || row.part.symbolByteOffset >= row.bytes || row.part.symbolByteOffset % 4 !== 0
          || !baserom.subarray(row.romStart, row.romStart + row.part.symbolByteOffset).some((byte) => byte !== 0)) {
        fail(`active target reviewedPhysicalEntryOffset is invalid or unsupported: ${entry.symbol}`);
      }
    } else if (!row.retainedPadding && !acceptedOwners.contract && row.part.symbolByteOffset !== 0) {
      fail(`active target requires reviewedPhysicalEntryOffset for non-zero symbolByteOffset: ${entry.symbol}`);
    }
    const reviewedPhysicalEntryOffset = Boolean(entry.reviewedPhysicalEntryOffset || acceptedOwners.contract?.reviewedPhysicalEntryOffset);
    const firstOwner = owners[0];
    const lastOwner = owners[owners.length - 1];
    const slice = row.slices.find((candidate) => candidate.sectionName === firstOwner.sectionName);
    const lastRow = rows[rows.length - 1];
    const lastSlice = lastRow.slices.find((candidate) => candidate.sectionName === lastOwner.sectionName);
    const bytes = owners.reduce((sum, owner) => sum + owner.bytes, 0);
    for (const record of relocationContract.expectedRelocations) {
      if (Number.parseInt(record.offset.slice(2), 16) >= bytes) {
        fail(`relocation contract offset is outside target ${entry.symbol}: ${record.offset}`);
      }
    }
    const sourceFile = resolveRelative(ROOT, entry.source, 'target source');
    if (inputSet.isResearch(inputs)) inputs.declared(sourceFile);
    else if (!fs.existsSync(readPath(sourceFile)) || !fs.statSync(readPath(sourceFile)).isFile()) fail(`active target source is missing: ${entry.symbol}`);
    for (const owner of acceptedOwners.owners) {
      assemblySource(owner.originalAssembly, owner.originalAssemblySha256);
    }
    let descriptor = null;
    if (slice.overlayDescriptorId !== null) {
      descriptor = overlayConfig.descriptors.find((item) => item.id === slice.overlayDescriptorId);
      if (!descriptor) fail(`accepted overlay descriptor is missing: ${entry.symbol}`);
    }
    const expectedTextSha256 = sha256Buffer(baserom.subarray(firstOwner.romStartNumber, lastOwner.romEndNumber));
    const textOwners = acceptedOwners.owners.map((owner) => ({
      ...owner,
      expectedTextSha256: owner.expectedTextSha256
        || sha256Buffer(baserom.subarray(owner.romStartNumber, owner.romEndNumber)),
    }));
    const target = {
      ...(group ? { compilationGroupId: group.id } : {}),
      ...(translationUnit ? { translationUnitId: translationUnit.id } : {}),
      symbol: entry.symbol,
      ...(hasOwnerSymbol ? { ownerSymbol: entry.ownerSymbol } : {}),
      ...(reviewedPhysicalEntryOffset ? { reviewedPhysicalEntryOffset: true } : {}),
      ...(isNonDefaultProfile ? { compilerProfileId } : {}),
      compilerProfile,
      source: entry.source,
      targetIndex,
      primaryId: row.primaryId,
      rowIndex: row.index,
      chunkIndex: row.part.chunkIndex,
      originalAssembly: row.part.file,
      originalAssemblySha256: row.part.sha256,
      romStart: `0x${firstOwner.romStartNumber.toString(16).toUpperCase().padStart(8, '0')}`,
      romEndExclusive: `0x${lastOwner.romEndNumber.toString(16).toUpperCase().padStart(8, '0')}`,
      romStartNumber: firstOwner.romStartNumber,
      romEndNumber: lastOwner.romEndNumber,
      vramStart: `0x${slice.vramStart.toString(16).toUpperCase().padStart(8, '0')}`,
      vramEndExclusive: `0x${lastSlice.vramEndExclusive.toString(16).toUpperCase().padStart(8, '0')}`,
      vramStartNumber: slice.vramStart,
      vramEndNumber: lastSlice.vramEndExclusive,
      bytes,
      sectionName: slice.sectionName,
      textOwners,
      multiOwner: textOwners.length > 1,
      multiOwnerContract: acceptedOwners.contract,
      overlayDescriptorId: slice.overlayDescriptorId,
      descriptorRawSha256: descriptor ? descriptor.rawSha256 : null,
      expectedTextSha256,
      expectedRelocations: relocationContract.expectedRelocations,
      ...(relocationContract.retainedLiteralReferences ? { retainedLiteralReferences: relocationContract.retainedLiteralReferences } : {}),
      ...(relocationContract.compilerTextTrailingZeroBytes ? { compilerTextTrailingZeroBytes: relocationContract.compilerTextTrailingZeroBytes } : {}),
      nativeTextTail: relocationContract.nativeTextTail || null,
      compilerTextFunctionsExplicit: Boolean(relocationContract.nativeTextTail) || relocationContract.compilerTextFunctions.length > 0,
      compilerTextFunctions: [],
      auxiliarySections: [],
      ...(relocationContract.auxiliaryProjection ? { auxiliaryProjection: relocationContract.auxiliaryProjection } : {}),
      ...(relocationContract.atomicText ? { atomicText: relocationContract.atomicText } : {}),
      relocationContractSource: relocationContract.source,
      legacyAncillaryRelocations: legacyTarget ? (legacyTarget.expectedRelocations || []).filter((record) => record.section === '.rel.pdr') : [],
      sourceSha256: inputSet.isResearch(inputs) ? inputs.declared(sourceFile).sha256 : sha256File(sourceFile),
      descriptor,
      model,
      row,
      rows,
    };
    target.compilerTextFunctions = resolveCompilerTextFunctions(
      target,
      relocationContract.compilerTextFunctions,
    );
    if (target.compilerTextTrailingZeroBytes && baserom.subarray(firstOwner.romStartNumber + target.compilerTextFunctions[0].bytes, firstOwner.romEndNumber).some((byte) => byte !== 0)) {
      fail(`compilerTextTrailingZeroBytes retail ROM bytes are nonzero: ${entry.symbol}`);
    }
    logicalSupport.assertActivationCompatible(logicalRegistry, ownerKey, rows, target.compilerTextFunctions, assemblySource, entry.symbol, Boolean(target.reviewedPhysicalEntryOffset), target.textOwners, target.compilerTextTrailingZeroBytes || 0, { deferTuAlignmentCheck: Boolean(target.translationUnitId), requireLogicalPartition: target.auxiliaryProjection?.schemaVersion === 3 });
    if (target.atomicText) require('./atomic_owner_union').bind(target, logicalRegistry);
    if (target.compilerTextFunctions.some(fn => fn.entryEvidence === 'reviewed-local-body' || (fn.entryEvidence === 'fixed-address-call' && fn.binding === 'GLOBAL'))) {
      target.reviewedLocalBodyRegistryIdentity = { ...logicalRegistry.identity };
    }
    if (target.translationUnitId) {
      rawTuAuxiliaryContracts.set(target, relocationContract.auxiliarySections);
    } else {
      target.auxiliarySections = resolveAuxiliarySectionContracts(
        model,
        baserom,
        target,
        relocationContract.auxiliarySections,
      );
      validateRetainedAuxiliaryComposition(target);
    }
    if (target.auxiliaryProjection && !auxiliaryProjection.occurrenceMode(target.auxiliaryProjection)) target.auxiliaryProjectionRetained = auxiliaryProjection.retainedBindings(target, model, baserom, assemblySource);
    const legacyView = legacyComparisonView(target, legacyTarget, logicalRegistry, baserom, assemblySource);
    const comparisons = legacyTarget ? [
      assertEquivalent(entry.symbol, 'primaryId', legacyView.target.primaryId, legacyTarget.primaryId),
      assertEquivalent(entry.symbol, 'rowIndex', legacyView.target.rowIndex, legacyTarget.rowIndex),
      assertEquivalent(entry.symbol, 'chunkIndex', legacyView.target.chunkIndex, legacyTarget.chunkIndex),
      assertEquivalent(entry.symbol, 'originalAssembly', legacyView.target.originalAssembly, legacyTarget.originalAssembly),
      assertEquivalent(entry.symbol, 'originalAssemblySha256', legacyView.target.originalAssemblySha256, legacyTarget.originalAssemblySha256),
      assertEquivalent(entry.symbol, 'romStart', legacyView.target.romStartNumber, parseNumber(legacyTarget.romStart, 'legacy ROM start')),
      assertEquivalent(entry.symbol, 'romEndExclusive', legacyView.target.romEndNumber, parseNumber(legacyTarget.romEndExclusive, 'legacy ROM end')),
      assertEquivalent(entry.symbol, 'vramStart', legacyView.target.vramStartNumber, parseNumber(legacyTarget.vramStart, 'legacy VRAM start')),
      assertEquivalent(entry.symbol, 'bytes', legacyView.target.bytes, legacyTarget.bytes),
      assertEquivalent(entry.symbol, 'sectionName', legacyView.target.sectionName, legacyTarget.sectionName),
      assertEquivalent(entry.symbol, 'overlayDescriptorId', legacyView.target.overlayDescriptorId, legacyTarget.overlayDescriptorId),
      assertEquivalent(entry.symbol, 'descriptorRawSha256', legacyView.target.descriptorRawSha256, legacyTarget.descriptorRawSha256),
      assertEquivalent(entry.symbol, 'expectedTextSha256', legacyView.target.expectedTextSha256, legacyTarget.expectedTextSha256),
    ] : [];
    compatibility.push({
      symbol: entry.symbol,
      legacyRecord: Boolean(legacyTarget),
      ...(legacyView.composition ? { legacyOwnerComposition: legacyView.composition } : {}),
      comparisons,
      sourceHashAtMigrationEquivalent: legacyTarget ? target.sourceSha256 === legacyTarget.sourceSha256 : null,
      relocationContractSource: relocationContract.source,
      canonicalLegacyEquivalent: relocationContract.canonicalLegacyEquivalent,
      relocationComparison: relocationContract.source === 'canonical'
        ? 'canonical-reviewed-contract'
        : relocationContract.source === 'legacy-compatibility'
          ? 'legacy-load-relevant-contract-retained'
          : 'missing-contract-allowed-for-selected-diff-only',
      relocationDerivationLimit: legacyTarget ? 'accepted .word assembly owners emit no ELF relocation records' : null,
      retainedBridgeFields: legacyTarget
        ? ['compiler', ...(relocationContract.source === 'legacy-compatibility' ? ['expectedRelocations'] : []), 'ancillaryPdrRelocations']
        : ['compiler'],
      retiredPins: ['sourceSha256', 'expectedObjectTextSha256'],
    });
    return target;
  });

  logicalSupport.bindPhysicalInterfaces(targets, logicalRegistry, reviewedLinkage.linkSymbols);
  let boundTranslationUnits;
  canonicalLoaderAuth.set(model, { baserom, inputs });
  try {
    groupSupport.bind(compilationGroups, targets, { model, baserom, logicalRegistry, linkSymbols: reviewedLinkage.linkSymbols });
    boundTranslationUnits = tuSupport.bind(translationUnits, targets, {
      model,
      baserom,
      logicalRegistry,
      linkSymbols: reviewedLinkage.linkSymbols,
      unitLinkage: reviewedLinkage.units,
      compilationGroups,
      rawAuxiliaryContracts: rawTuAuxiliaryContracts,
    });
  } finally {
    canonicalLoaderAuth.delete(model);
  }
  const boundTuById = new Map(boundTranslationUnits.map((tu) => [tu.id, tu]));
  for (const [tuId, unitContract] of (reviewedLinkage.units || new Map()).entries()) {
    const tu = boundTuById.get(tuId);
    if (!tu) fail(`matching-C linkage unit contract has no active translation unit: ${tuId}`);
    if (unitContract.rodataRelocations && tu.rodataOwners.length === 0) {
      fail(`matching-C linkage unit rodataRelocations requires rodataOwners: ${tuId}`);
    }
    if (unitContract.dataRelocations && tu.dataOwners.length === 0) {
      fail(`matching-C linkage unit dataRelocations requires dataOwners: ${tuId}`);
    }
  }
  require('./atomic_owner_union').assertCensus(targets);
  require('./atomic_owner_union').outputModel(model, targets);
  if (compilationGroups.length) {
    const paths = [...new Set(targets.filter(target => (target.nativeTextTail && !target.translationUnit) || target.compilationGroup).map(target => groupSupport.objectPath(target)))];
    for (const target of targets) target.nativeEmptyBssObjects = paths;
  }

  validateNoActiveLinkSymbolShadows(targets, reviewedLinkage.linkSymbols, assemblySource, boundTranslationUnits);
  validateLegacyLinkSymbols({
    legacyTargets: legacy.targets,
    reviewedLinkage,
    targets,
    boundTranslationUnits,
    model,
  });

  for (const key of reviewedLinkage.targets.keys()) {
    if (!usedCanonicalContracts.has(key)) fail(`matching-C linkage contract has no active target: ${reviewedLinkage.targets.get(key).symbol}`);
  }

  const rows = new Set();
  const symbols = new Set();
  const ownerSymbols = new Set();
  const textSections = new Set();
  for (const target of targets) {
    const symKey = target.symbol.toLowerCase();
    if (symbols.has(symKey) || ownerSymbols.has(symKey)) fail('active target list contains duplicate symbols');
    symbols.add(symKey);
    if (target.ownerSymbol) {
      const ownerSymKey = target.ownerSymbol.toLowerCase();
      if (symbols.has(ownerSymKey) || ownerSymbols.has(ownerSymKey)) fail('active target list contains duplicate or colliding ownerSymbol');
      ownerSymbols.add(ownerSymKey);
    }
    for (const owner of target.textOwners) {
      if (textSections.has(owner.sectionName)) {
        fail('active target list contains duplicate or ambiguous text owners');
      }
      rows.add(owner.rowIndex);
      textSections.add(owner.sectionName);
    }
    for (const auxiliary of target.auxiliarySections) {
      if (textSections.has(auxiliary.outputSection)) {
        fail(`active auxiliary-section ownership collision: ${target.symbol} ${auxiliary.outputSection}`);
      }
    }
  }
  validateAuxiliaryOwnerGroups(targets, model);
  for (const target of targets) {
    if (auxiliaryProjection.occurrenceMode(target.auxiliaryProjection)) {
      target.auxiliaryProjectionRetained = auxiliaryProjection.retainedBindings(target, model, baserom, assemblySource);
    }
  }
  for (const target of targets) literals.bind(target, targets, model, baserom, assemblySource);
  require("./compilation_groups").finishLiteralRunBindings(targets);
  literals.bindGroups(targets,model,baserom,assemblySource);
  const literalIntervals = [...targets.filter(t => t.retainedLiteralReferences).map(t => t.retainedLiteralReferences),...[...new Set(targets.map(t=>t.compilationGroup).filter(g=>g?.retainedLiteralReferences))].map(g=>g.retainedLiteralReferences)].sort((a,b) => a.romStart-b.romStart);
  for (let i=1;i<literalIntervals.length;i++) if(literalIntervals[i].romStart < literalIntervals[i-1].romStart+literalIntervals[i-1].bytes) fail('overlapping retained literal bindings');
  auxiliaryProjection.validateCensus(targets, assemblySource);
  const phase8 = {
    config: { ...minimal, compiler: legacy.compiler },
    compilerProfiles: loadedCompilerProfiles,
    compilerProfilesConfigIdentity: loadedCompilerProfiles.configIdentity,
    compilerProfileManifestIdentities: loadedCompilerProfiles.manifestIdentities,
    compatibility,
    descriptors: targets.map((target) => target.descriptor).filter(Boolean),
    toolchain,
    legacyConfig: legacy,
    linkageConfig: reviewedLinkage.config,
    linkageConfigIdentity: {
      path: path.relative(ROOT, LINKAGE_CONFIG_PATH).replace(/\\/g, '/'),
      bytes: fs.statSync(readPath(LINKAGE_CONFIG_PATH)).size,
      sha256: sha256File(LINKAGE_CONFIG_PATH),
    },
    multiOwnerConfig,
    compilationGroups,
    translationUnits: boundTranslationUnits,
    logicalFunctionConfigIdentity: logicalRegistry.identity,
    groupConfigIdentity: { path: path.relative(ROOT, groupSupport.CONFIG_PATH).replace(/\\/g, '/'),
      bytes: fs.statSync(readPath(groupSupport.CONFIG_PATH)).size, sha256: sha256File(groupSupport.CONFIG_PATH) },
    translationUnitsConfigIdentity: { path: path.relative(ROOT, tuSupport.CONFIG_PATH).replace(/\\/g, '/'),
      bytes: fs.statSync(readPath(tuSupport.CONFIG_PATH)).size, sha256: sha256File(tuSupport.CONFIG_PATH) },
    multiOwnerConfigIdentity: {
      path: path.relative(ROOT, MULTI_OWNER_CONFIG_PATH).replace(/\\/g, '/'),
      bytes: fs.statSync(readPath(MULTI_OWNER_CONFIG_PATH)).size,
      sha256: sha256File(MULTI_OWNER_CONFIG_PATH),
    },
    multiOwnerContracts,
    linkSymbols: reviewedLinkage.linkSymbols,
    minimalConfig: minimal,
    model,
    phase6Manifest,
    targets,
    target: targets[0],
  };
  inputSet.bind(phase8, inputs);
  for (const target of targets) inputSet.bind(target, inputs);
  multiOwnerInterfaceOrigins.set(phase8, { targets, model, contracts: multiOwnerContracts,
    identity: phase8.multiOwnerConfigIdentity, linkSymbols: phase8.linkSymbols });
  logicalSupport.bindMultiOwnerPhysicalInterfaces(phase8);
  fixedEntryBindingOrigins.set(phase8, { registry: logicalRegistry, targets, model, linkSymbols: reviewedLinkage.linkSymbols });
  logicalSupport.bindFixedEntryInterfaces(phase8,logicalRegistry,assemblySource);
  preparedModelSources.set(phase8, { model, cache: rowSymbolSourceCache,
    modelSha256: sha256Buffer(Buffer.from(JSON.stringify(model))) });
  modelActiveTargets.set(model, targets);
  workbenchViews.set(phase8, { model, baserom, registry: logicalRegistry });
  if (!deferFinish) finishActiveTargetModelSources(phase8);
  return phase8;
}

function validateLegacyLinkSymbols({ legacyTargets, reviewedLinkage, targets, boundTranslationUnits, model }) {
  const activeTargetBySymbol = new Map(targets.map((target) => [target.symbol, target]));
  const activeTargetRows = new Set(targets.map((target) => target.rowIndex));
  const trackedAsmExportVrams = new Set();
  for (const row of model.rows || []) {
    if (activeTargetRows.has(row.index)) continue;
    if (row.ownerKind === 'tracked-assembly-part'
        && row.primaryClass === 'code'
        && row.part && row.part.hasOwnerLabel
        && Array.isArray(row.slices) && row.slices.length === 1) {
      trackedAsmExportVrams.add(row.slices[0].vramStart + (row.part.symbolByteOffset || 0));
    }
  }
  const activeExportVramBySymbol = new Map();
  const activeExportVrams = new Set();
  for (const target of targets) {
    const fns = (target.compilerTextFunctions && target.compilerTextFunctions.length)
      ? target.compilerTextFunctions
      : [{ symbol: target.symbol, binding: target.isLocalFunction ? 'LOCAL' : 'GLOBAL', offsetNumber: 0 }];
    for (const fn of fns) {
      if (fn.binding === 'GLOBAL') {
        const vram = target.vramStartNumber + fn.offsetNumber;
        activeExportVramBySymbol.set(fn.symbol, vram);
        activeExportVrams.add(vram);
      }
    }
  }
  const canonicalLinkSymbolVrams = new Set(
    Object.entries(reviewedLinkage.linkSymbols).map(([name, addr]) => parseNumber(addr, `canonical link symbol ${name}`)),
  );
  const referencedRelocSymbols = new Set();
  for (const t of targets) {
    for (const rel of t.expectedRelocations || []) referencedRelocSymbols.add(rel.symbol);
    for (const aux of t.auxiliarySections || []) {
      for (const rel of aux.expectedRelocations || []) referencedRelocSymbols.add(rel.symbol);
    }
    for (const rel of t.compilationGroup?.relocations || []) referencedRelocSymbols.add(rel.symbol);
    for (const sec of t.compilationGroup?.auxiliary?.sections || []) {
      for (const rel of sec.expectedRelocations || []) referencedRelocSymbols.add(rel.symbol);
    }
  }
  for (const u of (reviewedLinkage.units || new Map()).values()) {
    for (const rel of u.dataRelocations || []) referencedRelocSymbols.add(rel.symbol);
    for (const rel of u.rodataRelocations || []) referencedRelocSymbols.add(rel.symbol);
  }
  const activeTuDataBySymbol = new Map();
  const activeTuDataRanges = [];
  for (const tu of boundTranslationUnits || []) {
    for (const sym of tu.rodataSymbols || []) {
      if (!sym.local) activeTuDataBySymbol.set(sym.symbol, tu.rodataVramStart + sym.offset);
    }
    for (const sym of tu.dataSymbols || []) {
      if (!sym.local) activeTuDataBySymbol.set(sym.symbol, tu.dataVramStart + sym.offset);
    }
    for (const owner of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
      activeTuDataRanges.push({ tuId: tu.id, vramStart: owner.vramStartNumber, vramEndExclusive: owner.vramEndNumber });
    }
    if (tu.bssContract) {
      if (tu.bssContract.staticBaseNumber !== null) {
        activeTuDataRanges.push({
          tuId: tu.id,
          vramStart: tu.bssContract.staticBaseNumber,
          vramEndExclusive: tu.bssContract.staticBaseNumber + tu.bssContract.staticBytes,
        });
      }
      for (const spec of tu.bssContract.commonSymbols || []) {
        activeTuDataBySymbol.set(spec.symbol, spec.vramNumber);
        activeTuDataRanges.push({
          tuId: tu.id,
          vramStart: spec.vramNumber,
          vramEndExclusive: spec.vramNumber + spec.bytes,
        });
      }
    }
  }
  for (const legacyTarget of legacyTargets) {
    for (const [symbol, address] of Object.entries(legacyTarget.linkSymbols || {})) {
      const expectedAddress = parseNumber(address, `legacy link symbol ${symbol}`);
      if (Object.prototype.hasOwnProperty.call(reviewedLinkage.linkSymbols, symbol)) {
        if (parseNumber(reviewedLinkage.linkSymbols[symbol], `canonical link symbol ${symbol}`) !== expectedAddress) {
          fail(`canonical/legacy link symbol mismatch: ${symbol}`);
        }
      } else {
        const activeOwner = activeTargetBySymbol.get(symbol);
        const activeExportVram = activeExportVramBySymbol.get(symbol);
        const activeDataVram = activeTuDataBySymbol.get(symbol);
        const owningRange = activeTuDataRanges.find((r) => expectedAddress >= r.vramStart && expectedAddress < r.vramEndExclusive);
        const retiredIntoTu = Boolean(owningRange) && !targets.some((t) => (
          t.translationUnit?.id !== owningRange.tuId
          && (t.expectedRelocations || []).some((rel) => rel.symbol === symbol)
        ));
        const legacyActiveOwner = activeTargetBySymbol.get(legacyTarget.symbol);
        const retiredIntoOwnText = !referencedRelocSymbols.has(symbol)
          && Boolean(legacyActiveOwner)
          && legacyActiveOwner.rowIndex === legacyTarget.rowIndex
          && expectedAddress >= legacyActiveOwner.vramStartNumber
          && expectedAddress < legacyActiveOwner.vramStartNumber + legacyActiveOwner.bytes;
        const retiredAlias = !referencedRelocSymbols.has(symbol)
          && (activeExportVrams.has(expectedAddress)
              || trackedAsmExportVrams.has(expectedAddress)
              || canonicalLinkSymbolVrams.has(expectedAddress));
        if ((!activeOwner || activeOwner.vramStartNumber !== expectedAddress)
            && activeExportVram !== expectedAddress
            && activeDataVram !== expectedAddress
            && !retiredIntoTu
            && !retiredIntoOwnText
            && !retiredAlias) {
          fail(`canonical/legacy link symbol mismatch: ${symbol}`);
        }
      }
    }
  }
}

function loadActiveTargetModel(options = {}) { inputSet.assertProduction(options.inputs); return loadActiveTargetModelInternal(options, false); }
function loadActiveTargetModelForResearch(options = {}) {
  if (!inputSet.isResearch(options.inputs)) fail("research model requires private research input context");
  return loadActiveTargetModelInternal(options, false);
}
// Preparation-only API: the caller MUST consume finishActiveTargetModelSources
// before using this model as authenticated context. Other callers use the loader above.
function loadActiveTargetModelForContext(options = {}) { inputSet.assertProduction(options.inputs); return loadActiveTargetModelInternal(options, true); }

const modelActiveTargets = new WeakMap();
function activeTargetsForModel(model) {
  return model && modelActiveTargets.get(model) || null;
}

module.exports = {
  activeTargetsForModel,
  workbenchView, loadActiveTargetModelForResearch,
  consumeFixedEntryBindingOrigin, consumeMultiOwnerInterfaceBindingOrigin, hasCanonicalLoaderProvenance,
  legacyComparisonView,
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  LEGACY_CONFIG_PATH,
  MULTI_OWNER_CONFIG_PATH,
  TOOLCHAIN_CONFIG_PATH,
  TOOLCHAIN_BUILD_PATH,
  loadActiveTargetModel,
  loadActiveTargetModelForContext,
  finishActiveTargetModelSources,
  assemblySymbolNames,
  auxiliaryInputSection,
  isMixedAuxiliary,
  isRodataLiteralsAuxiliary,
  compilerOccurrencePaddingBytes,
  normalizeAuxiliaryRelocationRecords,
  normalizeAuxiliarySectionContracts,
  normalizeCompilerTextFunctions,
  normalizeRelocationRecords,
  normalizeTuDataRelocationRecords,
  parseNumber,
  resolveAcceptedRow,
  resolveAcceptedRows,
  resolveAuxiliarySectionContracts,
  resolveCompilerTextFunctions,
  safeRelative,
  selectRelocationContract,
  validateLinkageConfig,
  validateAuxiliaryOwnerGroups,
  validateRetainedAuxiliaryComposition,
  validateActiveTargetEntry,
  validateOwnerSymbolProducerMode,
  validateMultiOwnerConfig,
  validateLegacyLinkSymbols,
  validateNoActiveLinkSymbolShadows,
  validateToolchainPin,
  verifyRowSymbolSourceCache,
};



