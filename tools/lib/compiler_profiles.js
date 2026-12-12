'use strict';

const fs = require('fs');
const os = require('os');
const path = require('path');
const {
  ROOT,
  elfSectionBytes,
  fail,
  hex,
  normalizePath,
  parseElf32BigEndian,
  readJson,
  run,
  sha256Buffer,
  sha256File,
} = require('./phase7_conventional');
const { runAsync } = require('./parallel');
const inputSet = require('./matching/input_set');

const DEFAULT_PROFILE_ID = 'kmc-o2';
const COMPILER_PROFILES_CONFIG_PATH = path.join(ROOT, 'config', 'compiler-profiles.json');
const IDO_53_TOOLCHAIN_PATH = path.join(ROOT, 'config', 'ido-5.3-toolchain.json');
const SHA256 = /^[0-9A-F]{64}$/;
const SAFE_PROFILE_ID = /^[a-z0-9][a-z0-9.-]{1,47}$/;
const IDO_FORBIDDEN_FINAL_SECTIONS = Object.freeze(['.mdebug', '.options', '.reginfo', '.pdr', '.comment', '.note']);
const IDO_FORBIDDEN_DATA_SECTIONS = Object.freeze(['.data', '.bss', '.sdata', '.sbss', '.lit4', '.lit8']);

function sameJson(left, right) {
  return JSON.stringify(left) === JSON.stringify(right);
}

function exactKeys(value, expected) {
  return Boolean(
    value
    && typeof value === 'object'
    && !Array.isArray(value)
    && sameJson(Object.keys(value).sort(), [...expected].sort()),
  );
}

function safeRelative(relative, label) {
  if (typeof relative !== 'string') fail(`${label} is not a path`);
  const normalized = normalizePath(relative);
  if (!normalized || path.isAbsolute(relative) || normalized === '..'
      || normalized.startsWith('../') || normalized.includes('/../')) {
    fail(`${label} is not a safe relative path: ${relative}`);
  }
  return normalized;
}

function isRegularFile(file) {
  if (!fs.existsSync(file)) return false;
  const stat = fs.lstatSync(file);
  return stat.isFile() && !stat.isSymbolicLink();
}

function validateIdoManifest(manifest, expectedProfile, label) {
  if (!exactKeys(manifest, [
    'schemaVersion',
    'id',
    'kind',
    'sourceProject',
    'releaseTag',
    'releaseArchiveSha256',
    'localRoot',
    'driver',
    'requiredFiles',
    'objcopy',
    'note',
  ])
      || manifest.schemaVersion !== 1
      || typeof manifest.id !== 'string' || !manifest.id
      || manifest.kind !== 'sgi-ido-static-recomp'
      || typeof manifest.sourceProject !== 'string' || !manifest.sourceProject
      || typeof manifest.releaseTag !== 'string' || !manifest.releaseTag
      || typeof manifest.releaseArchiveSha256 !== 'string' || !SHA256.test(manifest.releaseArchiveSha256)
      || typeof manifest.localRoot !== 'string'
      || typeof manifest.note !== 'string' || !manifest.note
      || !Array.isArray(manifest.requiredFiles) || manifest.requiredFiles.length === 0) {
    fail(`${label} schema drift`);
  }
  const localRoot = safeRelative(manifest.localRoot, `${label} localRoot`);
  const validateFileRec = (rec, recLabel, allowOutsideLocalRoot = false) => {
    if (!rec || typeof rec !== 'object' || Array.isArray(rec)
        || typeof rec.path !== 'string'
        || !Number.isInteger(rec.bytes) || rec.bytes <= 0
        || typeof rec.sha256 !== 'string' || !SHA256.test(rec.sha256)) {
      fail(`${recLabel} identity is malformed`);
    }
    const rel = safeRelative(rec.path, recLabel);
    if (!allowOutsideLocalRoot && !rel.startsWith(localRoot + '/')) {
      fail(`${recLabel} escapes localRoot: ${rel}`);
    }
    return { path: rel, bytes: rec.bytes, sha256: rec.sha256 };
  };
  if (!exactKeys(manifest.driver, ['path', 'bytes', 'sha256'])) fail(`${label} driver schema drift`);
  const driver = validateFileRec(manifest.driver, `${label} driver`);
  if (driver.sha256 !== expectedProfile.executableSha256) {
    fail(`${label} driver SHA-256 does not match compiler profile`);
  }
  if (!exactKeys(manifest.objcopy, ['path', 'bytes', 'sha256', 'version'])
      || typeof manifest.objcopy.version !== 'string' || !manifest.objcopy.version) {
    fail(`${label} objcopy schema drift`);
  }
  const objcopy = {
    ...validateFileRec(manifest.objcopy, `${label} objcopy`, true),
    version: manifest.objcopy.version,
  };
  if (objcopy.sha256 !== expectedProfile.objcopySha256) {
    fail(`${label} objcopy SHA-256 does not match compiler profile`);
  }
  const seen = new Set();
  const requiredFiles = manifest.requiredFiles.map((entry, idx) => {
    if (!exactKeys(entry, ['path', 'bytes', 'sha256'])) fail(`${label} requiredFiles[${idx}] schema drift`);
    const rec = validateFileRec(entry, `${label} requiredFiles[${idx}]`);
    if (seen.has(rec.path)) fail(`${label} duplicate required file: ${rec.path}`);
    seen.add(rec.path);
    return rec;
  });
  if (!requiredFiles.some((rec) => rec.path === driver.path && rec.bytes === driver.bytes && rec.sha256 === driver.sha256)) {
    fail(`${label} driver must be pinned in requiredFiles`);
  }
  return {
    ...manifest,
    localRoot,
    driver,
    requiredFiles,
    objcopy,
  };
}

