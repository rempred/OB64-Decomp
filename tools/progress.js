#!/usr/bin/env node
'use strict';

const fs = require('fs');
const path = require('path');
const { loadAcceptedModel } = require('./lib/phase7_conventional');

const ROOT = path.resolve(__dirname, '..');
const README_PATH = path.join(ROOT, 'README.md');
const DISCORD_LIMIT = 2000;
const START_MARKER = '<!-- PROGRESS:START -->';
const END_MARKER = '<!-- PROGRESS:END -->';

const LABELS = {
  'early-boot-linear': 'Boot / OS / Core Lib',
  'boot-resource-loader-0003f1b0': 'Boot Res Loader',
  'cold-boot-loader-00040e80': 'Resident Core Engine',
  'cold-boot-loader-00071280': 'Cold Boot 071280',
  'cold-boot-loader-00079730': 'Cold Boot 079730',
  'loader-dma-00087200': 'Loader / DMA 087200',
  'cold-boot-loader-0023a3a0': 'Cold Boot 23A3A0',
  'cold-boot-loader-0023b220': 'Cold Boot 23B220',
  'cold-boot-loader-002447a0': 'Cold Boot 2447A0',
  'resource-loader-00213b10': 'Battle Engine 213B10',
  'resource-loader-0022a280': 'Battle Engine 22A280',
  'resource-dispatcher-00286bd0': 'Dispatcher 286BD0',
  'loader-dma-0029a4c0': 'Loader / DMA 29A4C0',
  'resource-dispatcher-002a8d20': 'Dispatcher 2A8D20',
  'resource-dispatcher-002ae3c0': 'Dispatcher 2AE3C0',
  'ovl18-table-loader-001c3300': 'Ovl18 Table 1C3300',
  'ovl18-table-loader-001c9050': 'Ovl18 Table 1C9050',
};

function labelFor(key) {
  if (LABELS[key]) return LABELS[key];
  const sc = key.match(/^scenario-loader-([0-9a-f]{8})$/);
  if (sc) return `Scenario ${sc[1].slice(2).toUpperCase()}`;
  return key;
}

function fmtSize(bytes) {
  if (bytes < 1024) return `${bytes} B`;
  const kib = bytes / 1024;
  return kib >= 100 ? `${Math.round(kib)}K` : `${kib.toFixed(1)}K`;
}

function readJson(rel) {
  return JSON.parse(fs.readFileSync(path.join(ROOT, rel), 'utf8'));
}

function computeProgress() {
  const model = loadAcceptedModel();
  const targets = readJson('config/matching-c-targets.json').targets || [];
  const multiEntries = readJson('config/matching-c-multi-owner.json').targets || [];
  const multiBySym = new Map(multiEntries.map((t) => [t.symbol, t]));
  const groups = readJson('config/matching-c-compilation-groups.json').groups || [];
  const cuts = readJson('config/phase7/conventional-build.json').retainedPaddingCuts || [];
  const logicalBodies = readJson('config/logical-functions.json').bodies || [];

  const cutById = new Map(cuts.map((c) => [c.id, c]));
  const rowByIndex = new Map(model.rows.map((r) => [r.index, r]));
  const rowByName = new Map();
  const rowByRom = new Map();
  const bodyBySym = new Map();
  for (const r of model.rows) {
    if (r.part && r.part.name) rowByName.set(r.part.name.toLowerCase(), r.index);
    rowByRom.set(r.romStart, r.index);
  }
  for (const c of cuts) {
    for (const cf of c.compilerFunctions || []) rowByName.set(cf.symbol.toLowerCase(), c.rowIndex);
  }
  for (const g of groups) {
    for (const mem of g.members || []) rowByName.set(mem.symbol.toLowerCase(), mem.ownerRowIndex);
  }
  for (const b of logicalBodies) {
    bodyBySym.set(b.symbol.toLowerCase(), b);
    for (const alias of b.aliases || []) bodyBySym.set(alias.toLowerCase(), b);
  }

  const matchedSlices = new Set();
  const addRowBodySlices = (rowIndex) => {
    const r = rowByIndex.get(rowIndex);
    if (!r) return;
    for (const s of r.slices) {
      if (s.executable && !s.retainedPaddingId) matchedSlices.add(s.sectionName);
    }
  };
  for (const t of targets) {
    const ownerKey = t.ownerSymbol || t.symbol;
    const mo = multiBySym.get(ownerKey);
    if (mo) {
      if (Array.isArray(mo.ownerSlices)) {
        for (const sec of mo.ownerSlices) matchedSlices.add(sec);
      } else {
        for (const idx of mo.ownerRows) addRowBodySlices(idx);
      }
      continue;
    }
    const byName = rowByName.get(ownerKey.toLowerCase());
    if (byName !== undefined) {
      addRowBodySlices(byName);
      continue;
    }
    const body = bodyBySym.get(ownerKey.toLowerCase());
    if (body && Array.isArray(body.fragments) && body.fragments.length === 1) {
      matchedSlices.add(body.fragments[0].sectionName);
      continue;
    }
    const fm = ownerKey.match(/^func_([0-9a-fA-F]{8})$/);
    if (fm && rowByRom.has(parseInt(fm[1], 16))) {
      addRowBodySlices(rowByRom.get(parseInt(fm[1], 16)));
      continue;
    }
    throw new Error(`progress: unresolved active target ${t.symbol}`);
  }

  const subs = new Map();
  let totalBytes = 0;
  let matchedBytes = 0;
  for (const r of model.rows) {
    for (const s of r.slices) {
      if (!s.executable) continue;
      if (s.retainedPaddingId && cutById.get(s.retainedPaddingId)?.retainedKind !== 'original-asm-tail') continue;
      const key = s.placementKind === 'overlay'
        ? `ovl_${String(s.overlayDescriptorId).padStart(2, '0')}`
        : (s.loadSlabId || s.placementKind);
      let entry = subs.get(key);
      if (!entry) {
        entry = { key, label: labelFor(key), matchedBytes: 0, totalBytes: 0 };
        subs.set(key, entry);
      }
      entry.totalBytes += s.bytes;
      totalBytes += s.bytes;
      if (matchedSlices.has(s.sectionName)) {
        entry.matchedBytes += s.bytes;
        matchedBytes += s.bytes;
      }
    }
  }

  const modules = [...subs.values()].map((m) => ({
    ...m,
    pct: m.totalBytes > 0 ? (m.matchedBytes / m.totalBytes) * 100 : 0,
    complete: m.matchedBytes === m.totalBytes && m.totalBytes > 0,
  }));
  modules.sort((a, b) => {
    if (a.complete !== b.complete) return a.complete ? -1 : 1;
    const dp = b.pct - a.pct;
    if (Math.abs(dp) > 1e-9) return dp;
    if (b.totalBytes !== a.totalBytes) return b.totalBytes - a.totalBytes;
    return a.key < b.key ? -1 : 1;
  });

  return {
    matchedFunctions: targets.length,
    matchedBytes,
    totalBytes,
    pct: totalBytes > 0 ? (matchedBytes / totalBytes) * 100 : 0,
    completeModules: modules.filter((m) => m.complete).length,
    totalModules: modules.length,
    modules,
  };
}

