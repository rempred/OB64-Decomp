#!/usr/bin/env node
'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const ROOT = path.resolve(__dirname, '..');

const INFORMATIONAL_LIMITATION_REASONS = new Set([
  'callee-without-unique-analyzed-C-provider',
  'unsupported-return-type',
  'unsupported-parameter-type',
  'call-type-analysis-incomplete',
  'indirect-call',
]);

const LIVE_DOC_PATTERNS = [
  'README.md',
  'AGENTS.md',
  'CONTRIBUTING.md',
  'config/README.md',
  'docs/AUDIT.md',
  'docs/INTEGRATION.md',
  'docs/NEXT_STEPS.md',
  'docs/SOURCE_POLICY.md',
  'docs/TOOLCHAIN.md',
  'docs/WORKFLOW.md',
  'docs/research/how-matching-works-20261117.md',
  'docs/Plans/army-record-ownership-program.md',
  'docs/Plans/editor-function-families-20261120.md',
  'docs/Plans/cursors/*.md',
  'docs/subsystems/*.md',
  'tools/total_resolver/AGENTS.md',
];

function gitFiles(patterns) {
  const out = execFileSync('git', ['ls-files', '--', ...patterns], { cwd: ROOT, encoding: 'utf8' });
  return out.split(/\r?\n/).map((line) => line.trim()).filter(Boolean).sort();
}

function parseTrackedJson(relativePath) {
  const fullPath = path.join(ROOT, relativePath);
  const bytes = fs.readFileSync(fullPath);
  const text = bytes.toString('utf8');
  assert.ok(Buffer.from(text, 'utf8').equals(bytes), `${relativePath}: must be valid UTF-8`);
  try {
    return JSON.parse(text);
  } catch (error) {
    throw new Error(`${relativePath}: invalid JSON (${error.message})`);
  }
}

