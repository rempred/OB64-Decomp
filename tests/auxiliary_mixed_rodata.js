#!/usr/bin/env node
'use strict';

const assert = require('assert');
const {
  auxiliaryInputSection,
  normalizeAuxiliarySectionContracts,
} = require('../tools/lib/active_targets');
const {
  adjustSectionAssembly,
  selectAuxiliarySourceObjectPrefixes,
  verifyAuxiliaryCompilerOccurrences,
  verifyAuxiliaryPaddingBytes,
  verifySharedAuxiliaryScript,
} = require('../tools/lib/phase8_matching_c');
const {
  hex,
  parseElf32BigEndian,
  sha256Buffer,
} = require('../tools/lib/phase7_conventional');

function makeMixedContract(overrides = {}) {
  const bytes = Buffer.alloc(128, 0);
  // Table 1 at [0..56), two doubles at [56..72), Table 2 at [72..128)
  bytes.writeUInt32BE(0x3FB99999, 56);
  bytes.writeUInt32BE(0x9999999A, 60);
  bytes.writeUInt32BE(0x3FB99999, 64);
  bytes.writeUInt32BE(0x9999999A, 68);
  const relocs = [];
  for (let i = 0; i < 14; i += 1) {
    bytes.writeUInt32BE(0x00000100 + i * 4, i * 4);
    relocs.push({ offset: hex(i * 4), type: 'R_MIPS_32', symbol: '.text', addend: hex(0x100 + i * 4), section: '.rel.rodata' });
  }
  for (let i = 0; i < 14; i += 1) {
    bytes.writeUInt32BE(0x00000200 + i * 4, 72 + i * 4);
    relocs.push({ offset: hex(72 + i * 4), type: 'R_MIPS_32', symbol: '.text', addend: hex(0x200 + i * 4), section: '.rel.rodata' });
  }
  const occ1Bytes = bytes.subarray(0, 56);
  const occ2Bytes = bytes.subarray(72, 128);
  const base = {
    kind: 'switch-table-with-literals',
    compilerSection: '.rodata',
    outputSection: '.ob64.r4248',
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: 8,
    romStart: '0x0023A0B8',
    romEndExclusive: '0x0023A138',
    vramStart: '0x801F6DE8',
    vramEndExclusive: '0x801F6E68',
    bytes: 128,
    entries: 28,
    expectedObjectSha256: sha256Buffer(bytes),
    expectedLinkedSha256: sha256Buffer(bytes),
    preservedTail: null,
    expectedRelocations: relocs,
    compilerOccurrences: [
      {
        label: '.L10',
        offset: '0x00000000',
        bytes: 56,
        entries: 14,
        alignment: 8,
        alignmentDirectives: [3, 2],
        expectedObjectSha256: sha256Buffer(occ1Bytes),
        expectedLinkedSha256: sha256Buffer(occ1Bytes),
      },
      {
        label: '.L20',
        offset: '0x00000048',
        bytes: 56,
        entries: 14,
        alignment: 8,
        alignmentDirectives: [3, 2],
        expectedObjectSha256: sha256Buffer(occ2Bytes),
        expectedLinkedSha256: sha256Buffer(occ2Bytes),
      },
    ],
  };
  return { contract: { ...base, ...overrides }, bytes };
}

