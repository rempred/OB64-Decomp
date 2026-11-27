'use strict';
const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');
const { copyTree } = require('../tools/matching_studies/regalloc_oracle/patch_gcc');
const { publishVerified, parseArgs } = require('../tools/verify_baserom');
const ROOT = path.resolve(__dirname, '..');
const base = fs.mkdtempSync(path.join(ROOT, 'build', 'safe-tool-outputs-'));
let checks = 0;
const file = (name, bytes = 'untouched') => { const p = path.join(base, name); fs.writeFileSync(p, bytes, { flag: 'wx' }); return p; };
const dir = name => { const p = path.join(base, name); fs.mkdirSync(p); return p; };
function reject(fn, pattern) { assert.throws(fn, pattern); checks++; }
function unchanged(p, bytes = 'untouched') { assert.equal(fs.readFileSync(p).toString(), bytes); checks++; }
const source = dir('source'); fs.writeFileSync(path.join(source, 'global.c'), 'pristine');
const nested = path.join(source, 'nested'); fs.mkdirSync(nested); fs.writeFileSync(path.join(nested, 'object.obj'), 'object');
const copied = path.join(base, 'copied'); copyTree(source, copied);
unchanged(path.join(copied, 'global.c'), 'pristine'); unchanged(path.join(copied, 'nested', 'object.obj'), 'object');
fs.symlinkSync(base, path.join(source, '.git'), process.platform === 'win32' ? 'junction' : 'dir');
const skipGit = path.join(base, 'skip-git'); copyTree(source, skipGit);
assert(!fs.existsSync(path.join(skipGit, '.git'))); checks++;
reject(() => copyTree(source, copied), /already exists/);
reject(() => copyTree(source, source), /overlap/);
reject(() => copyTree(source, path.join(source, 'output')), /overlap/);
reject(() => copyTree(source, base), /overlap/);
const sentinel = file('sentinel'); reject(() => copyTree(source, sentinel), /already exists/); unchanged(sentinel);
const linked = path.join(base, 'hardlink'); fs.linkSync(sentinel, linked);
reject(() => copyTree(source, linked), /multiply linked/); unchanged(sentinel);
const junction = path.join(base, 'junction'); fs.symlinkSync(source, junction, process.platform === 'win32' ? 'junction' : 'dir');
reject(() => copyTree(junction, path.join(base, 'linked-source-output')), /redirected/);
reject(() => copyTree(source, path.join(junction, 'output')), /redirected/);
const treeWithLink = dir('tree-with-link'); fs.symlinkSync(source, path.join(treeWithLink, 'link'), process.platform === 'win32' ? 'junction' : 'dir');
reject(() => copyTree(treeWithLink, path.join(base, 'rejected-link-tree')), /redirected/);
assert(!fs.existsSync(path.join(base, 'rejected-link-tree')));
const treeWithHardlink = dir('tree-with-hardlink'); fs.linkSync(sentinel, path.join(treeWithHardlink, 'file'));
reject(() => copyTree(treeWithHardlink, path.join(base, 'rejected-hardlink-tree')), /multiply linked/);
const originalCopy = fs.copyFileSync;
try {
  fs.copyFileSync = () => { throw new Error('injected copy failure'); };
  reject(() => copyTree(source, path.join(base, 'failed-copy')), /injected copy failure/);
} finally { fs.copyFileSync = originalCopy; }
unchanged(path.join(source, 'global.c'), 'pristine'); assert(fs.existsSync(path.join(base, 'failed-copy')));

