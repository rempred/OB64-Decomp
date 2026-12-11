'use strict';

const fs = require('fs');
const auxiliaryProjection = require('../auxiliary_projection');
const { fail, sha256Buffer } = require('../phase7_conventional');
const { isMixedAuxiliary, compilerOccurrencePaddingBytes } = require('../active_targets');
const { sameJson } = require('./common');

function legalizeCop1BinaryAssembly(text) {
  const functions = Object.freeze({
    'add.s': 0x00,
    'sub.s': 0x01,
    'mul.s': 0x02,
    'div.s': 0x03,
  });
  return text.replace(
    /^([ \t]*)(add\.s|sub\.s|mul\.s|div\.s)[ \t]+\$f(\d+)[ \t]*,[ \t]*\$f(\d+)[ \t]*,[ \t]*\$f(\d+)[ \t]*(\r?)$/gm,
    (line, indent, mnemonic, fdText, fsText, ftText, carriageReturn) => {
      const fd = Number(fdText);
      const fs = Number(fsText);
      const ft = Number(ftText);
      if (fd > 31 || fs > 31 || ft > 31) fail(`KMC compiler emitted a malformed ${mnemonic} register`);
      const word = (0x46000000 | (ft << 16) | (fs << 11) | (fd << 6) | functions[mnemonic]) >>> 0;
      return `${indent}.word\t0x${word.toString(16).toUpperCase().padStart(8, '0')}${carriageReturn}`;
    },
  );
}

