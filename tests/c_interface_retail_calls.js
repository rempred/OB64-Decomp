'use strict';
const fs = require('fs');
const path = require('path');
const assert = require('assert');
const crypto = require('crypto');

const repoRoot = path.resolve(__dirname, '..');
const checker = require('../tools/lib/c_interfaces');
const policy = require('../tools/lib/c_interface_prospective');
const exceptionPolicy = require('../tools/lib/c_interface_exceptions');
const retailCalls = require('../tools/lib/c_interface_retail_calls');

const frontendConfig = JSON.parse(fs.readFileSync(path.join(repoRoot, 'config/c-interface-frontend.json'), 'utf8'));
const clangExe = checker.authenticate(repoRoot, frontendConfig);
const exceptionsBytes = fs.readFileSync(path.join(repoRoot, 'config/c-interface-exceptions.json'));

const scratchBase = path.join(repoRoot, 'build', 'c-interface-retail-call-tests');
fs.rmSync(scratchBase, { recursive: true, force: true });
fs.mkdirSync(scratchBase, { recursive: true });

let serial = 0;
let passed = 0;

function digest(value) {
  const bytes = Buffer.isBuffer(value) || typeof value === 'string'
    ? value
    : JSON.stringify(value);
  return crypto.createHash('sha256').update(bytes).digest('hex').toUpperCase();
}

function check(name, cond) {
  assert.ok(cond, name);
  passed += 1;
}

function checkThrows(name, fn, pattern) {
  let threw = false;
  let message = '';
  try {
    fn();
  } catch (err) {
    threw = true;
    message = err && err.message ? err.message : String(err);
  }
  assert.ok(threw, `${name}: expected throw`);
  if (pattern) {
    assert.ok(pattern.test(message), `${name}: unexpected message "${message}"`);
  }
  passed += 1;
}

function buildAsmText(words) {
  const lines = ['.set noat', '.set noreorder', '.text', 'caller_fn:'];
  for (let i = 0; i < words.length; i += 1) {
    const hex = (words[i] >>> 0).toString(16).toUpperCase().padStart(8, '0');
    lines.push(`/* +0x${(i * 4).toString(16)} */ .word 0x${hex}`);
  }
  return lines.join('\n') + '\n';
}