function loadCompilerProfiles(legacyCompiler, options = {}) {
  const inputs = options.inputs;
  const expectedProfile = options.expectedProfile || 'us-rev0';
  const configPath = options.configPath || COMPILER_PROFILES_CONFIG_PATH;
  const readJsonFile = (file) => readJson(file, inputs);
  const hashFile = (file) => sha256File(file, inputs);
  const readPath = (file) => inputSet.resolve(inputs, file);

  if (!fs.existsSync(readPath(configPath))) fail('compiler profiles configuration is missing');
  const rawConfig = readJsonFile(configPath);
  if (!exactKeys(rawConfig, ['schemaVersion', 'profile', 'defaultProfile', 'profiles'])
      || rawConfig.schemaVersion !== 1
      || rawConfig.profile !== expectedProfile
      || rawConfig.defaultProfile !== DEFAULT_PROFILE_ID
      || !rawConfig.profiles || typeof rawConfig.profiles !== 'object' || Array.isArray(rawConfig.profiles)) {
    fail('compiler profiles configuration schema or profile drift');
  }

  const profilesById = new Map();
  const manifestByProfileId = new Map();
  const manifestIdentities = new Map();

  for (const [id, spec] of Object.entries(rawConfig.profiles)) {
    if (!SAFE_PROFILE_ID.test(id) || !spec || typeof spec !== 'object' || Array.isArray(spec)) {
      fail(`compiler profile entry is malformed: ${id}`);
    }
    if (spec.pipeline === 'kmc-cc1-as') {
      if (!exactKeys(spec, ['pipeline', 'manifest', 'manifestSha256', 'executableSha256', 'compileFlags'])
          || typeof spec.manifest !== 'string'
          || typeof spec.manifestSha256 !== 'string' || !SHA256.test(spec.manifestSha256)
          || typeof spec.executableSha256 !== 'string' || !SHA256.test(spec.executableSha256)
          || !Array.isArray(spec.compileFlags) || spec.compileFlags.length === 0
          || spec.compileFlags.some((flag) => typeof flag !== 'string' || !flag)) {
        fail(`KMC compiler profile schema drift: ${id}`);
      }
      if (legacyCompiler && (
        spec.manifest !== legacyCompiler.manifest
        || spec.manifestSha256 !== legacyCompiler.manifestSha256
        || spec.executableSha256 !== legacyCompiler.executableSha256
      )) {
        fail(`KMC compiler profile does not match accepted compiler contract: ${id}`);
      }
      if (id === DEFAULT_PROFILE_ID && legacyCompiler && !sameJson(spec.compileFlags, legacyCompiler.compileFlags)) {
        fail('default kmc-o2 compiler profile flags differ from accepted compiler contract');
      }
      profilesById.set(id, Object.freeze({
        id,
        pipeline: spec.pipeline,
        manifest: safeRelative(spec.manifest, `compiler profile ${id} manifest`),
        manifestSha256: spec.manifestSha256,
        executableSha256: spec.executableSha256,
        compileFlags: Object.freeze([...spec.compileFlags]),
      }));
    } else if (spec.pipeline === 'ido-direct-object') {
      if (!exactKeys(spec, [
        'pipeline',
        'manifest',
        'manifestSha256',
        'executableSha256',
        'objcopySha256',
        'compileFlags',
        'inputLineEndings',
      ])
          || typeof spec.manifest !== 'string'
          || typeof spec.manifestSha256 !== 'string' || !SHA256.test(spec.manifestSha256)
          || typeof spec.executableSha256 !== 'string' || !SHA256.test(spec.executableSha256)
          || typeof spec.objcopySha256 !== 'string' || !SHA256.test(spec.objcopySha256)
          || !Array.isArray(spec.compileFlags) || spec.compileFlags.length === 0
          || spec.compileFlags.some((flag) => typeof flag !== 'string' || !flag)
          || !spec.compileFlags.includes('-c')
          || !spec.compileFlags.includes('-non_shared')
          || spec.inputLineEndings !== 'lf') {
        fail(`IDO compiler profile schema drift: ${id}`);
      }
      const gIndex = spec.compileFlags.indexOf('-G');
      if (gIndex < 0 || spec.compileFlags[gIndex + 1] !== '0') {
        fail(`IDO compiler profile must enforce -G 0: ${id}`);
      }
      const manifestRel = safeRelative(spec.manifest, `compiler profile ${id} manifest`);
      const manifestAbs = path.join(ROOT, ...manifestRel.split('/'));
      if (!fs.existsSync(readPath(manifestAbs)) || hashFile(manifestAbs) !== spec.manifestSha256) {
        fail(`IDO compiler profile manifest drift: ${id}`);
      }
      const parsedManifest = validateIdoManifest(readJsonFile(manifestAbs), spec, `IDO manifest ${id}`);
      manifestByProfileId.set(id, Object.freeze(parsedManifest));
      manifestIdentities.set(manifestRel, {
        path: manifestRel,
        bytes: fs.statSync(readPath(manifestAbs)).size,
        sha256: spec.manifestSha256,
      });
      profilesById.set(id, Object.freeze({
        id,
        pipeline: spec.pipeline,
        manifest: manifestRel,
        manifestSha256: spec.manifestSha256,
        executableSha256: spec.executableSha256,
        objcopySha256: spec.objcopySha256,
        compileFlags: Object.freeze([...spec.compileFlags]),
        inputLineEndings: spec.inputLineEndings,
      }));
    } else {
      fail(`unsupported compiler profile pipeline: ${id}`);
    }
  }

  if (!profilesById.has(DEFAULT_PROFILE_ID)) {
    fail(`compiler profiles configuration is missing default profile ${DEFAULT_PROFILE_ID}`);
  }

  const configRel = normalizePath(path.relative(ROOT, configPath));
  const configIdentity = {
    path: configRel,
    bytes: fs.statSync(readPath(configPath)).size,
    sha256: hashFile(configPath),
  };

  return {
    config: rawConfig,
    configIdentity,
    defaultProfileId: DEFAULT_PROFILE_ID,
    profilesById,
    manifestByProfileId,
    manifestIdentities: [...manifestIdentities.values()].sort((a, b) => a.path.localeCompare(b.path)),
  };
}