function checkConfigJsonAndSorting() {
  const jsonFiles = gitFiles(['config/*.json', 'config/**/*.json']);
  assert.ok(jsonFiles.length > 0, 'expected tracked JSON files under config/');
  const parsed = new Map();
  for (const rel of jsonFiles) {
    parsed.set(rel, parseTrackedJson(rel));
  }

  // matching-c-compilation-groups.json: collect valid group IDs first for cross-checking
  const groupsDoc = parsed.get('config/matching-c-compilation-groups.json');
  assert.ok(groupsDoc && Array.isArray(groupsDoc.groups),
    'config/matching-c-compilation-groups.json: missing groups array');
  const seenGroups = new Set();
  for (const group of groupsDoc.groups) {
    assert.ok(group.id && !seenGroups.has(group.id), `matching-c-compilation-groups: invalid/duplicate id ${group.id}`);
    seenGroups.add(group.id);
    assert.ok(group.source && fs.existsSync(path.join(ROOT, group.source)),
      `matching-c-compilation-groups: missing source ${group.source}`);
    assert.ok(Array.isArray(group.members) && group.members.length > 0,
      `matching-c-compilation-groups: empty members in ${group.id}`);
  }

  // compiler-profiles.json and ido-5.3-toolchain.json: valid pinned compiler profiles
  const profilesDoc = parsed.get('config/compiler-profiles.json');
  assert.ok(profilesDoc && profilesDoc.profiles && typeof profilesDoc.profiles === 'object',
    'config/compiler-profiles.json: missing profiles map');
  const legacyDoc = parsed.get('config/phase8/matching-c.json');
  const loadedProfiles = require('./lib/compiler_profiles').loadCompilerProfiles(legacyDoc && legacyDoc.compiler, {
    expectedProfile: profilesDoc.profile,
  });

  // translation-units.json: collect valid TU IDs for cross-checking
  const tuDoc = parsed.get('config/translation-units.json');
  assert.ok(tuDoc && (tuDoc.schemaVersion === 1 || tuDoc.schemaVersion === 2) && Array.isArray(tuDoc.units),
    'config/translation-units.json: missing schemaVersion 1 or 2 or units array');
  require('./lib/translation_units').registry(tuDoc, 'us-rev0', loadedProfiles);
  const seenTus = new Set();
  const tuMemberToUnit = new Map();
  const tuSources = new Set();
  for (const unit of tuDoc.units) {
    assert.ok(typeof unit.id === 'string' && /^[a-z][a-z0-9_]{0,63}$/.test(unit.id) && !seenTus.has(unit.id),
      `translation-units: invalid/duplicate id ${unit.id}`);
    seenTus.add(unit.id);
    assert.ok(typeof unit.source === 'string' && fs.existsSync(path.join(ROOT, unit.source)),
      `translation-units: missing source ${unit.source}`);
    const srcKey = unit.source.toLowerCase();
    assert.ok(!tuSources.has(srcKey), `translation-units: duplicate source ${unit.source}`);
    tuSources.add(srcKey);
    if (Object.prototype.hasOwnProperty.call(unit, 'compilerProfile')) {
      assert.ok(typeof unit.compilerProfile === 'string'
        && unit.compilerProfile !== loadedProfiles.defaultProfileId
        && loadedProfiles.profilesById.has(unit.compilerProfile),
      `translation-units: invalid or redundant compilerProfile ${unit.compilerProfile} for ${unit.id}`);
    }
    assert.ok(Array.isArray(unit.members) && unit.members.length >= 2,
      `translation-units: unit ${unit.id} must have at least 2 members`);
    for (const member of unit.members) {
      const sym = typeof member === 'string' ? member : member?.symbol;
      assert.ok(typeof sym === 'string' && sym.length > 0, `translation-units: invalid member in ${unit.id}`);
      const key = sym.toLowerCase();
      assert.ok(!tuMemberToUnit.has(key), `translation-units: duplicate member ${sym}`);
      tuMemberToUnit.set(key, unit);
    }
  }

  // matching-c-targets.json: unique symbols and existing source file or valid compilationGroup
  const targetsDoc = parsed.get('config/matching-c-targets.json');
  assert.ok(targetsDoc && Array.isArray(targetsDoc.targets) && targetsDoc.targets.length > 0,
    'config/matching-c-targets.json: missing targets array');
  const seenSymbols = new Set();
  const seenOwnerSymbols = new Set();
  for (const entry of targetsDoc.targets) {
    assert.ok(typeof entry.symbol === 'string' && entry.symbol.length > 0, 'matching-c-targets: empty symbol');
    if (Object.prototype.hasOwnProperty.call(entry, 'compilerProfile')) {
      assert.ok(!entry.compilationGroup, `matching-c-targets: compilerProfile unsupported on compilationGroup ${entry.symbol}`);
      assert.ok(typeof entry.compilerProfile === 'string'
        && entry.compilerProfile !== loadedProfiles.defaultProfileId
        && loadedProfiles.profilesById.has(entry.compilerProfile),
      `matching-c-targets: invalid or redundant compilerProfile ${entry.compilerProfile} for ${entry.symbol}`);
    }
    const symKey = entry.symbol.toLowerCase();
    assert.ok(!seenSymbols.has(symKey) && !seenOwnerSymbols.has(symKey), `matching-c-targets: duplicate symbol ${entry.symbol}`);
    seenSymbols.add(symKey);
    if (Object.prototype.hasOwnProperty.call(entry, 'ownerSymbol')) {
      assert.ok(!entry.compilationGroup, `matching-c-targets: ownerSymbol unsupported on compilationGroup ${entry.symbol}`);
      assert.ok(typeof entry.ownerSymbol === 'string' && entry.ownerSymbol.length > 0, `matching-c-targets: invalid ownerSymbol for ${entry.symbol}`);
      const ownerKey = entry.ownerSymbol.toLowerCase();
      assert.ok(ownerKey !== symKey, `matching-c-targets: redundant ownerSymbol for ${entry.symbol}`);
      assert.ok(!seenSymbols.has(ownerKey) && !seenOwnerSymbols.has(ownerKey), `matching-c-targets: duplicate or colliding ownerSymbol ${entry.ownerSymbol}`);
      seenOwnerSymbols.add(ownerKey);
    }

    if (entry.compilationGroup) {
      assert.ok(!entry.translationUnit,
        `matching-c-targets: ${entry.symbol} cannot combine compilationGroup and translationUnit`);
      assert.ok(seenGroups.has(entry.compilationGroup),
        `matching-c-targets: unknown compilationGroup ${entry.compilationGroup} for ${entry.symbol}`);
    } else if (entry.translationUnit) {
      assert.ok(seenTus.has(entry.translationUnit),
        `matching-c-targets: unknown translationUnit ${entry.translationUnit} for ${entry.symbol}`);
      const expectedUnit = tuMemberToUnit.get(symKey);
      assert.ok(expectedUnit && expectedUnit.id === entry.translationUnit,
        `matching-c-targets: ${entry.symbol} is not a member of translationUnit ${entry.translationUnit}`);
      assert.strictEqual(entry.source, expectedUnit.source,
        `matching-c-targets: ${entry.symbol} source must match translationUnit ${entry.translationUnit}`);
      assert.ok(typeof entry.source === 'string' && fs.existsSync(path.join(ROOT, entry.source)),
        `matching-c-targets: missing source ${entry.source} for ${entry.symbol}`);
    } else {
      assert.ok(!tuMemberToUnit.has(symKey),
        `matching-c-targets: ${entry.symbol} is listed in translation-units.json without matching translationUnit field`);
      assert.ok(typeof entry.source === 'string' && fs.existsSync(path.join(ROOT, entry.source)),
        `matching-c-targets: missing source ${entry.source} for ${entry.symbol}`);
    }
  }

  for (const unit of tuDoc.units) {
    for (const member of unit.members) {
      const sym = typeof member === 'string' ? member : member.symbol;
      assert.ok(seenSymbols.has(sym.toLowerCase()),
        `translation-units: member ${sym} (${unit.id}) missing from matching-c-targets.json`);
    }
  }

  for (const group of groupsDoc.groups) {
    for (const member of group.members) {
      assert.ok(seenSymbols.has(member.symbol.toLowerCase()),
        `matching-c-compilation-groups: member ${member.symbol} (${group.id}) missing from matching-c-targets.json`);
    }
  }

  // matching-c-linkage.json: valid symbols/targets maps
  const linkageDoc = parsed.get('config/matching-c-linkage.json');
  assert.ok(linkageDoc && linkageDoc.symbols && typeof linkageDoc.symbols === 'object',
    'config/matching-c-linkage.json: missing symbols map');
  assert.ok(linkageDoc.targets && typeof linkageDoc.targets === 'object',
    'config/matching-c-linkage.json: missing targets map');

  // matching-c-multi-owner.json: unique symbols, valid contiguous ownerRows & spans
  const multiOwnerDoc = parsed.get('config/matching-c-multi-owner.json');
  assert.ok(multiOwnerDoc && Array.isArray(multiOwnerDoc.targets),
    'config/matching-c-multi-owner.json: missing targets array');
  const seenMultiOwner = new Set();
  for (const union of multiOwnerDoc.targets) {
    assert.ok(union.symbol && !seenMultiOwner.has(union.symbol),
      `matching-c-multi-owner: invalid/duplicate symbol ${union.symbol}`);
    seenMultiOwner.add(union.symbol);
    assert.ok(Array.isArray(union.ownerRows) && union.ownerRows.length >= 2,
      `matching-c-multi-owner: ${union.symbol} must span at least 2 ownerRows`);
    assert.ok(typeof union.expectedTextSha256 === 'string' && /^[A-F0-9]{64}$/.test(union.expectedTextSha256),
      `matching-c-multi-owner: invalid expectedTextSha256 for ${union.symbol}`);
    for (let i = 1; i < union.ownerRows.length; i += 1) {
      assert.strictEqual(union.ownerRows[i], union.ownerRows[i - 1] + 1,
        `matching-c-multi-owner: non-contiguous ownerRows for ${union.symbol}`);
    }
    const romStart = parseInt(union.romStart, 16);
    const romEnd = parseInt(union.romEndExclusive, 16);
    const vramStart = parseInt(union.vramStart, 16);
    const vramEnd = parseInt(union.vramEndExclusive, 16);
    assert.ok(Number.isFinite(romStart) && Number.isFinite(romEnd) && romEnd > romStart,
      `matching-c-multi-owner: invalid ROM span for ${union.symbol}`);
    assert.ok(Number.isFinite(vramStart) && Number.isFinite(vramEnd) && vramEnd > vramStart,
      `matching-c-multi-owner: invalid VRAM span for ${union.symbol}`);
    assert.strictEqual(romEnd - romStart, vramEnd - vramStart,
      `matching-c-multi-owner: ROM/VRAM span mismatch for ${union.symbol}`);
  }

  // phase7/conventional-build.json: row indices and ROM spans strictly ordered
  const convBuild = parsed.get('config/phase7/conventional-build.json');
  if (convBuild && Array.isArray(convBuild.rows)) {
    let prevRom = -1;
    for (let i = 0; i < convBuild.rows.length; i += 1) {
      const row = convBuild.rows[i];
      assert.strictEqual(row.index, i, `conventional-build.json: row index mismatch at ${i}`);
      const rom = typeof row.romStart === 'string' ? parseInt(row.romStart, 16) : row.romStart;
      if (Number.isFinite(rom)) {
        assert.ok(rom >= prevRom, `conventional-build.json: out-of-order romStart at row ${i}`);
        prevRom = rom;
      }
    }
  }

  // c-interface-exceptions.json: permanent empty exception list
  const exceptionsDoc = parsed.get('config/c-interface-exceptions.json');
  assert.strictEqual(exceptionsDoc.phase, 'permanent',
    'config/c-interface-exceptions.json: phase must remain permanent');
  assert.ok(Array.isArray(exceptionsDoc.exceptions) && exceptionsDoc.exceptions.length === 0,
    'config/c-interface-exceptions.json: exceptions list must remain empty');

  // c-interface-retail-calls.json: ROM-proven omitted-argument retail call contracts
  const retailCallsDoc = parsed.get('config/c-interface-retail-calls.json');
  assert.ok(retailCallsDoc, 'config/c-interface-retail-calls.json: missing config');
  require('./lib/c_interface_retail_calls').validateConfigShape(retailCallsDoc);

  // c-interface-baseline.json: strict structure, zero findings, no informational bloat
  const baselineDoc = parsed.get('config/c-interface-baseline.json');
  assert.strictEqual(baselineDoc.schemaVersion, 1, 'config/c-interface-baseline.json: expected schemaVersion 1');
  assert.strictEqual(baselineDoc.purpose, 'reviewed-existing-interface-debt',
    'config/c-interface-baseline.json: unexpected purpose');
  assert.ok(Array.isArray(baselineDoc.findings) && baselineDoc.findings.length === 0,
    'config/c-interface-baseline.json: findings must remain empty');
  assert.ok(Array.isArray(baselineDoc.producers) && Array.isArray(baselineDoc.limitations),
    'config/c-interface-baseline.json: missing producers or limitations');
  const seenProducers = new Set();
  for (const prod of baselineDoc.producers) {
    assert.ok(prod.source && !seenProducers.has(prod.source),
      `config/c-interface-baseline.json: invalid/duplicate producer ${prod.source}`);
    seenProducers.add(prod.source);
  }
  const informational = baselineDoc.limitations.filter((lim) => INFORMATIONAL_LIMITATION_REASONS.has(lim.reason));
  assert.strictEqual(informational.length, 0,
    `config/c-interface-baseline.json: found ${informational.length} retired informational limitation entries`);

  return { jsonCount: jsonFiles.length, targetCount: targetsDoc.targets.length };
}