function makeFixture(opts = {}) {
  const dir = path.join(scratchBase, `case-${serial++}`);
  fs.mkdirSync(path.join(dir, 'config'), { recursive: true });
  fs.mkdirSync(path.join(dir, 'asm', 'original', 'rev0', 'lib'), { recursive: true });
  fs.writeFileSync(path.join(dir, 'config', 'c-interface-exceptions.json'), exceptionsBytes);

  const callerVma = 0x80216E30;
  const providerVma = 0x801B0D58;
  const jalProvider = (0x0C000000 | ((providerVma >>> 2) & 0x03FFFFFF)) >>> 0;
  const jalPreceding = 0x0C024B6C; // jal 0x80092DB0
  const delayWord = 0xE4400014; // swc1 $f0, 0x14($v0)

  // Default 12-word retail window:
  // +0x00: jal preceding (0x0C024B6C)
  // +0x04: mov.s $f12, $f22 (0x4600B306)
  // +0x08: nop (0x00000000)
  // +0x0C: mul.s $f20, $f20, $f0 (0x4600A502)
  // +0x10: lwc1 $f0, 0x24($s0) (0xC6000024)
  // +0x14: add.s $f0, $f0, $f20 (0x46140000)
  // +0x18: lui $v0, 0x8019 (0x3C028019)
  // +0x1C: lw $v0, -0xA74($v0) (0x8C42F58C)
  // +0x20: swc1 $f0, 0x18($s0) (0xE6000018)
  // +0x24: jal provider (0x0C06C356)
  // +0x28: swc1 $f0, 0x14($v0) (0xE4400014)
  // +0x2C: jr $ra (0x03E00008)
  const words = opts.words ? opts.words.slice() : [
    jalPreceding,
    0x4600B306,
    0x00000000,
    0x4600A502,
    0xC6000024,
    0x46140000,
    0x3C028019,
    0x8C42F58C,
    0xE6000018,
    jalProvider,
    delayWord,
    0x03E00008,
  ];
  const asmText = buildAsmText(words);
  const asmPath = 'asm/original/rev0/lib/caller_fn.s';
  fs.writeFileSync(path.join(dir, asmPath), asmText, 'utf8');
  const asmSha = digest(Buffer.from(asmText, 'utf8'));

  const manifest = {
    schemaVersion: 1,
    chunks: [{
      parts: [{
        name: 'caller_fn',
        file: asmPath,
        sha256: asmSha,
        romStart: 0x1000,
        romEndExclusive: 0x1000 + words.length * 4,
      }],
    }],
  };
  const manifestPath = path.join(dir, 'asm', 'original', 'rev0', 'manifest.json');
  const manifestText = JSON.stringify(manifest, null, 2);
  fs.writeFileSync(manifestPath, manifestText, 'utf8');
  const manifestSha = digest(Buffer.from(manifestText, 'utf8'));

  const callerSrc = opts.callerSrc || `
void callee_fn(int update_flags);
void caller_fn(void) {
    ((void (*)(void))callee_fn)();
}
`;
  const providerSrc = opts.providerSrc || `
void callee_fn(int update_flags) {
    (void)update_flags;
}
`;
  const callerFile = path.join(dir, 'caller.i');
  const providerFile = path.join(dir, 'provider.i');
  fs.writeFileSync(callerFile, callerSrc, 'utf8');
  fs.writeFileSync(providerFile, providerSrc, 'utf8');
  const callerAnalysis = checker.parse(clangExe, callerFile, callerSrc);
  const providerAnalysis = checker.parse(clangExe, providerFile, providerSrc);

  const sections = [
    { index: 0, name: '', flags: 0, size: 0, address: 0 },
    { index: 1, name: '.ob64.r2923', flags: 6, address: callerVma, size: words.length * 4 },
    { index: 2, name: '.ob64.r2223', flags: 6, address: providerVma, size: 0x40 },
  ];
  const symbols = [
    { name: 'caller_fn', binding: 1, symbolType: 2, size: words.length * 4, sectionIndex: 1, value: callerVma },
    { name: 'callee_fn', binding: 1, symbolType: 2, size: 0x40, sectionIndex: 2, value: providerVma },
  ];
  if (opts.extraProvider) {
    sections.push({ index: 3, name: '.ob64.r9999', flags: 6, address: 0x801C0000, size: 0x40 });
    symbols.push({ name: 'other_fn', binding: 1, symbolType: 2, size: 0x40, sectionIndex: 3, value: 0x801C0000 });
  }

  const units = [
    {
      identity: {
        source: 'src/lib/caller_fn.c',
        sha256: digest(callerSrc),
        authoredSha256: digest(callerSrc),
      },
      analysis: callerAnalysis,
      entries: [{ symbol: 'caller_fn', binding: 'GLOBAL' }],
      sections: ['.ob64.r2923'],
      relocations: [],
    },
    {
      identity: {
        source: 'src/overlays/descriptor_07/callee_fn.c',
        sha256: digest(providerSrc),
        authoredSha256: digest(providerSrc),
      },
      analysis: providerAnalysis,
      entries: [{ symbol: 'callee_fn', binding: 'GLOBAL' }],
      sections: ['.ob64.r2223'],
      relocations: [],
    },
  ];
  if (opts.extraProvider) {
    const extraSrc = 'void other_fn(int x) { (void)x; }\n';
    const extraFile = path.join(dir, 'other.i');
    fs.writeFileSync(extraFile, extraSrc, 'utf8');
    units.push({
      identity: {
        source: 'src/lib/other_fn.c',
        sha256: digest(extraSrc),
        authoredSha256: digest(extraSrc),
      },
      analysis: checker.parse(clangExe, extraFile, extraSrc),
      entries: [{ symbol: 'other_fn', binding: 'GLOBAL' }],
      sections: ['.ob64.r9999'],
      relocations: [],
    });
  }

  const linked = { sections, symbols, programHeaders: [] };
  const raw = checker.analyze(units, linked);
  const report = {
    producers: units.map((u) => u.identity),
    ...raw,
    verdict: { pass: raw.findings.length === 0, newConflicts: [], changedUnresolved: [] },
  };
  const conflicts = exceptionPolicy.liveConflicts(report.comparisons, units);
  const callerDef = callerAnalysis.functions.find((f) => f.definition && f.name === 'caller_fn');
  const providerDef = providerAnalysis.functions.find((f) => f.definition && f.name === 'callee_fn');
  const castCall = callerAnalysis.calls.find((c) => !c.name && c.addressedDeclaration?.name === 'callee_fn');

  const defaultEntry = conflicts[0] && castCall ? {
    id: 'caller_fn-callee_fn-omitted-a0',
    kind: 'retail-omitted-arg-call',
    conflictId: conflicts[0].id,
    caller: {
      source: 'src/lib/caller_fn.c',
      owner: 'caller_fn',
      functionFingerprint: callerDef.bodyFingerprint,
      anchor: castCall.anchor,
      occurrence: castCall.occurrence,
    },
    provider: {
      source: 'src/overlays/descriptor_07/callee_fn.c',
      name: 'callee_fn',
      functionFingerprint: providerDef.bodyFingerprint,
      section: '.ob64.r2223',
      address: providerVma,
    },
    omittedRegisters: opts.omittedRegisters || [4],
    retailWindow: {
      asmPath,
      asmSha256: asmSha,
      callerSection: '.ob64.r2923',
      precedingJalOffset: opts.precedingJalOffset ?? 0,
      callOffset: opts.callOffset ?? 0x24,
      jalWord: jalProvider,
      delayWord,
    },
  } : null;

  const entry = opts.mutateEntry ? opts.mutateEntry(defaultEntry) : defaultEntry;
  const configDoc = {
    schemaVersion: 1,
    phase: 'permanent',
    calls: opts.calls !== undefined ? opts.calls : (entry ? [entry] : []),
  };
  fs.writeFileSync(path.join(dir, 'config', 'c-interface-retail-calls.json'), JSON.stringify(configDoc, null, 2), 'utf8');

  const buildReport = {
    acceptedInputs: {
      linkageConfig: { sha256: 'A'.repeat(64) },
      phase7Model: [{ path: 'asm/original/rev0/manifest.json', sha256: manifestSha }],
    },
  };

  return { dir, report, units, linked, buildReport, entry, conflicts };
}

