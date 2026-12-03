#!/usr/bin/env node
'use strict';

const fs = require('fs');
const path = require('path');
const { defaultConcurrency, mapConcurrent } = require('./lib/parallel');
const {
  ROOT,
  SOURCE_CLASSES,
  classifySourceAsync,
  preprocessorIdentity,
  resolvePreprocessor,
} = require('./lib/source_policy');

function usage() {
  console.log('Usage: node tools/source_policy.js [--target <symbol>]');
}

function parseArgs(argv) {
  let target = null;
  for (let index = 0; index < argv.length; index += 1) {
    const arg = argv[index];
    if (arg === '--help' || arg === '-h') return { help: true, target: null };
    if (arg !== '--target') throw new Error(`unknown argument: ${arg}`);
    if (target !== null || !argv[index + 1] || argv[index + 1].startsWith('--')) throw new Error('invalid --target argument');
    target = argv[++index];
  }
  return { help: false, target };
}

function loadGroupSources() {
  const groupFile = path.join(ROOT, 'config', 'matching-c-compilation-groups.json');
  if (!fs.existsSync(groupFile)) return new Map();
  const groupConfig = JSON.parse(fs.readFileSync(groupFile, 'utf8'));
  const groups = new Map();
  for (const group of groupConfig.groups || []) {
    if (group && typeof group.id === 'string' && typeof group.source === 'string' && group.source.length > 0) {
      groups.set(group.id, group.source);
    }
  }
  return groups;
}

function loadTargetEntries() {
  const minimal = path.join(ROOT, 'config', 'matching-c-targets.json');
  const legacy = path.join(ROOT, 'config', 'phase8', 'matching-c.json');
  const config = JSON.parse(fs.readFileSync(fs.existsSync(minimal) ? minimal : legacy, 'utf8'));
  if (!Array.isArray(config.targets) || config.targets.length === 0) throw new Error('active target configuration is empty');
  const groupSources = loadGroupSources();
  return config.targets.map((target) => {
    if (typeof target.source === 'string' && target.source.length > 0) {
      return { symbol: target.symbol, source: target.source, compilationGroup: null };
    }
    if (typeof target.compilationGroup === 'string' && target.compilationGroup.length > 0) {
      const source = groupSources.get(target.compilationGroup);
      if (!source) {
        throw new Error(`compilation group source is missing for ${target.symbol}: ${target.compilationGroup}`);
      }
      return { symbol: target.symbol, source, compilationGroup: target.compilationGroup };
    }
    throw new Error(`target source is missing for ${target.symbol}`);
  });
}

function selectTargets(targets, requested) {
  if (!requested) return targets;
  const matches = targets.filter((target) => target.symbol.toLowerCase() === requested.toLowerCase());
  if (matches.length !== 1) throw new Error(`target does not resolve uniquely: ${requested}`);
  return matches;
}

function writeReport(results, preprocessor) {
  const outputRoot = path.join(ROOT, 'build', 'source-policy');
  fs.mkdirSync(outputRoot, { recursive: true });
  const counts = Object.fromEntries(Object.values(SOURCE_CLASSES).map((name) => [name, results.filter((item) => item.class === name).length]));
  const report = {
    schemaVersion: 2,
    status: counts.UNKNOWN === 0 ? 'pass' : 'unknown',
    preprocessor: preprocessorIdentity(preprocessor),
    counts,
    targets: results,
  };
  const output = path.join(outputRoot, 'report.json');
  fs.writeFileSync(output, `${JSON.stringify(report, null, 2)}\n`);
  return { output, report };
}

async function classifyEntries(targets, preprocessor) {
  const uniqueSources = [];
  const sourceIndexByKey = new Map();
  const entrySourceIndexes = targets.map((target) => {
    const key = target.source.toLowerCase();
    let idx = sourceIndexByKey.get(key);
    if (idx === undefined) {
      idx = uniqueSources.length;
      uniqueSources.push(target.source);
      sourceIndexByKey.set(key, idx);
    }
    return idx;
  });
  const classifications = await mapConcurrent(
    uniqueSources,
    Math.min(defaultConcurrency(), Math.max(1, uniqueSources.length)),
    (source) => classifySourceAsync(source, { preprocessor }),
  );
  return targets.map((target, index) => ({
    symbol: target.symbol,
    ...classifications[entrySourceIndexes[index]],
  }));
}

async function main(argv = process.argv.slice(2)) {
  const args = parseArgs(argv);
  if (args.help) {
    usage();
    return;
  }
  const preprocessor = resolvePreprocessor();
  const targets = selectTargets(loadTargetEntries(), args.target);
  const results = await classifyEntries(targets, preprocessor);
  const { output, report } = writeReport(results, preprocessor);
  console.log('OB64 Source Policy');
  console.log('');
  for (const result of results) console.log(`${result.symbol.padEnd(24)} ${result.class}`);
  console.log('');
  for (const name of Object.values(SOURCE_CLASSES)) console.log(`${name.padEnd(10)} ${report.counts[name]}`);
  console.log(`Report: ${output}`);
  if (report.counts.UNKNOWN > 0) process.exitCode = 1;
}

if (require.main === module) {
  main().catch((error) => {
    console.error(`Source policy failed: ${error.message}`);
    process.exitCode = 1;
  });
}

module.exports = { classifyEntries, loadTargetEntries, main, parseArgs, selectTargets, writeReport };
