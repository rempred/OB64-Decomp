'use strict';

const assert = require('assert');
const cp = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const ROOT = path.resolve(__dirname, '..');
const act = require(path.join(ROOT, 'tools/lib/active_targets'));
const p7 = require(path.join(ROOT, 'tools/lib/phase7_conventional'));
const p8 = require(path.join(ROOT, 'tools/lib/phase8_matching_c'));
const literals = require(path.join(ROOT, 'tools/lib/retained_literal_references'));

const rom = fs.readFileSync(path.join(ROOT, 'build/baserom.us_rev0.z64'));
const active = act.loadActiveTargetModel({ baserom: rom });
const model = active.model;
const readSource = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// 1. Compile real func_002190AC native object once for projection positive + replay negative controls
const tc = JSON.parse(fs.readFileSync(path.join(ROOT, 'config/local-tools.json'), 'utf8'));
const cpp = path.join(ROOT, '.toolchains/gcc-toolchain-mips64-win64/bin/mips64-elf-cpp.exe');
const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-nonboot-lit-'));

function buildNative(srcRel, secName) {
  const iFile = path.join(tmpDir, secName + '.i');
  const sFile = path.join(tmpDir, secName + '.s');
  const adjFile = path.join(tmpDir, secName + '.adj.s');
  const oFile = path.join(tmpDir, secName + '.o');
  cp.execFileSync(cpp, ['-I', path.join(ROOT, 'include'), '-o', iFile, path.join(ROOT, srcRel)]);
  cp.execFileSync(tc.compiler, ['-quiet', '-O2', '-G0', '-mips3', '-mgp32', '-mfp32', '-meb', '-fno-builtin', iFile, '-o', sFile]);
  fs.writeFileSync(adjFile, p8.adjustSectionAssembly(fs.readFileSync(sFile), secName));
  cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', oFile, adjFile]);
  return fs.readFileSync(oFile);
}