function adjustSectionAssembly(compilerAssembly, sectionName, options = {}) {
  if (!Buffer.isBuffer(compilerAssembly)) fail('compiler assembly is not a byte buffer');
  if (typeof sectionName !== 'string' || !/^\.ob64\.r[0-9]+(?:\.s[0-9]+)?$/.test(sectionName)) {
    fail('target section name is malformed');
  }
  const text = compilerAssembly.toString('utf8');
  if (!Buffer.from(text, 'utf8').equals(compilerAssembly)) fail('compiler assembly is not exact UTF-8');
  const textMatches = [...text.matchAll(/^[ \t]*\.text[ \t]*(\r?)$/gm)];
  const broadTextMatches = text.match(/^[ \t]*\.text\b[^\r\n]*$/gm) || [];
  const explicitSectionLines = [...text.matchAll(/^[ \t]*\.section\b([^\r\n]*)(\r?)$/gm)];
  const shorthandDataSections = text.match(/^[ \t]*\.(?:data|bss|rdata|sdata|sbss)\b[^\r\n]*$/gm) || [];
  const allowAuxiliaryReadOnlySections = options.allowAuxiliaryReadOnlySections === true;
  const auxiliarySections = options.auxiliarySections === undefined ? [] : options.auxiliarySections;
  if (!Array.isArray(auxiliarySections)) fail('KMC auxiliary-section contract is malformed');
  if (allowAuxiliaryReadOnlySections && auxiliarySections.length > 0) {
    fail('KMC scratch and canonical auxiliary-section policies cannot be combined');
  }
  const composedGroup = options.composedGroup;
  if (composedGroup !== undefined) {
    const projection = auxiliaryProjection.groupContract(composedGroup);
    const tables = projection.segments.filter(segment => segment.kind === 'payload');
    let end = 0;
    const occurrences = auxiliaryProjection.groupOccurrences(composedGroup).map(segment => {
      const record = { label: segment.label, offset: '0x' + segment.offset.toString(16).toUpperCase().padStart(8, '0'),
        bytes: segment.bytes, entries: segment.bytes / 4, alignment: projection.alignment,
        alignmentDirectives: segment.alignmentDirectives,
        ...(segment.offset > end ? { paddingBefore: { offset: '0x' + end.toString(16).toUpperCase().padStart(8, '0'),
          bytes: segment.offset - end, expectedSha256: sha256Buffer(Buffer.alloc(segment.offset - end)) } } : {}) };
      end = segment.offset + segment.bytes; return record;
    });
    if (allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions
        || composedGroup.owners?.[0]?.sectionName !== sectionName
        || !sameJson(auxiliarySections, [{ compilerSection: '.rodata', outputSection: tables[0].outputSection,
          bytes: end, compilerOccurrences: occurrences }])) fail('composed auxiliary grammar context drift');
  }
  let adjusted = text;
  if (auxiliarySections.length > 0) {
    const auxiliary = auxiliarySections[0];
    const isMixed = isMixedAuxiliary(auxiliary);
    const compilerOccurrences = auxiliary && auxiliary.compilerOccurrences;
    const hasSourceObjectPrefix = auxiliary && Object.prototype.hasOwnProperty.call(
      auxiliary,
      'sourceObjectPrefix',
    );
    if ((hasSourceObjectPrefix || isMixed) && compilerOccurrences === undefined) {
      fail('KMC target source-object prefix compiler grammar is missing: ' + sectionName);
    }
    const occurrenceCount = compilerOccurrences === undefined ? 1 : compilerOccurrences.length;
    const minimumCompilerOccurrences = isMixed || hasSourceObjectPrefix || composedGroup !== undefined ? 1 : 2;
    if (auxiliarySections.length !== 1
        || auxiliary.compilerSection !== '.rodata'
        || typeof auxiliary.outputSection !== 'string'
        || !/^\.ob64\.r[0-9]+(?:\.s[0-9]+)?$/.test(auxiliary.outputSection)
        || auxiliarySections[0].outputSection === sectionName
        || options.legalizeCop1BinaryInstructions === true
        || (compilerOccurrences !== undefined && (
          !Array.isArray(compilerOccurrences)
            || compilerOccurrences.length < minimumCompilerOccurrences
        ))
        || textMatches.length !== occurrenceCount + 1
        || broadTextMatches.length !== textMatches.length
        || explicitSectionLines.length !== occurrenceCount
        || shorthandDataSections.length !== 0) {
      fail('KMC target auxiliary-section grammar drift: ' + sectionName);
    }
    if (isMixed && hasSourceObjectPrefix && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE'])) {
      const beforeFirstRodata = text.slice(0, explicitSectionLines[0].index);
      if (!/^[ \t]+li\.[ds]\b/m.test(beforeFirstRodata)) {
        fail('KMC mixed auxiliary SHF_WRITE requires li.d/li.s before first .section .rodata: ' + sectionName);
      }
    }
    let occurrenceCursor = 0;
    for (const [occurrenceIndex, explicit] of explicitSectionLines.entries()) {
      const exactSection = /^[ \t]+(\.[A-Za-z0-9_.]+)[ \t]*$/.exec(explicit[1]);
      if (!exactSection
          || exactSection[1] !== auxiliary.compilerSection
          || !(textMatches[occurrenceIndex].index < explicit.index
            && explicit.index < textMatches[occurrenceIndex + 1].index)) {
        fail('KMC target auxiliary-section grammar drift: ' + sectionName);
      }
      if (compilerOccurrences === undefined) continue;
      const occurrence = compilerOccurrences[occurrenceIndex];
      if (!occurrence || typeof occurrence.label !== 'string' || !/^\.L[0-9]+$/.test(occurrence.label)
          || !Array.isArray(occurrence.alignmentDirectives)
          || !Number.isInteger(occurrence.entries) || occurrence.entries <= 0
          || occurrence.bytes !== occurrence.entries * 4) {
        fail('KMC target auxiliary occurrence contract drift: ' + sectionName);
      }
      const block = text.slice(explicit.index + explicit[0].length, textMatches[occurrenceIndex + 1].index);
      const meaningfulLines = block.split(/\r?\n/).map((line) => line.trim())
        .filter((line) => line.length > 0 && !line.startsWith('#'));
      const labelLine = occurrence.label + ':';
      const labelIndex = meaningfulLines.indexOf(labelLine);
      const declarationMatches = text.match(new RegExp(
        '^[ \\t]*' + occurrence.label.replace('.', '\\.') + ':[ \\t]*(?:\\r)?$',
        'gm',
      )) || [];
      const alignmentDirectives = meaningfulLines.slice(0, labelIndex).map((line) => {
        const match = /^\.align[ \t]+([0-9]+)$/.exec(line);
        return match ? Number.parseInt(match[1], 10) : null;
      });
      const words = meaningfulLines.slice(labelIndex + 1);
      if (labelIndex < 0
          || declarationMatches.length !== 1
          || !sameJson(alignmentDirectives, occurrence.alignmentDirectives)
          || words.length !== occurrence.entries
          || words.some((line) => !/^\.word[ \t]+\.L[0-9]+$/.test(line))) {
        fail('KMC target auxiliary occurrence grammar drift: ' + sectionName + ' ' + occurrence.label);
      }
      if (isMixed) {
        if (Object.prototype.hasOwnProperty.call(occurrence, 'paddingBefore')
            || !Number.isInteger(occurrence.offsetNumber)
            || !Number.isInteger(occurrence.endOffsetNumber)
            || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
            || occurrence.offsetNumber < occurrenceCursor
            || occurrence.endOffsetNumber > auxiliary.bytes) {
          fail('KMC target mixed auxiliary occurrence layout drift: ' + sectionName + ' ' + occurrence.label);
        }
        occurrenceCursor = occurrence.endOffsetNumber;
      } else {
        const paddingBytes = compilerOccurrencePaddingBytes(occurrence, occurrenceCursor, sectionName);
        occurrenceCursor += paddingBytes + occurrence.bytes;
      }
    }
    if (compilerOccurrences !== undefined && !isMixed && occurrenceCursor + (auxiliary.trailingPaddingBytes || 0) !== auxiliary.bytes) {
      fail('KMC target auxiliary occurrence extent drift: ' + sectionName);
    }
    if (!isMixed) {
      adjusted = adjusted.replace(
        /^[ \t]*\.section\b[^\r\n]*(\r?)$/gm,
        (_, carriageReturn) => `.section ${auxiliary.outputSection},"a",@progbits${carriageReturn}`,
      );
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/gm,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  } else if (!allowAuxiliaryReadOnlySections) {
    if (textMatches.length !== 1
        || broadTextMatches.length !== textMatches.length
        || explicitSectionLines.length !== 0
        || shorthandDataSections.length !== 0) {
      fail('KMC target assembly section grammar drift: ' + sectionName);
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/m,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  } else {
    if (textMatches.length === 0) fail('KMC scratch assembly section grammar drift: ' + sectionName);
    const explicitSections = explicitSectionLines.map((match) => {
      const exact = /^[ \t]+(\.[A-Za-z0-9_.]+)[ \t]*$/.exec(match[1]);
      return exact ? exact[1] : null;
    });
    if (broadTextMatches.length !== textMatches.length
        || shorthandDataSections.length !== 0
        || explicitSections.some((name) => name !== '.rodata')) {
      fail('KMC scratch assembly owns a non-read-only auxiliary section');
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/gm,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  }
  return Buffer.from(options.legalizeCop1BinaryInstructions === true
    ? legalizeCop1BinaryAssembly(adjusted)
    : adjusted, 'utf8');
}

module.exports = {
  legalizeCop1BinaryAssembly,
  adjustSectionAssembly,
};