function targetCompilerProfileId(target) {
  return (target && typeof target.compilerProfileId === 'string' && target.compilerProfileId)
    || (target && target.compilerProfile && target.compilerProfile.id)
    || DEFAULT_PROFILE_ID;
}

function targetCompilerProfile(target, phase8 = null) {
  if (target && target.compilerProfile && typeof target.compilerProfile === 'object') {
    return target.compilerProfile;
  }
  const id = targetCompilerProfileId(target);
  if (phase8 && phase8.compilerProfiles && phase8.compilerProfiles.profilesById
      && phase8.compilerProfiles.profilesById.has(id)) {
    return phase8.compilerProfiles.profilesById.get(id);
  }
  if (id === DEFAULT_PROFILE_ID && phase8 && phase8.config && phase8.config.compiler) {
    return {
      id: DEFAULT_PROFILE_ID,
      pipeline: 'kmc-cc1-as',
      manifest: phase8.config.compiler.manifest,
      manifestSha256: phase8.config.compiler.manifestSha256,
      executableSha256: phase8.config.compiler.executableSha256,
      compileFlags: phase8.config.compiler.compileFlags,
    };
  }
  fail(`unknown compiler profile for target ${target && target.symbol}: ${id}`);
}

function isDirectObjectProfile(profileOrTarget, phase8 = null) {
  if (!profileOrTarget) return false;
  if (typeof profileOrTarget.pipeline === 'string') {
    return profileOrTarget.pipeline === 'ido-direct-object';
  }
  return targetCompilerProfile(profileOrTarget, phase8).pipeline === 'ido-direct-object';
}

function usedCompilerProfileIds(phase8) {
  const ids = new Set([DEFAULT_PROFILE_ID]);
  for (const target of (phase8 && phase8.targets) || []) {
    ids.add(targetCompilerProfileId(target));
  }
  return [...ids].sort();
}

