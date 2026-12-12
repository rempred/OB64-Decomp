'use strict';

const fs = require('fs');
const path = require('path');
const { isDeepStrictEqual } = require('util');
const {
  ROOT,
  ensureDir,
  fail,
  normalizePath,
  sha256Buffer,
  sha256File,
} = require('../phase7_conventional');
const { loadActiveTargetModel } = require('../active_targets');
const { verifyCompilerProfiles } = require('../compiler_profiles');

const PHASE8_MODULE_FILES = Object.freeze([
  'tools/lib/compiler_profiles.js',
  'tools/lib/translation_units.js',
  'tools/lib/phase8/common.js',
  'tools/lib/phase8/assembly.js',
  'tools/lib/phase8/relocations.js',
  'tools/lib/phase8/physical_interface.js',
  'tools/lib/phase8/auxiliary.js',
  'tools/lib/phase8/phase7_objects.js',
  'tools/lib/phase8/worker_pool.js',
  'tools/lib/phase8/compile.js',
  'tools/lib/phase8/proofs.js',
  'tools/lib/phase8/layout_link.js',
  'tools/lib/phase8/verify.js',
]);

const constructionRepresentations = new WeakMap();
const verifiedSourceProofs = new WeakMap();
const elfIndexCache = new WeakMap();

function getElfIndex(elf) {
  let index = elfIndexCache.get(elf);
  if (index) return index;
  const sectionsByName = new Map();
  for (const section of elf.sections || []) {
    if (!section) continue;
    let list = sectionsByName.get(section.name);
    if (!list) { list = []; sectionsByName.set(section.name, list); }
    list.push(section);
  }
  const symbolsByName = new Map();
  const symbolsBySectionIndex = new Map();
  for (const symbol of elf.symbols || []) {
    if (!symbol) continue;
    let byName = symbolsByName.get(symbol.name);
    if (!byName) { byName = []; symbolsByName.set(symbol.name, byName); }
    byName.push(symbol);
    let bySec = symbolsBySectionIndex.get(symbol.sectionIndex);
    if (!bySec) { bySec = []; symbolsBySectionIndex.set(symbol.sectionIndex, bySec); }
    bySec.push(symbol);
  }
  const loadHeadersByPaddr = new Map();
  const loadHeadersByOffset = new Map();
  for (const header of elf.programHeaders || []) {
    if (!header || header.type !== 1) continue;
    let byPaddr = loadHeadersByPaddr.get(header.paddr);
    if (!byPaddr) { byPaddr = []; loadHeadersByPaddr.set(header.paddr, byPaddr); }
    byPaddr.push(header);
    let byOffset = loadHeadersByOffset.get(header.offset);
    if (!byOffset) { byOffset = []; loadHeadersByOffset.set(header.offset, byOffset); }
    byOffset.push(header);
  }
  index = { sectionsByName, symbolsByName, symbolsBySectionIndex, loadHeadersByPaddr, loadHeadersByOffset };
  elfIndexCache.set(elf, index);
  return index;
}

function parseNumber(value, label) {
  if (Number.isInteger(value)) return value;
  if (typeof value === 'string' && /^0x[0-9a-f]+$/i.test(value)) return Number.parseInt(value.slice(2), 16);
  fail(label + ' is not an integer or hexadecimal string');
}

function sameJson(left, right) {
  return JSON.stringify(left) === JSON.stringify(right);
}

function sameCompilerOccurrenceEvidence(left, right) {
  return isDeepStrictEqual(left, right);
}

function safeRelative(relative, label) {
  const normalized = normalizePath(relative);
  if (!normalized || path.isAbsolute(relative) || normalized === '..' || normalized.startsWith('../') || normalized.includes('/../')) {
    fail(label + ' is not a safe relative path: ' + relative);
  }
  return normalized;
}

function resolveRelative(root, relative, label) {
  return path.join(root, ...safeRelative(relative, label).split('/'));
}

function loadPhase8Model() {
  return loadActiveTargetModel();
}

function loadCanonicalBaserom(phase8) {
  if (!phase8 || !phase8.model || !phase8.model.config || !phase8.model.config.rom) {
    fail('canonical baserom model is missing');
  }
  const expected = phase8.model.config.rom;
  if (!Number.isInteger(expected.bytes) || expected.bytes <= 0 || typeof expected.sha256 !== 'string') {
    fail('canonical baserom model is malformed');
  }
  const file = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
  if (!fs.existsSync(file) || !fs.statSync(file).isFile()) fail('canonical normalized baserom is missing: ' + file);
  const bytes = fs.readFileSync(file);
  if (bytes.length !== expected.bytes || sha256Buffer(bytes) !== expected.sha256) fail('canonical normalized baserom identity drift');
  return bytes;
}