function makeFakeElf({ rodataFlags, rodataAlign, rodataBytes, relocOffsets, textSize = 0x400 }) {
  const shstr = Buffer.from('\0.ob64.r4227\0.rodata\0.rel.rodata\0.symtab\0.strtab\0.shstrtab\0');
  const strtab = Buffer.from('\0');
  const textBytes = Buffer.alloc(textSize, 0);
  const symtab = Buffer.alloc(3 * 16, 0);
  symtab[16 + 12] = 3;
  symtab.writeUInt16BE(1, 16 + 14);
  symtab[32 + 12] = 3;
  symtab.writeUInt16BE(2, 32 + 14);
  const relBytes = Buffer.alloc(relocOffsets.length * 8, 0);
  relocOffsets.forEach((off, idx) => {
    relBytes.writeUInt32BE(off, idx * 8);
    relBytes.writeUInt32BE((1 << 8) | 2, idx * 8 + 4);
  });
  const alignUp = (n, a) => (n + a - 1) & ~(a - 1);
  let cursor = 52;
  const textOff = cursor; cursor = alignUp(cursor + textBytes.length, 16);
  const roOff = cursor; cursor = alignUp(cursor + rodataBytes.length, 4);
  const relOff = cursor; cursor = alignUp(cursor + relBytes.length, 4);
  const symOff = cursor; cursor = alignUp(cursor + symtab.length, 4);
  const strOff = cursor; cursor = alignUp(cursor + strtab.length, 4);
  const shstrOff = cursor; cursor = alignUp(cursor + shstr.length, 4);
  const shoff = cursor;
  const total = shoff + 7 * 40;
  const buf = Buffer.alloc(total, 0);
  buf.write('\x7fELF', 0, 'binary');
  buf[4] = 1; buf[5] = 2; buf[6] = 1;
  buf.writeUInt16BE(1, 16);
  buf.writeUInt16BE(8, 18);
  buf.writeUInt32BE(1, 20);
  buf.writeUInt32BE(shoff, 32);
  buf.writeUInt16BE(52, 40);
  buf.writeUInt16BE(40, 46);
  buf.writeUInt16BE(7, 48);
  buf.writeUInt16BE(6, 50);
  textBytes.copy(buf, textOff);
  rodataBytes.copy(buf, roOff);
  relBytes.copy(buf, relOff);
  symtab.copy(buf, symOff);
  strtab.copy(buf, strOff);
  shstr.copy(buf, shstrOff);
  const writeSh = (idx, nameOff, type, flags, offset, size, link, info, align, entsize) => {
    const o = shoff + idx * 40;
    buf.writeUInt32BE(nameOff, o);
    buf.writeUInt32BE(type, o + 4);
    buf.writeUInt32BE(flags, o + 8);
    buf.writeUInt32BE(0, o + 12);
    buf.writeUInt32BE(offset, o + 16);
    buf.writeUInt32BE(size, o + 20);
    buf.writeUInt32BE(link, o + 24);
    buf.writeUInt32BE(info, o + 28);
    buf.writeUInt32BE(align, o + 32);
    buf.writeUInt32BE(entsize, o + 36);
  };
  writeSh(1, shstr.indexOf('.ob64.r4227\0'), 1, 6, textOff, textBytes.length, 0, 0, 4, 0);
  writeSh(2, shstr.indexOf('.rodata\0'), 1, rodataFlags, roOff, rodataBytes.length, 0, 0, rodataAlign, 0);
  writeSh(3, shstr.indexOf('.rel.rodata\0'), 9, 0, relOff, relBytes.length, 4, 2, 4, 8);
  writeSh(4, shstr.indexOf('.symtab\0'), 2, 0, symOff, symtab.length, 5, 3, 4, 16);
  writeSh(5, shstr.indexOf('.strtab\0'), 3, 0, strOff, strtab.length, 0, 0, 1, 0);
  writeSh(6, shstr.indexOf('.shstrtab\0'), 3, 0, shstrOff, shstr.length, 0, 0, 1, 0);
  return buf;
}

// 1. Valid mixed contract normalizes and selects .rodata as input section
{
  const { contract, bytes } = makeMixedContract();
  const [norm] = normalizeAuxiliarySectionContracts([contract], 'func_test', 'test');
  assert.strictEqual(auxiliaryInputSection(norm), '.rodata');
  verifyAuxiliaryPaddingBytes(bytes, norm, 'mixed-valid');
  verifyAuxiliaryCompilerOccurrences(bytes, norm.expectedRelocations, norm, 'mixed-valid');

  // Missing endOffsetNumber must fail closed
  const badEnd = { ...norm, compilerOccurrences: norm.compilerOccurrences.map((o) => ({ ...o, endOffsetNumber: undefined })) };
  assert.throws(() => verifyAuxiliaryPaddingBytes(bytes, badEnd, 'missing-end'), /bounds drift/);
}

