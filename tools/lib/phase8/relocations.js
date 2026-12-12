'use strict';

const textContract = require('../text_contract');
const auxiliaryProjection = require('../auxiliary_projection');
const compilationGroups = require('../compilation_groups');
const atomic = require('../atomic_owner_union');
const { elfSectionBytes, fail, hex } = require('../phase7_conventional');
const { auxiliaryInputSection } = require('../active_targets');

function rawRelocationRecords(elf) {
  const typeNames = {
    2: 'R_MIPS_32',
    4: 'R_MIPS_26',
    5: 'R_MIPS_HI16',
    6: 'R_MIPS_LO16',
  };
  const symbolTables = new Map();
  for (const symbol of elf.symbols) {
    if (!Number.isInteger(symbol.symbolTableIndex) || !Number.isInteger(symbol.symbolIndex)) continue;
    if (!symbolTables.has(symbol.symbolTableIndex)) symbolTables.set(symbol.symbolTableIndex, new Map());
    symbolTables.get(symbol.symbolTableIndex).set(symbol.symbolIndex, symbol);
  }
  const records = [];
  for (const section of elf.sections.filter((candidate) => candidate.type === 9)) {
    if (section.entrySize !== 8 || section.offset + section.size > elf.buffer.length) fail('ELF relocation section is invalid: ' + section.name);
    const symbols = symbolTables.get(section.link);
    if (!symbols) fail('ELF relocation symbol table is missing: ' + section.name);
    const count = section.size / section.entrySize;
    for (let index = 0; index < count; index += 1) {
      const offset = section.offset + index * section.entrySize;
      const relocationOffset = elf.buffer.readUInt32BE(offset);
      const info = elf.buffer.readUInt32BE(offset + 4);
      const symbol = symbols.get(info >>> 8);
      const type = typeNames[info & 0xff];
      if (!symbol || type === undefined) fail('unsupported ELF relocation entry: ' + section.name);
      records.push({
        offset: hex(relocationOffset),
        type,
        symbol: symbol.name,
        symbolSectionIndex: symbol.sectionIndex,
        symbolType: symbol.symbolType,
        symbolValue: symbol.value,
        section: section.name,
      });
    }
  }
  return records;
}

function sortRelocationRecords(records) {
  return records.sort((left, right) => {
    const leftRank = left.section === '.rel.text' ? 0 : 1;
    const rightRank = right.section === '.rel.text' ? 0 : 1;
    if (leftRank !== rightRank) return leftRank - rightRank;
    return Number.parseInt(left.offset.slice(2), 16) - Number.parseInt(right.offset.slice(2), 16);
  });
}