// These small records exercise publication mechanics, not the real ROM verifier.
const input = file('input', 'verified fixture');
const result = { inputPath: input, z64: Buffer.from('verified fixture'), verification: { ok: true } };
const report = { ok: true, fixture: true };
const args = name => ({ out: path.join(base, name + '.z64'), report: path.join(base, name + '.json') });
const good = args('good'); publishVerified(good, result, report); publishVerified(good, result, report);
unchanged(good.out, 'verified fixture'); assert.deepEqual(JSON.parse(fs.readFileSync(good.report)), report);
const bad = args('bad'); reject(() => publishVerified(bad, { ...result, verification: { ok: false } }, report), /failed verification/);
assert(!fs.existsSync(bad.out)); assert(!fs.existsSync(bad.report));
reject(() => publishVerified({ ...args('same-input'), out: input }, result, report), /overlap/); unchanged(input, 'verified fixture');
reject(() => publishVerified({ out: bad.out, report: bad.out }, result, report), /overlap/);
reject(() => publishVerified({ out: bad.out, report: path.join(bad.out, 'child') }, result, report), /overlap/);
reject(() => publishVerified({ ...bad, out: linked }, result, report), /multiply linked/); unchanged(sentinel);
reject(() => publishVerified({ ...bad, out: path.join(junction, 'new.z64') }, result, report), /redirected/);
const wrongReport = file('wrong-report.json');
const replaced = args('replace'); fs.writeFileSync(replaced.out, 'stale ROM'); fs.writeFileSync(replaced.report, '{"ok":true,"stale":true}');
publishVerified(replaced, result, report); unchanged(replaced.out, 'verified fixture'); assert.deepEqual(JSON.parse(fs.readFileSync(replaced.report)), report);
const inputAlias = path.join(base, 'input-alias'); fs.linkSync(input, inputAlias);
publishVerified(args('hardlinked-readonly-input'), result, report);
reject(() => publishVerified({ ...bad, out: inputAlias }, result, report), /multiply linked|alias/);
const reserved = args('reserve-failure'), originalOpen = fs.openSync;
try {
  let opens = 0;
  fs.openSync = (p, flags, ...rest) => { if (flags === 'wx' && ++opens === 2) throw new Error('injected reservation failure'); return originalOpen(p, flags, ...rest); };
  reject(() => publishVerified(reserved, result, report), /injected reservation failure/);
} finally { fs.openSync = originalOpen; }
assert(!fs.existsSync(reserved.out)); assert(!fs.existsSync(reserved.report));
const partial = args('second-publication-failure'), originalRename = fs.renameSync, originalLink = fs.linkSync;
try {
  fs.linkSync = (from, to) => {
    if (to === partial.report) throw new Error('injected second publication failure');
    return originalLink(from, to);
  };
  reject(() => publishVerified(partial, result, report), /second publication failure/);
} finally { fs.linkSync = originalLink; }
unchanged(partial.out, 'verified fixture'); assert(!fs.existsSync(partial.report));
const interrupted = args('interrupted-recovery'); fs.writeFileSync(interrupted.out, 'stale ROM'); fs.writeFileSync(interrupted.report, '{"ok":true,"stale":true}');
try {
  let reports = 0;
  fs.renameSync = (from, to) => {
    if (to === interrupted.report && ++reports === 2) throw new Error('injected final report failure');
    return originalRename(from, to);
  };
  reject(() => publishVerified(interrupted, result, report), /final report failure/);
} finally { fs.renameSync = originalRename; }
unchanged(interrupted.out, 'verified fixture'); assert.equal(JSON.parse(fs.readFileSync(interrupted.report)).ok, false);
const romFailure = args('rom-rename-failure'); fs.writeFileSync(romFailure.out, 'stale ROM'); fs.writeFileSync(romFailure.report, '{"ok":true}');
try {
  fs.renameSync = (from, to) => {
    if (to === romFailure.out) throw new Error('injected ROM rename failure');
    return originalRename(from, to);
  };
  reject(() => publishVerified(romFailure, result, report), /ROM rename failure/);
} finally { fs.renameSync = originalRename; }
unchanged(romFailure.out, 'stale ROM'); assert.equal(JSON.parse(fs.readFileSync(romFailure.report)).ok, false);
const raced = args('raced');
const originalWrite = fs.writeFileSync;
try {
  let writes = 0;
  fs.writeFileSync = (...values) => {
    const value = originalWrite(...values);
    if (++writes === 2) originalWrite(raced.out, 'racing sentinel', { flag: 'wx' });
    return value;
  };
  reject(() => publishVerified(raced, result, report), /output changed/);
} finally { fs.writeFileSync = originalWrite; }
unchanged(raced.out, 'racing sentinel'); assert(!fs.existsSync(raced.report));
for (const field of ['out', 'report']) {
  const collision = args('publish-race-' + field);
  try {
    fs.linkSync = (from, to) => {
      if (to === collision[field]) fs.writeFileSync(to, 'exclusive competitor', { flag: 'wx' });
      return originalLink(from, to);
    };
    reject(() => publishVerified(collision, result, report), /EEXIST/);
  } finally { fs.linkSync = originalLink; }
  unchanged(collision[field], 'exclusive competitor');
  assert(!fs.readdirSync(base).some(name => name.startsWith('.baserom-publish-')));
  if (field === 'out') assert(!fs.existsSync(collision.report));
  else unchanged(collision.out, 'verified fixture');
  // A new invocation can deliberately repair these now-existing fixture outputs.
  publishVerified(collision, result, report);
  unchanged(collision.out, 'verified fixture'); assert.deepEqual(JSON.parse(fs.readFileSync(collision.report)), report);
  try {
    fs.linkSync = fs.renameSync = () => { throw new Error('unchanged output must not be published'); };
    publishVerified(collision, result, report);
  } finally { fs.linkSync = originalLink; fs.renameSync = originalRename; }
  assert(!fs.readdirSync(base).some(name => name.startsWith('.baserom-publish-')));
}
assert(!fs.readdirSync(base).some(name => name.startsWith('.baserom-publish-'))); checks++;
for (const option of ['--input', '--out', '--report']) {
  reject(() => parseArgs([option]), /Missing value/);
  reject(() => parseArgs([option, '--no-write']), /Missing value/);
}
if (process.platform === 'win32') {
  reject(() => publishVerified({ ...bad, out: good.out.toUpperCase(), report: good.out }, result, report), /overlap/);
  for (const name of ['trailing.', 'trailing ', 'file:stream', 'NUL.z64']) {
    reject(() => publishVerified({ ...bad, out: path.join(base, name) }, result, report), /ambiguous Windows path/);
  }
}