// 2. sourceObjectPrefix: null must fail cleanly via fail(), not uncaught TypeError
{
  const { contract } = makeMixedContract({ sourceObjectPrefix: null });
  assert.throws(() => normalizeAuxiliarySectionContracts([contract], 'func_null', 'null-prefix'), /source-object prefix is malformed/);
}

// 3. Legacy switch-table must reject SHF_WRITE or alignment != contract.alignment in sourceObjectPrefix
{
  const { contract, bytes } = makeMixedContract();
  const padded = Buffer.concat([bytes.subarray(0, 56), Buffer.alloc(8, 0)]);
  const legacy = {
    ...contract,
    kind: 'switch-table',
    bytes: 56,
    romEndExclusive: '0x0023A0F0',
    vramEndExclusive: '0x801F6E20',
    entries: 14,
    expectedObjectSha256: sha256Buffer(bytes.subarray(0, 56)),
    expectedLinkedSha256: sha256Buffer(bytes.subarray(0, 56)),
    expectedRelocations: contract.expectedRelocations.slice(0, 14),
    compilerOccurrences: [contract.compilerOccurrences[0]],
    sourceObjectPrefix: {
      discardedTerminalAlignment: true,
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_WRITE'],
      alignment: 16,
      bytes: 64,
      expectedSha256: sha256Buffer(padded),
      prefixOffset: '0x00000000',
      prefixBytes: 56,
      expectedPrefixSha256: sha256Buffer(bytes.subarray(0, 56)),
      trailingPaddingOffset: '0x00000038',
      trailingPaddingBytes: 8,
      expectedTrailingPaddingSha256: sha256Buffer(Buffer.alloc(8)),
    },
  };
  assert.throws(() => normalizeAuxiliarySectionContracts([legacy], 'func_legacy', 'legacy'), /source-object prefix is malformed/);
}

// 4. Mixed contract with relocation inside a literal gap must be rejected
{
  const { contract } = makeMixedContract();
  const bad = {
    ...contract,
    entries: 29,
    expectedRelocations: [
      ...contract.expectedRelocations.slice(0, 14),
      { offset: '0x00000038', type: 'R_MIPS_32', symbol: '.text', addend: '0x00000100', section: '.rel.rodata' },
      ...contract.expectedRelocations.slice(14),
    ],
  };
  assert.throws(() => normalizeAuxiliarySectionContracts([bad], 'func_gap_rel', 'gap-rel'), /do not exactly cover/);
}

