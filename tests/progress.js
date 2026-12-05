'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const progress = require('../tools/progress');

// 1. Verify computeProgress() and checkReadme() succeed with zero baserom access
const origReadFileSync = fs.readFileSync;
const origExistsSync = fs.existsSync;
const origStatSync = fs.statSync;
const guardBaserom = (target) => {
  if (typeof target === 'string' && /baserom/i.test(target)) {
    throw new Error(`unexpected baserom access: ${target}`);
  }
};
let p;
try {
  fs.readFileSync = function (file, ...rest) { guardBaserom(file); return origReadFileSync.call(this, file, ...rest); };
  fs.existsSync = function (file) { guardBaserom(file); return origExistsSync.call(this, file); };
  fs.statSync = function (file, ...rest) { guardBaserom(file); return origStatSync.call(this, file, ...rest); };
  p = progress.computeProgress();
  progress.checkReadme();
} finally {
  fs.readFileSync = origReadFileSync;
  fs.existsSync = origExistsSync;
  fs.statSync = origStatSync;
}

assert.strictEqual(p.totalModules, 49, 'expected 49 executable modules');
assert.ok(p.matchedFunctions > 0, 'expected positive matched function count');
assert.ok(p.matchedBytes > 0 && p.matchedBytes <= p.totalBytes, 'expected valid matched byte range');

// 2. Verify row 810's 16-byte executable stub keeps Resident Core Engine below 100% and never displays 100.0%
const resident = p.modules.find((m) => m.key === 'cold-boot-loader-00040e80');
assert.ok(resident, 'expected Resident Core Engine module');
assert.strictEqual(resident.totalBytes, 111420, 'Resident Core Engine must include row 810 16-byte executable stub');
assert.strictEqual(resident.complete, false, 'Resident Core Engine is not 100% complete while row 810 stub remains ASM');

const text = progress.formatDiscord(p);
assert.ok(text.length < 2000, `Discord message must stay under 2000 chars (got ${text.length})`);
assert.ok(!text.includes('PURE_C') && !text.includes('HYBRID_C'), 'must not distinguish PURE_C vs HYBRID_C');
assert.ok(!/\bcode rows?\b/i.test(text), 'must not include code rows');
assert.ok(!text.includes('100.0%'), 'incomplete modules must never round up to 100.0%');
assert.ok(text.includes('Resident Core Engine 99.9%'), 'Resident Core Engine must display 99.9% while incomplete');
assert.ok(text.includes(`${p.completeModules}/${p.totalModules}`), 'must report complete/total modules');
assert.ok(text.includes('16 B'), 'tiny ovl_05 must render as 16 B');

// 3. Verify worst-case length stays under 2000 chars even if every module were at 99.9%
const worstCase = {
  ...p,
  matchedFunctions: 9999,
  completeModules: 0,
  pct: 99.99,
  modules: p.modules.map((m) => ({ ...m, pct: 99.99, complete: false })),
};
const worstText = progress.formatDiscord(worstCase);
assert.ok(worstText.length < 2000, `worst-case Discord message must stay under 2000 chars (got ${worstText.length})`);
assert.ok(!worstText.includes('100.0%'), 'clamped worst-case must never show 100.0%');

assert.throws(
  () => progress.replaceReadmeBlock('no markers here', text),
  /missing <!-- PROGRESS:START -->/,
);

console.log(`progress: ${p.totalModules} modules, ${p.completeModules} at 100%, ${text.length} chars (worst-case ${worstText.length}, zero-baserom) — PASS`);