function fmtPct(m) {
  if (m.complete) return '100%';
  return `${Math.min(99.9, m.pct).toFixed(1)}%`;
}

function formatDiscord(p) {
  const width = 20;
  const filled = Math.round((p.pct / 100) * width);
  const bar = '█'.repeat(filled) + '░'.repeat(width - filled);
  const mib = (b) => (b / (1024 * 1024)).toFixed(2);
  const overallPct = p.matchedBytes === p.totalBytes && p.totalBytes > 0
    ? '100.0%'
    : `${Math.min(99.9, p.pct).toFixed(1)}%`;
  const header = `**OB64 Decomp Progress**\n`
    + `\`[${bar}]\` **${overallPct}** (${mib(p.matchedBytes)}/${mib(p.totalBytes)} MiB) · **${p.matchedFunctions.toLocaleString('en-US')}** matched functions · **${p.completeModules}/${p.totalModules}** modules at 100%`;

  const lines = p.modules.map((m) => {
    const mark = m.complete ? '✅' : '  ';
    return `${mark} ${m.label.padEnd(20)} ${fmtPct(m).padStart(5)} ${fmtSize(m.totalBytes).padStart(5)}`;
  });
  const text = `${header}\n\`\`\`\n${lines.join('\n')}\n\`\`\`\n`;
  if (text.length >= DISCORD_LIMIT) {
    throw new Error(`progress: Discord output length ${text.length} exceeds ${DISCORD_LIMIT} chars`);
  }
  return text;
}

function replaceReadmeBlock(readmeText, block) {
  const start = readmeText.indexOf(START_MARKER);
  const end = readmeText.indexOf(END_MARKER);
  if (start < 0 || end < 0 || end < start) {
    throw new Error(`progress: README.md missing ${START_MARKER} ... ${END_MARKER} markers`);
  }
  const eol = readmeText.includes('\r\n') ? '\r\n' : '\n';
  const normalizedBlock = `${START_MARKER}\n${block.trimEnd()}\n${END_MARKER}`.replace(/\n/g, eol);
  return readmeText.slice(0, start) + normalizedBlock + readmeText.slice(end + END_MARKER.length);
}

function updateReadme(readmePath = README_PATH) {
  const current = fs.readFileSync(readmePath, 'utf8');
  const next = replaceReadmeBlock(current, formatDiscord(computeProgress()));
  if (next !== current) fs.writeFileSync(readmePath, next, 'utf8');
  return next !== current;
}

function checkReadme(readmePath = README_PATH) {
  const current = fs.readFileSync(readmePath, 'utf8');
  const expected = replaceReadmeBlock(current, formatDiscord(computeProgress()));
  if (current !== expected) {
    throw new Error('README.md progress block is out of date; run `node tools/progress.js --update-readme`');
  }
}

function writeDiscordFile(filePath = path.join(ROOT, 'build', 'current', 'discord-progress.txt')) {
  const text = formatDiscord(computeProgress());
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, text, 'utf8');
  return text;
}

function main(argv = process.argv.slice(2)) {
  if (argv.includes('--help') || argv.includes('-h')) {
    console.log('Usage: node tools/progress.js [--json] [--write <file>] [--update-readme] [--check-readme]');
    return;
  }
  if (argv.includes('--update-readme')) {
    const changed = updateReadme();
    console.log(changed ? 'Updated README.md progress block.' : 'README.md progress block already up to date.');
    return;
  }
  if (argv.includes('--check-readme')) {
    checkReadme();
    console.log('README.md progress block is up to date.');
    return;
  }
  const writeIdx = argv.indexOf('--write');
  if (writeIdx >= 0) {
    const outPath = argv[writeIdx + 1];
    if (!outPath || outPath.startsWith('--')) throw new Error('missing path after --write');
    writeDiscordFile(path.resolve(outPath));
    return;
  }
  const progress = computeProgress();
  if (argv.includes('--json')) {
    console.log(JSON.stringify(progress, null, 2));
    return;
  }
  process.stdout.write(formatDiscord(progress));
}

if (require.main === module) {
  try {
    main();
  } catch (err) {
    console.error(err.message);
    process.exitCode = 1;
  }
}

module.exports = { computeProgress, formatDiscord, replaceReadmeBlock, updateReadme, checkReadme, writeDiscordFile };