function cli(extra) {
  return spawnSync(process.execPath, ['tools/verify_baserom.js', ...extra], { cwd: ROOT, encoding: 'utf8', windowsHide: true });
}
const malformed = Buffer.alloc(64); malformed.writeUInt32BE(0x80371240);
const wrongRom = file('wrong.z64', malformed), failedCli = args('failed-cli');
const failure = cli(['--input', wrongRom, '--out', failedCli.out, '--report', failedCli.report]);
assert.equal(failure.status, 1); assert.match(failure.stdout, /verification: FAIL/);
assert(!fs.existsSync(failedCli.out)); assert(!fs.existsSync(failedCli.report)); checks++;
const existingFailure = cli(['--input', wrongRom, '--out', sentinel, '--report', wrongReport]);
assert.equal(existingFailure.status, 1); unchanged(sentinel); unchanged(wrongReport);
const defaults = parseArgs([]);
assert.equal(defaults.out, path.join(ROOT, 'build', 'baserom.us_rev0.z64'));
assert.equal(defaults.report, path.join(ROOT, 'build', 'baserom.us_rev0.report.json'));
// Real failed-then-successful recovery touches only scratch generated outputs.
const actual = args('real-positive');
fs.writeFileSync(actual.out, 'stale ROM'); fs.writeFileSync(actual.report, '{"ok":true,"old":true}');
const failedRecovery = cli(['--input', wrongRom, '--out', actual.out, '--report', actual.report]);
assert.equal(failedRecovery.status, 1); unchanged(actual.out, 'stale ROM'); unchanged(actual.report, '{"ok":true,"old":true}');
const positive = cli(['--input', defaults.out, '--out', actual.out, '--report', actual.report]);
assert.equal(positive.status, 0, positive.stderr); assert.match(positive.stdout, /verification: PASS/);
const beforeRepeat = fs.readdirSync(base).sort(), beforeStat = fs.statSync(actual.out);
const again = cli(['--input', defaults.out, '--out', actual.out, '--report', actual.report]);
assert.equal(again.status, 0, again.stderr); checks += 2;
assert.deepEqual(fs.readdirSync(base).sort(), beforeRepeat); assert.equal(fs.statSync(actual.out).mtimeMs, beforeStat.mtimeMs);
// Second verified input has its own identity/path; report updates while ROM is reused.
const secondInput = path.join(base, 'second-verified-input.z64'); fs.copyFileSync(defaults.out, secondInput, fs.constants.COPYFILE_EXCL);
const second = cli(['--input', secondInput, '--out', actual.out, '--report', actual.report]);
assert.equal(second.status, 0, second.stderr); assert.equal(JSON.parse(fs.readFileSync(actual.report)).inputPath, secondInput);
assert.equal(fs.statSync(actual.out).mtimeMs, beforeStat.mtimeMs); checks++;
const noWrite = args('no-write'); const readOnly = cli(['--input', defaults.out, '--out', noWrite.out, '--report', noWrite.report, '--no-write']);
assert.equal(readOnly.status, 0, readOnly.stderr); assert(!fs.existsSync(noWrite.out)); assert(!fs.existsSync(noWrite.report)); checks++;
const canonicalReadOnly = cli(['--input', defaults.out, '--no-write']);
assert.equal(canonicalReadOnly.status, 0, canonicalReadOnly.stderr); checks++;
// Remove only these two known regular bulky files, never recurse into fixture links.
for (const p of [actual.out, secondInput]) {
  const stat = fs.lstatSync(p); assert(stat.isFile() && !stat.isSymbolicLink() && stat.nlink === 1);
  assert.equal(path.dirname(p), base); fs.unlinkSync(p);
}
assert(!fs.readdirSync(base).some(name => name.startsWith('.baserom-publish-')));
console.log(JSON.stringify({ status: 'pass', checks, evidence: base, cleanup: 'two owned bulky fixture files unlinked; sentinels retained; no recursive cleanup' }));