function relocationRecords(elf, target) {
  auxiliaryProjection.validateOccurrenceObject(elf,target);
  if (target.compilationGroup) return compilationGroups.memberRelocations(target, elf);
  const owners = atomic.objectOwners(target);
  const targetSections = owners.map((owner) => {
    const matches = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (matches.length !== 1) fail('target relocation section owner drift: ' + target.symbol + ' ' + owner.sectionName);
    return { owner, section: matches[0], bytes: target.translationUnit ? Buffer.from(elfSectionBytes(elf, matches[0])) : null };
  });
  const targetBySectionIndex = new Map(targetSections.map((record) => [record.section.index, record.owner]));
  const bytesByRelSection = new Map(targetSections.map((record) => ['.rel' + textContract.inputSection(target, record.owner.sectionName), record.bytes]));
  let tuFirstSectionIndex = null;
  let tuFirstRodataIndex = null;
  let tuFirstDataIndex = null;
  let tuBssIndex = null;
  let tuBssStaticBase = null;
  if (target.translationUnit) {
    const tu = target.translationUnit;
    const tuFirstName = tu.owners[0].sectionName;
    const tuFirstMatches = elf.sections.filter((section) => section.name === tuFirstName);
    if (tuFirstMatches.length !== 1) fail('TU first text section drift: ' + target.symbol + ' ' + tuFirstName);
    tuFirstSectionIndex = tuFirstMatches[0].index;
    if (Array.isArray(tu.rodataOwners) && tu.rodataOwners.length > 0) {
      const roMatches = elf.sections.filter((section) => section.name === tu.rodataOwners[0].sectionName);
      if (roMatches.length !== 1) fail('TU first rodata section drift: ' + target.symbol);
      tuFirstRodataIndex = roMatches[0].index;
    }
    if (Array.isArray(tu.dataOwners) && tu.dataOwners.length > 0) {
      const dataMatches = elf.sections.filter((section) => section.name === tu.dataOwners[0].sectionName);
      if (dataMatches.length !== 1) fail('TU first data section drift: ' + target.symbol);
      tuFirstDataIndex = dataMatches[0].index;
    }
    if (tu.bssContract && tu.bssContract.staticBaseNumber !== null) {
      tuBssStaticBase = tu.bssContract.staticBaseNumber;
      const bssMatches = elf.sections.filter((section) => section.name === '.bss' && section.size > 0);
      if (bssMatches.length === 1) tuBssIndex = bssMatches[0].index;
    }
  }
  const compilerTextFunctions = Array.isArray(target.compilerTextFunctions)
    ? target.compilerTextFunctions
    : [{ symbol: target.symbol, offsetNumber: 0 }];
  const auxiliaryBySectionIndex = new Map();
  for (const auxiliary of target.auxiliarySections || []) {
    const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
    if (sections.length !== 1) fail('auxiliary relocation section owner drift: ' + target.symbol);
    auxiliaryBySectionIndex.set(sections[0].index, auxiliary);
  }
  const relocationOwners = new Map(owners.map((owner) => ['.rel' + textContract.inputSection(target, owner.sectionName), owner]));
  const records = rawRelocationRecords(elf)
    .filter((record) => relocationOwners.has(record.section))
    .map((record) => {
      const relocationOwner = relocationOwners.get(record.section);
      const relOffset = Number.parseInt(record.offset.slice(2), 16);
      let symbol = record.symbol;
      let addend;
      const contractedFunction = compilerTextFunctions.find((entry) => entry.symbol === record.symbol);
      if (target.translationUnit && record.symbolType === 3 && record.symbolValue === 0
          && record.symbolSectionIndex === tuFirstSectionIndex) {
        symbol = '.text';
        if (record.type === 'R_MIPS_26') {
          const ownerBytes = bytesByRelSection.get(record.section);
          if (!ownerBytes || relOffset + 4 > ownerBytes.length) fail('TU relocation word out of bounds: ' + target.symbol);
          addend = hex((ownerBytes.readUInt32BE(relOffset) & 0x03FFFFFF) * 4);
        }
      } else if ((contractedFunction
            && record.symbolType === 2
            && targetBySectionIndex.has(record.symbolSectionIndex)
            && record.symbolValue + targetBySectionIndex.get(record.symbolSectionIndex).logicalOffset
              === contractedFunction.offsetNumber)
          || (record.symbolType === 3 && targetBySectionIndex.has(record.symbolSectionIndex) && record.symbolValue === 0)) {
        symbol = '.text';
        if (target.translationUnit && record.type === 'R_MIPS_26') {
          const ownerBytes = bytesByRelSection.get(record.section);
          if (!ownerBytes || relOffset + 4 > ownerBytes.length) fail('TU relocation word out of bounds: ' + target.symbol);
          addend = hex(contractedFunction
            ? target.tuOffset + contractedFunction.offsetNumber
            : (ownerBytes.readUInt32BE(relOffset) & 0x03FFFFFF) * 4);
        }
      } else if (record.symbolType === 3
          && record.symbolValue === 0
          && tuFirstRodataIndex !== null
          && record.symbolSectionIndex === tuFirstRodataIndex) {
        symbol = '.rodata';
      } else if (record.symbolType === 3
          && record.symbolValue === 0
          && tuFirstDataIndex !== null
          && record.symbolSectionIndex === tuFirstDataIndex) {
        symbol = '.data';
      } else if ((record.symbolType === 3
            && record.symbolValue === 0
            && tuBssIndex !== null
            && record.symbolSectionIndex === tuBssIndex)
          || (tuBssStaticBase !== null
            && record.symbol === ''
            && record.symbolType === 0
            && record.symbolSectionIndex === 0xfff1
            && record.symbolValue === tuBssStaticBase)) {
        symbol = '.bss';
      } else if (record.symbolType === 3
          && record.symbolValue === 0
          && auxiliaryBySectionIndex.has(record.symbolSectionIndex)) {
        symbol = auxiliaryBySectionIndex.get(record.symbolSectionIndex).compilerSection;
      }
      return {
        offset: hex(relOffset + relocationOwner.logicalOffset),
        type: record.type,
        symbol,
        ...(addend !== undefined ? { addend } : {}),
        section: '.rel.text',
      };
    });
  return sortRelocationRecords(records);
}