try {
  const nativeObj = buildNative('src/lib/func_002190AC.c', '.ob64.r4014');
  const nativeObj80 = buildNative('src/lib/func_0021AE6C.c', '.ob64.r4022');
  const realTarget = active.targets.find((t) => t.symbol === 'func_002190AC');
  assert(realTarget && realTarget.retainedLiteralReferences, 'func_002190AC must be active with retainedLiteralReferences');
  assert.strictEqual(realTarget.retainedLiteralBinding.contract.ownerRowIndex, 4150);
  assert.strictEqual(realTarget.retainedLiteralBinding.base, 0x801E66D0);

  // Positive control 1: real 4014 -> 4150 (16 B) projection succeeds
  const projected = literals.project(nativeObj, realTarget);
  assert(projected && Buffer.isBuffer(projected.buffer) && projected.evidence.groups.length === 2, 'real 4014 -> 4150 projection');

  // Positive control 2: real 4022 -> 4155 (80 B, 10 LUI/LDC1 pairs) projection succeeds
  const realTarget80 = active.targets.find((t) => t.symbol === 'func_0021AE6C');
  assert(realTarget80 && realTarget80.retainedLiteralReferences, 'func_0021AE6C must be active with retainedLiteralReferences');
  assert.strictEqual(realTarget80.retainedLiteralBinding.contract.ownerRowIndex, 4155);
  assert.strictEqual(realTarget80.retainedLiteralBinding.contract.bytes, 80);
  const projected80 = literals.project(nativeObj80, realTarget80);
  assert(projected80 && Buffer.isBuffer(projected80.buffer) && projected80.evidence.groups.length === 10, 'real 4022 -> 4155 80B projection');

  let negatives = 0;

  // Negative 1: foreign producer slab with SAME ROM-to-VRAM delta as resource-loader-00213b10
  {
    const m2 = structuredClone(model);
    const slab = m2.nonDescriptorLoadSlabs.find((s) => s.id === 'resource-loader-00213b10');
    const shift = slab.romEndExclusive - slab.romStart;
    const foreignSlab = {
      ...slab,
      id: 'synthetic-foreign-same-delta-slab',
      romStart: slab.romStart + shift,
      romEndExclusive: slab.romEndExclusive + shift,
      vramStart: slab.vramStart + shift,
      vramEndExclusive: slab.vramEndExclusive + shift,
    };
    assert.strictEqual(foreignSlab.vramStart - foreignSlab.romStart, slab.vramStart - slab.romStart, 'same ROM-to-VRAM delta');
    m2.nonDescriptorLoadSlabs.push(foreignSlab);
    m2.rows[4014].slices[0].loadSlabId = foreignSlab.id;
    const t2 = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [{ ...realTarget.textOwners[0], row: m2.rows[4014] }],
      retainedLiteralBinding: undefined,
    };
    assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /non-boot producer slab mismatch/);
    negatives++;
  }

  // Negative 2: multi-owner producer where only the second owner is foreign
  {
    const m2 = structuredClone(model);
    const foreignRow = m2.rows.find((r) => r.primaryClass === 'code' && r.slices[0]?.loadSlabId && r.slices[0].loadSlabId !== 'resource-loader-00213b10');
    assert(foreignRow, 'need a foreign executable slab row');
    const t2 = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [
        { ...realTarget.textOwners[0], row: m2.rows[4014] },
        { rowIndex: foreignRow.index, sectionName: foreignRow.slices[0].sectionName, bytes: foreignRow.bytes, logicalOffset: realTarget.bytes, row: foreignRow },
      ],
      retainedLiteralBinding: undefined,
    };
    assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /non-boot producer slab mismatch/);
    negatives++;
  }

  // Negative 3 & 4: post-bind in-place producer slice loadSlabId mutation rejects projection; restore succeeds
  {
    const m2 = structuredClone(model);
    const t2 = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [{ ...realTarget.textOwners[0], row: m2.rows[4014] }],
      retainedLiteralBinding: undefined,
    };
    literals.bind(t2, active.targets, m2, rom, readSource);
    const origSlabId = m2.rows[4014].slices[0].loadSlabId;
    m2.rows[4014].slices[0].loadSlabId = 'cold-boot-loader-0023a3a0';
    assert.throws(() => literals.project(nativeObj, t2), /non-boot producer slab mismatch/);
    negatives++;
    m2.rows[4014].slices[0].loadSlabId = origSlabId;
    const restored = literals.project(nativeObj, t2);
    assert(restored && Buffer.isBuffer(restored.buffer), 'restored producer slice must succeed');

    // Negative 5: empty textOwners after bind rejects projection
    const savedOwners = t2.textOwners;
    t2.textOwners = [];
    assert.throws(() => literals.project(nativeObj, t2), /non-boot producer owners/);
    negatives++;
    t2.textOwners = savedOwners;

    // Negative 6: post-bind addition of compilationGroupId rejects projection
    t2.compilationGroupId = 'synthetic-group-id';
    assert.throws(() => literals.project(nativeObj, t2), /incompatible producer/);
    negatives++;
    t2.compilationGroupId = null;

    // Negative 7: post-bind addition of a second overlapping slab containing row 4150 rejects projection
    const slab4150 = m2.nonDescriptorLoadSlabs.find((s) => s.id === 'resource-loader-00213b10');
    m2.nonDescriptorLoadSlabs.push({ ...slab4150, id: 'synthetic-overlapping-slab' });
    assert.throws(() => literals.project(nativeObj, t2), /unique boot initial image/);
    negatives++;
    m2.nonDescriptorLoadSlabs.pop();

    // Negative 8: shortened/substituted multi-owner textOwners after bind rejects projection
    const secondRow = m2.rows.find((r) => r.index !== 4014 && r.primaryClass === 'code' && r.slices[0]?.executable && r.slices[0]?.loadSlabId === 'resource-loader-00213b10');
    const tMulti = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [
        { ...realTarget.textOwners[0], row: m2.rows[4014] },
        { rowIndex: secondRow.index, sectionName: secondRow.slices[0].sectionName, bytes: secondRow.bytes, logicalOffset: realTarget.bytes, row: secondRow },
      ],
      retainedLiteralBinding: undefined,
    };
    literals.bind(tMulti, active.targets, m2, rom, readSource);
    tMulti.textOwners = [tMulti.textOwners[0]];
    assert.throws(() => literals.project(nativeObj, tMulti), /changed binding inputs/);
    negatives++;
  }

  // Negative 9: non-executable code-class storage rejected
  {
    const m2 = structuredClone(model);
    m2.rows[4150].primaryClass = 'code';
    const t2 = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [{ ...realTarget.textOwners[0], row: m2.rows[4014] }],
      retainedLiteralBinding: undefined,
    };
    assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /non-boot literal eligibility/);
    negatives++;
  }

  // Negative 10: executable data-class storage rejected
  {
    const m2 = structuredClone(model);
    m2.rows[4150].slices[0].executable = true;
    const t2 = {
      ...realTarget,
      model: m2,
      row: m2.rows[4014],
      textOwners: [{ ...realTarget.textOwners[0], row: m2.rows[4014] }],
      retainedLiteralBinding: undefined,
    };
    assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /unique boot initial image/);
    negatives++;
  }

  // Negative 11: real valid schema-1/16-byte group (library_l2_lookatref) pointed at non-boot storage row 4150 rejected specifically by non-boot literal eligibility
  {
    const m2 = structuredClone(model);
    const groupMembers = active.targets.filter((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref');
    assert.strictEqual(groupMembers.length, 2, 'library_l2_lookatref must have 2 members');
    const origGroup = groupMembers[0].compilationGroup;
    const clonedGroup = {
      ...structuredClone(origGroup),
      retainedLiteralReferences: { ...realTarget.retainedLiteralReferences },
    };
    const clonedMembers = groupMembers.map((t) => ({
      ...t,
      model: m2,
      row: m2.rows[t.row.index],
      compilationGroup: clonedGroup,
      retainedLiteralBinding: undefined,
    }));
    assert.throws(() => literals.bindGroups(clonedMembers, m2, rom, readSource), /non-boot literal eligibility/);
    negatives++;
  }

  // Negative 12: non-multiple-of-16 byte size rejected by normalize()
  assert.throws(() => literals.normalize({ ...realTarget80.retainedLiteralReferences, bytes: 24 }), /contract schema/);
  negatives++;

  // Negative 13: standalone boot-initialized-data target with 80 B (or 32 B) remains rejected
  {
    const m2 = structuredClone(model);
    const bootLitRow = m2.rows[789];
    const tBoot = {
      ...realTarget80,
      model: m2,
      row: m2.rows[4022],
      retainedLiteralReferences: {
        ...realTarget80.retainedLiteralReferences,
        bytes: 32,
        ownerRowIndex: bootLitRow.index,
        romStart: 257344,
      },
      retainedLiteralBinding: undefined,
    };
    assert.throws(() => literals.bind(tBoot, active.targets, m2, rom, readSource), /standalone literal size/);
    negatives++;
  }

  // Negative 14: boot-initialized-data schema-1 group with 80 B (outside [16, 64]) remains rejected
  {
    const m2 = structuredClone(model);
    const groupMembers = active.targets.filter((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref');
    const origGroup = groupMembers[0].compilationGroup;
    const clonedGroup = {
      ...structuredClone(origGroup),
      retainedLiteralReferences: { ...origGroup.retainedLiteralReferences, bytes: 80 },
    };
    const clonedMembers = groupMembers.map((t) => ({
      ...t,
      model: m2,
      row: m2.rows[t.row.index],
      compilationGroup: clonedGroup,
      retainedLiteralBinding: undefined,
    }));
    assert.throws(() => literals.bindGroups(clonedMembers, m2, rom, readSource), /literal group mode/);
    negatives++;
  }

  // Negatives 15–18: validateProof() rejects 16 -> 80 width tamper on boot standalone (func_00020d40) & boot schema-1 group (library_l2_lookatref), both with recorded 16B .rodata and forged 80B .rodata
  {
    const implHash = p7.sha256File(path.join(ROOT, 'tools/lib/retained_literal_references.js'));
    const makeProof = (contract, binding, schemaVersion, groupObj, projEv) => {
      const dummyArt = { path: 'objects/c/x.o', bytes: 64, sha256: 'A'.repeat(64) };
      const bindingClone = structuredClone(binding);
      bindingClone.contract = structuredClone(contract);
      const projRaw = projEv
        ? { ...structuredClone(projEv.raw), sha256: dummyArt.sha256 }
        : { sha256: dummyArt.sha256, sections: [{ name: '.rodata', size: contract.bytes }] };
      return {
        target: {
          sourceSha256: bindingClone.sourceHash,
          ...(groupObj ? {} : { retainedLiteralReferences: structuredClone(contract) }),
        },
        textContract: {
          ...(groupObj ? { producer: { ...groupObj, retainedLiteralReferences: structuredClone(contract) } } : {}),
          retainedLiteralReferences: structuredClone(contract),
          retainedLiteralBinding: structuredClone(bindingClone),
          literalImplementationSha256: implHash,
        },
        objectEvidence: {
          schemaVersion,
          artifacts: {
            unsplitAssemblerObject: dummyArt,
            literalProjectedObject: dummyArt,
            rawObject: dummyArt,
            stripIntermediateObject: dummyArt,
            strippedObject: dummyArt,
          },
          retainedLiteralReferences: {
            schemaVersion: 1,
            binding: structuredClone(bindingClone),
            implementationSha256: implHash,
            projection: {
              binding: structuredClone(bindingClone),
              raw: projRaw,
              projected: { sha256: dummyArt.sha256 },
              ...(projEv ? { anchorIndex: projEv.anchorIndex, anchorTable: projEv.anchorTable, groups: structuredClone(projEv.groups) } : {}),
            },
            strip: {
              intermediate: { sha256: dummyArt.sha256 },
              final: { sha256: dummyArt.sha256 },
              correction: { old: 1, new: 0, fileOffset: 16 },
            },
            artifacts: { native: dummyArt, reference: dummyArt, source: dummyArt, intermediate: dummyArt, final: dummyArt },
          },
        },
        linkEvidence: {
          retainedLiteralReferences: {
            schemaVersion: 1,
            binding: structuredClone(bindingClone),
            allReferencesExact: true,
            linkedAnchor: { symbolType: 0, binding: 0, sectionIndex: 0xFFF1, value: bindingClone.base, size: 0, visibility: 0 },
          },
        },
      };
    };

    const bootStandalone = active.targets.find((t) => t.symbol === 'func_00020d40');
    assert(bootStandalone && bootStandalone.retainedLiteralReferences, 'func_00020d40 boot standalone target required');
    const validBootProof = makeProof(bootStandalone.retainedLiteralReferences, bootStandalone.retainedLiteralBinding, 18, null);
    literals.validateProof(validBootProof);

    // Boot standalone mutated to 80 B while raw .rodata remains 16 B
    const badBootRaw16 = makeProof({ ...bootStandalone.retainedLiteralReferences, bytes: 80 }, bootStandalone.retainedLiteralBinding, 18, null);
    badBootRaw16.objectEvidence.retainedLiteralReferences.projection.raw.sections[0].size = 16;
    assert.throws(() => literals.validateProof(badBootRaw16), /proof binding schema/);
    negatives++;

    // Boot standalone mutated to 80 B even with forged 80 B raw .rodata
    const badBootRaw80 = makeProof({ ...bootStandalone.retainedLiteralReferences, bytes: 80 }, bootStandalone.retainedLiteralBinding, 18, null);
    assert.throws(() => literals.validateProof(badBootRaw80), /proof binding schema/);
    negatives++;

    const grpTarget = active.targets.find((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref');
    assert(grpTarget, 'library_l2_lookatref group required');
    const validGroupProof = makeProof(grpTarget.compilationGroup.retainedLiteralReferences, grpTarget.compilationGroup.retainedLiteralBinding, 19, { id: grpTarget.compilationGroup.id, mode: grpTarget.compilationGroup.mode });
    literals.validateProof(validGroupProof);

    // Boot schema-1 group mutated to 80 B while raw .rodata remains 16 B
    const badGrpRaw16 = makeProof({ ...grpTarget.compilationGroup.retainedLiteralReferences, bytes: 80 }, grpTarget.compilationGroup.retainedLiteralBinding, 19, { id: grpTarget.compilationGroup.id, mode: grpTarget.compilationGroup.mode });
    badGrpRaw16.objectEvidence.retainedLiteralReferences.projection.raw.sections[0].size = 16;
    assert.throws(() => literals.validateProof(badGrpRaw16), /proof binding schema/);
    negatives++;

    // Boot schema-1 group mutated to 80 B even with forged 80 B raw .rodata
    const badGrpRaw80 = makeProof({ ...grpTarget.compilationGroup.retainedLiteralReferences, bytes: 80 }, grpTarget.compilationGroup.retainedLiteralBinding, 19, { id: grpTarget.compilationGroup.id, mode: grpTarget.compilationGroup.mode });
    assert.throws(() => literals.validateProof(badGrpRaw80), /proof binding schema/);
    negatives++;

    // Boot standalone claiming romStart outside its recorded partition (e.g. 0x3F1B0, 80 B) is rejected
    const badBootOutsidePartition = makeProof({ ...bootStandalone.retainedLiteralReferences, romStart: 0x3F1B0, bytes: 80 }, bootStandalone.retainedLiteralBinding, 18, null);
    assert.throws(() => literals.validateProof(badBootOutsidePartition), /proof binding schema/);
    negatives++;

    // Non-boot standalone (func_002190AC, 16 B row 4150 partition) claiming 80 B overflows its recorded partition and is rejected
    const nonBoot16 = active.targets.find((t) => t.symbol === 'func_002190AC');
    assert(nonBoot16 && nonBoot16.retainedLiteralReferences, 'func_002190AC non-boot standalone target required');
    literals.validateProof(makeProof(nonBoot16.retainedLiteralReferences, nonBoot16.retainedLiteralBinding, 18, null, projected.evidence));
    const badNonBootOverflow = makeProof({ ...nonBoot16.retainedLiteralReferences, bytes: 80 }, nonBoot16.retainedLiteralBinding, 18, null, projected.evidence);
    assert.throws(() => literals.validateProof(badNonBootOverflow), /proof binding schema/);
    negatives++;

    // trailingZeroPaddingBytes: 8 on func_00020d40 (2 active doubles) rejected by proof literal coverage; rejected on boot group proofs
    assert.throws(
      () => literals.validateProof(makeProof({ ...bootStandalone.retainedLiteralReferences, trailingZeroPaddingBytes: 8 }, bootStandalone.retainedLiteralBinding, 18, null)),
      /proof literal coverage/,
    );
    negatives++;
    assert.throws(
      () => literals.validateProof(makeProof({ ...grpTarget.compilationGroup.retainedLiteralReferences, trailingZeroPaddingBytes: 8 }, grpTarget.compilationGroup.retainedLiteralBinding, 19, { id: grpTarget.compilationGroup.id, mode: grpTarget.compilationGroup.mode })),
      /proof binding schema/,
    );
    negatives++;
    assert.throws(
      () => literals.validateProof(makeProof({ ...nonBoot16.retainedLiteralReferences, trailingZeroPaddingBytes: 8 }, nonBoot16.retainedLiteralBinding, 18, null, projected.evidence)),
      /proof literal coverage/,
    );
    negatives++;
    // Contradictory proof: relabeling a loaded double as padding by adding trailingZeroPaddingBytes: 8 AND dropping its group while raw native relocs still reference it
    {
      const droppedEv = { ...structuredClone(projected.evidence), groups: [structuredClone(projected.evidence.groups[0])] };
      assert.throws(
        () => literals.validateProof(makeProof({ ...nonBoot16.retainedLiteralReferences, trailingZeroPaddingBytes: 8 }, nonBoot16.retainedLiteralBinding, 18, null, droppedEv)),
        /proof literal coverage/,
      );
      negatives++;
    }
    // Wrong-anchor proof: claiming a non-.rodata symbol (e.g. g_battle_side0_source) as anchor to hide genuine .rodata literal relocations is rejected
    {
      const otherSym = projected.evidence.raw.symbols.find((s) => s.name === 'g_battle_side0_source');
      assert(otherSym, 'need g_battle_side0_source symbol in func_002190AC raw native census');
      const wrongEv = structuredClone(projected.evidence);
      wrongEv.anchorIndex = otherSym.symbolIndex;
      wrongEv.anchorTable = otherSym.symbolTableIndex;
      const otherRels = [];
      for (const r of wrongEv.raw.relocationSections) {
        const buf = Buffer.from(r.payloadHex, 'hex');
        for (let i = 0; i < r.bytes; i += 8) {
          const place = buf.readUInt32BE(i), info = buf.readUInt32BE(i + 4);
          if (r.link === otherSym.symbolTableIndex && (info >>> 8) === otherSym.symbolIndex) {
            otherRels.push({ relocationSectionIndex: r.index, recordOffset: i, place, info, type: info & 255 });
          }
        }
      }
      assert(otherRels.length >= 2, 'need at least one HI/LO pair for g_battle_side0_source');
      const g0 = structuredClone(wrongEv.groups[0]);
      g0.anchorIndex = otherSym.symbolIndex;
      g0.hi = otherRels[0].place;
      g0.los = [otherRels[1].place];
      g0.records[0] = { ...g0.records[0], ...otherRels[0] };
      g0.records[1] = { ...g0.records[1], ...otherRels[1] };
      wrongEv.groups = [g0];
      assert.throws(
        () => literals.validateProof(makeProof({ ...nonBoot16.retainedLiteralReferences, trailingZeroPaddingBytes: 8 }, nonBoot16.retainedLiteralBinding, 18, null, wrongEv)),
        /proof literal coverage/,
      );
      negatives++;
    }

    // Partition-to-base mapping drift (shifted base while keeping romStart inside partition) is rejected
    const badBaseDrift = makeProof(bootStandalone.retainedLiteralReferences, { ...bootStandalone.retainedLiteralBinding, base: bootStandalone.retainedLiteralBinding.base + 16 }, 18, null);
    assert.throws(() => literals.validateProof(badBaseDrift), /proof binding schema/);
    negatives++;

    // Boot-straddling partition (extending past 0x3F1B0 or before 0x3DDC0) is rejected
    const origPart = bootStandalone.retainedLiteralBinding.partition;
    const extendHi = 0x3F1C0 - origPart.romEndNumber;
    const straddleHiBinding = {
      ...structuredClone(bootStandalone.retainedLiteralBinding),
      partition: { ...origPart, romEndNumber: 0x3F1C0, vramEndNumber: origPart.vramEndNumber + extendHi },
    };
    const badStraddleHi = makeProof({ ...bootStandalone.retainedLiteralReferences, bytes: 80 }, straddleHiBinding, 18, null);
    assert.throws(() => literals.validateProof(badStraddleHi), /proof binding schema/);
    negatives++;

    const extendLo = origPart.romStartNumber - 0x3DDB0;
    const straddleLoBinding = {
      ...structuredClone(bootStandalone.retainedLiteralBinding),
      partition: { ...origPart, romStartNumber: 0x3DDB0, vramStartNumber: origPart.vramStartNumber - extendLo },
    };
    const badStraddleLo = makeProof({ ...bootStandalone.retainedLiteralReferences, bytes: 80 }, straddleLoBinding, 18, null);
    assert.throws(() => literals.validateProof(badStraddleLo), /proof binding schema/);
    negatives++;

    // Group proof (library_l2_lookatref, schema 19) redirected to non-boot overlay row 2561 with consistent bounds/base is rejected
    const ovl2561 = model.rows[2561];
    const ovl2561Slice = ovl2561.slices[0];
    const groupOvlContract = {
      schemaVersion: 1,
      compilerSection: '.rodata',
      bytes: 16,
      alignment: 16,
      expectedPayloadSha256: p7.sha256Buffer(rom.subarray(ovl2561.romStart, ovl2561.romStart + 16)),
      ownerRowIndex: 2561,
      romStart: ovl2561.romStart,
    };
    const groupOvlBinding = {
      ...structuredClone(grpTarget.compilationGroup.retainedLiteralBinding),
      contract: groupOvlContract,
      base: ovl2561Slice.vramStart,
      ownerSource: ovl2561.part.file,
      ownerHash: ovl2561.part.sha256,
      partition: {
        inputSection: ovl2561Slice.sectionName,
        romStartNumber: ovl2561.romStart,
        romEndNumber: ovl2561.romEndExclusive,
        vramStartNumber: ovl2561Slice.vramStart,
        vramEndNumber: ovl2561Slice.vramEndExclusive,
        expectedSha256: p7.sha256Buffer(rom.subarray(ovl2561.romStart, ovl2561.romEndExclusive)),
        ownerOriginalAssembly: ovl2561.part.file,
        ownerOriginalAssemblySha256: ovl2561.part.sha256,
      },
      payloadHash: groupOvlContract.expectedPayloadSha256,
    };
    const badGrpRedirectedToOvl = makeProof(groupOvlContract, groupOvlBinding, 19, { id: grpTarget.compilationGroup.id, mode: grpTarget.compilationGroup.mode });
    assert.throws(() => literals.validateProof(badGrpRedirectedToOvl), /proof binding schema/);
    negatives++;
  }

  // Same-overlay descriptor standalone retained literals (func_00113C8C row 2299 -> row 2561, 32 B in ovl_07)
  {
    const ovlTarget = active.targets.find((t) => t.symbol === 'func_00113C8C');
    assert(ovlTarget && ovlTarget.retainedLiteralReferences, 'func_00113C8C must be active with retainedLiteralReferences');
    assert.strictEqual(ovlTarget.retainedLiteralBinding.contract.ownerRowIndex, 2561);
    assert.strictEqual(ovlTarget.retainedLiteralBinding.contract.bytes, 32);
    assert.strictEqual(ovlTarget.retainedLiteralBinding.base, 0x801EE330);
    const nativeOvl = buildNative('src/overlays/descriptor_07/func_00113C8C.c', '.ob64.r2299');
    const projOvl = literals.project(nativeOvl, ovlTarget);
    assert(projOvl && Buffer.isBuffer(projOvl.buffer) && projOvl.evidence.groups.length === 4, 'real 2299 -> 2561 (32B, 4 pairs) projection');

    // Negative: producer in descriptor 10 (which shares descriptor 7 text_start) referencing ovl_07 row 2561 is rejected
    {
      const m2 = structuredClone(model);
      const ovl10Row = m2.rows.find((r) => r.primaryClass === 'code' && r.slices[0]?.placementKind === 'overlay' && r.slices[0]?.overlayDescriptorId === 10 && r.slices[0]?.executable);
      assert(ovl10Row, 'need an executable ovl_10 row');
      const t2 = {
        ...ovlTarget,
        model: m2,
        row: ovl10Row,
        textOwners: [{ rowIndex: ovl10Row.index, sectionName: ovl10Row.slices[0].sectionName, bytes: ovl10Row.bytes, logicalOffset: 0, row: ovl10Row }],
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay producer descriptor mismatch/);
      negatives++;
    }

    // Negative: cross-placement (non-descriptor slab producer referencing overlay row 2561) is rejected
    {
      const m2 = structuredClone(model);
      const slabRow = m2.rows[4014];
      const t2 = {
        ...ovlTarget,
        model: m2,
        row: slabRow,
        textOwners: [{ rowIndex: slabRow.index, sectionName: slabRow.slices[0].sectionName, bytes: slabRow.bytes, logicalOffset: 0, row: slabRow }],
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay producer descriptor mismatch/);
      negatives++;
    }

    // Negative: executable overlay row as literal storage is rejected
    {
      const m2 = structuredClone(model);
      m2.rows[2561].slices[0].executable = true;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay literal eligibility/);
      negatives++;
    }

    // Negative: literalGroup on overlay target via bindGroups() reaches overlay literal eligibility check
    {
      const m2 = structuredClone(model);
      const realGrpTarget = active.targets.find((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref');
      const g2 = structuredClone(realGrpTarget.compilationGroup);
      const r2561 = m2.rows[2561];
      g2.retainedLiteralReferences = {
        schemaVersion: 1,
        compilerSection: '.rodata',
        bytes: 16,
        alignment: 16,
        expectedPayloadSha256: p7.sha256Buffer(rom.subarray(r2561.romStart, r2561.romStart + 16)),
        ownerRowIndex: 2561,
        romStart: r2561.romStart,
      };
      g2.retainedLiteralBinding = undefined;
      const gTargets = active.targets
        .filter((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref')
        .map((t) => ({ ...t, compilationGroup: g2 }));
      assert.throws(() => literals.bindGroups(gTargets, m2, rom, readSource), /overlay literal eligibility/);
      negatives++;
    }

    // Negative: shortened storage slice on row 2561 (152 B -> 16 B preserving ROM-to-VRAM delta) is rejected
    {
      const m2 = structuredClone(model);
      m2.rows[2561].slices[0].bytes = 16;
      m2.rows[2561].slices[0].romEndExclusive = m2.rows[2561].slices[0].romStart + 16;
      m2.rows[2561].slices[0].vramEndExclusive = m2.rows[2561].slices[0].vramStart + 16;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay storage placement/);
      negatives++;
    }

    // Negative: shortened producer slice on row 2299 (4020 B -> 16 B) is rejected
    {
      const m2 = structuredClone(model);
      m2.rows[2299].slices[0].bytes = 16;
      m2.rows[2299].slices[0].romEndExclusive = m2.rows[2299].slices[0].romStart + 16;
      m2.rows[2299].slices[0].vramEndExclusive = m2.rows[2299].slices[0].vramStart + 16;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay producer descriptor mismatch/);
      negatives++;
    }

    // Negative: deleted overlay descriptor bound (data_rodata_rom_end_exclusive) is rejected
    {
      const m2 = structuredClone(model);
      delete m2.overlays.find((o) => o.descriptor_id === 7).data_rodata_rom_end_exclusive;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay storage placement/);
      negatives++;
    }

    // Negative: overlay storage VRAM-to-ROM affine drift is rejected
    {
      const m2 = structuredClone(model);
      m2.overlays.find((o) => o.descriptor_id === 7).data_rodata_start += 16;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay storage placement/);
      negatives++;
    }

    // Negative: producer text slice VRAM-to-ROM affine drift is rejected
    {
      const m2 = structuredClone(model);
      m2.overlays.find((o) => o.descriptor_id === 7).text_start += 16;
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(t2, active.targets, m2, rom, readSource), /overlay producer descriptor mismatch/);
      negatives++;
    }

    // Negative: post-bind overlay descriptor mutation rejects replay projection
    {
      const m2 = structuredClone(model);
      const t2 = { ...ovlTarget, model: m2, row: m2.rows[2299], textOwners: [{ ...ovlTarget.textOwners[0], row: m2.rows[2299] }], retainedLiteralBinding: undefined };
      literals.bind(t2, active.targets, m2, rom, readSource);
      const ovl7 = m2.overlays.find((o) => o.descriptor_id === 7);
      const origRaw = ovl7.raw_sha256;
      ovl7.raw_sha256 = '0'.repeat(64);
      assert.throws(() => literals.project(nativeOvl, t2), /changed binding inputs/);
      negatives++;
      ovl7.raw_sha256 = origRaw;
      const ok = literals.project(nativeOvl, t2);
      assert(ok && Buffer.isBuffer(ok.buffer), 'restored overlay descriptor must succeed');
    }
  }

  // Same-overlay odd-double literal pool with trailingZeroPaddingBytes: 8 (func_002023A4 row 3795 -> row 3983, 208 B = 25 doubles + 8 zero pad in ovl_10)
  {
    const padTarget = active.targets.find((t) => t.symbol === 'func_002023A4');
    assert(padTarget && padTarget.retainedLiteralReferences, 'func_002023A4 must be active with retainedLiteralReferences');
    assert.strictEqual(padTarget.retainedLiteralBinding.contract.ownerRowIndex, 3983);
    assert.strictEqual(padTarget.retainedLiteralBinding.contract.bytes, 208);
    assert.strictEqual(padTarget.retainedLiteralBinding.contract.trailingZeroPaddingBytes, 8);
    assert.strictEqual(padTarget.retainedLiteralBinding.base, 0x801D02D0);
    const nativePad = buildNative('src/overlays/descriptor_10/func_002023A4.c', '.ob64.r3795');
    const projPad = literals.project(nativePad, padTarget);
    assert(projPad && Buffer.isBuffer(projPad.buffer) && projPad.evidence.groups.length === 25, 'real 3795 -> 3983 (208B, 25 doubles + 8 zero pad) projection');

    // Invalid trailingZeroPaddingBytes values and schemaVersion 2 rejected by normalize()
    for (const badVal of [0, 4, 16]) {
      assert.throws(() => literals.normalize({ ...padTarget.retainedLiteralReferences, trailingZeroPaddingBytes: badVal }), /contract schema/);
      negatives++;
    }
    assert.throws(() => literals.normalize({ ...padTarget.retainedLiteralReferences, schemaVersion: 2, bytes: 32, trailingZeroPaddingBytes: 8 }), /contract schema/);
    negatives++;

    // Omitting trailingZeroPaddingBytes on func_002023A4 rejects at project() with unexplained literal bytes
    {
      const m2 = structuredClone(model);
      const noPadContract = { ...padTarget.retainedLiteralReferences };
      delete noPadContract.trailingZeroPaddingBytes;
      const t2 = {
        ...padTarget,
        model: m2,
        row: m2.rows[3795],
        textOwners: [{ ...padTarget.textOwners[0], row: m2.rows[3795] }],
        retainedLiteralReferences: noPadContract,
        retainedLiteralBinding: undefined,
      };
      literals.bind(t2, active.targets, m2, rom, readSource);
      assert.throws(() => literals.project(nativePad, t2), /unexplained literal bytes/);
      negatives++;
    }

    // Boot standalone with non-zero second double rejects trailingZeroPaddingBytes: 8; boot group always rejects it
    {
      const m2 = structuredClone(model);
      const bootStandalone = active.targets.find((t) => t.symbol === 'func_00020d40');
      const tBoot = {
        ...bootStandalone,
        model: m2,
        row: m2.rows[bootStandalone.row.index],
        retainedLiteralReferences: { ...bootStandalone.retainedLiteralReferences, trailingZeroPaddingBytes: 8 },
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(tBoot, active.targets, m2, rom, readSource), /nonzero trailing literal padding/);
      negatives++;
    }
    {
      const m2 = structuredClone(model);
      const groupMembers = active.targets.filter((t) => t.compilationGroup && t.compilationGroup.id === 'library_l2_lookatref');
      const g2 = structuredClone(groupMembers[0].compilationGroup);
      g2.retainedLiteralReferences = { ...g2.retainedLiteralReferences, trailingZeroPaddingBytes: 8 };
      g2.retainedLiteralBinding = undefined;
      assert.throws(
        () => literals.bindGroups(groupMembers.map((t) => ({ ...t, compilationGroup: g2 })), m2, rom, readSource),
        /literal group padding unsupported/,
      );
      negatives++;
    }

    // Non-boot standalone with non-zero trailing 8 bytes (func_002190AC opted into padding) rejected at bind()
    {
      const m2 = structuredClone(model);
      const tNonZero = {
        ...realTarget,
        model: m2,
        row: m2.rows[4014],
        textOwners: [{ ...realTarget.textOwners[0], row: m2.rows[4014] }],
        retainedLiteralReferences: { ...realTarget.retainedLiteralReferences, trailingZeroPaddingBytes: 8 },
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(tNonZero, active.targets, m2, rom, readSource), /nonzero trailing literal padding/);
      negatives++;
    }

    // Native load targeting the reserved trailing 8-byte padding slot (offset 200) rejected by project()
    {
      const elfPad = p7.parseElf32BigEndian(nativePad);
      const textSec = elfPad.sections.find((s) => s.name === '.ob64.r3795');
      const lastGroup = projPad.evidence.groups[projPad.evidence.groups.length - 1];
      const loRec = lastGroup.records[1];
      const tamperedObj = Buffer.from(nativePad);
      const origWord = tamperedObj.readUInt32BE(textSec.offset + loRec.place);
      tamperedObj.writeUInt32BE(((origWord & 0xFFFF0000) | 200) >>> 0, textSec.offset + loRec.place);
      assert.throws(() => literals.project(tamperedObj, padTarget), /literal coverage\/alignment/);
      negatives++;
    }

    // validateProof() positive for 25-group padded proof + negatives for flag removal, padding-slot load, and paired-LW second-word into padding
    {
      const implHash = p7.sha256File(path.join(ROOT, 'tools/lib/retained_literal_references.js'));
      const dummyArt = { path: 'objects/c/x.o', bytes: 64, sha256: 'A'.repeat(64) };
      const buildPadProof = (contract, projEv) => {
        const bClone = structuredClone(padTarget.retainedLiteralBinding);
        bClone.contract = structuredClone(contract);
        return {
          target: { sourceSha256: bClone.sourceHash, retainedLiteralReferences: structuredClone(contract) },
          textContract: { retainedLiteralReferences: structuredClone(contract), retainedLiteralBinding: structuredClone(bClone), literalImplementationSha256: implHash },
          objectEvidence: {
            schemaVersion: 18,
            artifacts: { unsplitAssemblerObject: dummyArt, literalProjectedObject: dummyArt, rawObject: dummyArt, stripIntermediateObject: dummyArt, strippedObject: dummyArt },
            retainedLiteralReferences: {
              schemaVersion: 1,
              binding: structuredClone(bClone),
              implementationSha256: implHash,
              projection: {
                binding: structuredClone(bClone),
                raw: { ...structuredClone(projEv.raw), sha256: dummyArt.sha256 },
                projected: { sha256: dummyArt.sha256 },
                anchorIndex: projEv.anchorIndex,
                anchorTable: projEv.anchorTable,
                groups: structuredClone(projEv.groups),
              },
              strip: { intermediate: { sha256: dummyArt.sha256 }, final: { sha256: dummyArt.sha256 }, correction: { old: 1, new: 0, fileOffset: 16 } },
              artifacts: { native: dummyArt, reference: dummyArt, source: dummyArt, intermediate: dummyArt, final: dummyArt },
            },
          },
          linkEvidence: {
            retainedLiteralReferences: {
              schemaVersion: 1,
              binding: structuredClone(bClone),
              allReferencesExact: true,
              linkedAnchor: { symbolType: 0, binding: 0, sectionIndex: 0xFFF1, value: bClone.base, size: 0, visibility: 0 },
            },
          },
        };
      };
      literals.validateProof(buildPadProof(padTarget.retainedLiteralReferences, projPad.evidence));
      const noPadContract = { ...padTarget.retainedLiteralReferences };
      delete noPadContract.trailingZeroPaddingBytes;
      assert.throws(() => literals.validateProof(buildPadProof(noPadContract, projPad.evidence)), /proof literal coverage/);
      negatives++;
      const badPadEv = structuredClone(projPad.evidence);
      badPadEv.groups[badPadEv.groups.length - 1].records[1].word = ((badPadEv.groups[badPadEv.groups.length - 1].records[1].word & 0xFFFF0000) | 200) >>> 0;
      assert.throws(() => literals.validateProof(buildPadProof(padTarget.retainedLiteralReferences, badPadEv)), /proof literal coverage/);
      negatives++;

      // Paired-LW group: valid (192, 196) passes, whereas mutating second LW into trailing padding (192, 200) is rejected
      {
        const lwEv = structuredClone(projPad.evidence);
        const lastIdx = lwEv.groups.length - 1;
        const g = lwEv.groups[lastIdx];
        const hi = g.records[0];
        const lo1 = { ...g.records[1], word: ((35 << 26) | (1 << 21) | (4 << 16) | 192) >>> 0 };
        const lo2Ok = {
          place: hi.place + 8,
          info: lo1.info,
          type: 6,
          relocationSectionIndex: lo1.relocationSectionIndex,
          recordOffset: lo1.recordOffset + 8,
          word: ((35 << 26) | (1 << 21) | (5 << 16) | 196) >>> 0,
        };
        g.los = [lo1.place, lo2Ok.place];
        g.records = [hi, lo1, lo2Ok];
        const relSec = lwEv.raw.relocationSections.find((r) => r.index === lo1.relocationSectionIndex);
        const origRelBuf = Buffer.from(relSec.payloadHex, 'hex');
        const extra = Buffer.alloc(8);
        extra.writeUInt32BE(lo2Ok.place >>> 0, 0);
        extra.writeUInt32BE(lo2Ok.info >>> 0, 4);
        const insAt = lo1.recordOffset + 8;
        const newRelBuf = Buffer.concat([origRelBuf.subarray(0, insAt), extra, origRelBuf.subarray(insAt)]);
        relSec.bytes = newRelBuf.length;
        relSec.payloadHex = newRelBuf.toString('hex');
        for (const og of lwEv.groups) {
          if (og === g) continue;
          for (const rec of og.records) {
            if (rec.relocationSectionIndex === lo1.relocationSectionIndex && rec.recordOffset >= insAt) rec.recordOffset += 8;
          }
        }
        literals.validateProof(buildPadProof(padTarget.retainedLiteralReferences, lwEv));
        lo2Ok.word = ((35 << 26) | (1 << 21) | (5 << 16) | 200) >>> 0;
        assert.throws(() => literals.validateProof(buildPadProof(padTarget.retainedLiteralReferences, lwEv)), /proof literal coverage/);
        negatives++;
      }
    }
  }

  // Rank 1 & Rank 5B positive + negative controls (func_00016efc, func_000cc460, func_00248C20)
  {
    // Positive: func_00016efc (boot-initialized-data standalone 16 B with trailingZeroPaddingBytes: 8)
    const bootPadTarget = active.targets.find((t) => t.symbol === 'func_00016efc');
    assert(bootPadTarget && bootPadTarget.retainedLiteralReferences && bootPadTarget.retainedLiteralReferences.trailingZeroPaddingBytes === 8, 'func_00016efc must be active');
    const native16efc = buildNative('src/lib/func_00016efc.c', '.ob64.r0326');
    const proj16efc = literals.project(native16efc, bootPadTarget);
    assert.strictEqual(proj16efc.evidence.groups.length, 1, 'func_00016efc has 1 active double group');
    // Negative: discardedTrailingZeroPadding rejected on boot-initialized-data
    {
      const badBootDiscard = {
        ...bootPadTarget,
        retainedLiteralReferences: { ...bootPadTarget.retainedLiteralReferences, discardedTrailingZeroPadding: true },
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(badBootDiscard, active.targets, model, rom, readSource), /boot literal option unsupported/);
      negatives++;
    }
    // Positive: func_000cc460 (loader-dma 16 B with discardedTrailingZeroPadding: true over 8 B retail double at 0xDCB80)
    const discardTarget = active.targets.find((t) => t.symbol === 'func_000cc460');
    assert(discardTarget && discardTarget.retainedLiteralReferences && discardTarget.retainedLiteralReferences.discardedTrailingZeroPadding === true, 'func_000cc460 must be active');
    const nativeCc460 = buildNative('src/lib/func_000cc460.c', '.ob64.r1872');
    const projCc460 = literals.project(nativeCc460, discardTarget);
    assert.strictEqual(projCc460.evidence.groups.length, 1, 'func_000cc460 has 1 active double group');
    // Negative: discardedTrailingZeroPadding rejected when bytes != 16 or without trailingZeroPaddingBytes
    assert.throws(() => literals.normalize({ ...discardTarget.retainedLiteralReferences, bytes: 32 }), /contract schema/);
    negatives++;
    {
      const noPad = { ...discardTarget.retainedLiteralReferences };
      delete noPad.trailingZeroPaddingBytes;
      assert.throws(() => literals.normalize(noPad), /contract schema/);
      negatives++;
    }
    // Positive: func_00248C20 (loader-dma 192 B with retailAlignment: 8 & contiguousOwnerRows: [4407, 4408])
    const contigTarget = active.targets.find((t) => t.symbol === 'func_00248C20');
    assert(contigTarget && contigTarget.retainedLiteralReferences && contigTarget.retainedLiteralReferences.retailAlignment === 8, 'func_00248C20 must be active');
    const native248c = buildNative('src/lib/func_00248C20.c', '.ob64.r4388');
    const proj248c = literals.project(native248c, contigTarget);
    assert.strictEqual(proj248c.evidence.groups.length, 24, 'func_00248C20 has 24 double groups');
    // Negative: missing retailAlignment on 8-aligned romStart rejected
    {
      const noAlign = { ...contigTarget.retainedLiteralReferences };
      delete noAlign.retailAlignment;
      assert.throws(() => literals.normalize(noAlign), /contract schema/);
      negatives++;
    }
    // Negative: non-contiguous contiguousOwnerRows rejected
    {
      const badRows = {
        ...contigTarget,
        retainedLiteralReferences: { ...contigTarget.retainedLiteralReferences, contiguousOwnerRows: [4407, 4409] },
        retainedLiteralBinding: undefined,
      };
      assert.throws(() => literals.bind(badRows, active.targets, model, rom, readSource), /non-contiguous literal rows/);
      negatives++;
    }
    // Negative: auxiliary overlap on second row of contiguousOwnerRows rejected
    {
      const fakeAuxTargets = [...active.targets, { textOwners: [], auxiliarySections: [{ outputSection: '.ob64.r4408' }] }];
      const tClone = { ...contigTarget, retainedLiteralBinding: undefined };
      assert.throws(() => literals.bind(tClone, fakeAuxTargets, model, rom, readSource), /contiguous literal auxiliary overlap/);
      negatives++;
    }
  }

  console.log(`retained-literal-nonboot: real 4014->4150 (16B), 4022->4155 (80B), 2299->2561 (32B ovl_07), 3795->3983 (208B+8z ovl_10), 326->789 (16B+8z boot), 1872->1932 (16B discard), 4388->4407+4408 (192B al8) positives + ${negatives} negative controls pass`);
} finally {
  fs.rmSync(tmpDir, { recursive: true, force: true });
}
