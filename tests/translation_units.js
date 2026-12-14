'use strict';

const assert = require('assert');
const fs = require('fs');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const p8 = require('../tools/lib/phase8_matching_c');
const activeTargets = require('../tools/lib/active_targets');
const cp = require('../tools/lib/compiler_profiles');
const logical = require('../tools/lib/logical_functions');
const policy = require('../tools/lib/source_policy');
const realTc = require('../tools/lib/real_mips_toolchain');
const diffCache = require('../tools/lib/diff_object_cache');
const compilationGroups = require('../tools/lib/compilation_groups');
const tuLib = require('../tools/lib/translation_units');
const textContract = require('../tools/lib/text_contract');
const { adjustTuAssembly } = require('../tools/lib/phase8/assembly');
const { verifyAuxiliaryMapOwner, verifyInteriorGroupMapOwners, verifyTuDataOwnership, phase8VerificationModel, verifyElfRomBinding } = require('../tools/lib/phase8/verify');
const { orderedAuxiliaryGroup, sharedAuxiliaryContributions } = require('../tools/lib/phase8/layout_link');

function makeScratchRow(out, rom, index, start, bytes, vram, executable, name, slabId = 'tu-test-slab', extra = {}) {
  const file = `row_${index}.s`;
  const words = [];
  for (let i = 0; i < bytes; i += 4) {
    const word = rom.readUInt32BE(start + i);
    words.push(`/* ${p7.hex(start + i)} ${p7.hex(vram + i)} ${p7.hex(word)} */ .word ${p7.hex(word)}`);
  }
  const original = Buffer.from(`.set noat\n.set noreorder\n.text\n${name}:\n${words.join('\n')}\n`);
  fs.writeFileSync(path.join(out, file), original);
  const rel = path.relative(p7.ROOT, path.join(out, file)).replace(/\\/g, '/');
  return {
    index,
    primaryId: `fixture:${index}`,
    primaryClass: executable ? 'code' : 'data',
    ambiguous: false,
    inputKind: 'tracked-assembly',
    romStart: start,
    romEndExclusive: start + bytes,
    bytes,
    ...extra,
    part: {
      name,
      file: rel,
      sha256: p7.sha256Buffer(original),
      textBytes: original.length,
      symbolByteOffset: 0,
      chunkIndex: executable ? 16 : 20,
    },
    slices: [{
      ordinal: index,
      rowIndex: index,
      sectionName: `.ob64.r${index}`,
      phdrName: `p${index}`,
      sliceIndex: 0,
      sliceCount: 1,
      romStart: start,
      romEndExclusive: start + bytes,
      bytes,
      vramStart: vram,
      vramEndExclusive: vram + bytes,
      executable,
      placementKind: 'non-descriptor-load-slab',
      overlayDescriptorId: null,
      overlaySection: null,
      loadSlabId: slabId,
      nonExecutableRangeId: null,
      executableRangeId: null,
    }],
  };
}

function makeTargetFromRow(phase8, row, sourceRel, sourceAbs, textBytes, options = {}) {
  const slice = row.slices[0];
  const sym = options.symbol || row.part.name;
  const owner = {
    ownerIndex: 0,
    logicalOffset: 0,
    logicalEnd: textBytes.length,
    rowIndex: row.index,
    row,
    primaryId: row.primaryId,
    chunkIndex: row.part.chunkIndex,
    sectionName: slice.sectionName,
    symbol: sym,
    originalAssembly: row.part.file,
    originalAssemblySha256: row.part.sha256,
    bytes: textBytes.length,
    romStartNumber: row.romStart,
    romEndNumber: row.romEndExclusive,
    vramStartNumber: slice.vramStart,
    vramEndNumber: slice.vramEndExclusive,
    expectedTextSha256: p7.sha256Buffer(textBytes),
  };
  const profileId = options.compilerProfileId || 'kmc-o2';
  const profile = phase8.compilerProfiles.profilesById.get(profileId);
  return {
    ...owner,
    source: sourceRel,
    sourceSha256: p7.sha256File(sourceAbs),
    rows: [row],
    model: options.model || phase8.model,
    textOwners: [owner],
    multiOwner: false,
    multiOwnerContract: null,
    overlayDescriptorId: null,
    descriptorRawSha256: null,
    compilerProfileId: profileId === 'kmc-o2' ? null : profileId,
    compilerProfile: profile,
    compilerTextTrailingZeroBytes: options.compilerTextTrailingZeroBytes || 0,
    nativeTextTail: options.nativeTextTail || null,
    compilerTextFunctions: options.compilerTextFunctions || [{
      symbol: sym,
      offset: '0x00000000',
      offsetNumber: 0,
      bytes: textBytes.length - (options.compilerTextTrailingZeroBytes || 0),
      binding: 'GLOBAL',
      entryEvidence: 'owner',
    }],
    compilerTextFunctionsExplicit: Boolean(options.nativeTextTail),
    auxiliarySections: options.auxiliarySections || [],
    legacyAncillaryRelocations: [],
    expectedRelocations: options.expectedRelocations || [],
    translationUnitId: options.translationUnitId || null,
  };
}

