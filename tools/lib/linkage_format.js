'use strict';

const TYPE_TO_CODE = Object.freeze(Object.assign(Object.create(null), {
  R_MIPS_26: '26',
  R_MIPS_HI16: 'H',
  R_MIPS_LO16: 'L',
  R_MIPS_32: '32',
}));

const CODE_TO_TYPE = Object.freeze(Object.assign(Object.create(null), {
  26: 'R_MIPS_26',
  H: 'R_MIPS_HI16',
  L: 'R_MIPS_LO16',
  32: 'R_MIPS_32',
}));

const HEX_8 = /^0x[0-9A-F]{8}$/;
const MINIMAL_HEX = /^(?:0|[1-9a-f][0-9a-f]{0,7})$/;

function fail(message) {
  throw new Error(message);
}

function formatHex8(value) {
  return `0x${(value >>> 0).toString(16).toUpperCase().padStart(8, '0')}`;
}

function parseMinimalHex(token, label) {
  if (typeof token !== 'string' || !MINIMAL_HEX.test(token)) {
    fail(`${label} has invalid compact hex token: ${token}`);
  }
  const numeric = Number.parseInt(token, 16);
  if (!Number.isSafeInteger(numeric) || numeric < 0 || numeric > 0xFFFFFFFF) {
    fail(`${label} has out-of-range compact hex value: ${token}`);
  }
  return formatHex8(numeric);
}

function encodeRelocations(records, defaultSection = '.rel.text') {
  if (!Array.isArray(records)) fail('encodeRelocations requires an array');
  if (records.length === 0) return '';
  let hasPrev = false;
  let prevSym = '';
  return records.map((record, index) => {
    if (!record || typeof record !== 'object' || !HEX_8.test(record.offset || '')) {
      fail(`encodeRelocations record ${index} has malformed offset`);
    }
    const typeCode = Object.hasOwn(TYPE_TO_CODE, record.type) ? TYPE_TO_CODE[record.type] : null;
    if (!typeCode) fail(`encodeRelocations record ${index} has unsupported type: ${record.type}`);
    if (typeof record.symbol !== 'string') {
      fail(`encodeRelocations record ${index} has malformed symbol`);
    }
    if (record.symbol === '=' || /[\s:@/]/.test(record.symbol)) {
      fail(`encodeRelocations record ${index} has unencodable symbol: ${record.symbol}`);
    }
    const offsetHex = Number.parseInt(record.offset.slice(2), 16).toString(16);
    const symToken = hasPrev && record.symbol === prevSym ? '=' : record.symbol;
    hasPrev = true;
    prevSym = record.symbol;
    let addendSuffix = '';
    if (record.addend !== undefined) {
      if (!HEX_8.test(record.addend || '')) {
        fail(`encodeRelocations record ${index} has malformed addend`);
      }
      addendSuffix = `@${Number.parseInt(record.addend.slice(2), 16).toString(16)}`;
    }
    const section = record.section;
    if (typeof section !== 'string' || !section || /[\s:@/]/.test(section)) {
      fail(`encodeRelocations record ${index} has malformed section: ${section}`);
    }
    const sectionSuffix = section === defaultSection ? '' : `/${section}`;
    return `${offsetHex}:${typeCode}:${symToken}${addendSuffix}${sectionSuffix}`;
  }).join(' ');
}