function verifyIdoManifestFiles(idoManifest, label) {
  const verifiedFiles = [];
  for (const record of idoManifest.requiredFiles) {
    const abs = path.join(ROOT, ...record.path.split('/'));
    if (!isRegularFile(abs)) fail(`${label} required file is missing: ${record.path}`);
    const bytes = fs.statSync(abs).size;
    const sha256 = sha256File(abs);
    if (bytes !== record.bytes || sha256 !== record.sha256) {
      fail(`${label} required file identity drift: ${record.path}`);
    }
    verifiedFiles.push({ path: record.path, bytes, sha256 });
  }
  const objcopyAbs = path.join(ROOT, ...idoManifest.objcopy.path.split('/'));
  if (!isRegularFile(objcopyAbs)) fail(`${label} objcopy is missing: ${idoManifest.objcopy.path}`);
  const objcopyBytes = fs.statSync(objcopyAbs).size;
  const objcopySha256 = sha256File(objcopyAbs);
  if (objcopyBytes !== idoManifest.objcopy.bytes || objcopySha256 !== idoManifest.objcopy.sha256) {
    fail(`${label} objcopy identity drift: ${idoManifest.objcopy.path}`);
  }
  return {
    id: idoManifest.id,
    kind: idoManifest.kind,
    releaseTag: idoManifest.releaseTag,
    releaseArchiveSha256: idoManifest.releaseArchiveSha256,
    driver: { ...idoManifest.driver },
    objcopy: { ...idoManifest.objcopy },
    requiredFilesCount: verifiedFiles.length,
    requiredFilesSha256: sha256Buffer(Buffer.from(JSON.stringify(verifiedFiles))),
  };
}

function verifyCompilerProfiles(phase8, kmcCompilerPath, options = {}) {
  const registry = phase8 && phase8.compilerProfiles;
  if (!registry || !(registry.profilesById instanceof Map)) {
    fail('compiler profiles registry is missing from Phase 8 model');
  }
  const kmcResolved = path.resolve(kmcCompilerPath);
  if (!isRegularFile(kmcResolved)) fail('KMC compiler is missing: ' + kmcResolved);
  const kmcBytes = fs.statSync(kmcResolved).size;
  const kmcSha256 = sha256File(kmcResolved);
  const defaultProfile = registry.profilesById.get(DEFAULT_PROFILE_ID);
  if (!defaultProfile || kmcSha256 !== defaultProfile.executableSha256) {
    fail('KMC compiler executable SHA-256 drift');
  }

  const profileIds = options.verifyAll === true
    ? [...registry.profilesById.keys()].sort()
    : usedCompilerProfileIds(phase8);

  const verified = {};
  for (const id of profileIds) {
    const profile = registry.profilesById.get(id);
    if (!profile) fail(`unknown compiler profile: ${id}`);
    if (profile.pipeline === 'kmc-cc1-as') {
      if (kmcSha256 !== profile.executableSha256) fail(`KMC compiler profile SHA-256 drift: ${id}`);
      verified[id] = {
        id: profile.id,
        pipeline: profile.pipeline,
        manifestPath: profile.manifest,
        manifestSha256: profile.manifestSha256,
        bytes: kmcBytes,
        sha256: kmcSha256,
        sourceCommit: phase8.phase6Manifest.compiler.commit,
        sourceTree: phase8.phase6Manifest.compiler.tree,
        target: phase8.phase6Manifest.compiler.target,
        abi: phase8.phase6Manifest.compiler.abi,
        endianness: phase8.phase6Manifest.compiler.endianness,
        isa: phase8.phase6Manifest.compiler.isa,
        compileFlags: [...profile.compileFlags],
      };
    } else if (profile.pipeline === 'ido-direct-object') {
      const idoManifest = registry.manifestByProfileId.get(id);
      if (!idoManifest) fail(`IDO manifest missing for profile: ${id}`);
      const bundle = verifyIdoManifestFiles(idoManifest, `compiler profile ${id}`);
      verified[id] = {
        id: profile.id,
        pipeline: profile.pipeline,
        manifestPath: profile.manifest,
        manifestSha256: profile.manifestSha256,
        bytes: bundle.driver.bytes,
        sha256: bundle.driver.sha256,
        objcopyPath: bundle.objcopy.path,
        objcopyBytes: bundle.objcopy.bytes,
        objcopySha256: bundle.objcopy.sha256,
        toolchainId: bundle.id,
        releaseTag: bundle.releaseTag,
        releaseArchiveSha256: bundle.releaseArchiveSha256,
        requiredFilesCount: bundle.requiredFilesCount,
        requiredFilesSha256: bundle.requiredFilesSha256,
        compileFlags: [...profile.compileFlags],
        inputLineEndings: profile.inputLineEndings,
      };
    } else {
      fail(`unsupported compiler profile pipeline: ${id}`);
    }
  }
  return verified;
}