// 5. adjustSectionAssembly & selectAuxiliarySourceObjectPrefixes round-trip
{
  const { contract, bytes } = makeMixedContract();
  const prefix120 = bytes.subarray(0, 120);
  const full128 = Buffer.concat([prefix120, Buffer.alloc(8, 0)]);
  const c120 = {
    ...contract,
    bytes: 120,
    romEndExclusive: '0x0023A130',
    vramEndExclusive: '0x801F6E60',
    entries: 26,
    expectedObjectSha256: sha256Buffer(prefix120),
    expectedLinkedSha256: sha256Buffer(prefix120),
    expectedRelocations: contract.expectedRelocations.slice(0, 26),
    compilerOccurrences: [
      contract.compilerOccurrences[0],
      {
        ...contract.compilerOccurrences[1],
        bytes: 48,
        entries: 12,
        expectedObjectSha256: sha256Buffer(prefix120.subarray(72, 120)),
        expectedLinkedSha256: sha256Buffer(prefix120.subarray(72, 120)),
      },
    ],
    sourceObjectPrefix: {
      discardedTerminalAlignment: true,
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_WRITE'],
      alignment: 16,
      bytes: 128,
      expectedSha256: sha256Buffer(full128),
      prefixOffset: '0x00000000',
      prefixBytes: 120,
      expectedPrefixSha256: sha256Buffer(prefix120),
      trailingPaddingOffset: '0x00000078',
      trailingPaddingBytes: 8,
      expectedTrailingPaddingSha256: sha256Buffer(Buffer.alloc(8)),
    },
  };
  const [norm] = normalizeAuxiliarySectionContracts([c120], 'func_mixed', 'mixed');
  const words14 = Array.from({ length: 14 }, () => '\t.word\t.L1').join('\n');
  const words12 = Array.from({ length: 12 }, () => '\t.word\t.L1').join('\n');
  const asmWithLid = `\t.text\n\tli.d\t$f2,1.5\n.section\t.rodata\n\t.align\t3\n\t.align\t2\n.L10:\n${words14}\n\t.text\n.section\t.rodata\n\t.align\t3\n\t.align\t2\n.L20:\n${words12}\n\t.text\n`;
  const adjusted = adjustSectionAssembly(Buffer.from(asmWithLid, 'utf8'), '.ob64.r4227', { auxiliarySections: [norm] }).toString('utf8');
  assert(adjusted.includes('.section\t.rodata'), 'mixed auxiliary must preserve .section .rodata');
  assert(!adjusted.includes('.section .ob64.r4248'), 'mixed auxiliary must not rewrite .section .rodata to .ob64.r4248');

  const asmWithoutLid = asmWithLid.replace('\tli.d\t$f2,1.5\n', '\tnop\n');
  assert.throws(() => adjustSectionAssembly(Buffer.from(asmWithoutLid, 'utf8'), '.ob64.r4227', { auxiliarySections: [norm] }), /requires li\.d\/li\.s/);

  const asmWithSbss = asmWithLid + '\t.sbss\n';
  assert.throws(() => adjustSectionAssembly(Buffer.from(asmWithSbss, 'utf8'), '.ob64.r4227', { auxiliarySections: [norm] }), /grammar drift/);

  const targetObj = {
    symbol: 'func_mixed',
    sectionName: '.ob64.r4227',
    bytes: 0x400,
    auxiliarySections: [{ ...norm, ownerTailBytes: 0, ownerTailSha256: sha256Buffer(Buffer.alloc(0)) }],
  };
  const goodElfBuf = makeFakeElf({
    rodataFlags: 1,
    rodataAlign: 16,
    rodataBytes: full128,
    relocOffsets: norm.expectedRelocations.map((r) => Number.parseInt(r.offset.slice(2), 16)),
  });
  const selected = selectAuxiliarySourceObjectPrefixes(goodElfBuf, targetObj);
  const patchedElf = parseElf32BigEndian(selected.buffer);
  const ro = patchedElf.sections.find((s) => s.name === '.rodata');
  assert.strictEqual(ro.flags, 2);
  assert.strictEqual(ro.alignment, 8);
  assert.strictEqual(ro.size, 120);
  assert.strictEqual(patchedElf.sections.filter((s) => s.size > 0 && (s.flags & 1) !== 0).length, 0);

  const badFlagsElf = makeFakeElf({
    rodataFlags: 3,
    rodataAlign: 16,
    rodataBytes: full128,
    relocOffsets: norm.expectedRelocations.map((r) => Number.parseInt(r.offset.slice(2), 16)),
  });
  assert.throws(() => selectAuxiliarySourceObjectPrefixes(badFlagsElf, targetObj), /section shape drift/);

  const badPad = Buffer.from(full128);
  badPad[124] = 1;
  const badPadElf = makeFakeElf({
    rodataFlags: 1,
    rodataAlign: 16,
    rodataBytes: badPad,
    relocOffsets: norm.expectedRelocations.map((r) => Number.parseInt(r.offset.slice(2), 16)),
  });
  assert.throws(() => selectAuxiliarySourceObjectPrefixes(badPadElf, targetObj), /prefix bytes drift/);

  // 5b. Mixed contract with 0 trailing padding bytes normalizing alignment 16 -> 8 (e.g. 128 B .rodata)
  const c128ZeroPad = {
    ...contract,
    sourceObjectPrefix: {
      discardedTerminalAlignment: true,
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: 16,
      bytes: 128,
      expectedSha256: sha256Buffer(bytes),
      prefixOffset: '0x00000000',
      prefixBytes: 128,
      expectedPrefixSha256: sha256Buffer(bytes),
      trailingPaddingOffset: '0x00000080',
      trailingPaddingBytes: 0,
      expectedTrailingPaddingSha256: sha256Buffer(Buffer.alloc(0)),
    },
  };
  const [normZeroPad] = normalizeAuxiliarySectionContracts([c128ZeroPad], 'func_mixed_zpad', 'mixed-zpad');
  const targetZeroPad = {
    symbol: 'func_mixed_zpad',
    sectionName: '.ob64.r4227',
    bytes: 0x400,
    auxiliarySections: [{ ...normZeroPad, ownerTailBytes: 0, ownerTailSha256: sha256Buffer(Buffer.alloc(0)) }],
  };
  const elfZeroPad = makeFakeElf({
    rodataFlags: 2,
    rodataAlign: 16,
    rodataBytes: bytes,
    relocOffsets: normZeroPad.expectedRelocations.map((r) => Number.parseInt(r.offset.slice(2), 16)),
  });
  const selZeroPad = selectAuxiliarySourceObjectPrefixes(elfZeroPad, targetZeroPad);
  const patchedZeroPad = parseElf32BigEndian(selZeroPad.buffer).sections.find((s) => s.name === '.rodata');
  assert.strictEqual(patchedZeroPad.flags, 2);
  assert.strictEqual(patchedZeroPad.alignment, 8);
  assert.strictEqual(patchedZeroPad.size, 128);
}

