#!/usr/bin/env node
'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const logical = require('../tools/lib/logical_functions');
const targetModel = require('../tools/lib/matching/target_model');

const clone = (v) => structuredClone(v);
const model = p7.loadAcceptedModel();
const rom = fs.readFileSync(path.join(p7.ROOT, 'build/baserom.us_rev0.z64'));
const workbench = targetModel.loadWorkbenchModel();
const nonTuWorkbench = {
  ...workbench,
  bySymbol: new Map([...workbench.bySymbol].map(([k, v]) => [k, v.activeMatchingProducer?.kind === 'translation-unit' ? { ...v, activeMatchingProducer: null } : v])),
  activeTargetsBySymbol: new Map([...workbench.activeTargetsBySymbol].map(([k, v]) => [k, v.translationUnit ? { ...v, translationUnit: null } : v])),
};
const assertRetainedScratchCapability = (selection) => {
  if (targetModel.scratchCapability(workbench, selection).code === 'complete-translation-unit-candidate-required') {
    assert.throws(() => targetModel.assertScratchCapability(workbench, selection), /translation-unit workbench/);
    const stripped = { ...selection, activeMatchingProducer: null };
    targetModel.assertScratchCapability(nonTuWorkbench, stripped);
  } else {
    targetModel.assertScratchCapability(workbench, selection);
  }
};

// 1. Positive verification: single-cut and dual-cut original-asm-tail rows split body vs retained slices accurately
for (const [rowIndex, symbol, bodyBytes, tailBytes, zeroBytes] of [
  [35, 'boot_bitstream_descriptor_encode', 548, 16, 0],
  [1877, 'func_000d0150', 548, 8, 12],
  [5036, 'func_002804E0', 536, 8, 12],
  [5557, 'func_002B3300', 404, 8, 0],
]) {
  const row = model.rows[rowIndex];
  const edge = p7.retainedPaddingSlices(row);
  assert.equal(edge.tailRecord.retainedKind, 'original-asm-tail');
  assert.equal(edge.body.bytes, bodyBytes);
  const tailSlice = edge.retainedSlices.find((s) => s.retainedPaddingId === edge.tailRecord.id);
  assert.equal(tailSlice.bytes, tailBytes);
  if (zeroBytes > 0) {
    assert.equal(edge.zeroRecords.length, 1);
    const zeroSlice = edge.retainedSlices.find((s) => s.retainedPaddingId === edge.zeroRecords[0].id);
    assert.equal(zeroSlice.bytes, zeroBytes);
  }
  const resolved = targetModel.resolveTarget(workbench, symbol);
  assert.equal(resolved.selectionKind, 'registered-padding-producer');
  assert.equal(resolved.bytes, bodyBytes);
  assertRetainedScratchCapability(resolved);
}

// 2. Successor selections (starting inside original-asm-tail slices) resolve cleanly and reject partial single-row activation
for (const [canonical, alias, start, end, rowIndex, sliceSuffix] of [
  ['func_000D0380', 'func_000D0388', 0xD0380, 0xD0B84, 1877, '.s2'],
  ['func_002806F8', 'func_00280700', 0x2806F8, 0x280B34, 5036, '.s2'],
  ['func_002B3494', 'func_002B349C', 0x2B3494, 0x2B3704, 5557, '.s1'],
]) {
  const byCanon = targetModel.resolveTarget(workbench, canonical);
  const byAlias = targetModel.resolveTarget(workbench, alias);
  assert.equal(byCanon.targetId, byAlias.targetId);
  assert.equal(byCanon.selectionKind, 'logical-body');
  assert.equal(byCanon.romStart, start);
  assert.equal(byCanon.romEndExclusive, end);
  assert.equal(byCanon.rowIndex, rowIndex);
  assert.equal(byCanon.row, workbench.model.rows[rowIndex]);
  assert.equal(byCanon.row.part.file, byCanon.originalAssembly);
  assert.equal(byCanon.sectionName, `.ob64.r${String(rowIndex).padStart(4, '0')}${sliceSuffix}`);
  assertRetainedScratchCapability(byCanon);
  assert.throws(() => logical.assertActivationCompatible(workbench.logicalRegistry, canonical, [model.rows[rowIndex]]), /retained padding|logical/);
  assert.throws(() => logical.assertActivationCompatible(workbench.logicalRegistry, alias, [model.rows[rowIndex + 1]]), /logical/);
}