function proofCompilerRecord(phase8, target) {
  const profile = targetCompilerProfile(target, phase8);
  if (profile.id === DEFAULT_PROFILE_ID) {
    return {
      manifestPath: profile.manifest,
      manifestSha256: profile.manifestSha256,
      executableSha256: profile.executableSha256,
      flags: [...profile.compileFlags],
    };
  }
  if (profile.pipeline === 'kmc-cc1-as') {
    return {
      profileId: profile.id,
      pipeline: profile.pipeline,
      manifestPath: profile.manifest,
      manifestSha256: profile.manifestSha256,
      executableSha256: profile.executableSha256,
      flags: [...profile.compileFlags],
    };
  }
  return {
    profileId: profile.id,
    pipeline: profile.pipeline,
    manifestPath: profile.manifest,
    manifestSha256: profile.manifestSha256,
    executableSha256: profile.executableSha256,
    objcopySha256: profile.objcopySha256,
    flags: [...profile.compileFlags],
    inputLineEndings: profile.inputLineEndings,
  };
}

function normalizeLfInput(buffer, label = 'IDO compilation input') {
  if (!Buffer.isBuffer(buffer)) fail(`${label} is not a buffer`);
  const text = buffer.toString('utf8');
  if (!Buffer.from(text, 'utf8').equals(buffer)) fail(`${label} is not valid UTF-8`);
  const lfText = text.replace(/\r\n/g, '\n');
  if (lfText.includes('\r')) fail(`${label} contains bare CR line endings`);
  return Buffer.from(lfText, 'utf8');
}

function idoEnvWithGnuBin(gnuBinDir) {
  const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
  const binDir = path.resolve(gnuBinDir);
  let pathKey = 'PATH';
  for (const key of Object.keys(env)) {
    if (key.toUpperCase() === 'PATH') {
      pathKey = key;
      break;
    }
  }
  env[pathKey] = env[pathKey] ? `${binDir}${path.delimiter}${env[pathKey]}` : binDir;
  return env;
}

function resolveIdoRuntimePaths(phase8, target, gnuObjcopyPath) {
  const profile = targetCompilerProfile(target, phase8);
  if (!isDirectObjectProfile(profile)) fail(`target ${target.symbol} is not an IDO direct-object profile`);
  const idoManifest = phase8.compilerProfiles?.manifestByProfileId?.get(profile.id);
  if (!idoManifest) fail(`IDO manifest missing for profile ${profile.id}`);
  const ccPath = path.join(ROOT, ...idoManifest.driver.path.split('/'));
  const objcopyPath = path.join(ROOT, ...idoManifest.objcopy.path.split('/'));
  const gnuBinDir = gnuObjcopyPath
    ? path.dirname(path.resolve(gnuObjcopyPath))
    : path.join(ROOT, '.toolchains', 'gnu-binutils-2.6-mips-kmc-elf-msys2', 'bin');
  return { profile, idoManifest, ccPath, objcopyPath, gnuBinDir };
}

function makeSpaceFreeTempDir() {
  const base = process.env.OB64_IDO_TMPDIR ? path.resolve(process.env.OB64_IDO_TMPDIR) : os.tmpdir();
  const dir = fs.mkdtempSync(path.join(base, 'ob64-ido-'));
  if (/\s/.test(dir)) {
    fs.rmSync(dir, { recursive: true, force: true });
    fail(`IDO compilation requires a space-free temporary directory; got: ${dir}`);
  }
  return dir;
}