// 6. verifySharedAuxiliaryScript: 2-row out-of-order .rodata passes; rogue/wildcard .rodata rejected
{
  const sha = '0'.repeat(64);
  const makeRow = (index, romStart, vramStart, bytes, symbol, executable) => ({
    index,
    primaryId: `primary:row_${index}`,
    primaryClass: executable ? 'code' : 'data',
    inputKind: 'tracked-assembly',
    romStart,
    romEndExclusive: romStart + bytes,
    bytes,
    slices: [{
      sectionName: `.ob64.r${index}`,
      romStart,
      romEndExclusive: romStart + bytes,
      vramStart,
      vramEndExclusive: vramStart + bytes,
      bytes,
      executable,
      placementKind: 'non-descriptor-load-slab',
      overlayDescriptorId: null,
      loadSlabId: 'slab-test',
    }],
    part: { name: symbol, file: `asm/original/rev0/lib/${symbol}.s`, sha256: sha, chunkIndex: 0, symbolByteOffset: 0 },
  });
  const text100 = makeRow(99, 0x000FF000, 0x800FF000, 128, 'func_a', true);
  const row100 = makeRow(100, 0x00100000, 0x80100000, 128, 'table_100', false);
  const text200 = makeRow(199, 0x001FF000, 0x801FF000, 128, 'func_b', true);
  const row200 = makeRow(200, 0x00200000, 0x80200000, 128, 'table_200', false);
  const makeTarget = (sym, textRow, auxRow) => ({
    symbol: sym,
    chunkIndex: 0,
    sectionName: textRow.slices[0].sectionName,
    vramStartNumber: textRow.slices[0].vramStart,
    bytes: textRow.bytes,
    row: { retainedPadding: null, slices: [] },
    textOwners: [{
      rowIndex: textRow.index,
      primaryId: textRow.primaryId,
      chunkIndex: 0,
      originalAssembly: textRow.part.file,
      originalAssemblySha256: sha,
      symbol: sym,
      sectionName: textRow.slices[0].sectionName,
      romStartNumber: textRow.romStart,
      romEndNumber: textRow.romEndExclusive,
      vramStartNumber: textRow.slices[0].vramStart,
      vramEndNumber: textRow.slices[0].vramEndExclusive,
      bytes: textRow.bytes,
      logicalOffset: 0,
      logicalEnd: textRow.bytes,
    }],
    auxiliarySections: [{
      kind: 'switch-table-with-literals',
      compilerSection: '.rodata',
      outputSection: auxRow.slices[0].sectionName,
      ownerRowIndex: auxRow.index,
      ownerPrimaryId: auxRow.primaryId,
      ownerChunkIndex: 0,
      ownerSectionBytes: auxRow.bytes,
      ownerRomStartNumber: auxRow.romStart,
      ownerRomEndNumber: auxRow.romEndExclusive,
      ownerVramStartNumber: auxRow.slices[0].vramStart,
      ownerVramEndNumber: auxRow.slices[0].vramEndExclusive,
      ownerSymbol: auxRow.part.name,
      ownerSymbolVram: auxRow.slices[0].vramStart,
      ownerSymbolInSlice: true,
      ownerSymbolSection: auxRow.slices[0].sectionName,
      ownerOriginalAssembly: auxRow.part.file,
      ownerOriginalAssemblySha256: sha,
      ownerPrefixBytes: 0,
      ownerPrefixRomStartNumber: auxRow.romStart,
      ownerPrefixRomEndNumber: auxRow.romStart,
      ownerPrefixVramStartNumber: auxRow.slices[0].vramStart,
      ownerPrefixVramEndNumber: auxRow.slices[0].vramStart,
      ownerTailBytes: 0,
      ownerTailRomStartNumber: auxRow.romEndExclusive,
      ownerTailRomEndNumber: auxRow.romEndExclusive,
      ownerTailVramStartNumber: auxRow.slices[0].vramEndExclusive,
      ownerTailVramEndNumber: auxRow.slices[0].vramEndExclusive,
      romStartNumber: auxRow.romStart,
      romEndNumber: auxRow.romEndExclusive,
      vramStartNumber: auxRow.slices[0].vramStart,
      vramEndNumber: auxRow.slices[0].vramEndExclusive,
      bytes: auxRow.bytes,
    }],
  });
  // Targets deliberately in reverse ownerRowIndex order (200 before 100)
  const phase8 = {
    model: { config: {}, nonDescriptorLoadSlabs: [], rows: [text100, row100, text200, row200] },
    targets: [
      makeTarget('func_b', text200, row200),
      makeTarget('func_a', text100, row100),
    ],
  };
  const validScript = [
    'OUTPUT_FORMAT("elf32-bigmips")',
    'OUTPUT_ARCH(mips)',
    'SECTIONS',
    '{',
    '  .ob64.r100 0x80100000 : AT(0x00100000)',
    '  {',
    '    __ob64_r100_vram_start = .;',
    '    table_100 = . + 0x00000000;',
    '    objects/c/func_a.o(.rodata)',
    '    __ob64_r100_vram_end = .;',
    '  }',
    '  .ob64.r200 0x80200000 : AT(0x00200000)',
    '  {',
    '    __ob64_r200_vram_start = .;',
    '    table_200 = . + 0x00000000;',
    '    objects/c/func_b.o(.rodata)',
    '    __ob64_r200_vram_end = .;',
    '  }',
    '}',
  ].join('\n');
  verifySharedAuxiliaryScript(phase8, validScript);

  const rogueScript = validScript.replace(
    '  .ob64.r200',
    '  .ob64.r999 0x80300000 : AT(0x00300000)\n  {\n    objects/c/rogue.o(.rodata)\n  }\n  .ob64.r200',
  );
  assert.throws(() => verifySharedAuxiliaryScript(phase8, rogueScript), /\.rodata selector census drift/);

  const wildcardScript = validScript.replace(
    '  .ob64.r200',
    '  .ob64.r999 0x80300000 : AT(0x00300000)\n  {\n    *(.rodata)\n  }\n  .ob64.r200',
  );
  assert.throws(() => verifySharedAuxiliaryScript(phase8, wildcardScript), /\.rodata selector census drift/);
}

// 7. CRLF regex check matching compiler.js gate
{
  const re = /^[ \t]*\.section[ \t]+\.rodata[ \t]*\r?$/m;
  const crlfAfterOnly = '\t.text\r\n.section\t.rodata\r\n\t.text\r\n\tli.d\t$f2,1.5\r\n';
  const match = re.exec(crlfAfterOnly);
  assert(match !== null, 'CRLF .section .rodata must match');
  assert(!/^[ \t]+li\.[ds]\b/m.test(crlfAfterOnly.slice(0, match.index)), 'li.d after CRLF .section .rodata must not satisfy pre-rodata gate');
}

console.log('auxiliary_mixed_rodata: PASS');