// 1. Positive fixture mirroring func_00173D50 passes prospective.enforce.
{
  const fx = makeFixture();
  policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  check('positive retail omitted-arg call passes verdict', fx.report.verdict.pass === true);
  check('positive records verified retail call', fx.report.compatibility.retailCalls.verified.length === 1);
  check('positive leaves exception conflicts empty', fx.report.compatibility.conflicts.length === 0);
}

// 2. Negative controls on retail .s window:
// (a) retail .s writes $4 ($a0) inside window
{
  const fx = makeFixture({
    words: [
      0x0C024B6C, // jal preceding
      0x4600B306, // delay
      0x24040000, // addiu $a0, $zero, 0 (WRITES $4!)
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x0C06C356,
      0xE4400014,
      0x03E00008,
    ],
  });
  checkThrows('rejects $a0 write inside window', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /writes omitted register \$4/);
}

// (b) retail .s writes $4 ($a0) in call delay slot
{
  const fx = makeFixture({
    words: [
      0x0C024B6C,
      0x4600B306,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x00000000,
      0x0C06C356,
      0x24040001, // addiu $a0, $zero, 1 in delay slot!
      0x03E00008,
    ],
    mutateEntry: (e) => ({ ...e, retailWindow: { ...e.retailWindow, delayWord: 0x24040001 } }),
  });
  checkThrows('rejects $a0 write in delay slot', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /writes omitted register \$4/);
}

// (c) branch enters mid-window
{
  // Put a beq at +0x30 targeting +0x10 (offset diff = (0x10 - 0x34)/4 = -9 = 0xFFF7)
  const fx = makeFixture({
    words: [
      0x0C024B6C,
      0x4600B306,
      0x00000000,
      0x4600A502,
      0xC6000024,
      0x46140000,
      0x3C028019,
      0x8C42F58C,
      0xE6000018,
      0x0C06C356,
      0xE4400014,
      0x03E00008,
      0x1000FFF7, // beq $zero, $zero, -9 -> targets +0x10 inside window!
      0x00000000,
    ],
  });
  checkThrows('rejects branch entering mid-window', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /branch.*enters retail window/);
}

// (d) precedingJalOffset is not a JAL
{
  const fx = makeFixture({
    words: [
      0x00000000, // nop instead of JAL!
      0x4600B306,
      0x00000000,
      0x4600A502,
      0xC6000024,
      0x46140000,
      0x3C028019,
      0x8C42F58C,
      0xE6000018,
      0x0C06C356,
      0xE4400014,
      0x03E00008,
    ],
  });
  checkThrows('rejects non-JAL precedingJalOffset', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /precedingJalOffset is not a JAL/);
}

// 3. Negative controls on non-tail / non-GP / conflicting-decl shapes:
// (a) return type mismatch
{
  const fx = makeFixture({
    callerSrc: 'int callee_fn(int x); void caller_fn(void) { ((void (*)(void))callee_fn)(); }\n',
    providerSrc: 'int callee_fn(int x) { return x; }\n',
  });
  checkThrows('rejects return type mismatch', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /return type mismatch/);
}

