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

function buildNative2190AC() {
  const iFile = path.join(tmpDir, 'f.i');
  const sFile = path.join(tmpDir, 'f.s');
  const adjFile = path.join(tmpDir, 'f.adj.s');
  const oFile = path.join(tmpDir, 'f.o');
  cp.execFileSync(cpp, ['-I', path.join(ROOT, 'include'), '-o', iFile, path.join(ROOT, 'src/lib/func_002190AC.c')]);
  cp.execFileSync(tc.compiler, ['-quiet', '-O2', '-G0', '-mips3', '-mgp32', '-mfp32', '-meb', '-fno-builtin', iFile, '-o', sFile]);
  fs.writeFileSync(adjFile, p8.adjustSectionAssembly(fs.readFileSync(sFile), '.ob64.r4014'));
  cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', oFile, adjFile]);
  return fs.readFileSync(oFile);
}

try {
  const nativeObj = buildNative2190AC();
  const realTarget = active.targets.find((t) => t.symbol === 'func_002190AC');
  assert(realTarget && realTarget.retainedLiteralReferences, 'func_002190AC must be active with retainedLiteralReferences');
  assert.strictEqual(realTarget.retainedLiteralBinding.contract.ownerRowIndex, 4150);
  assert.strictEqual(realTarget.retainedLiteralBinding.base, 0x801E66D0);

  // Positive control: real 4014 -> 4150 projection succeeds
  const projected = literals.project(nativeObj, realTarget);
  assert(projected && Buffer.isBuffer(projected.buffer) && projected.evidence.groups.length === 2, 'real 4014 -> 4150 projection');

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

  console.log(`retained-literal-nonboot: real 4014->4150 positive + ${negatives} negative controls pass`);
} finally {
  fs.rmSync(tmpDir, { recursive: true, force: true });
}