function decodeRelocations(value, defaultSection = '.rel.text', label = 'relocations') {
  if (Array.isArray(value)) return value;
  if (typeof value !== 'string') fail(`${label} must be an array or compact string`);
  if (value === '') return [];
  if (/^\s|\s$|\s{2,}|[\t\r\n]/.test(value)) {
    fail(`${label} has non-canonical whitespace`);
  }
  const tokens = value.split(' ');
  let hasPrev = false;
  let prevSym = '';
  return tokens.map((token, index) => {
    const tokenLabel = `${label} token ${index}`;
    const slashParts = token.split('/');
    if (slashParts.length > 2) fail(`${tokenLabel} has multiple section separators`);
    const section = slashParts.length === 2 ? slashParts[1] : defaultSection;
    if (!section) fail(`${tokenLabel} has empty section`);
    const atParts = slashParts[0].split('@');
    if (atParts.length > 2) fail(`${tokenLabel} has multiple addend separators`);
    const hasAddend = atParts.length === 2;
    const addend = hasAddend ? parseMinimalHex(atParts[1], `${tokenLabel} addend`) : undefined;
    const fields = atParts[0].split(':');
    if (fields.length !== 3) fail(`${tokenLabel} must have offset:type:symbol`);
    const offset = parseMinimalHex(fields[0], `${tokenLabel} offset`);
    const type = Object.hasOwn(CODE_TO_TYPE, fields[1]) ? CODE_TO_TYPE[fields[1]] : null;
    if (!type) fail(`${tokenLabel} has unknown relocation type code: ${fields[1]}`);
    let symbol;
    if (fields[2] === '=') {
      if (!hasPrev) fail(`${tokenLabel} repeats symbol without a preceding relocation`);
      symbol = prevSym;
    } else {
      symbol = fields[2];
    }
    hasPrev = true;
    prevSym = symbol;
    return hasAddend
      ? { offset, type, symbol, addend, section }
      : { offset, type, symbol, section };
  });
}

function decodeAuxiliarySection(section, label = 'auxiliary section') {
  if (!section || typeof section !== 'object' || Array.isArray(section)) return section;
  if (!Object.prototype.hasOwnProperty.call(section, 'expectedRelocations')) return { ...section };
  return {
    ...section,
    expectedRelocations: decodeRelocations(section.expectedRelocations, '.rel.rodata', `${label} relocations`),
  };
}

function encodeAuxiliarySection(section) {
  if (!section || typeof section !== 'object' || Array.isArray(section)) return section;
  const out = {};
  for (const [key, value] of Object.entries(section)) {
    if (key === 'expectedRelocations') {
      out[key] = typeof value === 'string' ? value : encodeRelocations(value, '.rel.rodata');
    } else {
      // Preserve preservedInteriorBefore.expectedRelocations as literal []
      out[key] = value;
    }
  }
  return out;
}

function decodeLinkageTarget(entry, label = 'linkage target') {
  if (!entry || typeof entry !== 'object' || Array.isArray(entry)) return entry;
  const decoded = { ...entry };
  if (Object.prototype.hasOwnProperty.call(entry, 'expectedRelocations')) {
    decoded.expectedRelocations = decodeRelocations(entry.expectedRelocations, '.rel.text', `${label} relocations`);
  }
  if (Array.isArray(entry.auxiliarySections)) {
    decoded.auxiliarySections = entry.auxiliarySections.map((aux, i) => decodeAuxiliarySection(aux, `${label} auxiliary ${i}`));
  }
  return decoded;
}

function encodeLinkageTarget(entry) {
  const out = {};
  for (const [key, value] of Object.entries(entry)) {
    if (key === 'expectedRelocations') {
      out[key] = typeof value === 'string' ? value : encodeRelocations(value, '.rel.text');
    } else if (key === 'auxiliarySections' && Array.isArray(value)) {
      out[key] = value.map(encodeAuxiliarySection);
    } else {
      out[key] = value;
    }
  }
  return out;
}

function decodeLinkageUnit(entry, label = 'linkage unit') {
  if (!entry || typeof entry !== 'object' || Array.isArray(entry)) return entry;
  const decoded = { ...entry };
  if (Object.prototype.hasOwnProperty.call(entry, 'rodataRelocations')) {
    decoded.rodataRelocations = decodeRelocations(entry.rodataRelocations, '.rel.rodata', `${label} rodata relocations`);
  }
  if (Object.prototype.hasOwnProperty.call(entry, 'dataRelocations')) {
    decoded.dataRelocations = decodeRelocations(entry.dataRelocations, '.rel.data', `${label} data relocations`);
  }
  return decoded;
}

