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

// 1. Positive verification: all 3 original-asm-tail cuts split body vs retained ASM bytes accurately
for (const [rowIndex, symbol, bodyBytes, tailBytes] of [
  [35, 'boot_bitstream_descriptor_encode', 548, 16],
  [1877, 'func_000d0150', 548, 20],
  [5557, 'func_002B3300', 404, 8],
]) {
  const row = model.rows[rowIndex];
  const edge = p7.retainedPaddingSlices(row);
  assert.equal(edge.record.retainedKind, 'original-asm-tail');
  assert.equal(edge.body.bytes, bodyBytes);
  assert.equal(edge.retained.bytes, tailBytes);
  const resolved = targetModel.resolveTarget(workbench, symbol);
  assert.equal(resolved.selectionKind, 'registered-padding-producer');
  assert.equal(resolved.bytes, bodyBytes);
  targetModel.assertScratchCapability(workbench, resolved);
}

// 2. Successor scratch selections (starting inside s1) succeed for scratch and reject production activation
for (const [canonical, alias, start, end, rowIndex] of [
  ['func_000D0380', 'func_000D0388', 0xD0380, 0xD0B84, 1877],
  ['func_002B3494', 'func_002B349C', 0x2B3494, 0x2B3704, 5557],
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
  assert.equal(byCanon.sectionName, `.ob64.r${String(rowIndex).padStart(4, '0')}.s1`);
  targetModel.assertScratchCapability(workbench, byCanon);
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
  assert.throws(() => logical.loadRegistry(badModel, rom), /schema/);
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

console.log(`retained-asm-tail: 3 producers, 2 successor scratch selections, and ${controls} negative controls pass`);