function checkNoTrackedBinaries() {
  const forbidden = gitFiles(['*.z64', '*.n64', '*.v64', '*.o', '*.elf']);
  assert.strictEqual(forbidden.length, 0,
    `Forbidden binary artifact(s) tracked in git: ${forbidden.join(', ')}`);
}

function checkLiveDocLinks() {
  const mdFiles = gitFiles(LIVE_DOC_PATTERNS);
  assert.ok(mdFiles.length > 0, 'expected live markdown files to check');
  const trackedSet = new Set(gitFiles(['.']));
  const trackedDirs = new Set();
  for (const file of trackedSet) {
    let dir = path.posix.dirname(file);
    while (dir && dir !== '.' && !trackedDirs.has(dir)) {
      trackedDirs.add(dir);
      dir = path.posix.dirname(dir);
    }
  }
  const linkRe = /\[([^\]]*)\]\(([^)\s]+)(?:\s+"[^"]*")?\)/g;
  const broken = [];

  for (const rel of mdFiles) {
    const full = path.join(ROOT, rel);
    const dir = path.dirname(full);
    const text = fs.readFileSync(full, 'utf8');
    // Ignore fenced code blocks and inline code spans
    const stripped = text.replace(/```[\s\S]*?```/g, '').replace(/`[^`\n]+`/g, '');
    let match;
    while ((match = linkRe.exec(stripped)) !== null) {
      const target = match[2];
      if (/^(?:https?:|mailto:|file:|codex:|#)/.test(target)) continue;
      const [filePart] = target.split('#');
      if (!filePart) continue;
      let decoded;
      try {
        decoded = decodeURIComponent(filePart);
      } catch {
        decoded = filePart;
      }
      const resolved = path.resolve(dir, decoded);
      const repoRel = path.relative(ROOT, resolved).replace(/\\/g, '/').replace(/\/+$/, '');
      // Gitignored local build/scratch outputs do not exist in a clean CI checkout.
      if (repoRel === 'build' || repoRel.startsWith('build/')) continue;
      if (!trackedSet.has(repoRel) && !trackedDirs.has(repoRel)) {
        broken.push(`${rel} -> ${target}`);
      }
    }
  }

  assert.strictEqual(broken.length, 0,
    `Broken relative markdown links in live docs:\n  ${broken.join('\n  ')}`);
  return { docCount: mdFiles.length };
}

const MAX_AGENTS_MD_BYTES = 20000;

function checkAgentsBudget() {
  const fullPath = path.join(ROOT, 'AGENTS.md');
  const bytes = fs.statSync(fullPath).size;
  assert.ok(bytes > 0 && bytes <= MAX_AGENTS_MD_BYTES,
    `AGENTS.md is ${bytes} bytes (limit ${MAX_AGENTS_MD_BYTES} bytes to avoid agent context truncation)`);
  return { agentsMdBytes: bytes };
}

const LOCAL_USER_PATH_RE = new RegExp(
  '(?:[A-Za-z]:[/\\\\]+Us' + 'ers[/\\\\]+[A-Za-z0-9._-]+|Us' + 'ers[/\\\\]+J' + 'oe\\b|OgreBattle' + 'l64)',
  'i',
);
const BINARY_EXT_RE = /\.(?:srcbin|bin|png|jpg|jpeg|gif|ico|zip|gz|xz|z64|n64|v64|o|elf|exe|dll|pdf)$/i;

function checkNoLocalUserPaths() {
  const tracked = gitFiles(['.']);
  const hits = [];
  for (const rel of tracked) {
    if (BINARY_EXT_RE.test(rel)) continue;
    const text = fs.readFileSync(path.join(ROOT, rel), 'utf8');
    if (LOCAL_USER_PATH_RE.test(text)) {
      const lines = text.split(/\r?\n/);
      for (let i = 0; i < lines.length; i += 1) {
        if (LOCAL_USER_PATH_RE.test(lines[i])) {
          hits.push(`${rel}:${i + 1}`);
          if (hits.length >= 25) break;
        }
      }
      if (hits.length >= 25) break;
    }
  }
  assert.strictEqual(hits.length, 0,
    `Hardcoded local user path(s) found in tracked files:\n  ${hits.join('\n  ')}`);
  return { trackedFilesScanned: tracked.length };
}

function main() {
  const configResult = checkConfigJsonAndSorting();
  checkNoTrackedBinaries();
  const docResult = checkLiveDocLinks();
  const agentsResult = checkAgentsBudget();
  const hygieneResult = checkNoLocalUserPaths();
  require('./progress').checkReadme();
  console.log(JSON.stringify({
    status: 'pass',
    configJsonFiles: configResult.jsonCount,
    matchingTargets: configResult.targetCount,
    liveDocsChecked: docResult.docCount,
    agentsMdBytes: agentsResult.agentsMdBytes,
    trackedForbiddenBinaries: 0,
    trackedLocalUserPaths: 0,
    trackedFilesScanned: hygieneResult.trackedFilesScanned,
    brokenLiveDocLinks: 0,
  }));
}

if (require.main === module) {
  try {
    main();
  } catch (error) {
    console.error(error && error.message ? error.message : String(error));
    process.exitCode = 1;
  }
}

module.exports = {
  checkConfigJsonAndSorting,
  checkNoTrackedBinaries,
  checkLiveDocLinks,
  checkNoLocalUserPaths,
  main,
};
