#!/usr/bin/env node
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const {
  ROOT,
  loadAndVerifyRom,
  loadProfile,
} = require('./lib/rom');
const outputPaths = require('./lib/fresh_output');

function usage() {
  console.log(`Usage: node tools/verify_baserom.js [--input <rom>] [--out <z64>] [--report <json>] [--no-write]\n\nVerifies the US Rev 0 ROM and normalizes local input to canonical z64 bytes.`);
}

function parseArgs(argv) {
  const args = {
    input: null,
    out: path.join(ROOT, 'build', 'baserom.us_rev0.z64'),
    report: path.join(ROOT, 'build', 'baserom.us_rev0.report.json'),
    write: true,
  };
  for (let i = 0; i < argv.length; i += 1) {
    const arg = argv[i];
    if (['--input', '--out', '--report'].includes(arg)
        && (!argv[i + 1] || argv[i + 1].startsWith('--'))) throw new Error(`Missing value for ${arg}`);
    if (arg === '--help' || arg === '-h') {
      usage();
      process.exit(0);
    } else if (arg === '--input') {
      args.input = argv[++i];
    } else if (arg === '--out') {
      args.out = path.resolve(argv[++i]);
    } else if (arg === '--report') {
      args.report = path.resolve(argv[++i]);
    } else if (arg === '--no-write') {
      args.write = false;
    } else {
      throw new Error(`Unknown argument: ${arg}`);
    }
  }
  return args;
}

function publishVerified(args, result, report) {
  if (result.verification.ok !== true) throw new Error('Refusing to publish a ROM that failed verification');
  outputPaths.disjoint(result.inputPath, args.out, args.report);
  const inputStat = outputPaths.regular(result.inputPath, { allowHardlinks: true });
  const outputs = [[args.out, result.z64], [args.report, Buffer.from(JSON.stringify(report, null, 2) + '\n')]];
  const sameFile = (a, b) => a && b && a.dev === b.dev && a.ino === b.ino;
  const plans = outputs.map(([file, bytes]) => {
    const stat = outputPaths.inspect(file);
    if (stat) outputPaths.regular(file);
    return { file, bytes, stat, unchanged: stat && fs.readFileSync(file).equals(bytes) };
  });
  if (plans.some(p => sameFile(p.stat, inputStat)) || sameFile(plans[0].stat, plans[1].stat)) throw new Error('input/output file identities alias');
  const owned = [];
  function stage(file, bytes) {
    outputPaths.directory(path.dirname(file));
    const temporary = path.join(path.dirname(file), `.baserom-publish-${crypto.randomUUID()}.tmp`);
    const fd = fs.openSync(temporary, 'wx');
    const entry = { temporary, stat: fs.fstatSync(fd) }; owned.push(entry);
    try { fs.writeFileSync(fd, bytes); fs.fsyncSync(fd); } finally { fs.closeSync(fd); }
    outputPaths.regular(temporary);
    if (!fs.readFileSync(temporary).equals(bytes)) throw new Error('staged publication bytes differ');
    return temporary;
  }
  function check(plan) {
    const current = outputPaths.inspect(plan.file);
    if (Boolean(current) !== Boolean(plan.stat) || current && (!sameFile(current, plan.stat)
        || current.size !== plan.stat.size || current.mtimeMs !== plan.stat.mtimeMs)) throw new Error(`output changed: ${plan.file}`);
  }
  try {
    // Stage both complete outputs before changing either destination; unchanged
    // files require no temporary or write (the usual repeated-setup path).
    for (const plan of plans) if (!plan.unchanged) plan.temporary = stage(plan.file, plan.bytes);
    const [rom, metadata] = plans;
    if (rom.temporary && metadata.stat && !metadata.temporary) metadata.temporary = stage(metadata.file, metadata.bytes);
    // Two renames cannot form one transaction. If replacing the ROM while an old
    // report exists, first atomically mark that report incomplete. A later failure
    // therefore cannot leave an old success report describing different bytes.
    const incomplete = rom.temporary && metadata.stat
      ? stage(metadata.file, Buffer.from(JSON.stringify({ ...report, ok: false, publication: 'incomplete' }, null, 2) + '\n')) : null;
    for (const plan of plans) check(plan);
    if (incomplete) {
      fs.renameSync(incomplete, metadata.file);
      metadata.stat = outputPaths.regular(metadata.file);
    }
    for (const plan of plans) {
      check(plan);
      if (plan.temporary) {
        if (plan.stat) fs.renameSync(plan.temporary, plan.file);
        else {
          // A rename can replace a competing creation after check(). Link the
          // complete same-volume stage exclusively for an absent destination.
          fs.linkSync(plan.temporary, plan.file);
          const temporaryStat = outputPaths.regular(plan.temporary, { allowHardlinks: true });
          const publishedStat = outputPaths.regular(plan.file, { allowHardlinks: true });
          const ownedStat = owned.find(entry => entry.temporary === plan.temporary).stat;
          if (!sameFile(temporaryStat, ownedStat) || !sameFile(temporaryStat, publishedStat)
              || temporaryStat.nlink !== 2) throw new Error('exclusive publication identity changed');
          fs.unlinkSync(plan.temporary);
        }
      }
      outputPaths.regular(plan.file);
      if (!fs.readFileSync(plan.file).equals(plan.bytes)) throw new Error(`published bytes differ: ${plan.file}`);
    }
  } finally {
    // Only exclusive temporary files created by this call may be removed. Never
    // recurse, follow links, or clean a replaced/foreign temporary name.
    for (const entry of owned) {
      const stat = outputPaths.inspect(entry.temporary, { allowHardlinks: true });
      if (!stat) continue;
      if (!stat.isFile() || !sameFile(stat, entry.stat)) throw new Error('temporary identity changed; retained');
      fs.unlinkSync(entry.temporary);
    }
  }
}

function main(argv = process.argv.slice(2)) {
  const args = parseArgs(argv);
  const profile = loadProfile();
  const result = loadAndVerifyRom({ inputPath: args.input, profile });

  const report = {
    tool: 'verify_baserom',
    profile: profile.id,
    inputPath: result.inputPath,
    detectedByteOrder: result.detectedByteOrder,
    outputPath: args.write ? args.out : null,
    header: result.verification.header,
    hashes: result.hashes,
    checks: result.verification.checks,
    ok: result.verification.ok,
  };

  if (args.write && result.verification.ok) publishVerified(args, result, report);

  console.log(`Input: ${result.inputPath}`);
  console.log(`Detected byte order: ${result.detectedByteOrder}`);
  console.log(`Rev 0 verification: ${result.verification.ok ? 'PASS' : 'FAIL'}`);
  for (const check of result.verification.checks) {
    console.log(`  ${check.ok ? 'PASS' : 'FAIL'} ${check.name}: ${check.actual}`);
  }
  if (args.write && result.verification.ok) {
    console.log(`Wrote normalized z64: ${args.out}`);
    console.log(`Wrote report: ${args.report}`);
  }
  if (!result.verification.ok) process.exitCode = 1;
}

if (require.main === module) main();
module.exports = { main, parseArgs, publishVerified };