// 3. Fail-closed negative controls in validateRetainedPaddingCuts & loadRegistry
let controls = 0;
const rejectCut = (mutate, pattern) => {
  const cfg = clone(model.config);
  mutate(cfg);
  assert.throws(() => p7.validateRetainedPaddingCuts(cfg, model.semantic.rows, model.parts), pattern);
  controls++;
};

// Reject unknown retainedKind
rejectCut((cfg) => { cfg.retainedPaddingCuts.find((c) => c.rowIndex === 35).retainedKind = 'other'; }, /schema/);
// Reject leading edge with original-asm-tail
rejectCut((cfg) => { cfg.retainedPaddingCuts.find((c) => c.rowIndex === 35).edge = 'leading'; }, /schema/);
// Reject all-zero tail marked original-asm-tail
rejectCut((cfg) => { cfg.retainedPaddingCuts.find((c) => c.rowIndex === 58).retainedKind = 'original-asm-tail'; }, /original bytes\/hash/);
// Reject non-zero tail without retainedKind (ordinary padding stays strictly zero-only)
rejectCut((cfg) => { delete cfg.retainedPaddingCuts.find((c) => c.rowIndex === 35).retainedKind; }, /original bytes\/hash/);
// Reject forged expectedSha256 in validateRetainedPaddingCuts
rejectCut((cfg) => { cfg.retainedPaddingCuts.find((c) => c.rowIndex === 35).expectedSha256 = '0'.repeat(64); }, /original bytes\/hash/);

// Reject prototype-inherited retainedKind on an ordinary non-zero cut
{
  const cfg = clone(model.config);
  const idx = cfg.retainedPaddingCuts.findIndex((c) => c.rowIndex === 35);
  const cut = cfg.retainedPaddingCuts[idx];
  delete cut.retainedKind;
  cfg.retainedPaddingCuts[idx] = Object.assign(Object.create({ retainedKind: 'original-asm-tail' }), cut);
  assert.throws(() => p7.validateRetainedPaddingCuts(cfg, model.semantic.rows, model.parts), /original bytes\/hash/);
  controls++;
}

// Reject unknown own retainedKind in direct loadRegistry(model, rom)
{
  const badModel = clone(model);
  badModel.config.retainedPaddingCuts.find((c) => c.rowIndex === 58).retainedKind = 'bogus';
  badModel.rows[58].retainedPadding.retainedKind = 'bogus';
  assert.throws(() => logical.loadRegistry(badModel, rom), /schema|slice binding drift/);
  controls++;
}

// Reject forged expectedSha256 in ROM-authenticated loadRegistry(model, rom)
{
  const badModel = clone(model);
  const badCut = badModel.config.retainedPaddingCuts.find((c) => c.rowIndex === 35);
  badCut.expectedSha256 = '0'.repeat(64);
  badModel.rows[35].retainedPadding.expectedSha256 = '0'.repeat(64);
  assert.throws(() => logical.loadRegistry(badModel, rom), /original-asm tail hash drift/);
  controls++;
}

// Reject all-zero tail masquerading as original-asm-tail in loadRegistry(model, rom)
{
  const badModel = clone(model);
  const fakeRom = Buffer.from(rom);
  fakeRom.fill(0, 0x4AB8, 0x4AC8);
  const zeroHash = p7.sha256Buffer(Buffer.alloc(16));
  badModel.config.retainedPaddingCuts.find((c) => c.rowIndex === 35).expectedSha256 = zeroHash;
  badModel.rows[35].retainedPadding.expectedSha256 = zeroHash;
  assert.throws(() => logical.loadRegistry(badModel, fakeRom), /original-asm tail hash drift/);
  controls++;
}