function targetTextOwners(target) {
  if (Array.isArray(target.textOwners) && target.textOwners.length > 0) return target.textOwners;
  return [{
    ownerIndex: 0,
    logicalOffset: 0,
    logicalEnd: target.bytes,
    primaryId: target.primaryId,
    rowIndex: target.rowIndex,
    chunkIndex: target.chunkIndex,
    sectionName: target.sectionName,
    symbol: target.symbol,
    originalAssembly: target.originalAssembly,
    originalAssemblySha256: target.originalAssemblySha256,
    romStartNumber: target.romStartNumber,
    romEndNumber: target.romEndNumber,
    vramStartNumber: target.vramStartNumber,
    vramEndNumber: target.vramStartNumber + target.bytes,
    bytes: target.bytes,
    expectedTextSha256: target.expectedTextSha256,
  }];
}

function isInside(candidate, root) {
  const resolvedCandidate = path.resolve(candidate).toLowerCase();
  const resolvedRoot = path.resolve(root).toLowerCase();
  return resolvedCandidate === resolvedRoot || resolvedCandidate.startsWith(resolvedRoot + path.sep);
}

function assertBuildOutputLocation(output) {
  if (isInside(output, ROOT)) fail('Phase 8 build output must remain outside the integration repository');
}

function assertBuildPathSeparation(output, phase7Output) {
  assertBuildOutputLocation(output);
  if (isInside(phase7Output, ROOT)) fail('Phase 7 input must remain outside the integration repository');
  if (path.resolve(output).toLowerCase() === path.resolve(phase7Output).toLowerCase()) fail('Phase 7 and Phase 8 outputs must differ');
}

function assertBuildLocations(output, phase7Output) {
  assertBuildPathSeparation(output, phase7Output);
  for (let current = path.resolve(output); ; current = path.dirname(current)) {
    if (fs.existsSync(current)) {
      const stat = fs.lstatSync(current);
      if (!stat.isDirectory() || stat.isSymbolicLink()) fail('fresh build path is not a regular directory');
    }
    if (path.dirname(current) === current) break;
  }
  if (fs.existsSync(output) && fs.readdirSync(output).length !== 0) fail('Phase 8 build output must be absent or empty');
  ensureDir(output);
}

function verifyCompiler(phase8, compiler) {
  const resolved = path.resolve(compiler);
  if (!fs.existsSync(resolved) || !fs.statSync(resolved).isFile()) fail('KMC compiler is missing: ' + resolved);
  const hash = sha256File(resolved);
  if (hash !== phase8.config.compiler.executableSha256) fail('KMC compiler executable SHA-256 drift');
  return {
    bytes: fs.statSync(resolved).size,
    sha256: hash,
    sourceCommit: phase8.phase6Manifest.compiler.commit,
    sourceTree: phase8.phase6Manifest.compiler.tree,
    target: phase8.phase6Manifest.compiler.target,
    abi: phase8.phase6Manifest.compiler.abi,
    endianness: phase8.phase6Manifest.compiler.endianness,
    isa: phase8.phase6Manifest.compiler.isa,
    compileFlags: phase8.config.compiler.compileFlags,
  };
}

function targetsByChunk(phase8) {
  const result = new Map();
  for (const target of phase8.targets) {
    const tuDataChunks = (target.translationUnit && target.tuMemberIndex === 0)
      ? [
        ...(target.translationUnit.rodataOwners || []).map((owner) => owner.chunkIndex),
        ...(target.translationUnit.dataOwners || []).map((owner) => owner.chunkIndex),
      ]
      : [];
    const chunkIndices = new Set([
      ...targetTextOwners(target).map((owner) => owner.chunkIndex),
      ...(target.auxiliarySections || []).map((auxiliary) => auxiliary.ownerChunkIndex),
      ...tuDataChunks,
    ]);
    for (const chunkIndex of chunkIndices) {
      if (!result.has(chunkIndex)) result.set(chunkIndex, []);
      result.get(chunkIndex).push(target);
    }
  }
  return result;
}

function fileIdentity(output, relative, label) {
  const file = resolveRelative(output, relative, label);
  if (!fs.existsSync(file) || !fs.statSync(file).isFile()) fail(label + ' is missing: ' + file);
  return {
    path: safeRelative(relative, label),
    bytes: fs.statSync(file).size,
    sha256: sha256File(file),
  };
}

function parseJsonOutput(value, label) {
  try {
    return JSON.parse(value);
  } catch (error) {
    fail(label + ' did not emit JSON: ' + error.message);
  }
}

function escapeRegex(value) {
  return value.replace(/[.*+?^$\\{}()|[\]\\]/g, '\\$&');
}

module.exports = {
  PHASE8_MODULE_FILES,
  constructionRepresentations,
  verifiedSourceProofs,
  getElfIndex,
  parseNumber,
  sameJson,
  sameCompilerOccurrenceEvidence,
  safeRelative,
  resolveRelative,
  loadPhase8Model,
  loadCanonicalBaserom,
  targetTextOwners,
  isInside,
  assertBuildOutputLocation,
  assertBuildPathSeparation,
  assertBuildLocations,
  verifyCompiler,
  verifyCompilerProfiles,
  targetsByChunk,
  fileIdentity,
  parseJsonOutput,
  escapeRegex,
};