async function main() {
  const phase8 = p8.loadPhase8Model();
  const tc = realTc.assertToolchainAvailable(realTc.loadToolchainConfig());
  const local = JSON.parse(fs.readFileSync(path.join(p7.ROOT, 'config/local-tools.json'), 'utf8'));
  const kmcO2 = phase8.compilerProfiles.profilesById.get('kmc-o2');
  const idoProfile = phase8.compilerProfiles.profilesById.get('ido-5.3-o2-mips2');
  const verifiedCompiler = p8.verifyCompiler(phase8, local.compiler);
  const assemblerInfo = { bytes: fs.statSync(tc.assemblerAbs).size, sha256: p7.sha256File(tc.assemblerAbs) };
  const objcopyInfo = { bytes: fs.statSync(tc.objcopyAbs).size, sha256: p7.sha256File(tc.objcopyAbs) };

  fs.mkdirSync(path.join(p7.ROOT, 'build/tests'), { recursive: true });
  const out = fs.mkdtempSync(path.join(p7.ROOT, 'build/tests/tu-'));
  const checks = [];
  const pass = (name) => checks.push(name);

  // 1. Registry & bind negative controls
  {
    const liveCfg = JSON.parse(fs.readFileSync(tuLib.CONFIG_PATH, 'utf8'));
    const liveReg = tuLib.registry(liveCfg, 'us-rev0', phase8.compilerProfiles);
    assert.equal(liveReg.length, liveCfg.units.length);
    assert.equal(tuLib.registry({ schemaVersion: 1, profile: 'us-rev0', units: [] }, 'us-rev0', phase8.compilerProfiles).length, 0);

    const dummySrc = path.join(out, 'neg_dummy.c');
    fs.writeFileSync(dummySrc, 'int a(void){return 1;}\nint b(void){return 2;}\n');
    const dummyRel = path.relative(p7.ROOT, dummySrc).replace(/\\/g, '/');

    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: 'bad-hyphen', source: dummyRel, members: ['a', 'b'] }],
    }, 'us-rev0', phase8.compilerProfiles), /identity or member count is malformed/);

    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: 'too_small', source: dummyRel, members: ['a'] }],
    }, 'us-rev0', phase8.compilerProfiles), /identity or member count is malformed/);

    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [
        { id: 'dup_unit', source: dummyRel, members: ['a', 'b'] },
        { id: 'dup_unit', source: dummyRel, members: ['c', 'd'] },
      ],
    }, 'us-rev0', phase8.compilerProfiles), /identity or member count is malformed/);

    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: 'redundant_prof', source: dummyRel, compilerProfile: 'kmc-o2', members: ['a', 'b'] }],
    }, 'us-rev0', phase8.compilerProfiles), /invalid or redundant/);

    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: 'dup_mem', source: dummyRel, members: ['a', { symbol: 'a', local: true }] }],
    }, 'us-rev0', phase8.compilerProfiles), /invalid or duplicated/);

    const rom = Buffer.alloc(0x1000);
    const r1 = makeScratchRow(out, rom, 9001, 0x100, 0x10, 0x80010000, true, 'neg_a');
    const r2 = makeScratchRow(out, rom, 9002, 0x120, 0x10, 0x80010020, true, 'neg_b'); // non-contiguous gap
    const r3 = makeScratchRow(out, rom, 9003, 0x110, 0x10, 0x80010010, true, 'neg_c', 'tu-test-slab', { retainedPadding: { edge: 'terminal' } });
    const r4 = makeScratchRow(out, rom, 9004, 0x120, 0x10, 0x80010020, true, 'neg_d');

    // Non-contiguous ROM/VRAM rejection
    {
      const reg = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'non_contig', source: dummyRel, members: ['neg_a', 'neg_b'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      const t1 = makeTargetFromRow(phase8, r1, dummyRel, dummySrc, Buffer.alloc(0x10), { translationUnitId: 'non_contig' });
      const t2 = makeTargetFromRow(phase8, r2, dummyRel, dummySrc, Buffer.alloc(0x10), { translationUnitId: 'non_contig' });
      assert.throws(() => tuLib.bind(reg, [t1, t2], { model: phase8.model, compilationGroups: [] }), /not contiguous/);
    }

    // Retained padding terminal cut on non-final member rejection
    {
      const reg = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'bad_pad', source: dummyRel, members: ['neg_c', 'neg_d'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      const t3 = makeTargetFromRow(phase8, r3, dummyRel, dummySrc, Buffer.alloc(0x10), { translationUnitId: 'bad_pad' });
      const t4 = makeTargetFromRow(phase8, r4, dummyRel, dummySrc, Buffer.alloc(0x10), { translationUnitId: 'bad_pad' });
      assert.throws(() => tuLib.bind(reg, [t3, t4], { model: phase8.model, compilationGroups: [] }), /retainedPadding/);
    }

    // IDO TU with local: true rejection & non-16-byte total rejection
    {
      const r5 = makeScratchRow(out, rom, 9005, 0x200, 0x0C, 0x80010100, true, 'neg_ido_a');
      const r6 = makeScratchRow(out, rom, 9006, 0x20C, 0x08, 0x8001010C, true, 'neg_ido_b'); // total 20 B (not % 16)
      const regLocal = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'ido_local', source: dummyRel, compilerProfile: 'ido-5.3-o2-mips2', members: [{ symbol: 'neg_ido_a', local: true }, 'neg_ido_b'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      const t5 = makeTargetFromRow(phase8, r5, dummyRel, dummySrc, Buffer.alloc(0x0C), { translationUnitId: 'ido_local', compilerProfileId: 'ido-5.3-o2-mips2' });
      const t6 = makeTargetFromRow(phase8, r6, dummyRel, dummySrc, Buffer.alloc(0x08), { translationUnitId: 'ido_local', compilerProfileId: 'ido-5.3-o2-mips2' });
      assert.throws(() => tuLib.bind(regLocal, [t5, t6], { model: phase8.model, compilationGroups: [] }), /does not support local/);

      const regAlign = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'ido_align', source: dummyRel, compilerProfile: 'ido-5.3-o2-mips2', members: ['neg_ido_a', 'neg_ido_b'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      const t5b = makeTargetFromRow(phase8, r5, dummyRel, dummySrc, Buffer.alloc(0x0C), { translationUnitId: 'ido_align', compilerProfileId: 'ido-5.3-o2-mips2' });
      const t6b = makeTargetFromRow(phase8, r6, dummyRel, dummySrc, Buffer.alloc(0x08), { translationUnitId: 'ido_align', compilerProfileId: 'ido-5.3-o2-mips2' });
      assert.throws(() => tuLib.bind(regAlign, [t5b, t6b], { model: phase8.model, compilationGroups: [] }), /16-byte aligned/);
    }

    // Non-TU target carrying R_MIPS_26 addend rejection
    {
      const r7 = makeScratchRow(out, rom, 9007, 0x300, 0x10, 0x80010300, true, 'neg_plain');
      const t7 = makeTargetFromRow(phase8, r7, dummyRel, dummySrc, Buffer.alloc(0x10), {
        expectedRelocations: [{ offset: '0x00000000', type: 'R_MIPS_26', symbol: '.text', addend: '0x00000000' }],
      });
      assert.throws(() => tuLib.bind([], [t7], { model: phase8.model, compilationGroups: [] }), /non-TU target cannot specify addend/);
    }

    // multiOwner target requiring a multiOwnerPhysicalInterface rejected early in bind()
    {
      const r8 = makeScratchRow(out, rom, 9008, 0x400, 0x10, 0x80010400, true, 'neg_mo_a');
      const r9 = makeScratchRow(out, rom, 9009, 0x410, 0x10, 0x80010410, true, 'neg_mo_phys_raw');
      const r10 = makeScratchRow(out, rom, 9010, 0x420, 0x10, 0x80010420, true, 'neg_mo_cont');
      const regMo = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'bad_mo_phys', source: dummyRel, members: ['neg_mo_a', 'neg_mo_b'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      const t8 = makeTargetFromRow(phase8, r8, dummyRel, dummySrc, Buffer.alloc(0x10), { translationUnitId: 'bad_mo_phys' });
      const t9 = makeTargetFromRow(phase8, r9, dummyRel, dummySrc, Buffer.alloc(0x20), { symbol: 'neg_mo_b', translationUnitId: 'bad_mo_phys' });
      t9.multiOwner = true;
      t9.textOwners = [
        { ...t9.textOwners[0], symbol: 'neg_mo_phys_raw', ownerSymbolInSlice: true, bytes: 0x10, logicalEnd: 0x10, romEndNumber: 0x420, vramEndNumber: 0x80010420 },
        { ...makeTargetFromRow(phase8, r10, dummyRel, dummySrc, Buffer.alloc(0x10)).textOwners[0], ownerIndex: 1, logicalOffset: 0x10, logicalEnd: 0x20 },
      ];
      assert.throws(() => tuLib.bind(regMo, [t8, t9], { model: phase8.model, compilationGroups: [] }), /incompatible producer mode/);
    }
  }
  pass('tu-config-and-bind-negative-controls');

  // 2. Real KMC 3-member TU: 1 static helper + 2 GLOBAL callers + 2 switch tables sharing one data row + long TU ID
  {
    const tuId = 'tu_test_long_unit_name_e2e';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const srcCode = [
      'static int tu_local_helper(int x) {',
      '    return (x * 3) + 7;',
      '}',
      '',
      'int tu_mid_switch(int a, int b) {',
      '    int v = tu_local_helper(a);',
      '    switch (b) {',
      '        case 0: return v + 11;',
      '        case 1: return v + 22;',
      '        case 2: return v + 33;',
      '        case 3: return v + 44;',
      '        case 4: return v + 55;',
      '        case 5: return v + 66;',
      '        default: return v;',
      '    }',
      '}',
      '',
      'int tu_end_switch(int a, int b) {',
      '    int v = tu_mid_switch(a, b);',
      '    switch (a) {',
      '        case 0: return v ^ 0x10;',
      '        case 1: return v ^ 0x20;',
      '        case 2: return v ^ 0x30;',
      '        case 3: return v ^ 0x40;',
      '        case 4: return v ^ 0x50;',
      '        case 5: return v ^ 0x60;',
      '        default: return v ^ 0x70;',
      '    }',
      '}',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);

    // Standalone sibling target to exercise diff_object_cache sibling TU miss -> hit
    const sibAbs = path.join(out, 'tu_standalone_req.c');
    const sibRel = path.relative(p7.ROOT, sibAbs).replace(/\\/g, '/');
    fs.writeFileSync(sibAbs, 'int tu_standalone_req(int x) { return x + 1; }\r\n');

    // Probe compiled assembly with real KMC 2.7.2 + GNU as/ld to derive exact ROM ground truth
    const probeDir = path.join(out, 'kmc-tu-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'tu_local_helper', source: srcRel, bytes: 4 }]).targets[0];
    assert.equal(rawCl.class, 'PURE_C');
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'tu.compiler.s', 'in.c'], { cwd: probeDir });
    const probeTuSpec = {
      id: tuId,
      tuTextSection: tuLib.tuTextSectionName(tuId),
      auxiliaries: [
        { inputSection: tuLib.tuAuxiliarySectionName(tuId, 0), isEdgePadding: false, auxiliary: { kind: 'switch-table', compilerSection: '.rodata' } },
        { inputSection: tuLib.tuAuxiliarySectionName(tuId, 1), isEdgePadding: false, auxiliary: { kind: 'switch-table', compilerSection: '.rodata' } },
      ],
    };
    const probeAdj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'tu.compiler.s')), probeTuSpec);
    fs.writeFileSync(path.join(probeDir, 'tu.adj.s'), probeAdj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'tu.asm.o', 'tu.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'tu.asm.o'));
    const tuSec = asmElf.sections.find((s) => s.name === probeTuSpec.tuTextSection);
    assert(tuSec, 'expected TU text section');
    const fnByName = (name) => asmElf.symbols.find((s) => s.name === name && s.symbolType === 2 && s.sectionIndex === tuSec.index);
    const fn0 = fnByName('tu_local_helper');
    const fn1 = fnByName('tu_mid_switch');
    const fn2 = fnByName('tu_end_switch');
    assert(fn0 && fn1 && fn2);
    assert.equal(fn0.binding, 0, 'expected STB_LOCAL for static helper');
    assert.equal(fn1.binding, 1);
    assert.equal(fn2.binding, 1);
    assert.equal(fn0.value, 0);
    assert.equal(fn1.value, fn0.size);
    assert.equal(fn2.value, fn0.size + fn1.size);
    assert.equal(fn0.size + fn1.size + fn2.size, tuSec.size);

    const ro0Sec = asmElf.sections.find((s) => s.name === tuLib.tuAuxiliarySectionName(tuId, 0));
    const ro1Sec = asmElf.sections.find((s) => s.name === tuLib.tuAuxiliarySectionName(tuId, 1));
    assert(ro0Sec && ro1Sec, 'expected 2 pure switch-table sections in TU object');
    assert.equal(ro0Sec.size, 24);
    assert.equal(ro1Sec.size, 24);

    // Probe standalone target bytes
    const sibRawCl = policy.classifyTargetSources([{ symbol: 'tu_standalone_req', source: sibRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'sib.c'), policy.compilationInputBytes(sibRawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'sib.s', 'sib.c'], { cwd: probeDir });
    fs.writeFileSync(path.join(probeDir, 'sib.adj.s'), p8.adjustSectionAssembly(fs.readFileSync(path.join(probeDir, 'sib.s')), '.ob64.r9204'));
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'sib.o', 'sib.adj.s'], { cwd: probeDir });
    const sibElf = p7.parseElfFile(path.join(probeDir, 'sib.o'));
    const sibBytes = Buffer.from(p7.elfSectionBytes(sibElf, sibElf.sections.find((s) => s.name === '.ob64.r9204')));

    // Split probe object and link at fixed VRAMs to capture exact linked ROM bytes & relocations
    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'tu.asm.o')),
      probeTuSpec.tuTextSection,
      [
        { sectionName: '.ob64.r9201', bytes: fn0.size },
        { sectionName: '.ob64.r9202', bytes: fn1.size },
        { sectionName: '.ob64.r9203', bytes: fn2.size },
      ],
      [
        { symbol: 'tu_local_helper', offsetNumber: fn0.value, bytes: fn0.size, binding: 'LOCAL' },
        { symbol: 'tu_mid_switch', offsetNumber: fn1.value, bytes: fn1.size, binding: 'GLOBAL' },
        { symbol: 'tu_end_switch', offsetNumber: fn2.value, bytes: fn2.size, binding: 'GLOBAL' },
      ],
    );
    fs.writeFileSync(path.join(probeDir, 'tu.split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'tu.split.o'));

    const textBaseRom = 0x100;
    const textBaseVram = 0x80050000;
    const dataRom = 0x800;
    const dataVram = 0x80051000;
    const sibRom = 0x900;
    const sibVram = 0x80052000;

    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9201 ${p7.hex(textBaseVram + fn0.value)} : AT(${p7.hex(textBaseRom + fn0.value)}) { tu.split.o(.ob64.r9201) }`,
      `  .ob64.r9202 ${p7.hex(textBaseVram + fn1.value)} : AT(${p7.hex(textBaseRom + fn1.value)}) { tu.split.o(.ob64.r9202) }`,
      `  .ob64.r9203 ${p7.hex(textBaseVram + fn2.value)} : AT(${p7.hex(textBaseRom + fn2.value)}) { tu.split.o(.ob64.r9203) }`,
      `  .ob64.r9200 ${p7.hex(dataVram)} : AT(${p7.hex(dataRom)}) { tu.split.o(${probeTuSpec.auxiliaries[0].inputSection}) tu.split.o(${probeTuSpec.auxiliaries[1].inputSection}) }`,
      `  .ob64.r9204 ${p7.hex(sibVram)} : AT(${p7.hex(sibRom)}) { sib.o(.ob64.r9204) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'tu.split.o', 'sib.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const linked0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9201')));
    const linked1 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9202')));
    const linked2 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9203')));
    const linkedData = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9200')));
    assert.equal(linkedData.length, ro0Sec.size + ro1Sec.size);

    const rom = Buffer.alloc(0x1000);
    linked0.copy(rom, textBaseRom + fn0.value);
    linked1.copy(rom, textBaseRom + fn1.value);
    linked2.copy(rom, textBaseRom + fn2.value);
    linkedData.copy(rom, dataRom);
    sibBytes.copy(rom, sibRom);

    const rowData = makeScratchRow(out, rom, 9200, dataRom, linkedData.length, dataVram, false, 'D_80051000');
    const row0 = makeScratchRow(out, rom, 9201, textBaseRom + fn0.value, fn0.size, textBaseVram + fn0.value, true, 'tu_local_helper');
    const row1 = makeScratchRow(out, rom, 9202, textBaseRom + fn1.value, fn1.size, textBaseVram + fn1.value, true, 'tu_mid_switch');
    const row2 = makeScratchRow(out, rom, 9203, textBaseRom + fn2.value, fn2.size, textBaseVram + fn2.value, true, 'tu_end_switch');
    const rowSib = makeScratchRow(out, rom, 9204, sibRom, sibBytes.length, sibVram, true, 'tu_standalone_req');
    const subModel = {
      ...phase8.model,
      rows: [rowData, row0, row1, row2, rowSib],
      slices: [rowData, row0, row1, row2, rowSib].flatMap((r) => r.slices),
      nonDescriptorLoadSlabs: [
        ...phase8.model.nonDescriptorLoadSlabs,
        { id: 'tu-test-slab', kind: 'loader-dma', romStart: 0, romEndExclusive: 0x2000, vramStart: 0x8004FF00, vramEndExclusive: 0x80053000 },
      ],
    };

    const rawRo0 = Buffer.from(p7.elfSectionBytes(splitElf, splitElf.sections.find((s) => s.name === probeTuSpec.auxiliaries[0].inputSection)));
    const rawRo1 = Buffer.from(p7.elfSectionBytes(splitElf, splitElf.sections.find((s) => s.name === probeTuSpec.auxiliaries[1].inputSection)));
    const makeAux = (fragIndex, inputSection, rawBytes, linkedSlice, offsetInRow, alignment) => ({
      kind: 'switch-table',
      compilerSection: '.rodata',
      tuInputSection: inputSection,
      outputSection: '.ob64.r9200',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment,
      romStart: p7.hex(dataRom + offsetInRow),
      romEndExclusive: p7.hex(dataRom + offsetInRow + rawBytes.length),
      romStartNumber: dataRom + offsetInRow,
      romEndNumber: dataRom + offsetInRow + rawBytes.length,
      vramStart: p7.hex(dataVram + offsetInRow),
      vramEndExclusive: p7.hex(dataVram + offsetInRow + rawBytes.length),
      vramStartNumber: dataVram + offsetInRow,
      vramEndNumber: dataVram + offsetInRow + rawBytes.length,
      bytes: rawBytes.length,
      entries: rawBytes.length / 4,
      entryBytes: rawBytes.length,
      trailingPaddingBytes: 0,
      expectedTrailingPaddingSha256: p7.sha256Buffer(Buffer.alloc(0)),
      expectedObjectSha256: p7.sha256Buffer(rawBytes),
      expectedLinkedSha256: p7.sha256Buffer(linkedSlice),
      preservedTail: null,
      preservedPrefix: null,
      retainedInteriorBefore: null,
      sourceObjectPrefix: null,
      ownerRowIndex: 9200,
      ownerPrimaryId: rowData.primaryId,
      ownerChunkIndex: 20,
      ownerMultiSlice: false,
      ownerFragmentIndex: fragIndex,
      ownerFragmentCount: 2,
      ownerVramStartNumber: dataVram,
      ownerVramEndNumber: dataVram + linkedData.length,
      ownerRomStartNumber: dataRom,
      ownerRomEndNumber: dataRom + linkedData.length,
      ownerSectionBytes: linkedData.length,
      ownerOriginalAssembly: rowData.part.file,
      ownerOriginalAssemblySha256: rowData.part.sha256,
      ownerSymbol: 'D_80051000',
      ownerSymbolVram: dataVram,
      ownerSymbolInSlice: true,
      ownerSymbolSection: '.ob64.r9200',
      ownerPrefixSection: fragIndex === 0 ? '.ob64.r9200.prefix' : null,
      ownerPrefixBytes: 0,
      ownerPrefixAlignment: 4,
      ownerPrefixSha256: p7.sha256Buffer(Buffer.alloc(0)),
      ownerPrefixRomStartNumber: dataRom,
      ownerPrefixRomEndNumber: dataRom,
      ownerPrefixVramStartNumber: dataVram,
      ownerPrefixVramEndNumber: dataVram,
      ownerTailSection: '.ob64.r9200.tail',
      ownerTailBytes: 0,
      ownerTailAlignment: 4,
      ownerTailSha256: p7.sha256Buffer(Buffer.alloc(0)),
      ownerTailRomStartNumber: dataRom + linkedData.length,
      ownerTailRomEndNumber: dataRom + linkedData.length,
      ownerTailVramStartNumber: dataVram + linkedData.length,
      ownerTailVramEndNumber: dataVram + linkedData.length,
      expectedRelocations: [],
    });

    const aux1 = makeAux(0, probeTuSpec.auxiliaries[0].inputSection, rawRo0, linkedData.subarray(0, rawRo0.length), 0, ro0Sec.alignment);
    const aux2 = makeAux(1, probeTuSpec.auxiliaries[1].inputSection, rawRo1, linkedData.subarray(rawRo0.length), rawRo0.length, ro1Sec.alignment);

    const t0 = makeTargetFromRow(phase8, row0, srcRel, srcAbs, linked0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, row1, srcRel, srcAbs, linked1, { model: subModel, translationUnitId: tuId, auxiliarySections: [aux1] });
    const t2 = makeTargetFromRow(phase8, row2, srcRel, srcAbs, linked2, { model: subModel, translationUnitId: tuId, auxiliarySections: [aux2] });
    const tSib = makeTargetFromRow(phase8, rowSib, sibRel, sibAbs, sibBytes, { model: subModel });

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{
        id: tuId,
        source: srcRel,
        members: [
          { symbol: 'tu_local_helper', local: true },
          'tu_mid_switch',
          'tu_end_switch',
        ],
      }],
    }, 'us-rev0', phase8.compilerProfiles);

    const subTargets = [t0, t1, t2, tSib];
    // Bind first with empty relocations to attach TU metadata, then extract exact relocations and re-bind cleanly!
    const boundFirst = tuLib.bind(reg, subTargets, { model: subModel, compilationGroups: [] });
    assert.equal(boundFirst.length, 1);
    assert.equal(t0.isLocalFunction, true);
    assert.equal(t0.compilerTextFunctions[0].binding, 'LOCAL');
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    t2.expectedRelocations = p8.relocationRecords(splitElf, t2);
    tSib.expectedRelocations = p8.relocationRecords(sibElf, tSib);
    aux1.expectedRelocations = p8.auxiliaryRelocationRecords(splitElf, t1, aux1);
    aux2.expectedRelocations = p8.auxiliaryRelocationRecords(splitElf, t2, aux2);

    // Verify intra-TU R_MIPS_26 .text addends were captured accurately!
    const t1CallRel = t1.expectedRelocations.find((r) => r.type === 'R_MIPS_26' && r.symbol === '.text');
    assert(t1CallRel && t1CallRel.addend === p7.hex(fn0.value), `expected t1 intra-TU R_MIPS_26 .text addend ${p7.hex(fn0.value)}, got ${JSON.stringify(t1CallRel)}`);
    const t2CallRel = t2.expectedRelocations.find((r) => r.type === 'R_MIPS_26' && r.symbol === '.text');
    assert(t2CallRel && t2CallRel.addend === p7.hex(fn1.value), `expected t2 intra-TU R_MIPS_26 .text addend ${p7.hex(fn1.value)}, got ${JSON.stringify(t2CallRel)}`);

    // Re-bind with populated expectedRelocations so bind() validates every addend!
    for (const t of [t0, t1, t2]) {
      delete t.translationUnit;
      delete t.tuMemberIndex;
      delete t.tuOffset;
      delete t.isLocalFunction;
      t.compilerTextFunctions[0].binding = 'GLOBAL';
    }
    const boundTus = tuLib.bind(reg, subTargets, { model: subModel, compilationGroups: [] });
    const subPhase8 = { ...phase8, model: subModel, targets: subTargets, compilationGroups: [], translationUnits: boundTus };

    // Exercise resolveAuxiliarySectionContracts with TU-relative addends for non-zero-offset TU members (t1, t2)
    // and verify an out-of-member addend pointing into t0 is rejected fail-closed.
    {
      const active = require('../tools/lib/active_targets');
      const resolveRawAux = (target, aux) => active.resolveAuxiliarySectionContracts(subModel, rom, target, [{
        kind: aux.kind,
        compilerSection: aux.compilerSection,
        outputSection: aux.outputSection,
        sectionType: aux.sectionType,
        sectionFlags: aux.sectionFlags,
        alignment: aux.alignment,
        romStart: aux.romStart,
        romEndExclusive: aux.romEndExclusive,
        romStartNumber: aux.romStartNumber,
        romEndNumber: aux.romEndNumber,
        vramStart: aux.vramStart,
        vramEndExclusive: aux.vramEndExclusive,
        vramStartNumber: aux.vramStartNumber,
        vramEndNumber: aux.vramEndNumber,
        bytes: aux.bytes,
        entries: aux.entries,
        entryBytes: aux.entryBytes,
        trailingPaddingBytes: aux.trailingPaddingBytes,
        expectedTrailingPaddingSha256: aux.expectedTrailingPaddingSha256,
        expectedObjectSha256: aux.expectedObjectSha256,
        expectedLinkedSha256: aux.expectedLinkedSha256,
        preservedPrefix: null,
        preservedTail: null,
        sourceObjectPrefix: null,
        expectedRelocations: aux.expectedRelocations,
      }]);
      const resolved1 = resolveRawAux(t1, aux1);
      const resolved2 = resolveRawAux(t2, aux2);
      assert.equal(resolved1.length, 1);
      assert.equal(resolved2.length, 1);
      assert(Number.parseInt(aux1.expectedRelocations[0].addend.slice(2), 16) >= t1.tuOffset);
      assert(Number.parseInt(aux2.expectedRelocations[0].addend.slice(2), 16) >= t2.tuOffset);
      assert.throws(() => resolveRawAux(t1, {
        ...aux1,
        expectedRelocations: [
          { ...aux1.expectedRelocations[0], addend: '0x00000000' },
          ...aux1.expectedRelocations.slice(1),
        ],
      }), /outside its accepted text owner/);
    }

    // Verify source_policy deduplication across TU members
    const classified = policy.classifyTargetSources(subTargets);
    assert.equal(classified.status, 'pass');
    assert.equal(classified.targets.length, 4);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    assert.equal(clBySym.get('tu_local_helper').class, 'PURE_C');
    assert.equal(clBySym.get('tu_mid_switch').class, 'PURE_C');
    assert.equal(clBySym.get('tu_end_switch').class, 'PURE_C');
    assert.equal(clBySym.get('tu_local_helper').digest, clBySym.get('tu_mid_switch').digest);

    // Sync compile all 3 TU members (compiles TU once, reuses for members 1 and 2) + async compile
    const syncOut = path.join(out, 'kmc-tu-sync');
    const asyncOut = path.join(out, 'kmc-tu-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const syncCompiled = new Map();
    for (const target of subTargets) {
      syncCompiled.set(target.symbol, p8.compileTarget(subPhase8, target, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, {
        classification: clBySym.get(target.symbol),
      }));
    }
    const asyncCompiled = await p8.compileTargetsParallel(subPhase8, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, clBySym);
    for (const target of subTargets) {
      assert.equal(syncCompiled.get(target.symbol).objectSha256, asyncCompiled.get(target.symbol).objectSha256);
    }

    // Verify collapseManifest / manifestMembers round-trip
    const fakeLinkedObjects = [
      ...subTargets.map((target) => {
        const res = syncCompiled.get(target.symbol);
        return {
          ownerKind: 'matching-c-target',
          targetSymbol: target.symbol,
          path: res.objectRelative,
          bytes: fs.statSync(path.join(syncOut, ...res.objectRelative.split('/'))).size,
          sha256: res.objectSha256,
          textContract: res.textContract,
          objectEvidence: res.objectEvidence,
        };
      }),
    ];
    const collapsed = compilationGroups.collapseManifest(fakeLinkedObjects, subPhase8);
    const tuEntries = collapsed.filter((entry) => entry.ownerKind === 'matching-c-tu');
    assert.equal(tuEntries.length, 1, 'expected 1 collapsed matching-c-tu manifest record');
    assert.equal(tuEntries[0].path, tuLib.objectPath(t0));
    assert.equal(tuEntries[0].tuSha256, textContract.hash(tuLib.tuIdentity(t0.translationUnit)));
    assert.equal(tuEntries[0].members.length, 3);
    const expanded = compilationGroups.manifestMembers(collapsed, subPhase8);
    assert.equal(expanded.filter((entry) => entry.ownerKind === 'matching-c-target').length, 4);

    // Link with real GNU ld 2.6 using 39-char TU auxiliary section names!
    const tuObjRel = tuLib.objectPath(t0);
    const orderedMembers = [{ target: t1, auxiliary: aux1 }, { target: t2, auxiliary: aux2 }];
    assert.equal(orderedAuxiliaryGroup(orderedMembers), true);
    const expectedSharedContribs = sharedAuxiliaryContributions(orderedMembers);
    assert.equal(expectedSharedContribs.length, 2);
    assert.equal(expectedSharedContribs[0].section, tuLib.tuAuxiliarySectionName(tuId, 0));
    assert.equal(expectedSharedContribs[1].section, tuLib.tuAuxiliarySectionName(tuId, 1));

    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9201 ${p7.hex(textBaseVram + fn0.value)} : AT(${p7.hex(textBaseRom + fn0.value)}) { ${tuObjRel}(.ob64.r9201) }`,
      `  .ob64.r9202 ${p7.hex(textBaseVram + fn1.value)} : AT(${p7.hex(textBaseRom + fn1.value)}) { ${tuObjRel}(.ob64.r9202) }`,
      `  .ob64.r9203 ${p7.hex(textBaseVram + fn2.value)} : AT(${p7.hex(textBaseRom + fn2.value)}) { ${tuObjRel}(.ob64.r9203) }`,
      `  .ob64.r9200 ${p7.hex(dataVram)} : AT(${p7.hex(dataRom)}) { D_80051000 = .; ${tuObjRel}(${aux1.tuInputSection}) ${tuObjRel}(${aux2.tuInputSection}) }`,
      `  .ob64.r9204 ${p7.hex(sibVram)} : AT(${p7.hex(sibRom)}) { objects/c/tu_standalone_req.o(.ob64.r9204) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', tuObjRel, 'objects/c/tu_standalone_req.o'], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');

    // Verify STB_LOCAL symbol present in phase8.elf and verifyTargetMapOwner passes for all 3 TU members
    const linkedLocal = linkedElf.symbols.filter((s) => s.name === 'tu_local_helper' && s.symbolType === 2);
    const sec0 = linkedElf.sections.find((s) => s.name === '.ob64.r9201');
    assert.equal(linkedLocal.length, 1);
    assert.equal(linkedLocal[0].binding, 0);
    assert.equal(linkedLocal[0].value, textBaseVram);
    assert.equal(linkedLocal[0].size, fn0.size);
    assert.equal(linkedLocal[0].sectionIndex, sec0.index);

    tuLib.withTuEvidence(() => {
      for (const target of [t0, t1, t2]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clBySym.get(target.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        assert.equal(proofRes.proof.textContract.schemaVersion, 16);
        assert.equal(proofRes.proof.textContract.mode, 'translation-unit');
        assert.equal(proofRes.proof.objectEvidence.schemaVersion, 27);
        assert.equal(proofRes.proof.objectEvidence.assemblyMode, 'translation-unit-split');
        assert.equal(proofRes.proof.assemblyContract.relocatableContainerSplit, true);
        tuLib.validateProof(proofRes.proof);
        const mapOwner = p8.verifyTargetMapOwner(target, mapText, subTargets);
        assert.equal(mapOwner.linkedOwner, tuObjRel);
      }
      const emptyTail = { tailBytes: 0, objectRelative: null, inputSection: '.ob64.r9200.tail' };
      verifyAuxiliaryMapOwner(t1, aux1, emptyTail, mapText);
      verifyAuxiliaryMapOwner(t2, aux2, emptyTail, mapText);
      verifyInteriorGroupMapOwners(subPhase8, mapText);
    });

    // Negative proof schema controls
    {
      const proofRes = p8.deriveSourceObjectProof(subPhase8, t0, syncOut, clBySym.get(t0.symbol), linkedElf, rom);
      const badSplit = structuredClone(proofRes.proof);
      badSplit.assemblyContract.relocatableContainerSplit = false;
      assert.throws(() => tuLib.validateProof(badSplit), /proof schema drift/);

      const badVer = structuredClone(proofRes.proof);
      badVer.objectEvidence.schemaVersion = 26;
      assert.throws(() => tuLib.validateProof(badVer), /proof schema drift/);
    }

    // diff_object_cache sync miss -> hit + async tu-requested
    const cacheRoot = path.join(out, 'cache-kmc-tu');
    const cacheOpts = {
      phase8: subPhase8,
      compiler: local.compiler,
      verifiedCompiler,
      assembler: assemblerInfo,
      objcopy: objcopyInfo,
      assemblerPath: tc.assemblerAbs,
      objcopyPath: tc.objcopyAbs,
      preprocessor: classified.preprocessor,
      classificationBySymbol: clBySym,
      cacheRoot,
    };
    const missOut = path.join(out, 'kmc-tu-cache-miss');
    const hitOut = path.join(out, 'kmc-tu-cache-hit');
    const asyncReqOut = path.join(out, 'kmc-tu-cache-async-req');
    fs.mkdirSync(missOut);
    fs.mkdirSync(hitOut);
    fs.mkdirSync(asyncReqOut);

    const missRun = diffCache.compileDiffTargets({ ...cacheOpts, requestedTargets: [tSib], output: missOut });
    assert.equal(missRun.cache.misses, 1, 'expected 1 TU miss');
    assert.equal(missRun.cache.hits, 0);
    assert.equal(missRun.cache.requestedFresh, 1);
    assert.equal(missRun.cache.compilerInvocations, 2, '1 TU compile + 1 requested sibling compile');
    assert.equal(missRun.compiled.size, 4);

    const hitRun = diffCache.compileDiffTargets({ ...cacheOpts, requestedTargets: [tSib], output: hitOut });
    assert.equal(hitRun.cache.hits, 1, 'expected 1 TU cache hit');
    assert.equal(hitRun.cache.misses, 0);
    assert.equal(hitRun.cache.compilerInvocations, 1, '0 TU compiles + 1 requested sibling compile');
    assert.equal(hitRun.compiled.get('tu_mid_switch').objectSha256, missRun.compiled.get('tu_mid_switch').objectSha256);

    const asyncReqRun = await diffCache.compileDiffTargetsAsync({ ...cacheOpts, requestedTargets: [t2], output: asyncReqOut });
    assert.equal(asyncReqRun.cache.requestedFresh, 1, 'expected 1 tu-requested compilation');
    assert.equal(asyncReqRun.compiled.size, 4);
    assert.equal(asyncReqRun.compiled.get('tu_local_helper').objectSha256, missRun.compiled.get('tu_local_helper').objectSha256);

    // Negative relocation tamper: wrong addend must fail compiledMember!
    const badT2 = {
      ...t2,
      expectedRelocations: t2.expectedRelocations.map((r) => (
        r.type === 'R_MIPS_26' && r.symbol === '.text' ? { ...r, addend: '0x00000000' } : r
      )),
    };
    assert.throws(() => tuLib.compiledMember(badT2, syncOut, clBySym.get('tu_end_switch'), null, { enforceAcceptedContract: true }), /relocation contract drift/);

    // Negative local binding tamper: declaring static helper as GLOBAL must fail loadSharedTuEvidence!
    const badTu = {
      ...t0.translationUnit,
      functions: t0.translationUnit.functions.map((f, idx) => (idx === 0 ? { ...f, binding: 'GLOBAL' } : f)),
    };
    const badT0 = { ...t0, translationUnit: badTu };
    assert.throws(() => tuLib.loadSharedTuEvidence(badT0, syncOut), /translation-unit function projection drift/);
  }
  pass('kmc-tu-3member-static-dual-switch-e2e');

  // 3. Real IDO 5.3 direct-object 2-member TU with non-16-byte interior boundary & trailing zero padding
  {
    const tuId = 'tu_ido_two_fn';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    // fn0 = 8 bytes (jr $ra; addu $v0, $a0, $a1), fn1 calls fn0 -> fn1 starts at +8 (non-16-byte offset!)
    const srcCode = [
      'int tu_ido_leaf(int a, int b) {',
      '    return a + b;',
      '}',
      '',
      'int tu_ido_caller(int a, int b) {',
      '    return tu_ido_leaf(a, b) + 1;',
      '}',
      '',
    ].join('\n');
    fs.writeFileSync(srcAbs, srcCode);
    const probeDir = path.join(out, 'ido-tu-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'tu_ido_leaf', source: srcRel, bytes: 8 }]).targets[0];
    assert.equal(rawCl.class, 'PURE_C');

    // Probe raw IDO .o in a space-free temp dir (IDO 5.3 requirement)
    const os = require('os');
    const idoTmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-ido-tu-probe-'));
    const idoManifest = phase8.compilerProfiles.manifestByProfileId.get('ido-5.3-o2-mips2');
    const ccPath = path.join(p7.ROOT, ...idoManifest.driver.path.split('/'));
    const idoObjcopyPath = path.join(p7.ROOT, ...idoManifest.objcopy.path.split('/'));
    const gnuBinDir = path.dirname(path.resolve(tc.objcopyAbs));
    const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
    const pathKey = Object.keys(env).find((k) => k.toUpperCase() === 'PATH') || 'PATH';
    env[pathKey] = `${gnuBinDir}${path.delimiter}${env[pathKey]}`;
    fs.writeFileSync(path.join(idoTmpDir, 'in.c'), cp.normalizeLfInput(policy.compilationInputBytes(rawCl)));
    p7.run(ccPath, [...idoProfile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: idoTmpDir, env });
    p7.run(idoObjcopyPath, ['--remove-section=.mdebug', '--rename-section', `.text=${tuLib.tuTextSectionName(tuId)}`, 'raw.o', 'renamed.o'], { cwd: idoTmpDir });
    fs.copyFileSync(path.join(idoTmpDir, 'raw.o'), path.join(probeDir, 'raw.o'));
    fs.copyFileSync(path.join(idoTmpDir, 'renamed.o'), path.join(probeDir, 'renamed.o'));
    fs.rmSync(idoTmpDir, { recursive: true, force: true });
    const rawElf = p7.parseElfFile(path.join(probeDir, 'raw.o'));
    const rawText = rawElf.sections.find((s) => s.name === '.text');
    const f0 = rawElf.symbols.find((s) => s.name === 'tu_ido_leaf' && s.symbolType === 2);
    const f1 = rawElf.symbols.find((s) => s.name === 'tu_ido_caller' && s.symbolType === 2);
    assert(f0 && f1 && rawText);
    assert.equal(f0.value, 0);
    assert(f1.value % 16 !== 0, `expected non-16-byte interior function offset, got ${f1.value}`);
    const tailZero = rawText.size - (f1.value + f1.size);
    assert(tailZero >= 0 && rawText.size % 16 === 0);
    const owner1Bytes = rawText.size - f1.value;

    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'renamed.o')),
      tuLib.tuTextSectionName(tuId),
      [
        { sectionName: '.ob64.r9301', bytes: f1.value },
        { sectionName: '.ob64.r9302', bytes: owner1Bytes },
      ],
      [
        { symbol: 'tu_ido_leaf', offsetNumber: 0, bytes: f0.size, binding: 'GLOBAL' },
        { symbol: 'tu_ido_caller', offsetNumber: f1.value, bytes: f1.size, binding: 'GLOBAL' },
      ],
      { allowReducedOwnerAlignment: true, trailingZeroBytes: tailZero },
    );
    fs.writeFileSync(path.join(probeDir, 'split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'split.o'));
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      '  .ob64.r9301 0x80060000 : AT(0x00000100) { split.o(.ob64.r9301) }',
      `  .ob64.r9302 ${p7.hex(0x80060000 + f1.value)} : AT(${p7.hex(0x100 + f1.value)}) { split.o(.ob64.r9302) }`,
      '  /DISCARD/ : { *(.reginfo) *(.options) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'split.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const b0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9301')));
    const b1 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9302')));
    const rom = Buffer.alloc(0x1000);
    b0.copy(rom, 0x100);
    b1.copy(rom, 0x100 + f1.value);

    const r0 = makeScratchRow(out, rom, 9301, 0x100, b0.length, 0x80060000, true, 'tu_ido_leaf');
    const r1 = makeScratchRow(out, rom, 9302, 0x100 + f1.value, b1.length, 0x80060000 + f1.value, true, 'tu_ido_caller');
    const subModel = { ...phase8.model, rows: [r0, r1], slices: [r0, r1].flatMap((r) => r.slices) };
    const t0 = makeTargetFromRow(phase8, r0, srcRel, srcAbs, b0, {
      model: subModel, translationUnitId: tuId, compilerProfileId: 'ido-5.3-o2-mips2',
    });
    const t1 = makeTargetFromRow(phase8, r1, srcRel, srcAbs, b1, {
      model: subModel, translationUnitId: tuId, compilerProfileId: 'ido-5.3-o2-mips2',
      compilerTextTrailingZeroBytes: tailZero,
    });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, compilerProfile: 'ido-5.3-o2-mips2', members: ['tu_ido_leaf', 'tu_ido_caller'] }],
    }, 'us-rev0', phase8.compilerProfiles);
    const boundTus = tuLib.bind(reg, [t0, t1], { model: subModel, compilationGroups: [] });
    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));

    const syncOut = path.join(out, 'ido-tu-sync');
    const asyncOut = path.join(out, 'ido-tu-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const s0 = p8.compileTarget(subPhase8, t0, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_ido_leaf') });
    const s1 = p8.compileTarget(subPhase8, t1, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_ido_caller') });
    const aMap = await p8.compileTargetsParallel(subPhase8, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, clBySym);
    assert.equal(s0.objectSha256, aMap.get('tu_ido_leaf').objectSha256);
    assert.equal(s1.objectSha256, aMap.get('tu_ido_caller').objectSha256);

    const objRel = tuLib.objectPath(t0);
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9301 0x80060000 : AT(0x00000100) { ${objRel}(.ob64.r9301) }`,
      `  .ob64.r9302 ${p7.hex(0x80060000 + f1.value)} : AT(${p7.hex(0x100 + f1.value)}) { ${objRel}(.ob64.r9302) }`,
      '  /DISCARD/ : { *(.reginfo) *(.options) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', objRel], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    tuLib.withTuEvidence(() => {
      for (const target of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clBySym.get(target.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        assert.equal(proofRes.proof.objectEvidence.assemblyMode, 'translation-unit-direct-object-split');
        assert.equal(proofRes.proof.toolchain.compiler.pipeline, 'ido-direct-object');
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(target, mapText, [t0, t1]);
      }
    });

    // IDO TU diff_object_cache miss -> hit
    const cacheOpts = {
      phase8: subPhase8,
      compiler: local.compiler,
      verifiedCompiler,
      assembler: assemblerInfo,
      objcopy: objcopyInfo,
      assemblerPath: tc.assemblerAbs,
      objcopyPath: tc.objcopyAbs,
      preprocessor: classified.preprocessor,
      cacheRoot: path.join(out, 'cache-ido-tu'),
    };
    const missOut = path.join(out, 'ido-tu-miss');
    const hitOut = path.join(out, 'ido-tu-hit');
    fs.mkdirSync(missOut);
    fs.mkdirSync(hitOut);
    assert.equal(diffCache.compileOrReuseTarget({ ...cacheOpts, target: t0, classification: clBySym.get('tu_ido_leaf'), output: missOut }).cache.status, 'miss');
    assert.equal(diffCache.compileOrReuseTarget({ ...cacheOpts, target: t0, classification: clBySym.get('tu_ido_leaf'), output: hitOut }).cache.status, 'hit');
  }
  pass('ido-tu-direct-object-split-e2e');

  // 4. KMC 2-member TU with a 2-row multiOwner member (continuationSymbol check)
  {
    const tuId = 'tu_multi_owner_member';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const srcCode = [
      'int tu_mo_first(int x) { return x + 5; }',
      'int tu_mo_second(int a, int b) {',
      '    int s = tu_mo_first(a);',
      '    if (b > 0) s += b * 2;',
      '    else s -= b * 3;',
      '    return s + 1;',
      '}',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);
    const probeDir = path.join(out, 'mo-tu-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'tu_mo_first', source: srcRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'mo.s', 'in.c'], { cwd: probeDir });
    const adj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'mo.s')), {
      id: tuId, tuTextSection: tuLib.tuTextSectionName(tuId), auxiliaries: [],
    });
    fs.writeFileSync(path.join(probeDir, 'mo.adj.s'), adj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'mo.asm.o', 'mo.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'mo.asm.o'));
    const tuSec = asmElf.sections.find((s) => s.name === tuLib.tuTextSectionName(tuId));
    const f0 = asmElf.symbols.find((s) => s.name === 'tu_mo_first' && s.symbolType === 2);
    const f1 = asmElf.symbols.find((s) => s.name === 'tu_mo_second' && s.symbolType === 2);
    assert(f0 && f1 && f1.size >= 16);
    const partA = Math.floor(f1.size / 8) * 4;
    const partB = f1.size - partA;
    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'mo.asm.o')),
      tuLib.tuTextSectionName(tuId),
      [
        { sectionName: '.ob64.r9401', bytes: f0.size },
        { sectionName: '.ob64.r9402', bytes: partA },
        { sectionName: '.ob64.r9403', bytes: partB, continuationSymbol: 'tu_mo_second_cont' },
      ],
      [
        { symbol: 'tu_mo_first', offsetNumber: 0, bytes: f0.size, binding: 'GLOBAL' },
        { symbol: 'tu_mo_second', offsetNumber: f0.size, bytes: f1.size, binding: 'GLOBAL' },
      ],
    );
    fs.writeFileSync(path.join(probeDir, 'mo.split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'mo.split.o'));
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      '  .ob64.r9401 0x80070000 : AT(0x00000100) { mo.split.o(.ob64.r9401) }',
      `  .ob64.r9402 ${p7.hex(0x80070000 + f0.size)} : AT(${p7.hex(0x100 + f0.size)}) { mo.split.o(.ob64.r9402) }`,
      `  .ob64.r9403 ${p7.hex(0x80070000 + f0.size + partA)} : AT(${p7.hex(0x100 + f0.size + partA)}) { mo.split.o(.ob64.r9403) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'mo.split.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const b0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9401')));
    const b1a = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9402')));
    const b1b = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9403')));
    const rom = Buffer.alloc(0x1000);
    b0.copy(rom, 0x100);
    b1a.copy(rom, 0x100 + f0.size);
    b1b.copy(rom, 0x100 + f0.size + partA);

    const r0 = makeScratchRow(out, rom, 9401, 0x100, b0.length, 0x80070000, true, 'tu_mo_first');
    const r1 = makeScratchRow(out, rom, 9402, 0x100 + f0.size, b1a.length, 0x80070000 + f0.size, true, 'tu_mo_second');
    const r2 = makeScratchRow(out, rom, 9403, 0x100 + f0.size + partA, b1b.length, 0x80070000 + f0.size + partA, true, 'tu_mo_second_cont');
    const subModel = { ...phase8.model, rows: [r0, r1, r2], slices: [r0, r1, r2].flatMap((r) => r.slices) };
    const t0 = makeTargetFromRow(phase8, r0, srcRel, srcAbs, b0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, r1, srcRel, srcAbs, Buffer.concat([b1a, b1b]), { model: subModel, translationUnitId: tuId });
    t1.multiOwner = true;
    t1.rows = [r1, r2];
    t1.bytes = f1.size;
    t1.romEndNumber = r2.romEndExclusive;
    t1.vramEndNumber = r2.slices[0].vramEndExclusive;
    t1.textOwners = [
      {
        ownerIndex: 0, logicalOffset: 0, logicalEnd: partA, rowIndex: 9402, row: r1,
        primaryId: r1.primaryId, chunkIndex: 16, sectionName: '.ob64.r9402', symbol: 'tu_mo_second',
        originalAssembly: r1.part.file, originalAssemblySha256: r1.part.sha256,
        bytes: partA, romStartNumber: r1.romStart, romEndNumber: r1.romEndExclusive,
        vramStartNumber: r1.slices[0].vramStart, vramEndNumber: r1.slices[0].vramEndExclusive,
        expectedTextSha256: p7.sha256Buffer(b1a),
      },
      {
        ownerIndex: 1, logicalOffset: partA, logicalEnd: f1.size, rowIndex: 9403, row: r2,
        primaryId: r2.primaryId, chunkIndex: 16, sectionName: '.ob64.r9403', symbol: 'tu_mo_second_cont',
        originalAssembly: r2.part.file, originalAssemblySha256: r2.part.sha256,
        bytes: partB, romStartNumber: r2.romStart, romEndNumber: r2.romEndExclusive,
        vramStartNumber: r2.slices[0].vramStart, vramEndNumber: r2.slices[0].vramEndExclusive,
        expectedTextSha256: p7.sha256Buffer(b1b),
      },
    ];
    t1.compilerTextFunctions = [{ symbol: 'tu_mo_second', offset: '0x00000000', offsetNumber: 0, bytes: f1.size, binding: 'GLOBAL', entryEvidence: 'owner' }];

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, members: ['tu_mo_first', 'tu_mo_second'] }],
    }, 'us-rev0', phase8.compilerProfiles);
    tuLib.bind(reg, [t0, t1], { model: subModel, compilationGroups: [] });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    for (const t of [t0, t1]) { delete t.translationUnit; delete t.tuMemberIndex; delete t.tuOffset; }
    const boundTus = tuLib.bind(reg, [t0, t1], { model: subModel, compilationGroups: [] });
    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'mo-tu-sync');
    fs.mkdirSync(syncOut);
    p8.compileTarget(subPhase8, t0, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_mo_first') });
    p8.compileTarget(subPhase8, t1, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_mo_second') });
    const objRel = tuLib.objectPath(t0);
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9401 0x80070000 : AT(0x00000100) { ${objRel}(.ob64.r9401) }`,
      `  .ob64.r9402 ${p7.hex(0x80070000 + f0.size)} : AT(${p7.hex(0x100 + f0.size)}) { ${objRel}(.ob64.r9402) }`,
      `  .ob64.r9403 ${p7.hex(0x80070000 + f0.size + partA)} : AT(${p7.hex(0x100 + f0.size + partA)}) { ${objRel}(.ob64.r9403) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', objRel], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    tuLib.withTuEvidence(() => {
      for (const target of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clBySym.get(target.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(target, mapText, [t0, t1]);
      }
    });
  }
  pass('kmc-tu-multi-owner-member-e2e');

  // 5. KMC 2-member TU with a local: true (static) member on a terminal retainedPadding row
  {
    const tuId = 'tu_kmc_local_pad';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const srcCode = [
      'static int tu_pad_local(int x);',
      'int tu_pad_entry(int x) { return tu_pad_local(x) + 2; }',
      'static int tu_pad_local(int x) { return x * 5; }',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);
    const probeDir = path.join(out, 'kmc-local-pad-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'tu_pad_entry', source: srcRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'lp.s', 'in.c'], { cwd: probeDir });
    const adj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'lp.s')), {
      id: tuId, tuTextSection: tuLib.tuTextSectionName(tuId), auxiliaries: [],
    });
    fs.writeFileSync(path.join(probeDir, 'lp.adj.s'), adj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'lp.asm.o', 'lp.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'lp.asm.o'));
    const f0 = asmElf.symbols.find((s) => s.name === 'tu_pad_entry' && s.symbolType === 2);
    const f1 = asmElf.symbols.find((s) => s.name === 'tu_pad_local' && s.symbolType === 2);
    assert(f0 && f1 && f1.binding === 0);

    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'lp.asm.o')),
      tuLib.tuTextSectionName(tuId),
      [
        { sectionName: '.ob64.r9501', bytes: f0.size },
        { sectionName: '.ob64.r9502.s0', bytes: f1.size },
      ],
      [
        { symbol: 'tu_pad_entry', offsetNumber: 0, bytes: f0.size, binding: 'GLOBAL' },
        { symbol: 'tu_pad_local', offsetNumber: f0.size, bytes: f1.size, binding: 'LOCAL' },
      ],
    );
    fs.writeFileSync(path.join(probeDir, 'lp.split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'lp.split.o'));
    const baseRom = 0x100;
    const baseVram = 0x80080000;
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9501 ${p7.hex(baseVram)} : AT(${p7.hex(baseRom)}) { lp.split.o(.ob64.r9501) }`,
      `  .ob64.r9502.s0 ${p7.hex(baseVram + f0.size)} : AT(${p7.hex(baseRom + f0.size)}) { lp.split.o(.ob64.r9502.s0) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'lp.split.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const b0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9501')));
    const b1 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9502.s0')));

    const rom = Buffer.alloc(0x1000);
    b0.copy(rom, baseRom);
    b1.copy(rom, baseRom + f0.size);
    // 4-byte zero terminal retainedPadding after b1
    const r0 = makeScratchRow(out, rom, 9501, baseRom, b0.length, baseVram, true, 'tu_pad_entry', 'fixture-lp-slab');
    const r1 = makeScratchRow(out, rom, 9502, baseRom + f0.size, b1.length + 4, baseVram + f0.size, true, 'tu_pad_local', 'fixture-lp-slab');
    const r1OrigSlice = r1.slices[0];
    r1.retainedPadding = {
      id: 'fixture-kmc-local-pad',
      rowIndex: 9502,
      romStart: baseRom + f0.size + b1.length,
      romEndExclusive: baseRom + f0.size + b1.length + 4,
      edge: 'terminal',
      sourceSha256: r1.part.sha256,
      expectedSha256: p7.sha256Buffer(Buffer.alloc(4)),
      compilerFunctions: [{ symbol: 'tu_pad_local', binding: 'GLOBAL', entryEvidence: 'owner' }],
    };
    r1.slices = [
      { ...r1OrigSlice, sectionName: '.ob64.r9502.s0', phdrName: 'p9502s0', romEndExclusive: baseRom + f0.size + b1.length, vramEndExclusive: baseVram + f0.size + b1.length, bytes: b1.length, sliceCount: 2 },
      { ...r1OrigSlice, sectionName: '.ob64.r9502.s1', phdrName: 'p9502s1', romStart: baseRom + f0.size + b1.length, vramStart: baseVram + f0.size + b1.length, bytes: 4, sliceIndex: 1, sliceCount: 2, retainedPaddingId: 'fixture-kmc-local-pad' },
    ];
    const subModel = {
      ...phase8.model,
      config: {
        ...phase8.model.config,
        rom: { ...phase8.model.config.rom, bytes: rom.length, sha256: p7.sha256Buffer(rom) },
        expected: { ...phase8.model.config.expected, nonDescriptorLoadSlabs: 1 },
        retainedPaddingCuts: [r1.retainedPadding],
        nonDescriptorLoadSlabs: [{
          id: 'fixture-lp-slab', kind: 'loader-dma',
          romStart: baseRom, romEndExclusive: baseRom + f0.size + b1.length + 4,
          vramStart: baseVram, vramEndExclusive: baseVram + f0.size + b1.length + 4,
        }],
      },
      rows: [r0, r1],
      slices: [...r0.slices, ...r1.slices],
      overlays: [],
    };
    subModel.nonDescriptorLoadSlabs = p7.validateNonDescriptorLoadSlabs(subModel.config, subModel.overlays);
    const realLogical = JSON.parse(fs.readFileSync(logical.CONFIG_PATH, 'utf8'));
    const authReg = logical.loadRegistry(subModel, rom, {
      schemaVersion: 1,
      profile: subModel.config.profile,
      evidence: realLogical.evidence,
      preservedProductionEnvelopes: [],
      unavailableBodies: [],
      padding: [{
        romStart: r1.retainedPadding.romStart,
        romEndExclusive: r1.retainedPadding.romEndExclusive,
        expectedBytesSha256: p7.sha256Buffer(Buffer.alloc(4)),
        evidence: 'Synthetic terminal pad.',
      }],
      bodies: [{
        romStart: baseRom + f0.size,
        romEndExclusive: baseRom + f0.size + b1.length,
        symbol: 'tu_pad_local',
        aliases: [],
        expectedBytesSha256: p7.sha256Buffer(b1),
        evidence: { caseId: 'fixture-lp', status: 'known-entry-or-ownership', rationale: 'Synthetic local pad body.' },
        fragments: [{
          rowIndex: 9502, romStart: baseRom + f0.size, romEndExclusive: baseRom + f0.size + b1.length,
          ownerOffset: 0, bytes: b1.length, vramStart: baseVram + f0.size, sectionName: '.ob64.r9502.s0',
          placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'fixture-lp-slab',
          file: r1.part.file, sha256: r1.part.sha256,
        }],
      }],
    });

    const t0 = makeTargetFromRow(phase8, r0, srcRel, srcAbs, b0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, r1, srcRel, srcAbs, b1, { model: subModel, translationUnitId: tuId });
    t1.romEndNumber = baseRom + f0.size + b1.length;
    t1.vramEndNumber = baseVram + f0.size + b1.length;
    t1.textOwners[0].romEndNumber = t1.romEndNumber;
    t1.textOwners[0].vramEndNumber = t1.vramEndNumber;

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, members: ['tu_pad_entry', { symbol: 'tu_pad_local', local: true }] }],
    }, 'us-rev0', phase8.compilerProfiles);

    // Pre-bind assertActivationCompatible succeeds, and post-bind bind() validates assertRetainedPaddingProducer with allowPrimaryLocal!
    logical.assertActivationCompatible(authReg, 'tu_pad_local', [r1], t1.compilerTextFunctions, null, 'tu_pad_local', false, t1.textOwners, 0, { deferTuAlignmentCheck: true });
    tuLib.bind(reg, [t0, t1], { model: subModel, logicalRegistry: authReg, compilationGroups: [] });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    for (const t of [t0, t1]) { delete t.translationUnit; delete t.tuMemberIndex; delete t.tuOffset; delete t.isLocalFunction; t.compilerTextFunctions[0].binding = 'GLOBAL'; }
    const boundTus = tuLib.bind(reg, [t0, t1], { model: subModel, logicalRegistry: authReg, compilationGroups: [] });
    assert.equal(t1.isLocalFunction, true);
    // Standalone strict call (without allowPrimaryLocal) still rejects LOCAL primary!
    assert.throws(() => logical.assertRetainedPaddingProducer(authReg, r1, 'tu_pad_local', t1.compilerTextFunctions, 0), /compiler function identity/);
    // TU-authorized call (with allowPrimaryLocal: true) succeeds!
    logical.assertRetainedPaddingProducer(authReg, r1, 'tu_pad_local', t1.compilerTextFunctions, 0, { allowPrimaryLocal: true, tuAlignedSpan: boundTus[0].bytes });

    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'kmc-local-pad-sync');
    fs.mkdirSync(syncOut);
    p8.compileTarget(subPhase8, t0, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_pad_entry') });
    p8.compileTarget(subPhase8, t1, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_pad_local') });

    // Build fallback & pruned assembly objects for row 9502's retained .s1 slice to test verifyEdgePhysicalOwner!
    fs.mkdirSync(path.join(syncOut, 'comparison/original'), { recursive: true });
    fs.mkdirSync(path.join(syncOut, 'objects/assembly'), { recursive: true });
    const fbAsm = [
      '.section .ob64.r9502.s0,"ax",@progbits',
      '.globl tu_pad_local',
      '.type tu_pad_local, @function',
      'tu_pad_local:',
      ...Array.from({ length: b1.length / 4 }, (_, i) => `  .word ${p7.hex(b1.readUInt32BE(i * 4))}`),
      '.section .ob64.r9502.s1,"ax",@progbits',
      '  .word 0x00000000',
      '',
    ].join('\n');
    fs.writeFileSync(path.join(syncOut, 'chunk_016.s'), fbAsm);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'comparison/original/chunk_016.o', 'chunk_016.s'], { cwd: syncOut });
    realTc.runTool(tc.objcopyAbs, ['--remove-section=.ob64.r9502.s0', '--remove-section=.reginfo', '--remove-section=.pdr', 'comparison/original/chunk_016.o', 'objects/assembly/chunk_016.o'], { cwd: syncOut });

    const objRel = tuLib.objectPath(t0);
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9501 ${p7.hex(baseVram)} : AT(${p7.hex(baseRom)}) { ${objRel}(.ob64.r9501) }`,
      `  __ob64_r9502_rom_start = ${p7.hex(r1.romStart)};`,
      `  __ob64_r9502_rom_end = ${p7.hex(r1.romEndExclusive)};`,
      `  __ob64_r9502_vram_start = ${p7.hex(baseVram + f0.size)};`,
      `  __ob64_r9502_vram_end = ${p7.hex(baseVram + f0.size + b1.length + 4)};`,
      `  .ob64.r9502.s0 ${p7.hex(baseVram + f0.size)} : AT(${p7.hex(baseRom + f0.size)}) { ${objRel}(.ob64.r9502.s0) }`,
      `  .ob64.r9502.s1 ${p7.hex(baseVram + f0.size + b1.length)} : AT(${p7.hex(baseRom + f0.size + b1.length)}) { objects/assembly/chunk_016.o(.ob64.r9502.s1) }`,
      `  .ob64.r9599 0x800F0000 : AT(0x00000F00) { LONG(0) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', objRel, 'objects/assembly/chunk_016.o'], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    const physMod = require('../tools/lib/phase8/physical_interface');
    const edgePhys = physMod.verifyEdgePhysicalOwner(
      t1,
      p7.parseElfFile(path.join(syncOut, 'comparison/original/chunk_016.o')),
      p7.parseElfFile(path.join(syncOut, 'objects/assembly/chunk_016.o')),
      p7.parseElfFile(path.join(syncOut, ...objRel.split('/'))),
      linkedElf,
      rom,
      new Set(),
      physMod.sliceCustody([t0, t1]),
    );
    assert.equal(edgePhys.rawBytesExact, true);
    tuLib.withTuEvidence(() => {
      for (const target of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clBySym.get(target.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(target, mapText, [t0, t1]);
      }
    });
  }
  pass('kmc-tu-local-retained-padding-e2e');

  // 6. IDO 5.3 TU ending on non-16-byte-multiple terminal retainedPadding member with compilerTextTrailingZeroBytes + rodata-literals
  {
    const tuId = 'tu_ido_pad_rodata';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    // fn0 = 8 bytes -> fn1 starts at +8 (not % 16!) and uses double literal in .rodata + trailing zero alignment so total % 16 == 0!
    const srcCode = [
      'int tu_ido_pr_leaf(int a, int b) {',
      '    return a + b;',
      '}',
      '',
      'double tu_ido_pr_rodata(double x) {',
      '    return x * 3.141592653589793 + 1.5;',
      '}',
      '',
    ].join('\n');
    fs.writeFileSync(srcAbs, srcCode);

    const os = require('os');
    const probeDir = path.join(out, 'ido-pad-rodata-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const idoTmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-ido-tu-pr-'));
    const rawCl = policy.classifyTargetSources([{ symbol: 'tu_ido_pr_leaf', source: srcRel, bytes: 8 }]).targets[0];
    const idoManifest = phase8.compilerProfiles.manifestByProfileId.get('ido-5.3-o2-mips2');
    const ccPath = path.join(p7.ROOT, ...idoManifest.driver.path.split('/'));
    const idoObjcopyPath = path.join(p7.ROOT, ...idoManifest.objcopy.path.split('/'));
    const gnuBinDir = path.dirname(path.resolve(tc.objcopyAbs));
    const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
    const pathKey = Object.keys(env).find((k) => k.toUpperCase() === 'PATH') || 'PATH';
    env[pathKey] = `${gnuBinDir}${path.delimiter}${env[pathKey]}`;
    fs.writeFileSync(path.join(idoTmpDir, 'in.c'), cp.normalizeLfInput(policy.compilationInputBytes(rawCl)));
    p7.run(ccPath, [...idoProfile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: idoTmpDir, env });
    p7.run(idoObjcopyPath, ['--remove-section=.mdebug', '--rename-section', `.text=${tuLib.tuTextSectionName(tuId)}`, 'raw.o', 'renamed.o'], { cwd: idoTmpDir });
    fs.copyFileSync(path.join(idoTmpDir, 'raw.o'), path.join(probeDir, 'raw.o'));
    fs.copyFileSync(path.join(idoTmpDir, 'renamed.o'), path.join(probeDir, 'renamed.o'));
    fs.rmSync(idoTmpDir, { recursive: true, force: true });

    const rawElf = p7.parseElfFile(path.join(probeDir, 'raw.o'));
    const rawText = rawElf.sections.find((s) => s.name === '.text');
    const rawRo = rawElf.sections.find((s) => s.name === '.rodata');
    const f0 = rawElf.symbols.find((s) => s.name === 'tu_ido_pr_leaf' && s.symbolType === 2);
    const f1 = rawElf.symbols.find((s) => s.name === 'tu_ido_pr_rodata' && s.symbolType === 2);
    assert(f0 && f1 && rawText && rawRo);
    assert.equal(f0.value, 0);
    assert(f1.value % 16 !== 0, `expected non-16-byte interior offset, got ${f1.value}`);
    const tailZero = rawText.size - (f1.value + f1.size);
    const owner1Bytes = rawText.size - f1.value;
    assert(owner1Bytes % 16 !== 0, `expected owner1Bytes (${owner1Bytes}) not divisible by 16`);
    assert(tailZero > 0 && [4, 8, 12].includes(tailZero), `expected IDO trailing zero bytes (4/8/12), got ${tailZero}`);

    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'renamed.o')),
      tuLib.tuTextSectionName(tuId),
      [
        { sectionName: '.ob64.r9601', bytes: f1.value },
        { sectionName: '.ob64.r9602.s0', bytes: owner1Bytes },
      ],
      [
        { symbol: 'tu_ido_pr_leaf', offsetNumber: 0, bytes: f0.size, binding: 'GLOBAL' },
        { symbol: 'tu_ido_pr_rodata', offsetNumber: f1.value, bytes: f1.size, binding: 'GLOBAL' },
      ],
      { allowReducedOwnerAlignment: true, trailingZeroBytes: tailZero },
    );
    fs.writeFileSync(path.join(probeDir, 'split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'split.o'));
    const baseRom = 0x100;
    const baseVram = 0x80090000;
    const roRom = 0x200;
    const roVram = 0x80090100;
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9601 ${p7.hex(baseVram)} : AT(${p7.hex(baseRom)}) { split.o(.ob64.r9601) }`,
      `  .ob64.r9602.s0 ${p7.hex(baseVram + f1.value)} : AT(${p7.hex(baseRom + f1.value)}) { split.o(.ob64.r9602.s0) }`,
      `  .ob64.r9603 ${p7.hex(roVram)} : AT(${p7.hex(roRom)}) { split.o(.rodata) }`,
      '  /DISCARD/ : { *(.reginfo) *(.options) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'split.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const b0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9601')));
    const b1 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9602.s0')));
    const roLinked = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9603')));
    const roRaw = Buffer.from(p7.elfSectionBytes(splitElf, splitElf.sections.find((s) => s.name === '.rodata')));

    const rom = Buffer.alloc(0x1000);
    b0.copy(rom, baseRom);
    b1.copy(rom, baseRom + f1.value);
    roLinked.copy(rom, roRom);

    const r0 = makeScratchRow(out, rom, 9601, baseRom, b0.length, baseVram, true, 'tu_ido_pr_leaf', 'fixture-ido-pr-slab');
    const r1 = makeScratchRow(out, rom, 9602, baseRom + f1.value, b1.length + 4, baseVram + f1.value, true, 'tu_ido_pr_rodata', 'fixture-ido-pr-slab');
    const rRo = makeScratchRow(out, rom, 9603, roRom, roLinked.length, roVram, false, 'D_80090100', 'fixture-ido-pr-slab');
    const r1Orig = r1.slices[0];
    r1.retainedPadding = {
      id: 'fixture-ido-pr-terminal',
      rowIndex: 9602,
      romStart: baseRom + f1.value + b1.length,
      romEndExclusive: baseRom + f1.value + b1.length + 4,
      edge: 'terminal',
      sourceSha256: r1.part.sha256,
      expectedSha256: p7.sha256Buffer(Buffer.alloc(4)),
      compilerFunctions: [{ symbol: 'tu_ido_pr_rodata', binding: 'GLOBAL', entryEvidence: 'owner' }],
    };
    r1.slices = [
      { ...r1Orig, sectionName: '.ob64.r9602.s0', phdrName: 'p9602s0', romEndExclusive: baseRom + f1.value + b1.length, vramEndExclusive: baseVram + f1.value + b1.length, bytes: b1.length, sliceCount: 2 },
      { ...r1Orig, sectionName: '.ob64.r9602.s1', phdrName: 'p9602s1', romStart: baseRom + f1.value + b1.length, vramStart: baseVram + f1.value + b1.length, bytes: 4, sliceIndex: 1, sliceCount: 2, retainedPaddingId: 'fixture-ido-pr-terminal' },
    ];
    const subModel = {
      ...phase8.model,
      config: {
        ...phase8.model.config,
        rom: { ...phase8.model.config.rom, bytes: rom.length, sha256: p7.sha256Buffer(rom) },
        expected: { ...phase8.model.config.expected, nonDescriptorLoadSlabs: 1 },
        retainedPaddingCuts: [r1.retainedPadding],
        nonDescriptorLoadSlabs: [{
          id: 'fixture-ido-pr-slab', kind: 'loader-dma',
          romStart: baseRom, romEndExclusive: roRom + roLinked.length,
          vramStart: baseVram, vramEndExclusive: roVram + roLinked.length,
        }],
      },
      rows: [r0, r1, rRo],
      slices: [...r0.slices, ...r1.slices, ...rRo.slices],
      overlays: [],
    };
    subModel.nonDescriptorLoadSlabs = p7.validateNonDescriptorLoadSlabs(subModel.config, subModel.overlays);
    const realLogical = JSON.parse(fs.readFileSync(logical.CONFIG_PATH, 'utf8'));
    const authReg = logical.loadRegistry(subModel, rom, {
      schemaVersion: 1,
      profile: subModel.config.profile,
      evidence: realLogical.evidence,
      preservedProductionEnvelopes: [],
      unavailableBodies: [],
      padding: [{
        romStart: r1.retainedPadding.romStart,
        romEndExclusive: r1.retainedPadding.romEndExclusive,
        expectedBytesSha256: p7.sha256Buffer(Buffer.alloc(4)),
        evidence: 'Synthetic IDO terminal pad.',
      }],
      bodies: [{
        romStart: baseRom + f1.value,
        romEndExclusive: baseRom + f1.value + b1.length,
        symbol: 'tu_ido_pr_rodata',
        aliases: [],
        expectedBytesSha256: p7.sha256Buffer(b1),
        evidence: { caseId: 'fixture-ido-pr', status: 'known-entry-or-ownership', rationale: 'Synthetic IDO pad body.' },
        fragments: [{
          rowIndex: 9602, romStart: baseRom + f1.value, romEndExclusive: baseRom + f1.value + b1.length,
          ownerOffset: 0, bytes: b1.length, vramStart: baseVram + f1.value, sectionName: '.ob64.r9602.s0',
          placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'fixture-ido-pr-slab',
          file: r1.part.file, sha256: r1.part.sha256,
        }],
      }],
    });

    const t0 = makeTargetFromRow(phase8, r0, srcRel, srcAbs, b0, {
      model: subModel, translationUnitId: tuId, compilerProfileId: 'ido-5.3-o2-mips2',
    });
    const t1 = makeTargetFromRow(phase8, r1, srcRel, srcAbs, b1, {
      model: subModel, translationUnitId: tuId, compilerProfileId: 'ido-5.3-o2-mips2',
      compilerTextTrailingZeroBytes: tailZero,
    });
    t1.romEndNumber = baseRom + f1.value + b1.length;
    t1.vramEndNumber = baseVram + f1.value + b1.length;
    t1.textOwners[0].romEndNumber = t1.romEndNumber;
    t1.textOwners[0].vramEndNumber = t1.vramEndNumber;

    // Exercise resolveCompilerTextFunctions pre-bind (owner1Bytes % 16 !== 0, deferred for TU!)
    t1.compilerTextFunctions = activeTargets.resolveCompilerTextFunctions(t1, []);
    assert.equal(t1.compilerTextFunctions[0].bytes, f1.size);
    // Pre-bind assertActivationCompatible with deferTuAlignmentCheck: true succeeds; without it, fails!
    assert.throws(() => logical.assertActivationCompatible(authReg, 'tu_ido_pr_rodata', [r1], t1.compilerTextFunctions, null, 'tu_ido_pr_rodata', false, t1.textOwners, tailZero), /trailing zero alignment drift/);
    logical.assertActivationCompatible(authReg, 'tu_ido_pr_rodata', [r1], t1.compilerTextFunctions, null, 'tu_ido_pr_rodata', false, t1.textOwners, tailZero, { deferTuAlignmentCheck: true });

    const roAuxRaw = {
      kind: 'rodata-literals',
      compilerSection: '.rodata',
      outputSection: '.ob64.r9603',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: 16,
      romStart: p7.hex(roRom),
      romEndExclusive: p7.hex(roRom + roLinked.length),
      vramStart: p7.hex(roVram),
      vramEndExclusive: p7.hex(roVram + roLinked.length),
      bytes: roLinked.length,
      entries: 0,
      expectedObjectSha256: p7.sha256Buffer(roRaw),
      expectedLinkedSha256: p7.sha256Buffer(roLinked),
      preservedTail: null,
      expectedRelocations: [],
    };
    t1.auxiliarySections = activeTargets.resolveAuxiliarySectionContracts(
      subModel, rom, t1, activeTargets.normalizeAuxiliarySectionContracts([roAuxRaw], 'tu_ido_pr_rodata', 'ido-tu-ro'),
    );
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, compilerProfile: 'ido-5.3-o2-mips2', members: ['tu_ido_pr_leaf', 'tu_ido_pr_rodata'] }],
    }, 'us-rev0', phase8.compilerProfiles);
    // tuLib.bind runs BOTH assertRetainedPaddingProducer (with tuAlignedSpan) AND active.validateRetainedAuxiliaryComposition!
    const boundTus = tuLib.bind(reg, [t0, t1], { model: subModel, logicalRegistry: authReg, compilationGroups: [] });
    assert.equal(boundTus[0].bytes % 16, 0);
    // Re-running resolveCompilerTextFunctions post-bind also passes with alignedSpan = tu.bytes!
    assert.equal(activeTargets.resolveCompilerTextFunctions(t1, [])[0].bytes, f1.size);

    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'ido-pr-sync');
    fs.mkdirSync(syncOut);
    p8.compileTarget(subPhase8, t0, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_ido_pr_leaf') });
    p8.compileTarget(subPhase8, t1, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get('tu_ido_pr_rodata') });
    fs.mkdirSync(path.join(syncOut, 'objects/assembly'), { recursive: true });
    fs.writeFileSync(path.join(syncOut, 'pad.s'), '.section .ob64.r9602.s1,"ax",@progbits\n.word 0x00000000\n');
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'objects/assembly/chunk_016.raw.o', 'pad.s'], { cwd: syncOut });
    realTc.runTool(tc.objcopyAbs, ['--remove-section=.reginfo', '--remove-section=.pdr', 'objects/assembly/chunk_016.raw.o', 'objects/assembly/chunk_016.o'], { cwd: syncOut });
    const objRel = tuLib.objectPath(t0);
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9601 ${p7.hex(baseVram)} : AT(${p7.hex(baseRom)}) { ${objRel}(.ob64.r9601) }`,
      `  .ob64.r9602.s0 ${p7.hex(baseVram + f1.value)} : AT(${p7.hex(baseRom + f1.value)}) { ${objRel}(.ob64.r9602.s0) }`,
      `  .ob64.r9602.s1 ${p7.hex(baseVram + f1.value + b1.length)} : AT(${p7.hex(baseRom + f1.value + b1.length)}) { objects/assembly/chunk_016.o(.ob64.r9602.s1) }`,
      `  .ob64.r9603 ${p7.hex(roVram)} : AT(${p7.hex(roRom)}) { D_80090100 = .; ${objRel}(.rodata) }`,
      '  /DISCARD/ : { *(.reginfo) *(.options) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', objRel, 'objects/assembly/chunk_016.o'], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    tuLib.withTuEvidence(() => {
      for (const target of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clBySym.get(target.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(target, mapText, [t0, t1]);
      }
    });
  }
  pass('ido-tu-terminal-retained-padding-rodata-e2e');

  // 7. Tier 1.5: KMC TU with static helper + switch-table auxiliary + nativeTextTail final member (+ negative controls)
  {
    const tuId = 'tu_kmc_ntt_e2e';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    // Pick function bodies so member0 + member1 sum is a multiple of 16 bytes, and member2 ends off a 16-byte boundary
    // so GNU as 2.6 appends 4, 8, or 12 trailing zero bytes inside native .text!
    const srcCode = [
      'static int ntt_helper(int x) {',
      '    return ((x * 5) + 3) ^ 1;',
      '}',
      '',
      'int ntt_switch(int a, int b) {',
      '    int v = ntt_helper(a);',
      '    switch (b) {',
      '        case 0: return v + 1;',
      '        case 1: return v + 2;',
      '        case 2: return v + 3;',
      '        case 3: return v + 4;',
      '        case 4: return v + 5;',
      '        case 5: return v + 6;',
      '        default: return v + 7;',
      '    }',
      '}',
      '',
      'int ntt_tail_fn(int x) {',
      '    int r = ntt_switch(x, x & 3);',
      '    return (r ^ 0x55) + 9;',
      '}',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);

    const probeDir = path.join(out, 'kmc-ntt-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'ntt_helper', source: srcRel, bytes: 4 }]).targets[0];
    assert.equal(rawCl.class, 'PURE_C');
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'tu.compiler.s', 'in.c'], { cwd: probeDir });
    const probeTuSpec = {
      id: tuId,
      tuTextSection: '.text',
      trailingNativeTextTail: true,
      auxiliaries: [
        { inputSection: tuLib.tuAuxiliarySectionName(tuId, 0), isEdgePadding: false, auxiliary: { kind: 'switch-table', compilerSection: '.rodata' } },
      ],
    };
    const probeAdj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'tu.compiler.s')), probeTuSpec);
    assert(probeAdj.toString('utf8').includes('\t.text'), 'expected .text preserved for trailingNativeTextTail TU');
    assert(probeAdj.toString('utf8').includes(probeTuSpec.auxiliaries[0].inputSection), 'expected switch-table .rodata renamed');
    fs.writeFileSync(path.join(probeDir, 'tu.adj.s'), probeAdj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'tu.asm.o', 'tu.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'tu.asm.o'));
    const textSec = asmElf.sections.find((s) => s.name === '.text');
    assert(textSec && textSec.alignment === 16 && textSec.size % 16 === 0);
    const fn0 = asmElf.symbols.find((s) => s.name === 'ntt_helper' && s.symbolType === 2);
    const fn1 = asmElf.symbols.find((s) => s.name === 'ntt_switch' && s.symbolType === 2);
    const fn2 = asmElf.symbols.find((s) => s.name === 'ntt_tail_fn' && s.symbolType === 2);
    assert(fn0 && fn1 && fn2);
    // Adjust helper padding if needed so fn2.value % 16 === 0 and tailBytes in {4, 8, 12}
    const tailBytes = textSec.size - (fn2.value + fn2.size);
    assert.equal(fn2.value % 16, 0, `expected fn2.value % 16 === 0, got 0x${fn2.value.toString(16)}`);
    assert([4, 8, 12].includes(tailBytes), `expected tailBytes in {4,8,12}, got ${tailBytes}`);
    const fn2Span = fn2.size + tailBytes;

    const splitProbe = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'tu.asm.o')),
      '.text',
      [
        { sectionName: '.ob64.r9701', bytes: fn0.size },
        { sectionName: '.ob64.r9702', bytes: fn1.size },
        { sectionName: '.ob64.r9703', bytes: fn2Span },
      ],
      [
        { symbol: 'ntt_helper', offsetNumber: fn0.value, bytes: fn0.size, binding: 'LOCAL' },
        { symbol: 'ntt_switch', offsetNumber: fn1.value, bytes: fn1.size, binding: 'GLOBAL' },
        { symbol: 'ntt_tail_fn', offsetNumber: fn2.value, bytes: fn2.size, binding: 'GLOBAL' },
      ],
      { allowNativeTextSection: true, allowReducedOwnerAlignment: true, trailingZeroBytes: tailBytes },
    );
    fs.writeFileSync(path.join(probeDir, 'tu.split.o'), splitProbe.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'tu.split.o'));
    const roSec = splitElf.sections.find((s) => s.name === probeTuSpec.auxiliaries[0].inputSection);
    const rawRo = Buffer.from(p7.elfSectionBytes(splitElf, roSec));

    const baseRom = 0x200;
    const baseVram = 0x80070000;
    const roRom = 0x900;
    const roVram = 0x80071000;
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9701 ${p7.hex(baseVram + fn0.value)} : AT(${p7.hex(baseRom + fn0.value)}) { tu.split.o(.ob64.r9701) }`,
      `  .ob64.r9702 ${p7.hex(baseVram + fn1.value)} : AT(${p7.hex(baseRom + fn1.value)}) { tu.split.o(.ob64.r9702) }`,
      `  .ob64.r9703 ${p7.hex(baseVram + fn2.value)} : AT(${p7.hex(baseRom + fn2.value)}) { tu.split.o(.ob64.r9703) }`,
      `  .ob64.r9700 ${p7.hex(roVram)} : AT(${p7.hex(roRom)}) { tu.split.o(${probeTuSpec.auxiliaries[0].inputSection}) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'tu.split.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const b0 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9701')));
    const b1 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9702')));
    const b2 = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9703')));
    const bRo = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9700')));
    const rom = Buffer.alloc(0x1000);
    b0.copy(rom, baseRom + fn0.value);
    b1.copy(rom, baseRom + fn1.value);
    b2.copy(rom, baseRom + fn2.value);
    bRo.copy(rom, roRom);

    const rowRo = makeScratchRow(out, rom, 9700, roRom, bRo.length, roVram, false, 'D_80071000');
    const row0 = makeScratchRow(out, rom, 9701, baseRom + fn0.value, b0.length, baseVram + fn0.value, true, 'ntt_helper');
    const row1 = makeScratchRow(out, rom, 9702, baseRom + fn1.value, b1.length, baseVram + fn1.value, true, 'ntt_switch');
    const row2 = makeScratchRow(out, rom, 9703, baseRom + fn2.value, b2.length, baseVram + fn2.value, true, 'ntt_tail_fn');
    const subModel = {
      ...phase8.model,
      rows: [rowRo, row0, row1, row2],
      slices: [rowRo, row0, row1, row2].flatMap((r) => r.slices),
      nonDescriptorLoadSlabs: [
        ...phase8.model.nonDescriptorLoadSlabs,
        { id: 'tu-test-slab', kind: 'loader-dma', romStart: 0, romEndExclusive: 0x2000, vramStart: 0x8006FE00, vramEndExclusive: 0x80072000 },
      ],
    };

    const nttContract = textContract.normalizeNativeTextTail({
      schemaVersion: 2,
      ownerRowIndex: 9703,
      inputSection: '.text',
      outputSection: '.ob64.r9703',
      inputShape: { type: 1, flags: 6, alignment: 16, bytes: fn2Span },
      outputShape: { type: 1, flags: 6, alignment: 16, bytes: fn2Span },
      functionBytes: fn2.size,
      tail: { ownerRowIndex: 9703, offset: fn2.size, bytes: tailBytes, fillByte: 0, sha256: p7.sha256Buffer(Buffer.alloc(tailBytes)), origin: 'native-assembler-section-alignment' },
    }, 'ntt_tail_fn');
    const t0 = makeTargetFromRow(phase8, row0, srcRel, srcAbs, b0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, row1, srcRel, srcAbs, b1, { model: subModel, translationUnitId: tuId });
    const t2 = makeTargetFromRow(phase8, row2, srcRel, srcAbs, b2, {
      model: subModel,
      translationUnitId: tuId,
      nativeTextTail: nttContract,
      compilerTextFunctions: [{ symbol: 'ntt_tail_fn', offset: '0x00000000', offsetNumber: 0, bytes: fn2.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
    });

    const reg = tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, members: [{ symbol: 'ntt_helper', local: true }, 'ntt_switch', 'ntt_tail_fn'] }],
    }, 'us-rev0', phase8.compilerProfiles);

    // Negative control: nativeTextTail on non-final member is rejected
    {
      const badReg = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: tuId, source: srcRel, members: [{ symbol: 'ntt_helper', local: true }, 'ntt_tail_fn', 'ntt_switch'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(badReg, [t0, t1, t2], { model: subModel, baserom: rom, compilationGroups: [] }), /incompatible producer mode/);
    }

    // Bind cleanly, extract relocations, and re-bind with rawAuxiliaryContracts so resolveAuxiliarySectionContracts runs
    tuLib.bind(reg, [t0, t1, t2], { model: subModel, baserom: rom, compilationGroups: [] });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    t2.expectedRelocations = p8.relocationRecords(splitElf, t2);
    const aux1Relocs = p8.auxiliaryRelocationRecords(splitElf, t1, {
      kind: 'switch-table',
      compilerSection: '.rodata',
      tuInputSection: probeTuSpec.auxiliaries[0].inputSection,
      outputSection: '.ob64.r9700',
      entryBytes: bRo.length,
    });
    const aux1Raw = activeTargets.normalizeAuxiliarySectionContracts([{
      kind: 'switch-table',
      compilerSection: '.rodata',
      outputSection: '.ob64.r9700',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: roSec.alignment,
      romStart: p7.hex(roRom),
      romEndExclusive: p7.hex(roRom + bRo.length),
      vramStart: p7.hex(roVram),
      vramEndExclusive: p7.hex(roVram + bRo.length),
      bytes: bRo.length,
      entries: bRo.length / 4,
      expectedObjectSha256: p7.sha256Buffer(rawRo),
      expectedLinkedSha256: p7.sha256Buffer(bRo),
      preservedTail: null,
      expectedRelocations: aux1Relocs,
    }], 'ntt_switch', 'ntt-aux')[0];
    for (const t of [t0, t1, t2]) {
      delete t.translationUnit;
      delete t.tuMemberIndex;
      delete t.tuOffset;
      delete t.isLocalFunction;
      t.compilerTextFunctions[0].binding = 'GLOBAL';
      t.auxiliarySections = [];
    }
    const rawAuxMap = new Map([[t0, []], [t1, [aux1Raw]], [t2, []]]);
    const boundTus = tuLib.bind(reg, [t0, t1, t2], { model: subModel, baserom: rom, compilationGroups: [], rawAuxiliaryContracts: rawAuxMap });
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    assert.equal(boundTus[0].tuTextSection, '.text');
    assert.equal(boundTus[0].trailingZeroBytes, tailBytes);
    assert(boundTus[0].trailingNativeTextTail);

    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1, t2], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1, t2]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'kmc-ntt-sync');
    fs.mkdirSync(syncOut);
    for (const t of [t0, t1, t2]) {
      p8.compileTarget(subPhase8, t, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get(t.symbol) });
    }
    const objRel = tuLib.objectPath(t0);
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9701 ${p7.hex(baseVram + fn0.value)} : AT(${p7.hex(baseRom + fn0.value)}) { ${objRel}(.ob64.r9701) }`,
      `  .ob64.r9702 ${p7.hex(baseVram + fn1.value)} : AT(${p7.hex(baseRom + fn1.value)}) { ${objRel}(.ob64.r9702) }`,
      `  .ob64.r9703 ${p7.hex(baseVram + fn2.value)} : AT(${p7.hex(baseRom + fn2.value)}) { ${objRel}(.ob64.r9703) }`,
      `  .ob64.r9700 ${p7.hex(roVram)} : AT(${p7.hex(roRom)}) { D_80071000 = .; ${objRel}(${probeTuSpec.auxiliaries[0].inputSection}) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', objRel], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    tuLib.withTuEvidence(() => {
      for (const t of [t0, t1, t2]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, t, syncOut, clBySym.get(t.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        if (t === t2) {
          assert.equal(proofRes.proof.textContract.tail.bytes, tailBytes);
          assert.equal(proofRes.proof.objectEvidence.tail.bytes, tailBytes);
        }
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(t, mapText, [t0, t1, t2]);
      }
    });

    // Negative control: corrupting a trailing zero byte in unsplit .text is rejected by loadSharedTuEvidence
    {
      const asmPath = path.join(syncOut, ...tuLib.objectPath(t0, '.assembler-object.o').split('/'));
      const origAsm = fs.readFileSync(asmPath);
      const parsedAsm = p7.parseElf32BigEndian(origAsm);
      const sec = parsedAsm.sections.find((s) => s.name === '.text');
      const tampered = Buffer.from(origAsm);
      tampered[sec.offset + sec.size - 1] = 0xFF;
      fs.writeFileSync(asmPath, tampered);
      assert.throws(() => tuLib.evidence(t2, syncOut), /reproducible|tail bytes drift/);
      fs.writeFileSync(asmPath, origAsm);
    }

    // Negative control: misaligned finalMember.tuOffset % 16 !== 0 is rejected in bind()
    {
      const badRow0 = makeScratchRow(out, rom, 9711, baseRom, 0x0C, baseVram, true, 'ntt_bad0');
      const badRow1 = makeScratchRow(out, rom, 9712, baseRom + 0x0C, 0x10, baseVram + 0x0C, true, 'ntt_bad1');
      const badSubModel = { ...subModel, rows: [badRow0, badRow1], slices: [...badRow0.slices, ...badRow1.slices] };
      const bt0 = makeTargetFromRow(phase8, badRow0, srcRel, srcAbs, Buffer.alloc(0x0C), { model: badSubModel, translationUnitId: 'tu_ntt_misalign' });
      const bt1 = makeTargetFromRow(phase8, badRow1, srcRel, srcAbs, Buffer.alloc(0x10), {
        model: badSubModel,
        translationUnitId: 'tu_ntt_misalign',
        nativeTextTail: textContract.normalizeNativeTextTail({
          schemaVersion: 2,
          ownerRowIndex: 9712,
          inputSection: '.text',
          outputSection: '.ob64.r9712',
          inputShape: { type: 1, flags: 6, alignment: 16, bytes: 0x10 },
          outputShape: { type: 1, flags: 6, alignment: 16, bytes: 0x10 },
          functionBytes: 0x0C,
          tail: { ownerRowIndex: 9712, offset: 0x0C, bytes: 4, fillByte: 0, sha256: p7.sha256Buffer(Buffer.alloc(4)), origin: 'native-assembler-section-alignment' },
        }, 'ntt_bad1'),
        compilerTextFunctions: [{ symbol: 'ntt_bad1', offset: '0x00000000', offsetNumber: 0, bytes: 0x0C, binding: 'GLOBAL', entryEvidence: 'owner' }],
      });
      const badReg = tuLib.registry({
        schemaVersion: 1,
        profile: 'us-rev0',
        units: [{ id: 'tu_ntt_misalign', source: srcRel, members: ['ntt_bad0', 'ntt_bad1'] }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(badReg, [bt0, bt1], { model: badSubModel, compilationGroups: [] }), /alignment or extent contract drift/);
    }
  }
  pass('kmc-tu-native-text-tail-e2e');

  // 8. Real KMC Tier 2 Stage 2A E2E: TU owning .text + switch-table auxiliary + multi-row .rodata + multi-row .data with pointers + cross-TU externs
  {
    const tuId = 'tu_t2_rodata_data';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const extAbs = path.join(out, 't2_ext_reader.c');
    const extRel = path.relative(p7.ROOT, extAbs).replace(/\\/g, '/');
    const srcCode = [
      'extern int t2_ext_reader(int x);',
      'static const int s_ro_tbl[4] = { 10, 20, 30, 40 };',
      'const int g_ro_magic[2] = { 0x1234, 0x5678 };',
      'static int s_data_a[2] = { 11, 22 };',
      'int g_data_b[2] = { 33, 44 };',
      'static int (*s_cb_tbl[2])(int) = { t2_ext_reader, (int (*)(int))0 };',
      'static int *s_self_ptr = &s_data_a[1];',
      '',
      'static int t2_helper(int v) {',
      '    return v + s_ro_tbl[1] + s_data_a[0] + *s_self_ptr;',
      '}',
      '',
      'int t2_entry(int mode, int x) {',
      '    int base = t2_helper(x);',
      '    switch (mode) {',
      '        case 0: return base + g_ro_magic[0];',
      '        case 1: return base + g_data_b[0];',
      '        case 2: return s_cb_tbl[0](base);',
      '        case 3: return base + s_ro_tbl[3];',
      '        case 4: return base + g_data_b[1];',
      '        case 5: return base ^ g_ro_magic[1];',
      '        default: return base;',
      '    }',
      '}',
      '',
    ].join('\r\n');
    const extCode = [
      'extern const int g_ro_magic[2];',
      'extern int g_data_b[2];',
      'int t2_ext_reader(int x) {',
      '    return x + g_ro_magic[1] + g_data_b[0];',
      '}',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);
    fs.writeFileSync(extAbs, extCode);

    const probeDir = path.join(out, 'kmc-t2-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 't2_helper', source: srcRel, bytes: 4 }]).targets[0];
    assert.equal(rawCl.class, 'PURE_C');
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'tu.compiler.s', 'in.c'], { cwd: probeDir });

    // Negative control: uncontracted .data/.rodata rejected by adjustTuAssembly
    assert.throws(() => adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'tu.compiler.s')), {
      id: tuId,
      tuTextSection: tuLib.tuTextSectionName(tuId),
      auxiliaries: [{ inputSection: tuLib.tuAuxiliarySectionName(tuId, 0), isEdgePadding: false, auxiliary: { kind: 'switch-table', compilerSection: '.rodata' } }],
    }), /uncontracted \.data/);

    const probeTuSpec = {
      id: tuId,
      tuTextSection: tuLib.tuTextSectionName(tuId),
      rodataOwners: [{}],
      dataOwners: [{}],
      auxiliaries: [
        { inputSection: tuLib.tuAuxiliarySectionName(tuId, 0), isEdgePadding: false, auxiliary: { kind: 'switch-table', compilerSection: '.rodata' } },
      ],
    };
    const probeAdj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'tu.compiler.s')), probeTuSpec);
    fs.writeFileSync(path.join(probeDir, 'tu.adj.s'), probeAdj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'tu.asm.o', 'tu.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'tu.asm.o'));
    const textSec = asmElf.sections.find((s) => s.name === tuLib.tuTextSectionName(tuId));
    const rodataSec = asmElf.sections.find((s) => s.name === tuLib.tuRodataSectionName(tuId));
    const dataSec = asmElf.sections.find((s) => s.name === tuLib.tuDataSectionName(tuId));
    const swSec = asmElf.sections.find((s) => s.name === tuLib.tuAuxiliarySectionName(tuId, 0));
    assert(textSec && rodataSec && dataSec && swSec);
    assert.equal(rodataSec.flags, 2);
    assert.equal(dataSec.flags, 3);
    // Non-16-byte section size confirms renaming .data suppressed spurious 16-byte padding!
    assert.equal(rodataSec.size, 24);
    assert.equal(dataSec.size, 28);

    const fn0 = asmElf.symbols.find((s) => s.name === 't2_helper' && s.symbolType === 2 && s.sectionIndex === textSec.index);
    const fn1 = asmElf.symbols.find((s) => s.name === 't2_entry' && s.symbolType === 2 && s.sectionIndex === textSec.index);
    assert(fn0 && fn1);
    assert.equal(fn0.value, 0);
    assert.equal(fn1.value, fn0.size);
    assert.equal(fn0.size + fn1.size, textSec.size);

    const roSyms = [
      { symbol: 's_ro_tbl', offset: 0, bytes: 16, local: true },
      { symbol: 'g_ro_magic', offset: 16, bytes: 8 },
    ];
    const dataSyms = [
      { symbol: 's_data_a', offset: 0, bytes: 8, local: true },
      { symbol: 'g_data_b', offset: 8, bytes: 8 },
      { symbol: 's_cb_tbl', offset: 16, bytes: 8, local: true },
      { symbol: 's_self_ptr', offset: 24, bytes: 4, local: true },
    ];

    // Probe external reader object
    const extCl = policy.classifyTargetSources([{ symbol: 't2_ext_reader', source: extRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'ext.c'), policy.compilationInputBytes(extCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'ext.s', 'ext.c'], { cwd: probeDir });
    fs.writeFileSync(path.join(probeDir, 'ext.adj.s'), p8.adjustSectionAssembly(fs.readFileSync(path.join(probeDir, 'ext.s')), '.ob64.r9807'));
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'ext.o', 'ext.adj.s'], { cwd: probeDir });
    const extElf = p7.parseElfFile(path.join(probeDir, 'ext.o'));
    const extSec = extElf.sections.find((s) => s.name === '.ob64.r9807');

    // Split TU object across 2 text rows, 2 contiguous rodata rows (16 + 8), 2 contiguous data rows (16 + 12)
    const baseTextRom = 0x100;
    const baseTextVram = 0x80080000;
    const extRom = baseTextRom + textSec.size;
    const extVram = baseTextVram + textSec.size;
    const swRom = 0x500;
    const swVram = 0x80081000;
    const ro0Rom = swRom + swSec.size;
    const ro0Vram = swVram + swSec.size;
    const ro1Rom = ro0Rom + 16;
    const ro1Vram = ro0Vram + 16;
    const da0Rom = 0x600;
    const da0Vram = 0x80082000;
    const da1Rom = da0Rom + 16;
    const da1Vram = da0Vram + 16;

    const splitText = require('../tools/lib/elf_text_split').splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'tu.asm.o')),
      tuLib.tuTextSectionName(tuId),
      [{ sectionName: '.ob64.r9805', bytes: fn0.size }, { sectionName: '.ob64.r9806', bytes: fn1.size }],
      [
        { symbol: 't2_helper', offsetNumber: fn0.value, bytes: fn0.size, binding: 'LOCAL' },
        { symbol: 't2_entry', offsetNumber: fn1.value, bytes: fn1.size, binding: 'GLOBAL' },
      ],
    );
    const splitRo = require('../tools/lib/elf_text_split').splitTuDataSection(
      splitText.buffer,
      tuLib.tuRodataSectionName(tuId),
      [{ sectionName: '.ob64.r9801', bytes: 16, vramStart: ro0Vram }, { sectionName: '.ob64.r9802', bytes: 8, vramStart: ro1Vram }],
      roSyms,
    );
    const splitDa = require('../tools/lib/elf_text_split').splitTuDataSection(
      splitRo.buffer,
      tuLib.tuDataSectionName(tuId),
      [{ sectionName: '.ob64.r9803', bytes: 16, vramStart: da0Vram }, { sectionName: '.ob64.r9804', bytes: 12, vramStart: da1Vram }],
      dataSyms,
    );
    fs.writeFileSync(path.join(probeDir, 'tu.split.o'), splitDa.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'tu.split.o'));

    // Link probe to capture exact linked ROM ground truth
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9805 ${p7.hex(baseTextVram + fn0.value)} : AT(${p7.hex(baseTextRom + fn0.value)}) { tu.split.o(.ob64.r9805) }`,
      `  .ob64.r9806 ${p7.hex(baseTextVram + fn1.value)} : AT(${p7.hex(baseTextRom + fn1.value)}) { tu.split.o(.ob64.r9806) }`,
      `  .ob64.r9807 ${p7.hex(extVram)} : AT(${p7.hex(extRom)}) { ext.o(.ob64.r9807) }`,
      `  .ob64.r9800 ${p7.hex(swVram)} : AT(${p7.hex(swRom)}) { tu.split.o(${probeTuSpec.auxiliaries[0].inputSection}) }`,
      `  .ob64.r9801 ${p7.hex(ro0Vram)} : AT(${p7.hex(ro0Rom)}) { tu.split.o(.ob64.r9801) }`,
      `  .ob64.r9802 ${p7.hex(ro1Vram)} : AT(${p7.hex(ro1Rom)}) { tu.split.o(.ob64.r9802) }`,
      `  .ob64.r9803 ${p7.hex(da0Vram)} : AT(${p7.hex(da0Rom)}) { tu.split.o(.ob64.r9803) }`,
      `  .ob64.r9804 ${p7.hex(da1Vram)} : AT(${p7.hex(da1Rom)}) { tu.split.o(.ob64.r9804) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'tu.split.o', 'ext.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const secBytes = (name) => Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === name)));
    const bFn0 = secBytes('.ob64.r9805');
    const bFn1 = secBytes('.ob64.r9806');
    const bExt = secBytes('.ob64.r9807');
    const bSw = secBytes('.ob64.r9800');
    const bRo0 = secBytes('.ob64.r9801');
    const bRo1 = secBytes('.ob64.r9802');
    const bDa0 = secBytes('.ob64.r9803');
    const bDa1 = secBytes('.ob64.r9804');
    // Verify s_self_ptr in .ob64.r9804 resolved to &s_data_a[1] === da0Vram + 4, and s_cb_tbl[0] resolved to extVram!
    assert.equal(bDa1.readUInt32BE(0), extVram);
    assert.equal(bDa1.readUInt32BE(8), da0Vram + 4);

    const rom = Buffer.alloc(0x800);
    bFn0.copy(rom, baseTextRom + fn0.value);
    bFn1.copy(rom, baseTextRom + fn1.value);
    bExt.copy(rom, extRom);
    bSw.copy(rom, swRom);
    bRo0.copy(rom, ro0Rom);
    bRo1.copy(rom, ro1Rom);
    bDa0.copy(rom, da0Rom);
    bDa1.copy(rom, da1Rom);

    const rowSw = makeScratchRow(out, rom, 9800, swRom, bSw.length, swVram, false, 'D_80081000');
    const rowRo0 = makeScratchRow(out, rom, 9801, ro0Rom, 16, ro0Vram, false, 'rodata_9801');
    const rowRo1 = makeScratchRow(out, rom, 9802, ro1Rom, 8, ro1Vram, false, 'rodata_9802');
    const rowDa0 = makeScratchRow(out, rom, 9803, da0Rom, 16, da0Vram, false, 'data_9803');
    const rowDa1 = makeScratchRow(out, rom, 9804, da1Rom, 12, da1Vram, false, 'data_9804');
    const rowFn0 = makeScratchRow(out, rom, 9805, baseTextRom + fn0.value, bFn0.length, baseTextVram + fn0.value, true, 't2_helper');
    const rowFn1 = makeScratchRow(out, rom, 9806, baseTextRom + fn1.value, bFn1.length, baseTextVram + fn1.value, true, 't2_entry');
    const rowExt = makeScratchRow(out, rom, 9807, extRom, bExt.length, extVram, true, 't2_ext_reader');
    const allRows = [rowSw, rowRo0, rowRo1, rowDa0, rowDa1, rowFn0, rowFn1, rowExt];
    const subModel = {
      ...phase8.model,
      config: { ...phase8.model.config, rom: { ...phase8.model.config.rom, bytes: rom.length }, representativeSymbols: [] },
      overlays: [],
      rows: allRows,
      slices: allRows.flatMap((r) => r.slices),
      nonDescriptorLoadSlabs: [
        ...phase8.model.nonDescriptorLoadSlabs,
        { id: 'tu-test-slab', kind: 'loader-dma', romStart: 0, romEndExclusive: 0x2000, vramStart: 0x8007FF00, vramEndExclusive: 0x80083000 },
      ],
    };

    const rawSw = Buffer.from(p7.elfSectionBytes(splitElf, splitElf.sections.find((s) => s.name === probeTuSpec.auxiliaries[0].inputSection)));
    const t0 = makeTargetFromRow(phase8, rowFn0, srcRel, srcAbs, bFn0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, rowFn1, srcRel, srcAbs, bFn1, { model: subModel, translationUnitId: tuId });
    const tExt = makeTargetFromRow(phase8, rowExt, extRel, extAbs, bExt, { model: subModel });

    // Negative control: schemaVersion 1 rejects Tier 2 data fields
    assert.throws(() => tuLib.registry({
      schemaVersion: 1,
      profile: 'us-rev0',
      units: [{ id: tuId, source: srcRel, members: ['t2_helper', 't2_entry'], rodataOwners: [9801], rodataSymbols: [] }],
    }, 'us-rev0', phase8.compilerProfiles), /require schemaVersion 2/);

    // Negative control: non-contiguous data rows rejected in bind()
    {
      const nonContigReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{ id: tuId, source: srcRel, members: [{ symbol: 't2_helper', local: true }, 't2_entry'], dataOwners: [9801, 9803], dataSymbols: [] }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(nonContigReg, [t0, t1], { model: subModel, baserom: rom, compilationGroups: [] }), /not contiguous/);
    }

    // Negative control: non-overlay TU claiming an overlay data row is rejected in bind()
    {
      const ovlRow = makeScratchRow(out, rom, 9899, da0Rom, 16, da0Vram, false, 'ovl_data_9899');
      ovlRow.slices[0].placementKind = 'overlay';
      ovlRow.slices[0].overlayDescriptorId = 7;
      ovlRow.slices[0].overlaySection = 'data-rodata';
      ovlRow.slices[0].loadSlabId = null;
      const ovlSubModel = { ...subModel, rows: [...subModel.rows, ovlRow], slices: [...subModel.slices, ...ovlRow.slices] };
      const ovlReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{ id: tuId, source: srcRel, members: [{ symbol: 't2_helper', local: true }, 't2_entry'], dataOwners: [9899], dataSymbols: [] }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(ovlReg, [t0, t1], { model: ovlSubModel, baserom: rom, compilationGroups: [] }), /overlay descriptor differs from TU text/);
    }

    const reg = tuLib.registry({
      schemaVersion: 2,
      profile: 'us-rev0',
      units: [{
        id: tuId,
        source: srcRel,
        members: [{ symbol: 't2_helper', local: true }, 't2_entry'],
        rodataOwners: [9801, 9802],
        rodataSymbols: roSyms,
        dataOwners: [9803, 9804],
        dataSymbols: dataSyms,
      }],
    }, 'us-rev0', phase8.compilerProfiles);

    // Bind once to extract exact relocations
    const firstBind = tuLib.bind(reg, [t0, t1, tExt], { model: subModel, baserom: rom, compilationGroups: [] });
    const dataRels = require('../tools/lib/phase8/relocations').tuDataRelocationRecords(splitElf, firstBind[0], 'data');
    const roRels = require('../tools/lib/phase8/relocations').tuDataRelocationRecords(splitElf, firstBind[0], 'rodata');
    assert.equal(roRels.length, 0);
    assert.equal(dataRels.length, 2);
    assert.equal(dataRels[0].symbol, 't2_ext_reader');
    assert.equal(dataRels[1].symbol, '.data');
    assert.equal(dataRels[1].addend, '0x00000004');

    // Verify linkage_format + validateLinkageConfig compact units round-trip
    const lf = require('../tools/lib/linkage_format');
    const compactDataRels = lf.encodeRelocations(dataRels, '.rel.data');
    const validatedLinkage = activeTargets.validateLinkageConfig({
      schemaVersion: 5,
      profile: 'us-rev0',
      symbols: [],
      targets: [],
      units: { [tuId]: { dataRelocations: compactDataRels } },
    }, 'us-rev0');
    assert.deepStrictEqual(validatedLinkage.units.get(tuId).dataRelocations, dataRels);
    const formattedCfg = JSON.parse(lf.formatLinkageConfig({
      schemaVersion: 5,
      profile: 'us-rev0',
      symbols: [],
      targets: [],
      units: { [tuId]: { dataRelocations: dataRels } },
    }));
    assert.equal(formattedCfg.units[tuId].dataRelocations, compactDataRels);

    // Extract text & switch-table relocations and re-bind cleanly with unitLinkage + rawAuxiliaryContracts
    const swRelocs = p8.auxiliaryRelocationRecords(splitElf, t1, {
      kind: 'switch-table',
      compilerSection: '.rodata',
      tuInputSection: probeTuSpec.auxiliaries[0].inputSection,
      outputSection: '.ob64.r9800',
      entryBytes: bSw.length,
    });
    const swRaw = activeTargets.normalizeAuxiliarySectionContracts([{
      kind: 'switch-table',
      compilerSection: '.rodata',
      outputSection: '.ob64.r9800',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: swSec.alignment,
      romStart: p7.hex(swRom),
      romEndExclusive: p7.hex(swRom + bSw.length),
      vramStart: p7.hex(swVram),
      vramEndExclusive: p7.hex(swVram + bSw.length),
      bytes: bSw.length,
      entries: bSw.length / 4,
      expectedObjectSha256: p7.sha256Buffer(rawSw),
      expectedLinkedSha256: p7.sha256Buffer(bSw),
      preservedTail: null,
      expectedRelocations: swRelocs,
    }], 't2_entry', 't2-aux')[0];

    for (const t of [t0, t1]) {
      delete t.translationUnit;
      delete t.tuMemberIndex;
      delete t.tuOffset;
      delete t.isLocalFunction;
      t.compilerTextFunctions[0].binding = 'GLOBAL';
      t.auxiliarySections = [];
    }
    // Negative control: rodataOwners colliding with auxiliarySections row 9800 is rejected
    {
      const collideReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{ id: tuId, source: srcRel, members: [{ symbol: 't2_helper', local: true }, 't2_entry'], rodataOwners: [9800], rodataSymbols: [] }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(collideReg, [t0, t1], {
        model: subModel,
        baserom: rom,
        compilationGroups: [],
        rawAuxiliaryContracts: new Map([[t0, []], [t1, [swRaw]]]),
      }), /collides with another active owner/);
    }

    const boundTus = tuLib.bind(reg, [t0, t1, tExt], {
      model: subModel,
      baserom: rom,
      compilationGroups: [],
      unitLinkage: validatedLinkage.units,
      rawAuxiliaryContracts: new Map([[t0, []], [t1, [swRaw]]]),
    });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    tExt.expectedRelocations = p8.relocationRecords(extElf, tExt);
    assert(t0.expectedRelocations.some((r) => r.symbol === '.rodata'));
    assert(t0.expectedRelocations.some((r) => r.symbol === '.data'));
    assert(tExt.expectedRelocations.some((r) => r.symbol === 'g_ro_magic'));
    assert(tExt.expectedRelocations.some((r) => r.symbol === 'g_data_b'));

    // Negative control: unretired ABS link symbol shadowing GLOBAL TU data symbol is rejected
    assert.throws(() => activeTargets.validateNoActiveLinkSymbolShadows([t0, t1, tExt], { g_data_b: p7.hex(da0Vram + 8) }, null, boundTus), /shadows active TU data symbol/);
    assert.throws(() => activeTargets.validateNoActiveLinkSymbolShadows([t0, t1, tExt], { g_ro_magic: p7.hex(ro1Vram) }, null, boundTus), /shadows active TU data symbol/);
    activeTargets.validateNoActiveLinkSymbolShadows([t0, t1, tExt], {}, null, boundTus);

    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1, tExt], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1, tExt]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'kmc-t2-sync');
    const asyncOut = path.join(out, 'kmc-t2-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const syncCompiled = new Map();
    for (const t of [t0, t1, tExt]) {
      syncCompiled.set(t.symbol, p8.compileTarget(subPhase8, t, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get(t.symbol) }));
    }
    const asyncCompiled = await p8.compileTargetsParallel(subPhase8, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, clBySym);
    for (const t of [t0, t1, tExt]) {
      assert.equal(syncCompiled.get(t.symbol).objectSha256, asyncCompiled.get(t.symbol).objectSha256);
    }

    const tuObjRel = tuLib.objectPath(t0);
    const extObjRel = 'objects/c/t2_ext_reader.o';
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9805 ${p7.hex(baseTextVram + fn0.value)} : AT(${p7.hex(baseTextRom + fn0.value)}) { ${tuObjRel}(.ob64.r9805) }`,
      `  .ob64.r9806 ${p7.hex(baseTextVram + fn1.value)} : AT(${p7.hex(baseTextRom + fn1.value)}) { ${tuObjRel}(.ob64.r9806) }`,
      `  .ob64.r9807 ${p7.hex(extVram)} : AT(${p7.hex(extRom)}) { ${extObjRel}(.ob64.r9807) }`,
      `  .ob64.r9800 ${p7.hex(swVram)} : AT(${p7.hex(swRom)}) { D_80081000 = .; ${tuObjRel}(${probeTuSpec.auxiliaries[0].inputSection}) }`,
      `  .ob64.r9801 ${p7.hex(ro0Vram)} : AT(${p7.hex(ro0Rom)}) { ${tuObjRel}(.ob64.r9801) }`,
      `  .ob64.r9802 ${p7.hex(ro1Vram)} : AT(${p7.hex(ro1Rom)}) { ${tuObjRel}(.ob64.r9802) }`,
      `  .ob64.r9803 ${p7.hex(da0Vram)} : AT(${p7.hex(da0Rom)}) { ${tuObjRel}(.ob64.r9803) }`,
      `  .ob64.r9804 ${p7.hex(da1Vram)} : AT(${p7.hex(da1Rom)}) { ${tuObjRel}(.ob64.r9804) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', tuObjRel, extObjRel], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');

    // Verify phase8VerificationModel marks .data slices writable (PF_R|PF_W === 6) and .rodata readonly (PF_R === 4)
    const verModel = phase8VerificationModel(subPhase8);
    assert.equal(verModel.rows.find((r) => r.index === 9801).inputKind, 'matching-c');
    assert.equal(verModel.rows.find((r) => r.index === 9803).inputKind, 'matching-c');
    assert.equal(verModel.slices.find((s) => s.sectionName === '.ob64.r9801').writable, undefined);
    assert.equal(verModel.slices.find((s) => s.sectionName === '.ob64.r9803').writable, true);
    assert.equal(verModel.slices.find((s) => s.sectionName === '.ob64.r9804').writable, true);
    // Verify linked ELF PHDR flags match PF_R (4) for .rodata and PF_R|PF_W (6) for .data!
    const da0Phdr = linkedElf.programHeaders.find((h) => h.type === 1 && h.vaddr === da0Vram);
    const ro0Phdr = linkedElf.programHeaders.find((h) => h.type === 1 && h.vaddr === ro0Vram);
    assert.equal(ro0Phdr.flags, 4);
    assert.equal(da0Phdr.flags, 6);

    tuLib.withTuEvidence(() => {
      for (const t of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, t, syncOut, clBySym.get(t.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        assert.equal(proofRes.proof.finalObject.ancillaryDiscardedRelocations.length, 0);
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(t, mapText, [t0, t1, tExt]);
      }
      verifyTuDataOwnership(subPhase8, syncOut, linkedElf, rom, mapText, null, null);
    });

    // Negative controls on data symbol / relocation tamper
    {
      const badDataSymTu = {
        ...boundTus[0],
        dataSymbols: boundTus[0].dataSymbols.map((s) => (s.symbol === 'g_data_b' ? { ...s, bytes: 4 } : s)),
      };
      assert.throws(() => tuLib.loadSharedTuEvidence({ ...t0, translationUnit: badDataSymTu }, syncOut), /data symbol projection drift/);

      const badDataRelTu = {
        ...boundTus[0],
        expectedDataRelocations: [],
      };
      assert.throws(() => tuLib.loadSharedTuEvidence({ ...t0, translationUnit: badDataRelTu }, syncOut), /data relocation contract drift/);
    }
  }
  pass('kmc-tu-tier2-rodata-data-e2e');

  // 9. Real KMC Tier 2 Stage 2B E2E: TU owning static .bss + SHN_COMMON + .data pointer to .bss + cross-TU extern COMMON + diff cache + negative controls
  {
    const tuId = 'tu_t2_bss_common';
    const srcAbs = path.join(out, `${tuId}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const extAbs = path.join(out, 't2_bss_ext.c');
    const extRel = path.relative(p7.ROOT, extAbs).replace(/\\/g, '/');
    const srcCode = [
      'static int s_bss_a;',
      'static short s_bss_b[3];',
      'int g_comm_x;',
      'short g_comm_y[2];',
      'static int *s_bss_ptr = &s_bss_a;',
      '',
      'static int bss_helper(int v) {',
      '    s_bss_a += v;',
      '    s_bss_b[1] = (short)v;',
      '    return *s_bss_ptr + s_bss_b[1];',
      '}',
      '',
      'int bss_entry(int v) {',
      '    g_comm_x += bss_helper(v);',
      '    g_comm_y[0] = (short)g_comm_x;',
      '    return g_comm_x + g_comm_y[0];',
      '}',
      '',
    ].join('\r\n');
    const extCode = [
      'extern int g_comm_x;',
      'extern short g_comm_y[2];',
      'int t2_bss_ext(int k) {',
      '    return g_comm_x + g_comm_y[1] + k;',
      '}',
      '',
    ].join('\r\n');
    fs.writeFileSync(srcAbs, srcCode);
    fs.writeFileSync(extAbs, extCode);

    const probeDir = path.join(out, 'kmc-t2-bss-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const rawCl = policy.classifyTargetSources([{ symbol: 'bss_helper', source: srcRel, bytes: 4 }]).targets[0];
    assert.equal(rawCl.class, 'PURE_C');
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(rawCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'tu.compiler.s', 'in.c'], { cwd: probeDir });
    const probeAdj = adjustTuAssembly(fs.readFileSync(path.join(probeDir, 'tu.compiler.s')), {
      id: tuId,
      tuTextSection: tuLib.tuTextSectionName(tuId),
      dataOwners: [{}],
      auxiliaries: [],
    });
    fs.writeFileSync(path.join(probeDir, 'tu.adj.s'), probeAdj);
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'tu.asm.o', 'tu.adj.s'], { cwd: probeDir });
    const asmElf = p7.parseElfFile(path.join(probeDir, 'tu.asm.o'));
    const textSec = asmElf.sections.find((s) => s.name === tuLib.tuTextSectionName(tuId));
    const dataSec = asmElf.sections.find((s) => s.name === tuLib.tuDataSectionName(tuId));
    const bssSec = asmElf.sections.find((s) => s.name === '.bss');
    assert(textSec && dataSec && bssSec);
    assert.equal(bssSec.type, 8);
    assert.equal(bssSec.alignment, 16);
    assert.equal(bssSec.size, 16);
    assert.equal(dataSec.size, 4);

    const fn0 = asmElf.symbols.find((s) => s.name === 'bss_helper' && s.symbolType === 2 && s.sectionIndex === textSec.index);
    const fn1 = asmElf.symbols.find((s) => s.name === 'bss_entry' && s.symbolType === 2 && s.sectionIndex === textSec.index);
    assert(fn0 && fn1);

    const extCl = policy.classifyTargetSources([{ symbol: 't2_bss_ext', source: extRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'ext.c'), policy.compilationInputBytes(extCl));
    realTc.runTool(local.compiler, [...kmcO2.compileFlags, '-o', 'ext.s', 'ext.c'], { cwd: probeDir });
    fs.writeFileSync(path.join(probeDir, 'ext.adj.s'), p8.adjustSectionAssembly(fs.readFileSync(path.join(probeDir, 'ext.s')), '.ob64.r9904'));
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'ext.o', 'ext.adj.s'], { cwd: probeDir });
    const extElf = p7.parseElfFile(path.join(probeDir, 'ext.o'));

    const baseTextRom = 0x100;
    const baseTextVram = 0x80090000;
    const extRom = baseTextRom + textSec.size;
    const extVram = baseTextVram + textSec.size;
    const dataRom = 0x400;
    const dataVram = 0x80091000;
    const staticBssBase = 0x80092000;
    const commXVram = 0x80093000;
    const commYVram = 0x80093010;

    const rawBssContract = {
      staticBase: p7.hex(staticBssBase),
      staticBytes: 16,
      staticSymbols: [
        { symbol: 's_bss_a', offset: 0, bytes: 4 },
        { symbol: 's_bss_b', offset: 4, bytes: 6 },
      ],
      commonSymbols: [
        { symbol: 'g_comm_x', vram: p7.hex(commXVram), align: 4, bytes: 4 },
        { symbol: 'g_comm_y', vram: p7.hex(commYVram), align: 2, bytes: 4 },
      ],
    };
    const dataSyms = [{ symbol: 's_bss_ptr', offset: 0, bytes: 4, local: true }];

    const ets = require('../tools/lib/elf_text_split');
    const splitText = ets.splitTranslationUnitTextSection(
      fs.readFileSync(path.join(probeDir, 'tu.asm.o')),
      tuLib.tuTextSectionName(tuId),
      [{ sectionName: '.ob64.r9901', bytes: fn0.size }, { sectionName: '.ob64.r9902', bytes: fn1.size }],
      [
        { symbol: 'bss_helper', offsetNumber: fn0.value, bytes: fn0.size, binding: 'LOCAL' },
        { symbol: 'bss_entry', offsetNumber: fn1.value, bytes: fn1.size, binding: 'GLOBAL' },
      ],
    );
    const splitData = ets.splitTuDataSection(
      splitText.buffer,
      tuLib.tuDataSectionName(tuId),
      [{ sectionName: '.ob64.r9903', bytes: 4, vramStart: dataVram }],
      dataSyms,
    );
    fs.writeFileSync(path.join(probeDir, 'tu.split.o'), splitData.buffer);
    const splitElf = p7.parseElfFile(path.join(probeDir, 'tu.split.o'));
    realTc.runTool(tc.objcopyAbs, ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', 'tu.split.o', 'tu.strip.o'], { cwd: probeDir });
    const projectedProbe = ets.projectTuBss(fs.readFileSync(path.join(probeDir, 'tu.strip.o')), {
      ...rawBssContract,
      staticBaseNumber: staticBssBase,
      commonSymbols: rawBssContract.commonSymbols.map((s) => ({ ...s, vramNumber: parseInt(s.vram.slice(2), 16) })),
    });
    fs.writeFileSync(path.join(probeDir, 'tu.final.o'), projectedProbe.buffer);

    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9901 ${p7.hex(baseTextVram + fn0.value)} : AT(${p7.hex(baseTextRom + fn0.value)}) { tu.final.o(.ob64.r9901) }`,
      `  .ob64.r9902 ${p7.hex(baseTextVram + fn1.value)} : AT(${p7.hex(baseTextRom + fn1.value)}) { tu.final.o(.ob64.r9902) }`,
      `  .ob64.r9903 ${p7.hex(dataVram)} : AT(${p7.hex(dataRom)}) { tu.final.o(.ob64.r9903) }`,
      `  .ob64.r9904 ${p7.hex(extVram)} : AT(${p7.hex(extRom)}) { ext.o(.ob64.r9904) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'tu.final.o', 'ext.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const secBytes = (name) => Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === name)));
    const bFn0 = secBytes('.ob64.r9901');
    const bFn1 = secBytes('.ob64.r9902');
    const bData = secBytes('.ob64.r9903');
    const bExt = secBytes('.ob64.r9904');
    // Verify s_bss_ptr resolved to staticBssBase (0x80092000)!
    assert.equal(bData.readUInt32BE(0), staticBssBase);

    const rom = Buffer.alloc(0x600);
    bFn0.copy(rom, baseTextRom + fn0.value);
    bFn1.copy(rom, baseTextRom + fn1.value);
    bData.copy(rom, dataRom);
    bExt.copy(rom, extRom);

    const rowFn0 = makeScratchRow(out, rom, 9901, baseTextRom + fn0.value, bFn0.length, baseTextVram + fn0.value, true, 'bss_helper');
    const rowFn1 = makeScratchRow(out, rom, 9902, baseTextRom + fn1.value, bFn1.length, baseTextVram + fn1.value, true, 'bss_entry');
    const rowData = makeScratchRow(out, rom, 9903, dataRom, bData.length, dataVram, false, 'data_9903');
    const rowExt = makeScratchRow(out, rom, 9904, extRom, bExt.length, extVram, true, 't2_bss_ext');
    const subModel = {
      ...phase8.model,
      config: { ...phase8.model.config, rom: { ...phase8.model.config.rom, bytes: rom.length }, representativeSymbols: [] },
      overlays: [{ descriptor_id: 99, bss_start: 0x80095000, bss_end_exclusive: 0x80095100 }],
      rows: [rowFn0, rowFn1, rowData, rowExt],
      slices: [rowFn0, rowFn1, rowData, rowExt].flatMap((r) => r.slices),
      nonDescriptorLoadSlabs: [
        ...phase8.model.nonDescriptorLoadSlabs,
        { id: 'tu-test-slab', kind: 'loader-dma', romStart: 0, romEndExclusive: 0x2000, vramStart: 0x8008FF00, vramEndExclusive: 0x80094000 },
      ],
    };

    const t0 = makeTargetFromRow(phase8, rowFn0, srcRel, srcAbs, bFn0, { model: subModel, translationUnitId: tuId });
    const t1 = makeTargetFromRow(phase8, rowFn1, srcRel, srcAbs, bFn1, { model: subModel, translationUnitId: tuId });
    const tExt = makeTargetFromRow(phase8, rowExt, extRel, extAbs, bExt, { model: subModel });

    // Negative controls on bssContract bind invariants
    {
      // 1. Overlapping static & common BSS inside the same TU
      const overlapReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{
          id: tuId,
          source: srcRel,
          members: [{ symbol: 'bss_helper', local: true }, 'bss_entry'],
          bssContract: {
            ...rawBssContract,
            commonSymbols: [{ symbol: 'g_comm_x', vram: p7.hex(staticBssBase + 4), align: 4, bytes: 4 }],
          },
        }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(overlapReg, [t0, t1], { model: subModel, baserom: rom, compilationGroups: [] }), /overlapping TU BSS VRAM intervals/);

      // 2. BSS interval colliding with same-scope accepted code/data slice
      const sliceCollideReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{
          id: tuId,
          source: srcRel,
          members: [{ symbol: 'bss_helper', local: true }, 'bss_entry'],
          bssContract: { commonSymbols: [{ symbol: 'g_comm_x', vram: p7.hex(dataVram), align: 4, bytes: 4 }] },
        }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(sliceCollideReg, [t0, t1], { model: subModel, baserom: rom, compilationGroups: [] }), /collides with accepted slice/);

      // 3. Overlay TU BSS outside overlay bss_start..bss_end_exclusive
      const ovlRow0 = makeScratchRow(out, rom, 9911, baseTextRom + fn0.value, bFn0.length, baseTextVram + fn0.value, true, 'ovl_bss_0');
      const ovlRow1 = makeScratchRow(out, rom, 9912, baseTextRom + fn1.value, bFn1.length, baseTextVram + fn1.value, true, 'ovl_bss_1');
      for (const r of [ovlRow0, ovlRow1]) {
        r.slices[0].placementKind = 'overlay';
        r.slices[0].overlayDescriptorId = 99;
        r.slices[0].overlaySection = 'text';
        r.slices[0].loadSlabId = null;
      }
      const ovlT0 = makeTargetFromRow(phase8, ovlRow0, srcRel, srcAbs, bFn0, { model: subModel, translationUnitId: 'tu_ovl_bss_bad' });
      const ovlT1 = makeTargetFromRow(phase8, ovlRow1, srcRel, srcAbs, bFn1, { model: subModel, translationUnitId: 'tu_ovl_bss_bad' });
      ovlT0.overlayDescriptorId = 99;
      ovlT1.overlayDescriptorId = 99;
      const ovlBadReg = tuLib.registry({
        schemaVersion: 2,
        profile: 'us-rev0',
        units: [{
          id: 'tu_ovl_bss_bad',
          source: srcRel,
          members: ['ovl_bss_0', 'ovl_bss_1'],
          bssContract: { commonSymbols: [{ symbol: 'g_comm_x', vram: '0x80096000', align: 4, bytes: 4 }] },
        }],
      }, 'us-rev0', phase8.compilerProfiles);
      assert.throws(() => tuLib.bind(ovlBadReg, [ovlT0, ovlT1], { model: subModel, baserom: rom, compilationGroups: [] }), /outside overlay BSS bounds/);
    }

    const reg = tuLib.registry({
      schemaVersion: 2,
      profile: 'us-rev0',
      units: [{
        id: tuId,
        source: srcRel,
        members: [{ symbol: 'bss_helper', local: true }, 'bss_entry'],
        dataOwners: [9903],
        dataSymbols: dataSyms,
        bssContract: rawBssContract,
      }],
    }, 'us-rev0', phase8.compilerProfiles);

    const firstBind = tuLib.bind(reg, [t0, t1, tExt], { model: subModel, baserom: rom, compilationGroups: [] });
    const dataRels = require('../tools/lib/phase8/relocations').tuDataRelocationRecords(splitElf, firstBind[0], 'data');
    assert.deepStrictEqual(dataRels, [{ offset: '0x00000000', type: 'R_MIPS_32', symbol: '.bss', addend: '0x00000000', section: '.rel.data' }]);
    const finalElfProbe = p7.parseElfFile(path.join(probeDir, 'tu.final.o'));
    // Projected final .o must normalize identically to unprojected source-object .o!
    assert.deepStrictEqual(require('../tools/lib/phase8/relocations').tuDataRelocationRecords(finalElfProbe, firstBind[0], 'data'), dataRels);

    for (const t of [t0, t1]) {
      delete t.translationUnit;
      delete t.tuMemberIndex;
      delete t.tuOffset;
      delete t.isLocalFunction;
      t.compilerTextFunctions[0].binding = 'GLOBAL';
    }
    const unitLinkage = new Map([[tuId, { dataRelocations: dataRels }]]);
    const boundTus = tuLib.bind(reg, [t0, t1, tExt], { model: subModel, baserom: rom, compilationGroups: [], unitLinkage });
    t0.expectedRelocations = p8.relocationRecords(splitElf, t0);
    t1.expectedRelocations = p8.relocationRecords(splitElf, t1);
    tExt.expectedRelocations = p8.relocationRecords(extElf, tExt);
    assert(t0.expectedRelocations.some((r) => r.symbol === '.bss'));
    assert(t1.expectedRelocations.some((r) => r.symbol === 'g_comm_x'));
    assert.deepStrictEqual(p8.relocationRecords(finalElfProbe, t0), t0.expectedRelocations);
    assert.deepStrictEqual(p8.relocationRecords(finalElfProbe, t1), t1.expectedRelocations);

    // Negative control: unretired ABS alias shadowing GLOBAL SHN_COMMON symbol rejected
    assert.throws(() => activeTargets.validateNoActiveLinkSymbolShadows([t0, t1, tExt], { g_comm_x: p7.hex(commXVram) }, null, boundTus), /shadows active TU data symbol/);
    activeTargets.validateNoActiveLinkSymbolShadows([t0, t1, tExt], {}, null, boundTus);

    const subPhase8 = { ...phase8, model: subModel, targets: [t0, t1, tExt], compilationGroups: [], translationUnits: boundTus };
    const classified = policy.classifyTargetSources([t0, t1, tExt]);
    const clBySym = new Map(classified.targets.map((r) => [r.symbol, r]));
    const syncOut = path.join(out, 'kmc-t2-bss-sync');
    const asyncOut = path.join(out, 'kmc-t2-bss-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const syncCompiled = new Map();
    for (const t of [t0, t1, tExt]) {
      syncCompiled.set(t.symbol, p8.compileTarget(subPhase8, t, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clBySym.get(t.symbol) }));
    }
    const asyncCompiled = await p8.compileTargetsParallel(subPhase8, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, clBySym);
    for (const t of [t0, t1, tExt]) {
      assert.equal(syncCompiled.get(t.symbol).objectSha256, asyncCompiled.get(t.symbol).objectSha256);
    }

    // Exercise diff_object_cache miss -> hit with strip-intermediate.o for BSS TU!
    const bssCacheRoot = path.join(out, 'cache-kmc-t2-bss');
    const bssCacheOpts = {
      phase8: subPhase8,
      compiler: local.compiler,
      verifiedCompiler,
      assembler: assemblerInfo,
      objcopy: objcopyInfo,
      assemblerPath: tc.assemblerAbs,
      objcopyPath: tc.objcopyAbs,
      preprocessor: classified.preprocessor,
      classificationBySymbol: clBySym,
      cacheRoot: bssCacheRoot,
    };
    const missDir = path.join(out, 'kmc-t2-bss-cache-miss');
    const hitDir = path.join(out, 'kmc-t2-bss-cache-hit');
    fs.mkdirSync(missDir);
    fs.mkdirSync(hitDir);
    const missRun = diffCache.compileDiffTargets({ ...bssCacheOpts, requestedTargets: [tExt], output: missDir });
    assert.equal(missRun.cache.misses, 1);
    const hitRun = diffCache.compileDiffTargets({ ...bssCacheOpts, requestedTargets: [tExt], output: hitDir });
    assert.equal(hitRun.cache.hits, 1);
    assert.equal(hitRun.compiled.get('bss_entry').objectSha256, syncCompiled.get('bss_entry').objectSha256);

    // Link with GNU ld 2.6 and verify zero .bss PT_LOAD, exact ROM bytes, exact SHN_ABS BSS symbols!
    const tuObjRel = tuLib.objectPath(t0);
    const extObjRel = 'objects/c/t2_bss_ext.o';
    fs.writeFileSync(path.join(syncOut, 'link.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .ob64.r9901 ${p7.hex(baseTextVram + fn0.value)} : AT(${p7.hex(baseTextRom + fn0.value)}) { ${tuObjRel}(.ob64.r9901) }`,
      `  .ob64.r9902 ${p7.hex(baseTextVram + fn1.value)} : AT(${p7.hex(baseTextRom + fn1.value)}) { ${tuObjRel}(.ob64.r9902) }`,
      `  .ob64.r9903 ${p7.hex(dataVram)} : AT(${p7.hex(dataRom)}) { ${tuObjRel}(.ob64.r9903) }`,
      `  .ob64.r9904 ${p7.hex(extVram)} : AT(${p7.hex(extRom)}) { ${extObjRel}(.ob64.r9904) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      '',
    ].join('\n'));
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', tuObjRel, extObjRel], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(syncOut, 'phase8.map'), 'utf8');
    // Zero .bss PT_LOAD segments (exact 4 PT_LOAD headers for the 4 slices)!
    assert.equal(linkedElf.programHeaders.filter((h) => h.type === 1).length, 4);

    tuLib.withTuEvidence(() => {
      for (const t of [t0, t1]) {
        const proofRes = p8.deriveSourceObjectProof(subPhase8, t, syncOut, clBySym.get(t.symbol), linkedElf, rom);
        assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
        tuLib.validateProof(proofRes.proof);
        p8.verifyTargetMapOwner(t, mapText, [t0, t1, tExt]);
      }
      verifyTuDataOwnership(subPhase8, syncOut, linkedElf, rom, mapText, null, null);
    });

    // Negative control: wrong staticSymbols offset/size or tampered final .o rejected by loadSharedTuEvidence
    {
      const badBssTu = {
        ...boundTus[0],
        bssContract: {
          ...boundTus[0].bssContract,
          staticSymbols: boundTus[0].bssContract.staticSymbols.map((s) => (s.symbol === 's_bss_a' ? { ...s, bytes: 8 } : s)),
        },
      };
      assert.throws(() => tuLib.loadSharedTuEvidence({ ...t0, translationUnit: badBssTu }, syncOut), /static symbol drift/);

      const finalPath = path.join(syncOut, ...tuObjRel.split('/'));
      const origFinal = fs.readFileSync(finalPath);
      const tampered = Buffer.from(origFinal);
      tampered[tampered.length - 1] ^= 0x01;
      fs.writeFileSync(finalPath, tampered);
      assert.throws(() => tuLib.loadSharedTuEvidence(t0, syncOut), /BSS projection is not independently reproducible/);
      fs.writeFileSync(finalPath, origFinal);
    }
  }
  pass('kmc-tu-tier2-bss-common-e2e');

  // 10. dataRowCut slice-capable TU dataOwners/rodataOwners positive & negative controls
  {
    const baseCfg = {
      schemaVersion: 2,
      profile: 'us-rev0',
      units: [
        {
          id: 'tu_slice_test',
          source: 'src/lib/tu_slice_test.c',
          members: ['fn_s0', 'fn_s1'],
          dataOwners: [{ rowIndex: 9950, sliceIndex: 0 }],
          dataSymbols: [{ symbol: 'g_slice_data', offset: 0, bytes: 16 }],
        },
      ],
    };
    const parsed = tuLib.registry(baseCfg, 'us-rev0');
    assert.deepEqual(parsed[0].dataOwnerRows, [{ rowIndex: 9950, sliceIndex: 0 }]);

    // Schema negative controls: duplicate slice, mixing whole-row and slice, extra key, negative sliceIndex
    const dupSlice = structuredClone(baseCfg);
    dupSlice.units[0].dataOwners = [{ rowIndex: 9950, sliceIndex: 0 }, { rowIndex: 9950, sliceIndex: 0 }];
    assert.throws(() => tuLib.registry(dupSlice, 'us-rev0'), /invalid or duplicate row slice/);

    const mixedRowSlice = structuredClone(baseCfg);
    mixedRowSlice.units[0].dataOwners = [9950, { rowIndex: 9950, sliceIndex: 0 }];
    assert.throws(() => tuLib.registry(mixedRowSlice, 'us-rev0'), /invalid or duplicate row slice/);

    const extraKey = structuredClone(baseCfg);
    extraKey.units[0].dataOwners = [{ rowIndex: 9950, sliceIndex: 0, extra: 1 }];
    assert.throws(() => tuLib.registry(extraKey, 'us-rev0'), /invalid or duplicate row index/);

    // Bind positive + negative controls on synthetic dataRowCut row
    const synthSlice0 = {
      ordinal: 100, rowIndex: 9950, sliceIndex: 0, sliceCount: 2,
      sectionName: '.ob64.r9950.s0', romStart: 0x10000, romEndExclusive: 0x10010, bytes: 16,
      vramStart: 0x80100000, vramEndExclusive: 0x80100010,
      placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'test-slab',
      overlaySection: null, executable: false,
    };
    const synthSlice1 = {
      ordinal: 101, rowIndex: 9950, sliceIndex: 1, sliceCount: 2,
      sectionName: '.ob64.r9950.s1', romStart: 0x10010, romEndExclusive: 0x10020, bytes: 16,
      vramStart: 0x80100010, vramEndExclusive: 0x80100020,
      placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'test-slab',
      overlaySection: null, executable: false,
    };
    const synthText0 = {
      ordinal: 98, rowIndex: 9948, sliceIndex: 0, sliceCount: 1,
      sectionName: '.ob64.r9948', romStart: 0x0F000, romEndExclusive: 0x0F010, bytes: 16,
      vramStart: 0x800FF000, vramEndExclusive: 0x800FF010,
      placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'test-slab',
      overlaySection: null, executable: true,
    };
    const synthText1 = {
      ordinal: 99, rowIndex: 9949, sliceIndex: 0, sliceCount: 1,
      sectionName: '.ob64.r9949', romStart: 0x0F010, romEndExclusive: 0x0F020, bytes: 16,
      vramStart: 0x800FF010, vramEndExclusive: 0x800FF020,
      placementKind: 'non-descriptor-load-slab', overlayDescriptorId: null, loadSlabId: 'test-slab',
      overlaySection: null, executable: true,
    };
    const makeSynthModel = (withDataCut) => ({
      overlays: [],
      rows: [
        { index: 9948, primaryId: 'p9948', romStart: 0x0F000, romEndExclusive: 0x0F010, bytes: 16, primaryClass: 'code', inputKind: 'tracked-assembly', ambiguous: false, part: { name: 'fn_s0', file: 'asm/s0.s', sha256: 'A'.repeat(64), chunkIndex: 0 }, slices: [synthText0] },
        { index: 9949, primaryId: 'p9949', romStart: 0x0F010, romEndExclusive: 0x0F020, bytes: 16, primaryClass: 'code', inputKind: 'tracked-assembly', ambiguous: false, part: { name: 'fn_s1', file: 'asm/s1.s', sha256: 'B'.repeat(64), chunkIndex: 0 }, slices: [synthText1] },
        {
          index: 9950, primaryId: 'p9950', romStart: 0x10000, romEndExclusive: 0x10020, bytes: 32,
          primaryClass: 'data', inputKind: 'tracked-assembly', ambiguous: false,
          ...(withDataCut ? { dataRowCut: { id: 'cut-9950', rowIndex: 9950, sourceSha256: 'C'.repeat(64), cutRomOffsets: [0x10010] } } : {}),
          part: { name: 'data_00010000', file: 'asm/d.s', sha256: 'C'.repeat(64), chunkIndex: 0 },
          slices: [synthSlice0, synthSlice1],
        },
      ],
    });
    const makeTargets = (model) => [
      {
        symbol: 'fn_s0', source: 'src/lib/tu_slice_test.c', translationUnitId: 'tu_slice_test', rowIndex: 9948, primaryId: 'p9948',
        sectionName: '.ob64.r9948', romStartNumber: 0x0F000, romEndNumber: 0x0F010, vramStartNumber: 0x800FF000, vramEndNumber: 0x800FF010,
        bytes: 16, overlayDescriptorId: null, row: model.rows[0], model,
        textOwners: [{ rowIndex: 9948, primaryId: 'p9948', chunkIndex: 0, sectionName: '.ob64.r9948', symbol: 'fn_s0', romStartNumber: 0x0F000, romEndNumber: 0x0F010, vramStartNumber: 0x800FF000, vramEndNumber: 0x800FF010, bytes: 16, logicalOffset: 0, logicalEnd: 16, row: model.rows[0] }],
        compilerTextFunctions: [{ symbol: 'fn_s0', offsetNumber: 0, bytes: 16, binding: 'GLOBAL', entryEvidence: 'owner' }],
        auxiliarySections: [],
      },
      {
        symbol: 'fn_s1', source: 'src/lib/tu_slice_test.c', translationUnitId: 'tu_slice_test', rowIndex: 9949, primaryId: 'p9949',
        sectionName: '.ob64.r9949', romStartNumber: 0x0F010, romEndNumber: 0x0F020, vramStartNumber: 0x800FF010, vramEndNumber: 0x800FF020,
        bytes: 16, overlayDescriptorId: null, row: model.rows[1], model,
        textOwners: [{ rowIndex: 9949, primaryId: 'p9949', chunkIndex: 0, sectionName: '.ob64.r9949', symbol: 'fn_s1', romStartNumber: 0x0F010, romEndNumber: 0x0F020, vramStartNumber: 0x800FF010, vramEndNumber: 0x800FF020, bytes: 16, logicalOffset: 0, logicalEnd: 16, row: model.rows[1] }],
        compilerTextFunctions: [{ symbol: 'fn_s1', offsetNumber: 0, bytes: 16, binding: 'GLOBAL', entryEvidence: 'owner' }],
        auxiliarySections: [],
      },
    ];

    // Positive bind: slice 0 gets row.part.name, slice 1 gets __ob64_row_9950_slice_1
    {
      const m = makeSynthModel(true);
      const t = makeTargets(m);
      const u = tuLib.registry({
        ...baseCfg,
        units: [{
          ...baseCfg.units[0],
          dataOwners: [{ rowIndex: 9950, sliceIndex: 1 }],
        }],
      }, 'us-rev0');
      const bound = tuLib.bind(u, t, { model: m });
      assert.equal(bound[0].dataOwners[0].sectionName, '.ob64.r9950.s1');
      assert.equal(bound[0].dataOwners[0].originalSymbol, '__ob64_row_9950_slice_1');
    }
    // Negative bind: slice ref on row without dataRowCut rejected
    {
      const m = makeSynthModel(false);
      const t = makeTargets(m);
      assert.throws(() => tuLib.bind(tuLib.registry(baseCfg, 'us-rev0'), t, { model: m }), /is not a clean data-cut slice owner/);
    }
    // Negative bind: whole-row integer ref on dataRowCut row rejected
    {
      const m = makeSynthModel(true);
      const t = makeTargets(m);
      const wholeRef = structuredClone(baseCfg);
      wholeRef.units[0].dataOwners = [9950];
      assert.throws(() => tuLib.bind(tuLib.registry(wholeRef, 'us-rev0'), t, { model: m }), /is not a clean single-slice assembly data owner/);
    }
    // Negative bind: collision between auxiliary outputSection and dataOwner slice rejected
    {
      const m = makeSynthModel(true);
      const t = makeTargets(m);
      t[0].auxiliarySections = [{ ownerRowIndex: 9950, outputSection: '.ob64.r9950.s0' }];
      assert.throws(() => tuLib.bind(tuLib.registry(baseCfg, 'us-rev0'), t, { model: m }), /collides with another active owner/);
    }
  }
  pass('tu-data-row-cut-slice-controls');

  console.log(JSON.stringify({ status: 'pass', checksCount: checks.length, checks, out }, null, 2));
}

main().catch((error) => {
  console.error(error && error.stack ? error.stack : String(error));
  process.exit(1);
});
