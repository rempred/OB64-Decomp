#!/usr/bin/env node
'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');

const { ROOT, sha256Buffer } = require('../tools/lib/phase7_conventional');
const { resolvePreprocessor } = require('../tools/lib/source_policy');
const wp = require('../tools/wave_preflight');

function makeSyntheticPhase8ForRelocTests() {
  const r1713 = {
    index: 1713,
    part: { name: 'func_000ba2b4' },
    slices: [
      { sectionName: '.ob64.r1713.s0', retainedPaddingId: 'structural-row1713-leading', executable: false, bytes: 12, vramStart: 0x801CD854 },
      { sectionName: '.ob64.r1713.s1', retainedPaddingId: null, executable: true, bytes: 1232, vramStart: 0x801CD860 },
    ],
  };
  const r810 = {
    index: 810,
    part: { name: 'data_00040638' },
    slices: [
      { sectionName: '.ob64.r0810.s0', retainedPaddingId: null, executable: false, bytes: 2120, vramStart: 0x8016A738 },
      { sectionName: '.ob64.r0810.s1', retainedPaddingId: null, executable: true, bytes: 16, vramStart: 0x8016AF80 },
    ],
  };
  const r954 = {
    index: 954,
    part: { name: 'func_00045df4' },
    slices: [
      { sectionName: '.ob64.r0954', retainedPaddingId: null, executable: true, bytes: 104, vramStart: 0x8016FEF4 },
    ],
  };
  const r999 = {
    index: 999,
    part: { name: 'asm_only_helper' },
    slices: [
      { sectionName: '.ob64.r0999', retainedPaddingId: null, executable: true, bytes: 32, vramStart: 0x80170100 },
    ],
  };

  const targets = [
    {
      symbol: 'func_000BA2C0',
      source: 'src/lib/func_000BA2C0.c',
      sectionName: '.ob64.r1713.s1',
      bytes: 1232,
      textOwners: [{ sectionName: '.ob64.r1713.s1', vramStartNumber: 0x801CD860, bytes: 1232, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol: 'func_000BA2C0', offsetNumber: 0, bytes: 1232, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'func_00040E80',
      source: 'src/lib/func_00040E80.c',
      sectionName: '.ob64.r0810.s1',
      bytes: 16,
      textOwners: [{ sectionName: '.ob64.r0810.s1', vramStartNumber: 0x8016AF80, bytes: 16, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol: 'func_00040E80', offsetNumber: 0, bytes: 16, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'event_flag_test',
      ownerSymbol: 'func_00045df4',
      source: 'src/lib/event_flag_test.c',
      sectionName: '.ob64.r0954',
      bytes: 104,
      textOwners: [{ sectionName: '.ob64.r0954', vramStartNumber: 0x8016FEF4, bytes: 104, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol: 'event_flag_test', offsetNumber: 0, bytes: 104, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'group_a',
      source: 'src/lib/group_ab.c',
      sectionName: '.ob64.r0318',
      bytes: 16,
      compilationGroup: { id: 'group-ab' },
      textOwners: [{ sectionName: '.ob64.r0318', vramStartNumber: 0x80085BD0, bytes: 16, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol: 'group_a', offsetNumber: 0, bytes: 16, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'group_b',
      source: 'src/lib/group_ab.c',
      sectionName: '.ob64.r0319',
      bytes: 16,
      compilationGroup: { id: 'group-ab' },
      textOwners: [{ sectionName: '.ob64.r0319', vramStartNumber: 0x80085BE0, bytes: 16, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol: 'group_b', offsetNumber: 0, bytes: 16, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'multi_head',
      source: 'src/lib/multi_head.c',
      sectionName: '.ob64.r0400',
      bytes: 48,
      textOwners: [
        { sectionName: '.ob64.r0400', symbol: 'multi_head', vramStartNumber: 0x80090000, bytes: 16, logicalOffset: 0 },
        { sectionName: '.ob64.r0401', symbol: 'multi_cont_sym', vramStartNumber: 0x80090010, bytes: 32, logicalOffset: 16 },
      ],
      compilerTextFunctions: [{ symbol: 'multi_head', offsetNumber: 0, bytes: 48, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
    {
      symbol: 'atomic_head',
      source: 'src/lib/atomic_head.c',
      sectionName: '.ob64.r0410',
      bytes: 48,
      atomicText: { mode: 'atomic-owner-union' },
      textOwners: [
        { sectionName: '.ob64.r0410', symbol: 'atomic_head', vramStartNumber: 0x80090100, bytes: 16, logicalOffset: 0 },
        { sectionName: '.ob64.r0411', symbol: 'atomic_cont_marker', vramStartNumber: 0x80090110, bytes: 32, logicalOffset: 16 },
      ],
      compilerTextFunctions: [{ symbol: 'atomic_head', offsetNumber: 0, bytes: 48, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: [],
    },
  ];

  return {
    model: { rows: [r1713, r810, r954, r999] },
    targets,
    linkageConfig: { symbols: [{ name: 'D_801939D4', address: '0x801939D4' }] },
    linkSymbols: { D_801939D4: '0x801939D4' },
  };
}

function writeSyntheticWorkspace(files, baselineOverride = null) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-wp-test-'));
  fs.mkdirSync(path.join(dir, 'config', 'splat'), { recursive: true });
  fs.mkdirSync(path.join(dir, 'src'), { recursive: true });
  fs.mkdirSync(path.join(dir, 'include'), { recursive: true });

  // Point the synthetic frontend config at the repository's real pinned Clang executable via a relative path?
  // cInterfaces.authenticate blocks escaping paths, so we reuse the real repo root for frontend config and test via a helper.
  for (const [rel, content] of Object.entries(files)) {
    const abs = path.join(dir, ...rel.split('/'));
    fs.mkdirSync(path.dirname(abs), { recursive: true });
    fs.writeFileSync(abs, content);
  }
  const baseline = baselineOverride || {
    schemaVersion: 1,
    purpose: 'reviewed-existing-interface-debt',
    producers: [],
    findings: [],
    limitations: [],
  };
  fs.writeFileSync(path.join(dir, 'config', 'c-interface-baseline.json'), JSON.stringify(baseline, null, 2));
  fs.writeFileSync(
    path.join(dir, 'config', 'splat', 'us_rev0.overlay-linker-inputs.json'),
    JSON.stringify({ overlayReservations: [] }, null, 2),
  );
  return dir;
}

async function runClangNegativeControls() {
  // Run synthetic Clang fixtures under a temp directory inside build/tests/ so the real repo root authenticates Clang.
  const baseDir = path.join(ROOT, 'build', 'tests');
  fs.mkdirSync(baseDir, { recursive: true });
  const caseDir = fs.mkdtempSync(path.join(baseDir, 'wp-ci-'));
  const relDir = path.relative(ROOT, caseDir).replace(/\\/g, '/');
  const preprocessor = resolvePreprocessor();

  function makeTarget(symbol, fileName, vram, sectionName, relocs = []) {
    return {
      symbol,
      source: `${relDir}/${fileName}`,
      sectionName,
      bytes: 64,
      textOwners: [{ sectionName, vramStartNumber: vram, bytes: 64, logicalOffset: 0 }],
      compilerTextFunctions: [{ symbol, offsetNumber: 0, bytes: 64, binding: 'GLOBAL' }],
      auxiliarySections: [],
      expectedRelocations: relocs,
    };
  }

  let checks = 0;
  try {
    const writeFile = (name, text) => fs.writeFileSync(path.join(caseDir, name), text);

    // Case A: clean wave caller + clean callee + clean existing caller -> PASS
    writeFile('callee.c', 'unsigned short callee_fn(unsigned char a, unsigned short b, unsigned char c) { return (unsigned short)(a + b + c); }\n');
    writeFile('existing_caller.c', 'void wave_fn(int x);\nvoid existing_caller_fn(void) { wave_fn(1); }\n');
    writeFile('wave_clean.c', 'unsigned short callee_fn(unsigned char a, unsigned short b, unsigned char c);\nvoid wave_fn(int x) { (void)callee_fn((unsigned char)x, 1, 2); }\n');

    const cleanTargets = [
      makeTarget('callee_fn', 'callee.c', 0x80100000, '.ob64.r0001'),
      makeTarget('existing_caller_fn', 'existing_caller.c', 0x80100100, '.ob64.r0002'),
      makeTarget('wave_fn', 'wave_clean.c', 0x80100200, '.ob64.r0003'),
    ];
    const cleanPhase8 = { targets: cleanTargets, linkageConfig: { symbols: [] }, linkSymbols: {} };
    const cleanRes = await wp.runScopedCInterfaceCheck(cleanPhase8, [cleanTargets[2]], null, null, { preprocessor });
    assert.strictEqual(cleanRes.pass, true, `expected clean wave to pass, got: ${JSON.stringify(cleanRes)}`);
    assert.strictEqual(cleanRes.findings.length, 0);
    assert.strictEqual(cleanRes.blockingGaps.length, 0);
    assert.strictEqual(cleanRes.outgoingNeighbors, 1);
    assert.strictEqual(cleanRes.incomingNeighbors, 1);
    checks += 5;

    // Case B: outgoing prototype mismatch (wave declares wrong signature for existing callee)
    writeFile('wave_bad_decl.c', 'void callee_fn(unsigned char a, int b, int c);\nvoid wave_fn(int x) { callee_fn((unsigned char)x, 1, 2); }\n');
    const badDeclTargets = [
      cleanTargets[0],
      cleanTargets[1],
      makeTarget('wave_fn', 'wave_bad_decl.c', 0x80100200, '.ob64.r0003'),
    ];
    const badDeclRes = await wp.runScopedCInterfaceCheck(
      { targets: badDeclTargets, linkageConfig: { symbols: [] }, linkSymbols: {} },
      [badDeclTargets[2]],
      null,
      null,
      { preprocessor },
    );
    assert.strictEqual(badDeclRes.pass, false);
    assert.ok(badDeclRes.findings.some((f) => f.kind === 'return-type'), 'expected return-type finding');
    assert.ok(badDeclRes.findings.some((f) => f.kind === 'parameter-type'), 'expected parameter-type finding');
    checks += 3;

    // Case C: incoming caller mismatch (existing caller expects different signature than wave definition)
    writeFile('wave_bad_def.c', 'unsigned short callee_fn(unsigned char a, unsigned short b, unsigned char c);\nint wave_fn(int x, int y) { return (int)callee_fn((unsigned char)x, (unsigned short)y, 2); }\n');
    const badDefTargets = [
      cleanTargets[0],
      cleanTargets[1],
      makeTarget('wave_fn', 'wave_bad_def.c', 0x80100200, '.ob64.r0003'),
    ];
    const badDefRes = await wp.runScopedCInterfaceCheck(
      { targets: badDefTargets, linkageConfig: { symbols: [] }, linkSymbols: {} },
      [badDefTargets[2]],
      null,
      null,
      { preprocessor },
    );
    assert.strictEqual(badDefRes.pass, false);
    assert.ok(badDefRes.findings.some((f) => f.kind === 'return-type' || f.kind === 'prototype-arity'), 'expected incoming caller mismatch');
    checks += 2;

    // Case D: implicit function declaration inside wave producer
    writeFile('wave_implicit.c', 'void wave_fn(int x) { undeclared_helper(x, 0, 0); }\n');
    const impTargets = [
      cleanTargets[1],
      makeTarget('wave_fn', 'wave_implicit.c', 0x80100200, '.ob64.r0003'),
    ];
    const impRes = await wp.runScopedCInterfaceCheck(
      { targets: impTargets, linkageConfig: { symbols: [] }, linkSymbols: {} },
      [impTargets[1]],
      null,
      null,
      { preprocessor },
    );
    assert.strictEqual(impRes.pass, false);
    assert.ok(impRes.blockingGaps.some((g) => g.reason === 'implicit-function-declaration'), 'expected implicit-function-declaration gap');
    checks += 2;

    // Case E: unbaselined Clang builtin attribute (__builtin_sqrtf)
    writeFile('wave_sqrtf.c', 'extern float __builtin_sqrtf(float);\nfloat wave_sqrt(float x) { return __builtin_sqrtf(x); }\n');
    const sqrtTargets = [
      makeTarget('wave_sqrt', 'wave_sqrtf.c', 0x80100300, '.ob64.r0004'),
    ];
    const sqrtRes = await wp.runScopedCInterfaceCheck(
      { targets: sqrtTargets, linkageConfig: { symbols: [] }, linkSymbols: {} },
      sqrtTargets,
      null,
      null,
      { preprocessor },
    );
    assert.strictEqual(sqrtRes.pass, false);
    assert.ok(
      sqrtRes.blockingGaps.some((g) => g.reason === 'function-attribute' && g.name === '__builtin_sqrtf'),
      'expected __builtin_sqrtf function-attribute gap',
    );
    checks += 2;

    // Case F: stale baseline entry is reported as an informational warning without failing pass
    const staleBaseline = {
      schemaVersion: 1,
      purpose: 'reviewed-existing-interface-debt',
      producers: [{
        source: cleanTargets[2].source,
        sha256: '0'.repeat(64),
        authoredSha256: '1'.repeat(64),
      }],
      findings: [],
      limitations: [],
    };
    const staleRes = await wp.runScopedCInterfaceCheck(
      cleanPhase8,
      [cleanTargets[2]],
      null,
      null,
      { preprocessor, baseline: staleBaseline },
    );
    assert.strictEqual(staleRes.pass, true);
    assert.strictEqual(staleRes.staleBaselineProducers.length, 1);
    assert.strictEqual(staleRes.staleBaselineProducers[0].source, cleanTargets[2].source);
    checks += 3;

    // Case G: fixed-address ABS alias (func_80100000 -> callee_fn) catches outgoing signature mismatch
    writeFile('wave_abs_bad.c', 'void func_80100000(int a);\nvoid wave_abs_fn(void) { func_80100000(1); }\n');
    const absTarget = makeTarget('wave_abs_fn', 'wave_abs_bad.c', 0x80100400, '.ob64.r0005', [
      { offset: '0x00000008', type: 'R_MIPS_26', symbol: 'func_80100000' },
    ]);
    const absPhase8 = {
      targets: [cleanTargets[0], absTarget],
      linkageConfig: { symbols: [{ name: 'func_80100000', address: '0x80100000' }] },
      linkSymbols: { func_80100000: '0x80100000' },
    };
    const absRes = await wp.runScopedCInterfaceCheck(absPhase8, [absTarget], null, null, { preprocessor });
    assert.strictEqual(absRes.pass, false, 'expected ABS alias mismatch to fail');
    assert.strictEqual(absRes.outgoingNeighbors, 1);
    assert.ok(absRes.findings.some((f) => f.kind === 'return-type' || f.kind === 'prototype-arity'));
    checks += 3;

    // Case H: physicalInterface alias (osCreateMesgQueue-style) catches incoming caller mismatch
    writeFile('phys_provider.c', 'void func_00023970(void *q, void **m, int cap) { (void)q; (void)m; (void)cap; }\n');
    writeFile('phys_caller.c', 'int os_queue_alias(void *q);\nint phys_caller_fn(void *q) { return os_queue_alias(q); }\n');
    const physProvider = {
      ...makeTarget('func_00023970', 'phys_provider.c', 0x80093570, '.ob64.r0554.s0'),
      physicalInterface: { symbol: 'os_queue_alias', sectionName: '.ob64.r0554.s0' },
    };
    const physCaller = makeTarget('phys_caller_fn', 'phys_caller.c', 0x80093600, '.ob64.r0555');
    const physPhase8 = {
      targets: [physProvider, physCaller],
      linkageConfig: { symbols: [] },
      linkSymbols: {},
    };
    const physRes = await wp.runScopedCInterfaceCheck(physPhase8, [physProvider], null, null, { preprocessor });
    assert.strictEqual(physRes.pass, false, 'expected physicalInterface incoming mismatch to fail');
    assert.strictEqual(physRes.incomingNeighbors, 1);
    assert.ok(physRes.findings.some((f) => f.kind === 'return-type' || f.kind === 'prototype-arity'));
    checks += 3;

    // Case I: UNKNOWN classification produces structured unparsed gap instead of crashing
    writeFile('wave_missing_inc.c', '#include "nonexistent_preflight_header_12345.h"\nvoid broken_fn(void) {}\n');
    const brokenTarget = makeTarget('broken_fn', 'wave_missing_inc.c', 0x80100500, '.ob64.r0006');
    const brokenClassMap = new Map([['broken_fn', {
      symbol: 'broken_fn',
      source: brokenTarget.source,
      class: 'UNKNOWN',
      error: 'preprocessor failed',
    }]]);
    const brokenRes = await wp.runScopedCInterfaceCheck(
      { targets: [brokenTarget], linkageConfig: { symbols: [] }, linkSymbols: {} },
      [brokenTarget],
      brokenClassMap,
      null,
      { preprocessor },
    );
    assert.strictEqual(brokenRes.pass, false, 'expected UNKNOWN classification to fail cleanly');
    assert.ok(brokenRes.blockingGaps.some((g) => g.reason === 'unparsed-producer'));
    checks += 2;
  } finally {
    fs.rmSync(caseDir, { recursive: true, force: true });
  }
  return checks;
}

async function main() {
  let checks = 0;

  // 1. CLI argument parsing
  const defaultArgs = wp.parseArgs([]);
  assert.strictEqual(defaultArgs.fromGit, true);
  assert.deepStrictEqual(defaultArgs.targets, []);
  const explicitArgs = wp.parseArgs(['--require-pure', '--targets', 'a, b', 'c', '--json']);
  assert.strictEqual(explicitArgs.fromGit, false);
  assert.strictEqual(explicitArgs.requirePure, true);
  assert.strictEqual(explicitArgs.json, true);
  assert.deepStrictEqual(explicitArgs.targets, ['a', 'b', 'c']);
  assert.throws(() => wp.parseArgs(['--bogus']), /unknown argument/);
  assert.throws(() => wp.parseArgs(['--targets']), /missing comma-separated/);
  checks += 8;

  // 2. Git porcelain parser
  const parsedPaths = wp.parseGitPorcelainPaths([
    ' M src/lib/func_000D0380.c',
    '?? src/boot/func_00009428.c',
    'R  src/lib/func_00016074.c -> src/lib/func_00015fd0_group.c',
    ' M "include/game/army_org.h"',
  ].join('\n'));
  assert.deepStrictEqual(parsedPaths, [
    'src/lib/func_000D0380.c',
    'src/boot/func_00009428.c',
    'src/lib/func_00015fd0_group.c',
    'include/game/army_org.h',
  ]);
  checks += 1;

  // 3. Git discovery with direct and transitive shared header expansion, plus header-mediated incoming callers
  const synthDir = writeSyntheticWorkspace({
    'src/lib/a.c': '#include "game/parent_test.h"\nvoid fn_a(void) {}\n',
    'src/lib/b.c': 'void fn_b(void) {}\n',
    'src/lib/wave_def.c': 'void leaf_declared_fn(int x) { (void)x; }\n',
    'include/game/parent_test.h': '#include "common/leaf_test.h"\nvoid fn_a(void);\n',
    'include/common/leaf_test.h': 'typedef int leaf_t;\nvoid leaf_declared_fn(int x);\n',
  });
  try {
    const synthTargets = [
      { symbol: 'fn_a', source: 'src/lib/a.c' },
      { symbol: 'fn_b', source: 'src/lib/b.c' },
      { symbol: 'leaf_declared_fn', source: 'src/lib/wave_def.c' },
    ];
    const discovered = wp.discoverTargetsFromGit(
      { targets: synthTargets },
      { cwd: synthDir, porcelain: ' M include/common/leaf_test.h\n' },
    );
    assert.deepStrictEqual(discovered, ['fn_a']);
    const incoming = wp.findIncomingCallerSources(
      { targets: synthTargets },
      new Set(['src/lib/wave_def.c']),
      new Set(['leaf_declared_fn']),
      synthDir,
    );
    assert.deepStrictEqual(incoming, ['src/lib/a.c']);
    checks += 2;
  } finally {
    fs.rmSync(synthDir, { recursive: true, force: true });
  }

  // 4. Target resolution expands compilation groups and rejects unknown symbols
  const phase8 = makeSyntheticPhase8ForRelocTests();
  const groupResolved = wp.resolveRequestedTargets(phase8, ['GROUP_A']);
  assert.deepStrictEqual(groupResolved.map((t) => t.symbol), ['group_a', 'group_b']);
  assert.throws(() => wp.resolveRequestedTargets(phase8, ['missing_target']), /not active/);
  checks += 2;

  // 5. Relocation symbol, renamed-symbol, leading-padding, and non-executable-prefix audit
  const auditIndex = wp.buildSymbolAuditIndex(phase8, { baselineStatePath: null });
  const testCaller = {
    symbol: 'caller_test',
    source: 'src/lib/caller_test.c',
    expectedRelocations: [
      { offset: '0x00000000', type: 'R_MIPS_26', symbol: 'func_00045df4' }, // renamed -> event_flag_test
      { offset: '0x00000008', type: 'R_MIPS_26', symbol: 'func_000ba2b4' }, // leading zero pad -> func_000BA2C0
      { offset: '0x00000010', type: 'R_MIPS_26', symbol: 'data_00040638' }, // non-exec prefix call -> func_00040E80
      { offset: '0x00000018', type: 'R_MIPS_HI16', symbol: 'data_00040638' }, // valid data ref (must pass)
      { offset: '0x0000001C', type: 'R_MIPS_LO16', symbol: 'data_00040638' }, // valid data ref (must pass)
      { offset: '0x00000024', type: 'R_MIPS_26', symbol: 'FUNC_000BA2C0' }, // case mismatch -> func_000BA2C0
      { offset: '0x0000002C', type: 'R_MIPS_26', symbol: 'does_not_exist' }, // undefined
      { offset: '0x00000034', type: 'R_MIPS_26', symbol: 'event_flag_test' }, // valid C target
      { offset: '0x0000003C', type: 'R_MIPS_26', symbol: 'asm_only_helper' }, // valid surviving ASM target
      { offset: '0x00000044', type: 'R_MIPS_HI16', symbol: 'D_801939D4' }, // valid link symbol
      { offset: '0x0000004C', type: 'R_MIPS_26', symbol: '.text' }, // valid section reloc
      { offset: '0x00000054', type: 'R_MIPS_HI16', symbol: '__ob64_readonly_anchor_20' }, // valid synthetic anchor
      { offset: '0x0000005C', type: 'R_MIPS_26', symbol: 'multi_cont_sym' }, // valid multi-owner continuation symbol
      { offset: '0x00000064', type: 'R_MIPS_HI16', symbol: 'atomic_cont_marker' }, // valid atomic boundary address ref
      { offset: '0x0000006C', type: 'R_MIPS_26', symbol: 'atomic_cont_marker' }, // invalid callable ref to atomic boundary marker
    ],
  };
  const issues = wp.auditTargetRelocations([testCaller], null, auditIndex);
  assert.strictEqual(issues.length, 6, `expected 6 issues, got: ${JSON.stringify(issues)}`);
  assert.deepStrictEqual(
    issues.map((i) => `${i.kind}:${i.symbol}:${i.suggestedSymbol || i.caseSuggestion || i.ownerTarget || ''}`),
    [
      'renamed-symbol:func_00045df4:event_flag_test',
      'leading-padding-label:func_000ba2b4:func_000BA2C0',
      'non-executable-call-target:data_00040638:func_00040E80',
      'undefined-symbol:FUNC_000BA2C0:func_000BA2C0',
      'undefined-symbol:does_not_exist:',
      'atomic-boundary-call-target:atomic_cont_marker:atomic_head',
    ],
  );
  checks += 2;

  // 6. Real pinned Clang scoped C-interface negative controls (skipped only with --non-rom)
  if (!process.argv.includes('--non-rom')) {
    checks += await runClangNegativeControls();
  }

  console.log(JSON.stringify({ status: 'pass', checks }));
}

if (require.main === module) {
  main().catch((error) => {
    console.error(error);
    process.exitCode = 1;
  });
}

module.exports = { main };
