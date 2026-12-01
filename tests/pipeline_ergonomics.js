#!/usr/bin/env node
'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');

const { defaultConcurrency, mapConcurrent, spawnAsync } = require('../tools/lib/parallel');
const {
  classifyTargetSources,
  classifyTargetSourcesAsync,
  resolvePreprocessor,
} = require('../tools/lib/source_policy');
const cInterfaces = require('../tools/lib/c_interfaces');
const { outputSeal, outputSealAsync } = require('../tools/lib/current_workflow');
const {
  addressFromName,
  detectExternInlineDefinitions,
  detectMultiOwnerUnion,
} = require('../tools/stage_wave');

async function main() {
  let checks = 0;

  // 1. parallel.js deterministic ordering & bounded concurrency
  assert.ok(defaultConcurrency() >= 1 && defaultConcurrency() <= 64);
  const input = [10, 20, 30, 40, 50, 60];
  let active = 0;
  let peak = 0;
  const output = await mapConcurrent(input, 3, async (value, idx) => {
    active += 1;
    if (active > peak) peak = active;
    await new Promise((r) => setTimeout(r, (input.length - idx) * 5));
    active -= 1;
    return value * 2;
  });
  assert.deepStrictEqual(output, [20, 40, 60, 80, 100, 120]);
  assert.ok(peak <= 3);
  checks += 3;

  await assert.rejects(
    () => mapConcurrent([1, 2, 3], 2, async (v) => { if (v === 2) throw new Error('boom'); return v; }),
    /boom/,
  );
  checks += 1;

  const spawned = await spawnAsync(process.execPath, ['-e', 'process.stdout.write("hello")'], { encoding: 'utf8' });
  assert.strictEqual(spawned.status, 0);
  assert.strictEqual(spawned.stdout, 'hello');
  checks += 2;

  // 2. classifyTargetSourcesAsync matches classifyTargetSources identically
  //    (requires local Windows MIPS64 preprocessor binary; skipped only when --non-rom is passed).
  if (!process.argv.includes('--non-rom')) {
    const preprocessor = resolvePreprocessor();
    const sampleTargets = [
      { symbol: 'ordinary_fixture', source: 'tests/fixtures/source-policy/ordinary.c', bytes: 4 },
      { symbol: 'inline_fixture', source: 'tests/fixtures/source-policy/inline_asm.c', bytes: 4 },
      { symbol: 'hidden_fixture', source: 'tests/fixtures/source-policy/hidden_macro.c', bytes: 4 },
    ];
    const syncClassified = classifyTargetSources(sampleTargets, { preprocessor });
    const asyncClassified = await classifyTargetSourcesAsync(sampleTargets, { preprocessor });
    assert.deepStrictEqual(asyncClassified, syncClassified);
    checks += 1;
  }

  // 3. outputSealAsync matches outputSeal identically
  const scratch = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-seal-test-'));
  try {
    fs.mkdirSync(path.join(scratch, 'sub'), { recursive: true });
    fs.writeFileSync(path.join(scratch, 'a.txt'), 'alpha');
    fs.writeFileSync(path.join(scratch, 'sub', 'b.txt'), 'beta');
    const syncSeal = outputSeal(scratch);
    const asyncSeal = await outputSealAsync(scratch);
    assert.deepStrictEqual(asyncSeal, syncSeal);
    checks += 1;
  } finally {
    fs.rmSync(scratch, { recursive: true, force: true });
  }

  // 4. compareBaseline treats benign coverage limitations as informational,
  //    while still failing closed on hard gaps and all conflicts.
  const emptyBaseline = {
    schemaVersion: 1,
    purpose: 'reviewed-existing-interface-debt',
    producers: [],
    findings: [],
    limitations: [],
  };
  const benignReport = {
    findings: [],
    gaps: [
      { producer: { source: 'src/new.c' }, reason: 'callee-without-unique-analyzed-C-provider', name: 'func_asm_only' },
      { producer: { source: 'src/new.c' }, reason: 'unsupported-parameter-type', name: 'f', index: 0 },
      { producer: { source: 'src/new.c' }, reason: 'unsupported-return-type', name: 'f' },
      { producer: { source: 'src/new.c' }, reason: 'call-type-analysis-incomplete', name: 'f' },
      { producer: { source: 'src/new.c' }, reason: 'indirect-call', owner: 'g' },
    ],
  };
  const benignVerdict = cInterfaces.compareBaseline(benignReport, emptyBaseline);
  assert.strictEqual(benignVerdict.pass, true);
  assert.strictEqual(benignVerdict.changedUnresolved.length, 0);
  assert.strictEqual(benignVerdict.informationalUnresolved.length, 5);
  checks += 3;

  for (const hardReason of ['unparsed-producer', 'frontend-conversion-diagnostics', 'implicit-function-declaration', 'old-style-definition-promotions']) {
    const hardReport = {
      findings: [],
      gaps: [{ producer: { source: 'src/bad.c' }, reason: hardReason }],
    };
    const hardVerdict = cInterfaces.compareBaseline(hardReport, emptyBaseline);
    assert.strictEqual(hardVerdict.pass, false, `expected ${hardReason} to fail`);
    assert.strictEqual(hardVerdict.changedUnresolved.length, 1);
    checks += 2;
  }

  // 5. stage_wave address symbol, extern inline, and multi-owner union helpers
  assert.strictEqual(addressFromName('D_801F02B8'), '0x801F02B8');
  assert.strictEqual(addressFromName('func_80123456'), '0x80123456');
  assert.strictEqual(addressFromName('unknown_helper'), null);
  assert.strictEqual(addressFromName('D_90000000'), null);
  checks += 4;

  assert.deepStrictEqual(
    detectExternInlineDefinitions('extern inline s16 HelperA(u8 a) { return a; }\nstatic __inline__ s16 HelperB(u8 b) { return b; }\nextern inline void DeclOnly(void);'),
    ['HelperA'],
  );
  assert.deepStrictEqual(
    detectExternInlineDefinitions('/* extern inline void Fake(void) {} */\nextern __inline__ int RealOne(int x) {\n  return x;\n}'),
    ['RealOne'],
  );
  checks += 2;

  const syntheticModel = {
    rows: [
      { index: 0, inputKind: 'tracked-assembly', romStart: 0x1000, romEndExclusive: 0x1100, bytes: 0x100, slices: [{ executable: true, vramStart: 0x80001000, vramEndExclusive: 0x80001100 }] },
      { index: 1, inputKind: 'tracked-assembly', romStart: 0x1100, romEndExclusive: 0x1140, bytes: 0x40, slices: [{ executable: true, vramStart: 0x80001100, vramEndExclusive: 0x80001140 }] },
    ],
  };
  const singleRow = {
    owners: [{ rowIndex: 0, bytes: 0x100, romStartNumber: 0x1000, romEndNumber: 0x1100, vramStartNumber: 0x80001000, vramEndNumber: 0x80001100 }],
  };
  const union = detectMultiOwnerUnion(syntheticModel, singleRow, 0x140);
  assert.deepStrictEqual(union, {
    ownerRows: [0, 1],
    romStart: '0x00001000',
    romEndExclusive: '0x00001140',
    vramStart: '0x80001000',
    vramEndExclusive: '0x80001140',
    bytes: 0x140,
  });
  assert.strictEqual(detectMultiOwnerUnion(syntheticModel, singleRow, 0x100), null);
  assert.strictEqual(detectMultiOwnerUnion(syntheticModel, singleRow, 0x150), null);
  checks += 3;

  console.log(JSON.stringify({ status: 'pass', checks }));
}

main().catch((error) => {
  console.error(error && error.stack ? error.stack : String(error));
  process.exitCode = 1;
});