// (b) float omitted parameter (non-GP)
{
  const fx = makeFixture({
    callerSrc: 'void callee_fn(float x); void caller_fn(void) { ((void (*)(void))callee_fn)(); }\n',
    providerSrc: 'void callee_fn(float x) { (void)x; }\n',
  });
  checkThrows('rejects float omitted parameter', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /not a 32-bit GP/);
}

// (c) retained leading parameter type mismatch
{
  const fx = makeFixture({
    callerSrc: 'void callee_fn(int *p, int x); void caller_fn(void) { ((void (*)(char *))callee_fn)(0); }\n',
    providerSrc: 'void callee_fn(int *p, int x) { (void)p; (void)x; }\n',
    omittedRegisters: [5],
  });
  checkThrows('rejects incompatible retained parameter', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /retained parameter 0 is incompatible/);
}

// (d) conflicting local declaration fails (definite finding blocks waiver)
{
  const fx = makeFixture({
    callerSrc: 'void callee_fn(void); void caller_fn(void) { callee_fn(); }\n',
    providerSrc: 'void callee_fn(int x) { (void)x; }\n',
    mutateEntry: (e) => ({
      id: 'bad-decl',
      kind: 'retail-omitted-arg-call',
      conflictId: e ? e.conflictId : 'A'.repeat(64),
      caller: {
        source: 'src/lib/caller_fn.c',
        owner: 'caller_fn',
        functionFingerprint: 'B'.repeat(64),
        anchor: 'callee_fn',
        occurrence: 0,
      },
      provider: {
        source: 'src/overlays/descriptor_07/callee_fn.c',
        name: 'callee_fn',
        functionFingerprint: 'C'.repeat(64),
        section: '.ob64.r2223',
        address: 0x801B0D58,
      },
      omittedRegisters: [4],
      retailWindow: {
        asmPath: 'asm/original/rev0/lib/caller_fn.s',
        asmSha256: 'D'.repeat(64),
        callerSection: '.ob64.r2923',
        precedingJalOffset: 0,
        callOffset: 0x24,
        jalWord: 0x0C06C356,
        delayWord: 0xE4400014,
      },
    }),
  });
  checkThrows('rejects conflicting local declaration', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /definite findings exist|stale retail call waiver/);
}

// 4. Drift and stale-entry negative controls:
// (a) drifted caller bodyFingerprint
{
  const fx = makeFixture({
    mutateEntry: (e) => ({ ...e, caller: { ...e.caller, functionFingerprint: '0'.repeat(64) } }),
  });
  checkThrows('rejects drifted caller bodyFingerprint', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /caller bodyFingerprint mismatch/);
}

// (b) drifted provider bodyFingerprint
{
  const fx = makeFixture({
    mutateEntry: (e) => ({ ...e, provider: { ...e.provider, functionFingerprint: '1'.repeat(64) } }),
  });
  checkThrows('rejects drifted provider bodyFingerprint', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /provider bodyFingerprint mismatch/);
}

// (c) drifted asmSha256
{
  const fx = makeFixture({
    mutateEntry: (e) => ({ ...e, retailWindow: { ...e.retailWindow, asmSha256: '2'.repeat(64) } }),
  });
  checkThrows('rejects drifted asmSha256', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /not authenticated in manifest/);
}

// (d) stale entry after caller fixed to pass callee_fn(0)
{
  const good = makeFixture();
  const staleFx = makeFixture({
    callerSrc: 'void callee_fn(int update_flags); void caller_fn(void) { callee_fn(0); }\n',
    calls: [good.entry],
  });
  checkThrows('rejects stale waiver once caller passes arg', () => {
    policy.enforce(staleFx.dir, null, staleFx.buildReport, staleFx.report, staleFx.units, staleFx.linked, { reference: null });
  }, /stale retail call waiver/);
}