function compileIdoDirectObjectSync({ phase8, target, compilationInput, rawObjectFile, proofObjectFile, objectFile, gnuObjcopyPath }) {
  const { profile, ccPath, objcopyPath, gnuBinDir } = resolveIdoRuntimePaths(phase8, target, gnuObjcopyPath);
  const lfBytes = normalizeLfInput(compilationInput, `IDO input ${target.symbol}`);
  const tempDir = makeSpaceFreeTempDir();
  try {
    const env = idoEnvWithGnuBin(gnuBinDir);
    fs.writeFileSync(path.join(tempDir, 'in.c'), lfBytes, { flag: 'wx' });
    run(ccPath, [...profile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'raw.o'), rawObjectFile, fs.constants.COPYFILE_EXCL);
    run(objcopyPath, [
      '--remove-section=.mdebug',
      '--rename-section',
      `.text=${target.sectionName}`,
      'raw.o',
      'renamed.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'renamed.o'), proofObjectFile, fs.constants.COPYFILE_EXCL);
    run(objcopyPath, [
      '--remove-section=.reginfo',
      '--remove-section=.options',
      'renamed.o',
      'final.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'final.o'), objectFile, fs.constants.COPYFILE_EXCL);
    return { lfBytes };
  } finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}

async function compileIdoDirectObjectAsync({ phase8, target, compilationInput, rawObjectFile, proofObjectFile, objectFile, gnuObjcopyPath }) {
  const { profile, ccPath, objcopyPath, gnuBinDir } = resolveIdoRuntimePaths(phase8, target, gnuObjcopyPath);
  const lfBytes = normalizeLfInput(compilationInput, `IDO input ${target.symbol}`);
  const tempDir = makeSpaceFreeTempDir();
  try {
    const env = idoEnvWithGnuBin(gnuBinDir);
    fs.writeFileSync(path.join(tempDir, 'in.c'), lfBytes, { flag: 'wx' });
    await runAsync(ccPath, [...profile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'raw.o'), rawObjectFile, fs.constants.COPYFILE_EXCL);
    await runAsync(objcopyPath, [
      '--remove-section=.mdebug',
      '--rename-section',
      `.text=${target.sectionName}`,
      'raw.o',
      'renamed.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'renamed.o'), proofObjectFile, fs.constants.COPYFILE_EXCL);
    await runAsync(objcopyPath, [
      '--remove-section=.reginfo',
      '--remove-section=.options',
      'renamed.o',
      'final.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'final.o'), objectFile, fs.constants.COPYFILE_EXCL);
    return { lfBytes };
  } finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}

function normalizedIdoTextRelocations(elf, textSection, rodataSection, label) {
  const typeNames = {
    2: 'R_MIPS_32',
    4: 'R_MIPS_26',
    5: 'R_MIPS_HI16',
    6: 'R_MIPS_LO16',
  };
  if (elf.sections.some((sec) => sec.type === 4 && sec.size > 0)) {
    fail(`${label} contains unsupported RELA relocation section`);
  }
  const relName = '.rel' + textSection.name;
  const relSections = elf.sections.filter((sec) => sec.type === 9);
  for (const sec of relSections) {
    if (sec.info !== textSection.index || sec.name !== relName) {
      fail(`${label} contains unexpected relocation section: ${sec.name}`);
    }
  }
  if (relSections.length === 0) return [];
  if (relSections.length !== 1) fail(`${label} has duplicate text relocation sections`);
  const relSec = relSections[0];
  if (relSec.entrySize !== 8 || relSec.size % 8 !== 0 || relSec.offset + relSec.size > elf.buffer.length) {
    fail(`${label} text relocation section is malformed`);
  }
  const symByIndex = new Map();
  for (const sym of elf.symbols) {
    if (sym.symbolTableIndex === relSec.link) symByIndex.set(sym.symbolIndex, sym);
  }
  const records = [];
  for (let offset = 0; offset < relSec.size; offset += 8) {
    const place = elf.buffer.readUInt32BE(relSec.offset + offset);
    const info = elf.buffer.readUInt32BE(relSec.offset + offset + 4);
    const typeCode = info & 0xff;
    const type = typeNames[typeCode];
    const sym = symByIndex.get(info >>> 8);
    if (!sym || !type) fail(`${label} contains unsupported MIPS relocation type ${typeCode}`);
    let symbolName = sym.name;
    if (sym.symbolType === 3 && sym.sectionIndex === textSection.index && sym.value === 0) {
      symbolName = '.text';
    } else if (rodataSection && sym.symbolType === 3 && sym.sectionIndex === rodataSection.index && sym.value === 0) {
      symbolName = '.rodata';
    }
    records.push({
      offset: hex(place),
      type,
      symbol: symbolName,
      section: '.rel.text',
    });
  }
  return records.sort((a, b) => Number.parseInt(a.offset.slice(2), 16) - Number.parseInt(b.offset.slice(2), 16));
}

function verifyIdoRawObjectInvariants(rawElf, target, label) {
  if (rawElf.header.type !== 1 || rawElf.header.machine !== 8 || rawElf.header.phnum !== 0 || rawElf.header.phoff !== 0) {
    fail(`${label} is not a relocatable big-endian MIPS ELF object`);
  }
  const profile = target.compilerProfile;
  if (profile && Array.isArray(profile.compileFlags) && profile.compileFlags.includes('-mips2')) {
    if (((rawElf.header.flags >>> 28) & 0xf) !== 1 || (rawElf.header.flags & 0x6) !== 0) {
      fail(`${label} ELF e_flags drift: expected non-PIC MIPS II (0x10000000), got ${hex(rawElf.header.flags)}`);
    }
  }
  for (const forbidden of IDO_FORBIDDEN_DATA_SECTIONS) {
    const sec = rawElf.sections.find((candidate) => candidate.name === forbidden && candidate.size > 0);
    if (sec) fail(`${label} unexpectedly owns ${forbidden} bytes`);
  }
  if (rawElf.sections.some((sec) => sec.name.startsWith('.gptab.') && sec.size > 0)) {
    fail(`${label} unexpectedly owns GP-table bytes`);
  }
  if (rawElf.symbols.some((sym) => [0xfff2, 0xff00, 0xff03].includes(sym.sectionIndex) && sym.size !== 0)) {
    fail(`${label} unexpectedly owns COMMON storage`);
  }
  const rawTexts = rawElf.sections.filter((sec) => sec.name === '.text');
  if (rawTexts.length !== 1 || rawTexts[0].type !== 1 || rawTexts[0].flags !== 6
      || rawTexts[0].alignment !== 16 || rawTexts[0].size !== target.bytes) {
    fail(`${label} raw .text section shape drift`);
  }
  const auxiliaries = target.auxiliarySections || [];
  if (auxiliaries.length > 1 || (auxiliaries.length === 1 && auxiliaries[0].kind !== 'rodata-literals')) {
    fail(`${label} unsupported auxiliary section contract for IDO direct-object`);
  }
  const rawRodatas = rawElf.sections.filter((sec) => sec.name === '.rodata' && sec.size > 0);
  if (auxiliaries.length === 0) {
    if (rawRodatas.length !== 0) fail(`${label} unexpectedly emits .rodata without a contracted auxiliary section`);
  } else {
    const aux = auxiliaries[0];
    if (rawRodatas.length !== 1 || rawRodatas[0].type !== 1 || rawRodatas[0].flags !== 2
        || rawRodatas[0].alignment !== 16 || rawRodatas[0].size !== aux.bytes) {
      fail(`${label} raw .rodata section shape drift`);
    }
  }
  const allowedAlloc = new Set(['.text', '.reginfo', ...(auxiliaries.length ? ['.rodata'] : [])]);
  const unexpectedAlloc = rawElf.sections.filter((sec) => sec.size > 0 && (sec.flags & 2) !== 0 && !allowedAlloc.has(sec.name));
  if (unexpectedAlloc.length > 0) {
    fail(`${label} owns uncontracted allocated section: ${unexpectedAlloc[0].name}`);
  }
  const unexpectedWritable = rawElf.sections.filter((sec) => sec.size > 0 && (sec.flags & 1) !== 0);
  if (unexpectedWritable.length > 0) {
    fail(`${label} unexpectedly owns writable bytes: ${unexpectedWritable[0].name}`);
  }
  return {
    textSection: rawTexts[0],
    rodataSection: rawRodatas[0] || null,
  };
}

function verifyRawToRenamedIdoObject(rawBytes, renamedBytes, target) {
  const label = `IDO object conversion ${target.symbol}`;
  const rawElf = parseElf32BigEndian(rawBytes);
  const renamedElf = parseElf32BigEndian(renamedBytes);
  const rawParts = verifyIdoRawObjectInvariants(rawElf, target, `${label} (raw)`);

  if (renamedElf.header.type !== 1 || renamedElf.header.machine !== 8
      || renamedElf.header.phnum !== 0 || renamedElf.header.phoff !== 0
      || renamedElf.header.flags !== rawElf.header.flags) {
    fail(`${label} changed ELF header identity`);
  }
  if (renamedElf.sections.some((sec) => sec.name === '.mdebug')) {
    fail(`${label} failed to strip .mdebug`);
  }
  if (renamedElf.sections.some((sec) => sec.name === '.text' && sec.size > 0)) {
    fail(`${label} retained nonempty .text after rename`);
  }
  const renamedTexts = renamedElf.sections.filter((sec) => sec.name === target.sectionName);
  if (renamedTexts.length !== 1 || renamedTexts[0].type !== 1 || renamedTexts[0].flags !== 6
      || renamedTexts[0].alignment !== 16 || renamedTexts[0].size !== target.bytes) {
    fail(`${label} renamed text section shape drift`);
  }
  const rawTextBytes = Buffer.from(elfSectionBytes(rawElf, rawParts.textSection));
  const renamedTextBytes = Buffer.from(elfSectionBytes(renamedElf, renamedTexts[0]));
  if (!rawTextBytes.equals(renamedTextBytes)) {
    fail(`${label} altered text payload bytes`);
  }

  let renamedRodata = null;
  if (rawParts.rodataSection) {
    const matches = renamedElf.sections.filter((sec) => sec.name === '.rodata');
    if (matches.length !== 1 || matches[0].type !== 1 || matches[0].flags !== 2
        || matches[0].alignment !== 16 || matches[0].size !== rawParts.rodataSection.size) {
      fail(`${label} altered .rodata section shape`);
    }
    const rawRoBytes = Buffer.from(elfSectionBytes(rawElf, rawParts.rodataSection));
    const renamedRoBytes = Buffer.from(elfSectionBytes(renamedElf, matches[0]));
    if (!rawRoBytes.equals(renamedRoBytes)) {
      fail(`${label} altered .rodata payload bytes`);
    }
    renamedRodata = matches[0];
  } else if (renamedElf.sections.some((sec) => sec.name === '.rodata' && sec.size > 0)) {
    fail(`${label} introduced unexpected .rodata bytes`);
  }

  const fnSignature = (elf, sec) => elf.symbols
    .filter((sym) => sym.sectionIndex === sec.index && sym.symbolType === 2)
    .map((sym) => ({
      name: sym.name,
      value: sym.value,
      size: sym.size,
      binding: sym.binding,
      visibility: sym.visibility,
    }))
    .sort((a, b) => a.value - b.value || a.name.localeCompare(b.name));

  if (!sameJson(fnSignature(rawElf, rawParts.textSection), fnSignature(renamedElf, renamedTexts[0]))) {
    fail(`${label} altered defined text function symbols`);
  }

  const rawRels = normalizedIdoTextRelocations(rawElf, rawParts.textSection, rawParts.rodataSection, `${label} (raw)`);
  const renamedRels = normalizedIdoTextRelocations(renamedElf, renamedTexts[0], renamedRodata, `${label} (renamed)`);
  if (!sameJson(rawRels, renamedRels)) {
    fail(`${label} altered load-relevant text relocations`);
  }

  return {
    rawElf,
    renamedElf,
    rawTextSha256: sha256Buffer(rawTextBytes),
    renamedTextSha256: sha256Buffer(renamedTextBytes),
    rawFlags: rawElf.header.flags,
    relocations: renamedRels,
  };
}

function verifyIdoTrailingZeroBytes(elf, target, section, normalizedRelocations, label = target.symbol) {
  const pad = target && target.compilerTextTrailingZeroBytes;
  if (!pad) return null;
  const alignedSpan = target.translationUnit ? target.translationUnit.bytes : target.bytes;
  if (![4, 8, 12].includes(pad) || !Number.isInteger(target.bytes) || alignedSpan % 16 !== 0
      || !section || section.size !== target.bytes) {
    fail(`IDO trailing-zero contract drift: ${label}`);
  }
  const fnBytes = target.bytes - pad;
  if (fnBytes <= 0 || fnBytes % 4 !== 0) fail(`IDO trailing-zero function extent drift: ${label}`);
  const bytes = Buffer.from(elfSectionBytes(elf, section));
  const tail = bytes.subarray(fnBytes);
  if (tail.length !== pad || !tail.equals(Buffer.alloc(pad))) {
    fail(`IDO trailing alignment bytes are nonzero: ${label}`);
  }
  for (const rel of normalizedRelocations || []) {
    const off = typeof rel.offset === 'string' ? Number.parseInt(rel.offset.slice(2), 16) : rel.offset;
    if (!Number.isInteger(off) || off < 0 || off + 4 > fnBytes) {
      fail(`IDO trailing alignment contains a relocation: ${label}`);
    }
  }
  const overlappingFn = elf.symbols.filter((sym) => (
    sym.sectionIndex === section.index && sym.symbolType === 2 && (sym.value + sym.size > fnBytes)
  ));
  if (overlappingFn.length > 0) {
    fail(`IDO trailing alignment overlaps a function symbol: ${label}`);
  }
  return {
    offset: fnBytes,
    bytes: pad,
    sha256: sha256Buffer(tail),
  };
}

function verifyFinalIdoAncillarySectionsRemoved(elf, target) {
  const forbidden = IDO_FORBIDDEN_FINAL_SECTIONS.filter((name) => elf.sections.some((sec) => sec.name === name));
  if (forbidden.length > 0) {
    fail(`linked IDO target retained forbidden ancillary section: ${target.symbol} ${forbidden[0]}`);
  }
}

module.exports = {
  DEFAULT_PROFILE_ID,
  COMPILER_PROFILES_CONFIG_PATH,
  IDO_53_TOOLCHAIN_PATH,
  IDO_FORBIDDEN_FINAL_SECTIONS,
  loadCompilerProfiles,
  targetCompilerProfileId,
  targetCompilerProfile,
  isDirectObjectProfile,
  usedCompilerProfileIds,
  verifyCompilerProfiles,
  verifyIdoManifestFiles,
  proofCompilerRecord,
  normalizeLfInput,
  compileIdoDirectObjectSync,
  compileIdoDirectObjectAsync,
  verifyIdoRawObjectInvariants,
  verifyRawToRenamedIdoObject,
  verifyIdoTrailingZeroBytes,
  verifyFinalIdoAncillarySectionsRemoved,
};