function auxiliaryRelocationRecords(elf, target, auxiliary) {
  const auxiliaryTextOwners = compilationGroups.readonlyProducer(target.compilationGroup)
    ? target.compilationGroup.owners.map(owner => ({ ...owner, logicalOffset: owner.groupOffset }))
    : target.translationUnit
      ? target.translationUnit.owners.map(owner => ({ ...owner, logicalOffset: owner.tuOffset }))
      : atomic.objectOwners(target);
  const targetSections = auxiliaryTextOwners.map((owner) => {
    const matches = elf.sections.filter((section) => section.name === owner.sectionName);
    if (matches.length !== 1) return null;
    return { owner, section: matches[0] };
  });
  const inputSection = auxiliaryInputSection(auxiliary);
  const auxiliarySections = elf.sections.filter((section) => section.name === inputSection);
  if (targetSections.some((record) => !record) || auxiliarySections.length !== 1) {
    fail('auxiliary relocation owner drift: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const targetBySectionIndex = new Map(targetSections.map((record) => [record.section.index, record.owner]));
  const auxiliarySection = auxiliarySections[0];
  const auxiliaryBytes = Buffer.from(elfSectionBytes(elf, auxiliarySection));
  const records = rawRelocationRecords(elf)
    .filter((record) => record.section === '.rel' + inputSection)
    .map((record) => {
      const offset = Number.parseInt(record.offset.slice(2), 16);
      const isEntry = auxiliary.contiguousSplitOccurrences
        ? auxiliary.contiguousSplitOccurrences.some((occurrence) => offset >= occurrence.offsetNumber
          && offset + 4 <= occurrence.endOffsetNumber)
        : auxiliary.compilerOccurrences
          ? auxiliary.compilerOccurrences.some((occurrence) => offset >= occurrence.offsetNumber
            && offset + 4 <= occurrence.endOffsetNumber)
          : offset + 4 <= auxiliary.entryBytes;
      if (offset < 0 || !isEntry || offset + 4 > auxiliaryBytes.length || offset % 4 !== 0
          || record.type !== 'R_MIPS_32'
          || record.symbolType !== 3
          || !targetBySectionIndex.has(record.symbolSectionIndex)
          || record.symbolValue !== 0) {
        fail('auxiliary local-label relocation drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      return {
        offset: record.offset,
        type: record.type,
        symbol: '.text',
        addend: hex(auxiliaryBytes.readUInt32BE(offset) + targetBySectionIndex.get(record.symbolSectionIndex).logicalOffset),
        section: '.rel.rodata',
      };
    });
  return records.sort((left, right) => (
    Number.parseInt(left.offset.slice(2), 16) - Number.parseInt(right.offset.slice(2), 16)
  ));
}

function tuDataRelocationRecords(elf, tu, kind) {
  if (kind !== 'rodata' && kind !== 'data') fail('tuDataRelocationRecords requires rodata or data kind');
  const owners = kind === 'rodata' ? (tu.rodataOwners || []) : (tu.dataOwners || []);
  const expectedRelSection = kind === 'rodata' ? '.rel.rodata' : '.rel.data';
  if (owners.length === 0) return [];
  const sectionIdxOf = (name, label) => {
    const matches = elf.sections.filter((section) => section.name === name);
    if (matches.length !== 1) fail(`TU ${label} section drift: ${tu.id} ${name}`);
    return matches[0];
  };
  const firstTextIdx = sectionIdxOf(tu.owners[0].sectionName, 'text').index;
  const firstRodataIdx = (tu.rodataOwners || []).length > 0 ? sectionIdxOf(tu.rodataOwners[0].sectionName, 'rodata').index : null;
  const firstDataIdx = (tu.dataOwners || []).length > 0 ? sectionIdxOf(tu.dataOwners[0].sectionName, 'data').index : null;
  const bssStaticBase = tu.bssContract && tu.bssContract.staticBaseNumber !== null ? tu.bssContract.staticBaseNumber : null;
  const bssMatches = bssStaticBase !== null ? elf.sections.filter((section) => section.name === '.bss' && section.size > 0) : [];
  const bssIdx = bssMatches.length === 1 ? bssMatches[0].index : null;
  const ownerByRelSection = new Map();
  for (const owner of owners) {
    const sec = sectionIdxOf(owner.sectionName, kind);
    ownerByRelSection.set(`.rel${owner.sectionName}`, { owner, bytes: Buffer.from(elfSectionBytes(elf, sec)) });
  }
  const records = rawRelocationRecords(elf)
    .filter((record) => ownerByRelSection.has(record.section))
    .map((record) => {
      const { owner, bytes } = ownerByRelSection.get(record.section);
      const relOffset = Number.parseInt(record.offset.slice(2), 16);
      if (record.type !== 'R_MIPS_32' || relOffset % 4 !== 0 || relOffset + 4 > bytes.length) {
        fail(`TU ${kind} relocation shape drift: ${tu.id} ${owner.sectionName} @ ${record.offset}`);
      }
      let symbol = record.symbol;
      let addend;
      if (record.symbolType === 3 && record.symbolValue === 0) {
        if (record.symbolSectionIndex === firstTextIdx) symbol = '.text';
        else if (firstRodataIdx !== null && record.symbolSectionIndex === firstRodataIdx) symbol = '.rodata';
        else if (firstDataIdx !== null && record.symbolSectionIndex === firstDataIdx) symbol = '.data';
        else if (bssIdx !== null && record.symbolSectionIndex === bssIdx) symbol = '.bss';
        else fail(`TU ${kind} relocation references uncontracted section: ${tu.id} ${owner.sectionName}`);
        addend = hex(bytes.readUInt32BE(relOffset));
      } else if (bssStaticBase !== null && record.symbol === '' && record.symbolType === 0
          && record.symbolSectionIndex === 0xfff1 && record.symbolValue === bssStaticBase) {
        symbol = '.bss';
        addend = hex(bytes.readUInt32BE(relOffset));
      }
      return {
        offset: hex(relOffset + owner.tuOffset),
        type: 'R_MIPS_32',
        symbol,
        ...(addend !== undefined ? { addend } : {}),
        section: expectedRelSection,
      };
    });
  return records.sort((a, b) => Number.parseInt(a.offset.slice(2), 16) - Number.parseInt(b.offset.slice(2), 16));
}

module.exports = {
  rawRelocationRecords,
  sortRelocationRecords,
  relocationRecords,
  auxiliaryRelocationRecords,
  tuDataRelocationRecords,
};