// Reject body crossing the cut boundary into retained tail
{
  const lf = JSON.parse(fs.readFileSync(logical.CONFIG_PATH, 'utf8'));
  const enc = lf.bodies.find((b) => b.symbol === 'boot_bitstream_descriptor_encode');
  enc.romEndExclusive += 4;
  enc.fragments[0].romEndExclusive += 4;
  enc.fragments[0].bytes += 4;
  enc.expectedBytesSha256 = p7.sha256Buffer(rom.subarray(enc.romStart, enc.romEndExclusive));
  assert.throws(() => logical.loadRegistry(model, rom, lf), /placement|coverage|fragment/);
  controls++;
}

// Reject dual cuts where compilerFunctions disagree on the same row
rejectCut((cfg) => {
  const tail = cfg.retainedPaddingCuts.find((c) => c.id === 'structural-row5036-terminal');
  tail.compilerFunctions[0].symbol = 'func_002804D4';
}, /schema/);

// Reject dual cuts where both cuts are zero-only (missing original-asm-tail)
rejectCut((cfg) => {
  const tail = cfg.retainedPaddingCuts.find((c) => c.id === 'structural-row5036-terminal');
  delete tail.retainedKind;
}, /original bytes\/hash|schema/);

// Reject dual cuts with a gap between terminal zero cut and original-asm-tail
rejectCut((cfg) => {
  const z = cfg.retainedPaddingCuts.find((c) => c.id === 'structural-row1877-terminal-zero');
  z.romEndExclusive -= 4;
  z.expectedSha256 = p7.sha256Buffer(Buffer.alloc(8));
}, /physical owner drift/);

// Reject 3 cuts on one row
rejectCut((cfg) => {
  const z = clone(cfg.retainedPaddingCuts.find((c) => c.id === 'structural-row1877-terminal-zero'));
  z.id = 'extra-third-cut';
  cfg.retainedPaddingCuts.push(z);
  cfg.expected.retainedPaddingCuts += 1;
}, /schema/);

// Reject Wave 18S-B2 ownerSlices & text-only atomicText negative controls
const activeTargets = require('../tools/lib/active_targets');
const moBase = JSON.parse(fs.readFileSync(activeTargets.MULTI_OWNER_CONFIG_PATH, 'utf8'));
const reg = logical.loadRegistry(model, rom);
// (a) Reject ownerSlices claiming a zero-only cut (.ob64.r1877.s1)
{
  const badMo = clone(moBase);
  const e = badMo.targets.find((t) => t.symbol === 'func_000D0380');
  e.ownerSlices = ['.ob64.r1877.s1', '.ob64.r1878.s0'];
  e.romStart = '0x000D0374';
  e.vramStart = '0x801E3914';
  e.expectedTextSha256 = p7.sha256Buffer(rom.subarray(0x000D0374, 0x000D0B84));
  assert.throws(() => activeTargets.validateMultiOwnerConfig(badMo, 'us-rev0', model, rom, null, reg), /unambiguous accepted executable assembly row/);
  controls++;
}
// (b) Reject redundant ownerSlices on whole-row multi-owner target (no .sN slice suffix)
{
  const badMo = clone(moBase);
  const e = badMo.targets.find((t) => t.symbol === 'func_000F0F64');
  e.ownerSlices = ['.ob64.r2040', '.ob64.r2041'];
  assert.throws(() => activeTargets.validateMultiOwnerConfig(badMo, 'us-rev0', model, rom, null, reg), /malformed/);
  controls++;
}
// (c) Reject text-only atomicText combined with auxiliarySections
{
  const badLink = JSON.parse(fs.readFileSync(activeTargets.LINKAGE_CONFIG_PATH, 'utf8'));
  const f = badLink.targets.find((t) => t.symbol === 'func_000F0F64');
  f.auxiliarySections = [badLink.targets.find((t) => Array.isArray(t.auxiliarySections) && t.auxiliarySections.length).auxiliarySections[0]];
  assert.throws(() => activeTargets.validateLinkageConfig(badLink, 'us-rev0'), /atomic projection admission/);
  controls++;
}

console.log(`retained-asm-tail: 4 producers, 3 successor selections, and ${controls} negative controls pass`);