// 5. Ordinary un-waived cast call to another function STILL rejects under global-zero.
{
  const fx = makeFixture({
    extraProvider: true,
    callerSrc: `
void callee_fn(int update_flags);
void other_fn(int x);
void caller_fn(void) {
    ((void (*)(void))callee_fn)();
    ((void (*)(void))other_fn)();
}
`,
    mutateEntry: () => null,
  });
  // Keep only callee_fn waived (pick its exact conflict), leaving other_fn un-waived.
  const calleeConflict = fx.conflicts.find((c) => c.providerName === 'callee_fn');
  const callerDef = fx.units[0].analysis.functions.find((f) => f.definition && f.name === 'caller_fn');
  const providerDef = fx.units[1].analysis.functions.find((f) => f.definition && f.name === 'callee_fn');
  const castCall = fx.units[0].analysis.calls.find((c) => !c.name && c.addressedDeclaration?.name === 'callee_fn');
  const asmText = fs.readFileSync(path.join(fx.dir, 'asm/original/rev0/lib/caller_fn.s'));
  const entry = {
    id: 'caller_fn-callee_fn-only',
    kind: 'retail-omitted-arg-call',
    conflictId: calleeConflict.id,
    caller: {
      source: 'src/lib/caller_fn.c',
      owner: 'caller_fn',
      functionFingerprint: callerDef.bodyFingerprint,
      anchor: castCall.anchor,
      occurrence: castCall.occurrence,
    },
    provider: {
      source: 'src/overlays/descriptor_07/callee_fn.c',
      name: 'callee_fn',
      functionFingerprint: providerDef.bodyFingerprint,
      section: '.ob64.r2223',
      address: 0x801B0D58,
    },
    omittedRegisters: [4],
    retailWindow: {
      asmPath: 'asm/original/rev0/lib/caller_fn.s',
      asmSha256: digest(asmText),
      callerSection: '.ob64.r2923',
      precedingJalOffset: 0,
      callOffset: 0x24,
      jalWord: 0x0C06C356,
      delayWord: 0xE4400014,
    },
  };
  fs.writeFileSync(
    path.join(fx.dir, 'config', 'c-interface-retail-calls.json'),
    JSON.stringify({ schemaVersion: 1, phase: 'permanent', calls: [entry] }, null, 2),
    'utf8',
  );
  policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  check('un-waived cast call to other_fn still fails verdict', fx.report.verdict.pass === false);
  check('only other_fn remains in conflicts', fx.report.compatibility.conflicts.length === 1
    && fx.report.compatibility.conflicts[0].providerName === 'other_fn');
}

// 6. Full ELF + hex-formatted targetReplacements relocation path (mirrors live verify.js).
{
  const fx = makeFixture();
  const elfWords = [
    0x0C024B6C, 0x4600B306, 0x00000000, 0x4600A502,
    0xC6000024, 0x46140000, 0x3C028019, 0x8C42F58C,
    0xE6000018, 0x0C06C356, 0xE4400014, 0x03E00008,
  ];
  const elfBuf = Buffer.alloc(0x100 + elfWords.length * 4);
  for (let i = 0; i < elfWords.length; i += 1) {
    elfBuf.writeUInt32BE(elfWords[i] >>> 0, 0x100 + i * 4);
  }
  const outDir = path.join(fx.dir, 'out');
  fs.mkdirSync(outDir, { recursive: true });
  fs.writeFileSync(path.join(outDir, 'phase8.elf'), elfBuf);
  fx.linked.sections[1].offset = 0x100;
  fx.buildReport.outputs = {
    elf: { bytes: elfBuf.length, sha256: digest(elfBuf) },
  };
  fx.buildReport.targetReplacements = [{
    symbol: 'caller_fn',
    source: 'src/lib/caller_fn.c',
    owners: [{ sectionName: '.ob64.r2923', logicalOffset: 0 }],
    relocations: [{ offset: '0x00000024', type: 'R_MIPS_26', symbol: 'callee_fn' }],
  }];
  policy.enforce(fx.dir, outDir, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  check('full ELF + hex relocation offset passes verdict', fx.report.verdict.pass === true);
  check('full ELF records verified retail call', fx.report.compatibility.retailCalls.verified.length === 1);

  // Negative: wrong relocation offset must throw.
  fx.buildReport.targetReplacements[0].relocations[0].offset = '0x00000020';
  checkThrows('rejects mismatched hex relocation offset in ELF path', () => {
    policy.enforce(fx.dir, outDir, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /expected R_MIPS_26 relocation/);
}

// 7. Second unverified cast call to same provider in same TU must be rejected (no multi-call bypass).
{
  const fx = makeFixture({
    callerSrc: `
void callee_fn(int update_flags);
void caller_fn(void) {
    ((void (*)(void))callee_fn)();
    ((void (*)(void))callee_fn)();
}
`,
  });
  checkThrows('rejects multiple incompatible cast calls to same provider', () => {
    policy.enforce(fx.dir, null, fx.buildReport, fx.report, fx.units, fx.linked, { reference: null });
  }, /expected exactly 1 incompatible cast comparison/);
}

fs.rmSync(scratchBase, { recursive: true, force: true });
console.log(`c_interface_retail_calls: ${passed} checks passed`);