function encodeLinkageUnit(entry) {
  const out = {};
  for (const [key, value] of Object.entries(entry)) {
    if (key === 'rodataRelocations') {
      out[key] = typeof value === 'string' ? value : encodeRelocations(value, '.rel.rodata');
    } else if (key === 'dataRelocations') {
      out[key] = typeof value === 'string' ? value : encodeRelocations(value, '.rel.data');
    } else {
      out[key] = value;
    }
  }
  return out;
}

function decodeLinkageConfig(linkage) {
  if (!linkage || typeof linkage !== 'object' || Array.isArray(linkage)) return linkage;
  let decodedUnits;
  if (linkage.units && typeof linkage.units === 'object' && !Array.isArray(linkage.units)) {
    decodedUnits = {};
    for (const [tuId, entry] of Object.entries(linkage.units)) {
      decodedUnits[tuId] = decodeLinkageUnit(entry, `matching-C linkage unit ${tuId}`);
    }
  }
  return {
    ...linkage,
    schemaVersion: 4,
    targets: Array.isArray(linkage.targets)
      ? linkage.targets.map((entry, i) => decodeLinkageTarget(entry, `matching-C linkage target ${entry?.symbol || i}`))
      : linkage.targets,
    ...(decodedUnits !== undefined ? { units: decodedUnits } : {}),
  };
}

function formatLinkageConfig(doc) {
  const symbols = Array.isArray(doc.symbols) ? doc.symbols : [];
  const targets = Array.isArray(doc.targets) ? doc.targets.map(encodeLinkageTarget) : [];
  const unitEntries = doc.units && typeof doc.units === 'object' && !Array.isArray(doc.units)
    ? Object.entries(doc.units).sort(([a], [b]) => a.localeCompare(b))
    : [];
  const lines = [
    '{',
    '  "schemaVersion": 5,',
    `  "profile": ${JSON.stringify(doc.profile)},`,
    '  "symbols": [',
  ];
  for (let i = 0; i < symbols.length; i += 1) {
    lines.push(`    ${JSON.stringify(symbols[i])}${i + 1 < symbols.length ? ',' : ''}`);
  }
  lines.push('  ],', '  "targets": [');
  for (let i = 0; i < targets.length; i += 1) {
    const entry = targets[i];
    const comma = i + 1 < targets.length ? ',' : '';
    const keys = Object.keys(entry);
    if (keys.length === 2 && keys[0] === 'symbol' && keys[1] === 'expectedRelocations') {
      lines.push(`    ${JSON.stringify(entry)}${comma}`);
    } else {
      lines.push(`    ${JSON.stringify(entry, null, 2).replace(/\n/g, '\n    ')}${comma}`);
    }
  }
  if (unitEntries.length > 0) {
    lines.push('  ],', '  "units": {');
    for (let i = 0; i < unitEntries.length; i += 1) {
      const [tuId, entry] = unitEntries[i];
      const comma = i + 1 < unitEntries.length ? ',' : '';
      lines.push(`    ${JSON.stringify(tuId)}: ${JSON.stringify(encodeLinkageUnit(entry))}${comma}`);
    }
    lines.push('  }', '}', '');
  } else {
    lines.push('  ]', '}', '');
  }
  return lines.join('\n');
}

module.exports = {
  CODE_TO_TYPE,
  TYPE_TO_CODE,
  encodeRelocations,
  decodeRelocations,
  decodeAuxiliarySection,
  encodeAuxiliarySection,
  decodeLinkageTarget,
  encodeLinkageTarget,
  decodeLinkageUnit,
  encodeLinkageUnit,
  decodeLinkageConfig,
  formatLinkageConfig,
};
