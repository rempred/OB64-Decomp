'use strict';

const crypto = require('crypto');
const fs = require('fs');
const textContract = require('./text_contract');
const auxiliaryProjection = require('./auxiliary_projection');
const compilationGroups = require('./compilation_groups');
const translationUnits = require('./translation_units');
const atomic = require('./atomic_owner_union');
const path = require('path');
const { projectInterior } = require('./auxiliary_interior');
const {
  ROOT,
  elfSectionBytes,
  parseElfFile,
  sha256Buffer,
  sha256File,
} = require('./phase7_conventional');
const {
  adjustSectionAssembly,
  auxiliaryRelocationRecords,
  compileTarget,
  compileTargetAsync,
  relocationRecords,
  targetTextOwners,
  verifyAuxiliaryCompilerOccurrences,
  verifyAuxiliaryLinkedObjectSection,
  verifyAuxiliaryPaddingBytes,
  verifyAuxiliarySourceObjectSection,
  verifyRetainedAuxiliaryCompilerAssembly,
  verifyCompilerTextFunctions,
  primaryCompilerFunctionBytes,
} = require('./phase8_matching_c');
const {
  compilationInputBytes,
  verifyClassificationInputs,
} = require('./source_policy');
const { splitRelocatableTextSection } = require('./elf_text_split');
const { defaultConcurrency, mapConcurrent } = require('./parallel');
const {
  DEFAULT_PROFILE_ID,
  isDirectObjectProfile,
  targetCompilerProfile,
  targetCompilerProfileId,
  usedCompilerProfileIds,
  verifyFinalIdoAncillarySectionsRemoved,
  verifyIdoTrailingZeroBytes,
  verifyRawToRenamedIdoObject,
} = require('./compiler_profiles');

const CACHE_SCHEMA_VERSION = 6;
const physicalInterface=target=>require('./logical_functions').physicalInterface(target);
const multiOwnerPhysicalInterface=target=>require('./logical_functions').multiOwnerPhysicalInterface(target);
const DEFAULT_CACHE_ROOT = path.join(ROOT, 'build', 'diff-object-cache');
const SAFE_SYMBOL = /^[A-Za-z_.$][A-Za-z0-9_.$]*$/;
const SHA256 = /^[0-9A-F]{64}$/;
const OBJCOPY_FLAGS = Object.freeze([
  '--remove-section=.reginfo',
  '--remove-section=.pdr',
  '--remove-section=.comment',
  '--remove-section=.note',
]);
const IMPLEMENTATION_FILES = Object.freeze([
  'tools/diff.js',
  'tools/lib/active_targets.js',
  'tools/lib/compiler_profiles.js',
  'tools/lib/overlay_config.js',
  'tools/lib/rom.js',
  'tools/lib/logical_functions.js',
  'tools/lib/auxiliary_interior.js',
  'tools/lib/auxiliary_projection.js',
  'tools/lib/diff_object_cache.js',
  'tools/lib/diff_preprocess_cache.js',
  'tools/lib/current_workflow.js',
  'tools/lib/diff_profile.js',
  'tools/lib/elf_text_split.js',
  'tools/lib/atomic_owner_union.js',
  'tools/lib/compilation_groups.js',
  'tools/lib/phase7_conventional.js',
  'tools/lib/boot_initialized_data.js',
  'tools/lib/word_asm.js',
  'tools/lib/linkage_format.js',
  'tools/lib/phase8_matching_c.js',
  ...require('./phase8/common').PHASE8_MODULE_FILES,
  'tools/lib/source_policy.js',
  'tools/lib/text_contract.js',
  'tools/lib/retained_literal_references.js',
  'tools/lib/prepared_link_view.js',
  'tools/lib/verification_profile.js',
  'tools/lib/scratch_retention.js',
  'tools/lib/parallel.js',
]);
const ACTIVE_CONFIGURATION_FILES = Object.freeze([
  'config/phase7/conventional-build.json',
  'config/matching-c-targets.json',
  'config/logical-functions.json',
  'config/matching-c-linkage.json',
  'config/matching-c-multi-owner.json',
  'config/matching-c-compilation-groups.json',
  'config/translation-units.json',
  'config/phase8/matching-c.json',
  'config/compiler-profiles.json',
  'config/ido-5.3-toolchain.json',
  'config/source-policy.json',
]);

function fail(message) {
  throw new Error(`diff object cache: ${message}`);
}

function profileMeasure(options, name, callback) {
  return options.profile && typeof options.profile.measure === 'function'
    ? options.profile.measure(name, callback)
    : callback();
}

function normalizePath(value) {
  return value.replace(/\\/g, '/');
}

function safeRelative(value, label) {
  if (typeof value !== 'string') fail(`${label} is not a path`);
  const normalized = normalizePath(value);
  if (!normalized || path.isAbsolute(value) || normalized === '..'
      || normalized.startsWith('../') || normalized.includes('/../')) {
    fail(`${label} is not a safe relative path: ${value}`);
  }
  return normalized;
}

function exactKeys(value, expected) {
  return value && typeof value === 'object' && !Array.isArray(value)
    && JSON.stringify(Object.keys(value).sort()) === JSON.stringify([...expected].sort());
}

function canonicalValue(value, label = 'value') {
  if (value === null || typeof value === 'string' || typeof value === 'boolean') return value;
  if (typeof value === 'number') {
    if (!Number.isFinite(value)) fail(`${label} contains a non-finite number`);
    return value;
  }
  if (Array.isArray(value)) return value.map((item, index) => canonicalValue(item, `${label}[${index}]`));
  if (!value || typeof value !== 'object' || Object.getPrototypeOf(value) !== Object.prototype) {
    fail(`${label} is not canonical JSON data`);
  }
  const result = {};
  for (const key of Object.keys(value).sort()) {
    if (value[key] === undefined) fail(`${label}.${key} is undefined`);
    result[key] = canonicalValue(value[key], `${label}.${key}`);
  }
  return result;
}

function canonicalJson(value) {
  return JSON.stringify(canonicalValue(value));
}

function sha256Value(value) {
  return crypto.createHash('sha256').update(canonicalJson(value)).digest('hex').toUpperCase();
}

function sameValue(left, right) {
  return canonicalJson(left) === canonicalJson(right);
}

function fileIdentity(file, shownPath) {
  if (!fs.existsSync(file)) fail(`identity input is missing: ${shownPath}`);
  const status = fs.lstatSync(file);
  if (!status.isFile() || status.isSymbolicLink()) fail(`identity input is not a regular file: ${shownPath}`);
  return { path: shownPath, bytes: status.size, sha256: sha256File(file) };
}

function defaultImplementationIdentities() {
  return IMPLEMENTATION_FILES.map((relative) => fileIdentity(
    path.join(ROOT, ...relative.split('/')),
    relative,
  ));
}

function defaultSourcePolicyConfigIdentity() {
  const relative = 'config/source-policy.json';
  return fileIdentity(path.join(ROOT, ...relative.split('/')), relative);
}

function defaultConfigurationIdentities(phase8) {
  const records = [
    ...((phase8 && phase8.model && phase8.model.inputFiles) || []),
    ...ACTIVE_CONFIGURATION_FILES.map((relative) => fileIdentity(
      path.join(ROOT, ...relative.split('/')),
      relative,
    )),
  ];
  if (phase8 && phase8.config && phase8.config.compiler
      && typeof phase8.config.compiler.manifest === 'string') {
    const relative = safeRelative(phase8.config.compiler.manifest, 'compiler manifest');
    records.push(fileIdentity(path.join(ROOT, ...relative.split('/')), relative));
  }
  const byPath = new Map();
  for (const record of records) {
    if (!record || typeof record.path !== 'string' || !Number.isInteger(record.bytes)
        || typeof record.sha256 !== 'string' || !SHA256.test(record.sha256)) {
      fail('sealed configuration identity is malformed');
    }
    const previous = byPath.get(record.path);
    if (previous && !sameValue(previous, record)) fail(`sealed configuration identity conflicts: ${record.path}`);
    byPath.set(record.path, { path: record.path, bytes: record.bytes, sha256: record.sha256 });
  }
  return [...byPath.values()].sort((left, right) => left.path.localeCompare(right.path));
}

function executableIdentity(record, label) {
  if (!record || !Number.isInteger(record.bytes) || record.bytes <= 0
      || typeof record.sha256 !== 'string' || !SHA256.test(record.sha256)) {
    fail(`${label} executable identity is malformed`);
  }
  return { bytes: record.bytes, sha256: record.sha256 };
}

function compilerIdentity(record) {
  const executable = executableIdentity(record, 'compiler');
  const fields = ['sourceCommit', 'sourceTree', 'target', 'abi', 'endianness', 'isa'];
  const result = { ...executable };
  for (const field of fields) {
    if (typeof record[field] !== 'string' || record[field].length === 0) {
      fail(`compiler identity ${field} is malformed`);
    }
    result[field] = record[field];
  }
  if (!Array.isArray(record.compileFlags) || record.compileFlags.some((flag) => typeof flag !== 'string')) {
    fail('compiler identity flags are malformed');
  }
  result.compileFlags = [...record.compileFlags];
  return result;
}

function createCacheSeal(options) {
  const implementationIdentities = options.implementationIdentities || defaultImplementationIdentities();
  const sourcePolicyConfigIdentity = options.sourcePolicyConfigIdentity || defaultSourcePolicyConfigIdentity();
  const configurationIdentities = options.configurationIdentities || defaultConfigurationIdentities(options.phase8);
  const preprocessor = canonicalValue(options.preprocessor, 'sealed source-policy preprocessor');
  if (!preprocessor || !preprocessor.config || !Array.isArray(preprocessor.executables)
      || preprocessor.executables.length < 2 || !sameValue(preprocessor.config, sourcePolicyConfigIdentity)) {
    fail('sealed source-policy preprocessor identity is malformed');
  }
  const profileExecutables = [];
  if (options.phase8 && options.phase8.compilerProfiles && options.phase8.compilerProfiles.manifestByProfileId) {
    for (const id of usedCompilerProfileIds(options.phase8)) {
      const idoManifest = options.phase8.compilerProfiles.manifestByProfileId.get(id);
      if (!idoManifest) continue;
      const pushRec = (role, rec) => {
        const rel = safeRelative(rec.path, `compiler profile ${id} executable`);
        profileExecutables.push({
          role,
          path: path.resolve(ROOT, ...rel.split('/')),
          ...executableIdentity(rec, role),
        });
      };
      pushRec(`profile-${id}-objcopy`, idoManifest.objcopy);
      for (const rec of idoManifest.requiredFiles) {
        pushRec(`profile-${id}-file-${path.posix.basename(rec.path)}`, rec);
      }
    }
  }
  const executableFiles = [
    { role: 'compiler', path: path.resolve(options.compiler), ...executableIdentity(options.verifiedCompiler, 'compiler') },
    { role: 'assembler', path: path.resolve(options.assemblerPath), ...executableIdentity(options.assembler, 'assembler') },
    { role: 'objcopy', path: path.resolve(options.objcopyPath), ...executableIdentity(options.objcopy, 'objcopy') },
    ...preprocessor.executables.map((record) => ({
      role: `source-policy-${record.role}`,
      path: path.resolve(ROOT, ...safeRelative(record.path, 'source-policy executable path').split('/')),
      ...executableIdentity(record, `source-policy ${record.role}`),
    })),
    ...profileExecutables,
  ];
  return {
    schemaVersion: 2,
    implementationIdentities: canonicalValue(implementationIdentities, 'sealed implementation identities'),
    sourcePolicyConfigIdentity: canonicalValue(sourcePolicyConfigIdentity, 'sealed source-policy config identity'),
    configurationIdentities: canonicalValue(configurationIdentities, 'sealed configuration identities'),
    preprocessor,
    ...(profileExecutables.length ? { compilerProfileExecutableRoles: profileExecutables.map((r) => r.role) } : {}),
    executableFiles,
  };
}

function verifyFileIdentity(file, expected, label) {
  if (!fs.existsSync(file)) fail(`${label} is missing`);
  const status = fs.lstatSync(file);
  if (!status.isFile() || status.isSymbolicLink()) fail(`${label} is not a regular file`);
  if (status.size !== expected.bytes || sha256File(file) !== expected.sha256) {
    fail(`${label} identity drift`);
  }
}

function verifyCacheSeal(seal) {
  if (!seal || seal.schemaVersion !== 2
      || !Array.isArray(seal.implementationIdentities)
      || !Array.isArray(seal.configurationIdentities)
      || !seal.preprocessor || !seal.preprocessor.config
      || !Array.isArray(seal.preprocessor.executables)
      || !Array.isArray(seal.executableFiles)) {
    fail('cache seal is malformed');
  }
  for (const record of seal.implementationIdentities) {
    const relative = safeRelative(record.path, 'sealed implementation path');
    verifyFileIdentity(path.join(ROOT, ...relative.split('/')), record, `sealed implementation ${relative}`);
  }
  for (const record of seal.configurationIdentities) {
    const relative = safeRelative(record.path, 'sealed configuration path');
    verifyFileIdentity(path.join(ROOT, ...relative.split('/')), record, `sealed configuration ${relative}`);
  }
  const sourcePolicyRelative = safeRelative(seal.sourcePolicyConfigIdentity.path, 'sealed source-policy path');
  verifyFileIdentity(
    path.join(ROOT, ...sourcePolicyRelative.split('/')),
    seal.sourcePolicyConfigIdentity,
    `sealed source-policy config ${sourcePolicyRelative}`,
  );
  if (!sameValue(seal.preprocessor.config, seal.sourcePolicyConfigIdentity)) {
    fail('sealed source-policy preprocessor config identity drift');
  }
  const roles = new Set();
  for (const record of seal.executableFiles) {
    if (!record || typeof record.role !== 'string' || roles.has(record.role)
        || typeof record.path !== 'string' || !path.isAbsolute(record.path)) {
      fail('sealed executable identity is malformed');
    }
    roles.add(record.role);
    verifyFileIdentity(record.path, record, `sealed ${record.role}`);
  }
  const expectedRoles = [
    'compiler',
    'assembler',
    'objcopy',
    ...seal.preprocessor.executables.map((record) => `source-policy-${record.role}`),
    ...(Array.isArray(seal.compilerProfileExecutableRoles) ? seal.compilerProfileExecutableRoles : []),
  ];
  if (!sameStringSet(roles, expectedRoles)) fail('sealed executable role census drift');
  for (const record of seal.preprocessor.executables) {
    const role = `source-policy-${record.role}`;
    const executable = seal.executableFiles.find((candidate) => candidate.role === role);
    const relative = safeRelative(record.path, `sealed ${role} path`);
    if (!executable || executable.path !== path.resolve(ROOT, ...relative.split('/'))
        || executable.bytes !== record.bytes || executable.sha256 !== record.sha256) {
      fail(`sealed ${role} identity drift`);
    }
  }
  return seal;
}

function verifyTargetSourceIdentity(target, classification) {
  if (!target || typeof target.source !== 'string' || typeof target.sourceSha256 !== 'string'
      || !SHA256.test(target.sourceSha256)) {
    fail('target source identity is malformed');
  }
  const relative = safeRelative(target.source, 'target source');
  const file = assertStrictDescendant(ROOT, path.join(ROOT, ...relative.split('/')), `target source ${target.symbol}`);
  verifyFileIdentity(file, { bytes: fs.existsSync(file) ? fs.statSync(file).size : -1, sha256: target.sourceSha256 }, `target source ${target.symbol}`);
  const identity = { path: relative, bytes: fs.statSync(file).size, sha256: target.sourceSha256 };
  if (classification) {
    validateClassification(target, classification);
    try {
      verifyClassificationInputs(classification);
    } catch (error) {
      fail(`${target.symbol} ${error.message}`);
    }
  }
  return identity;
}

function projectTargetContract(target) {
  if (!target || typeof target.symbol !== 'string' || !SAFE_SYMBOL.test(target.symbol)
      || typeof target.source !== 'string' || !target.source
      || typeof target.sourceSha256 !== 'string' || !SHA256.test(target.sourceSha256)) {
    fail('target contract is malformed');
  }
  const excluded = new Set(['targetIndex', 'model', 'row', 'rows', 'descriptor', 'multiOwnerContract', 'compilerProfile']);
  const projected = {};
  for (const [key, value] of Object.entries(target)) {
    if (excluded.has(key)) continue;
    if (key === 'textOwners') {
      projected.textOwners = targetTextOwners(target).map((owner) => {
        const result = {};
        for (const [ownerKey, ownerValue] of Object.entries(owner)) {
          if (ownerKey !== 'row') result[ownerKey] = ownerValue;
        }
        return result;
      });
      continue;
    }
    if (key === 'translationUnit') {
      projected.translationUnit = value ? translationUnits.tuIdentity(value) : null;
      continue;
    }
    projected[key] = value;
  }
  return canonicalValue(projected, `target contract ${target.symbol}`);
}

function validateClassification(target, classification) {
  if (!classification || typeof classification !== 'object'
      || classification.symbol !== target.symbol
      || classification.source !== target.source
      || classification.bytes !== target.bytes
      || classification.sourceSha256 !== target.sourceSha256
      || !Number.isInteger(classification.sourceBytes) || classification.sourceBytes <= 0
      || typeof classification.preprocessedSha256 !== 'string'
      || !SHA256.test(classification.preprocessedSha256)
      || !classification.compilationInput
      || !Number.isInteger(classification.compilationInput.bytes) || classification.compilationInput.bytes <= 0
      || typeof classification.compilationInput.sha256 !== 'string'
      || !SHA256.test(classification.compilationInput.sha256)
      || classification.preprocessedSha256 !== classification.compilationInput.sha256
      || !Array.isArray(classification.dependencies)
      || !classification.preprocessor || !classification.preprocessor.config
      || typeof classification.digest !== 'string' || !SHA256.test(classification.digest)
      || !['PURE_C', 'HYBRID_C'].includes(classification.class)) {
    fail(`fresh source-policy classification drift: ${target.symbol}`);
  }
  return canonicalValue(classification, `source-policy record ${target.symbol}`);
}

function createCacheKeyMaterial(options) {
  const {
    phase8,
    target,
    classification,
    verifiedCompiler,
    assembler,
    objcopy,
  } = options;
  if (!phase8 || !phase8.config || !phase8.config.compiler || !phase8.model
      || !phase8.model.config || !phase8.model.config.binutils) {
    fail('compile configuration is malformed');
  }
  const profile = targetCompilerProfile(target, phase8);
  const directObject = isDirectObjectProfile(profile);
  const compileFlags = profile.compileFlags;
  const assemblerFlags = phase8.model.config.binutils.compilerAssemblerFlags;
  if (!Array.isArray(compileFlags) || compileFlags.some((flag) => typeof flag !== 'string')
      || !Array.isArray(assemblerFlags) || assemblerFlags.some((flag) => typeof flag !== 'string')) {
    fail('compile or assembler flags are malformed');
  }
  const implementation = options.implementationIdentities || defaultImplementationIdentities();
  const sourcePolicyConfig = options.sourcePolicyConfigIdentity || defaultSourcePolicyConfigIdentity();
  const tuMemberContracts = target.translationUnit
    ? translationUnits.members(phase8, target).map((member) => projectTargetContract(member))
    : null;
  return canonicalValue({
    schemaVersion: CACHE_SCHEMA_VERSION,
    mode: 'accepted-diff-sibling-object',
    target: projectTargetContract(target),
    ...(tuMemberContracts ? { translationUnitMembers: tuMemberContracts } : {}),
    sourcePolicy: {
      record: validateClassification(target, classification),
      config: sourcePolicyConfig,
    },
    commands: {
      compilerProfile: profile,
      compiler: directObject ? {
        pipeline: profile.pipeline,
        manifest: profile.manifest,
        manifestSha256: profile.manifestSha256,
        executableSha256: profile.executableSha256,
        objcopySha256: profile.objcopySha256,
        flags: [...compileFlags],
        inputLineEndings: profile.inputLineEndings,
        source: 'authenticated-compilation-input',
        sourcePath: target.source,
        sourceSha256: classification.compilationInput.sha256,
        output: 'raw-compiler-object',
      } : {
        executable: compilerIdentity(verifiedCompiler),
        acceptedConfig: phase8.config.compiler,
        flags: [...compileFlags],
        source: 'authenticated-compilation-input',
        sourcePath: target.source,
        sourceSha256: classification.compilationInput.sha256,
        output: 'compiler-assembly',
      },
      textContract: textContract.resolveTextContract(target),
      sectionAdjustment: directObject ? {
        mode: target.translationUnit ? 'translation-unit-direct-compiler-object' : 'direct-compiler-object',
        renameTextTo: target.translationUnit ? target.translationUnit.tuTextSection : target.sectionName,
        stripRawSections: ['.mdebug'],
        stripFinalSections: ['.reginfo', '.options'],
      } : {
        mode: target.translationUnit
          ? (target.translationUnit.trailingNativeTextTail ? 'translation-unit-native-text-tail' : 'translation-unit-section-assigned')
          : (target.nativeTextTail || target.compilationGroup ? 'untouched-native-text' : 'section-assigned'),
        allowAuxiliaryReadOnlySections: false,
        auxiliarySections: target.auxiliarySections || [],
        legalizeCop1BinaryInstructions: false,
      },
      assembler: directObject ? null : {
        executable: executableIdentity(assembler, 'assembler'),
        flags: [...assemblerFlags],
        input: (!target.translationUnit && target.nativeTextTail) || target.compilationGroup ? 'untouched-compiler-assembly' : 'adjusted-assembly',
        output: physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.compilationGroup || target.translationUnit || targetTextOwners(target).length > 1 ? 'assembler-object' : 'source-object',
      },
      textSplit: Boolean(target.translationUnit) || (!directObject && (Boolean(target.compilationGroup) || targetTextOwners(target).length > 1)),
      auxiliarySourceObjectPrefixSelection: (target.auxiliarySections || [])
        .filter((auxiliary) => auxiliary.sourceObjectPrefix)
        .map((auxiliary) => auxiliary.outputSection),
      objcopy: directObject ? {
        sha256: profile.objcopySha256,
        input: 'raw-compiler-object',
        output: 'final-object',
      } : {
        executable: executableIdentity(objcopy, 'objcopy'),
        flags: [...OBJCOPY_FLAGS],
        input: 'source-object',
        output: 'final-object',
      },
    },
    implementation,
  }, `cache key material ${target.symbol}`);
}

function artifactSpecifications(target) {
  if (!target || typeof target.symbol !== 'string' || !SAFE_SYMBOL.test(target.symbol)) {
    fail('artifact target symbol is malformed');
  }
  const symbol = compilationGroups.stem(target);
  if (isDirectObjectProfile(target.compilerProfile)) {
    return [
      { name: 'compilation-input.c', destination: safeRelative(target.source, 'compilation input destination') },
      { name: 'raw-compiler-object.o', destination: `objects/c/${symbol}.raw-compiler-object.o` },
      ...(target.translationUnit
        ? [{ name: 'assembler-object.o', destination: `objects/c/${symbol}.assembler-object.o` }]
        : []),
      { name: 'source-object.o', destination: `objects/c/${symbol}.source-object.o` },
      { name: 'final.o', destination: `objects/c/${symbol}.o` },
    ];
  }
  const specs = [
    { name: 'compilation-input.c', destination: safeRelative(target.source, 'compilation input destination') },
    { name: 'compiler.s', destination: `generated/c/${symbol}.compiler.s` },
    { name: 'adjusted.s', destination: `generated/c/${symbol}.s` },
    { name: 'source-object.o', destination: `objects/c/${symbol}.source-object.o` },
  ];
  if (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.compilationGroup || target.translationUnit || targetTextOwners(target).length > 1) {
    specs.push({ name: 'assembler-object.o', destination: `objects/c/${symbol}.assembler-object.o` });
  }
  if (compilationGroups.readonlyProducer(target.compilationGroup)) specs.push({ name: 'text-projected.o', destination: `objects/c/${symbol}.text-projected.o` });
  if(target.retainedLiteralReferences||target.compilationGroup?.retainedLiteralReferences)specs.push({name:'literal-projected.o',destination:`objects/c/${symbol}.literal-projected.o`},{name:'strip-intermediate.o',destination:`objects/c/${symbol}.strip-intermediate.o`});
  if(compilationGroups.mixedMode(target.compilationGroup))specs.push({name:'mixed-projected.o',destination:`objects/c/${symbol}.mixed-projected.o`},{name:'strip-intermediate.o',destination:`objects/c/${symbol}.strip-intermediate.o`});
  if (target.translationUnit?.bssContract) specs.push({ name: 'strip-intermediate.o', destination: `objects/c/${symbol}.strip-intermediate.o` });
  specs.push({ name: 'final.o', destination: `objects/c/${symbol}.o` });
  return specs;
}

function outputArtifactFiles(output, target) {
  const files = {};
  for (const spec of artifactSpecifications(target)) {
    const relative = safeRelative(spec.destination, 'output artifact destination');
    files[spec.name] = path.join(output, ...relative.split('/'));
  }
  return files;
}

function cacheEntryPath(cacheRoot, target, key) {
  if (!target || typeof target.symbol !== 'string' || !SAFE_SYMBOL.test(target.symbol)) {
    fail('cache target symbol is malformed');
  }
  if (typeof key !== 'string' || !SHA256.test(key)) fail('cache key is malformed');
  const producer = target.compilationGroup
    ? `group-${target.compilationGroup.id}`
    : target.translationUnit
      ? `tu-${target.translationUnit.id}`
      : target.symbol;
  const validProducer = target.compilationGroup
    ? /^group-[a-z][a-z0-9_-]{0,63}$/.test(producer)
    : target.translationUnit
      ? /^tu-[a-z][a-z0-9_]{0,63}$/.test(producer)
      : SAFE_SYMBOL.test(producer);
  if (!validProducer) fail('cache producer identity is malformed');
  return path.join(path.resolve(cacheRoot), producer, key);
}

function assertStrictDescendant(root, candidate, label) {
  const resolvedRoot = path.resolve(root);
  const resolvedCandidate = path.resolve(candidate);
  const relative = path.relative(resolvedRoot, resolvedCandidate);
  if (!relative || relative === '..' || relative.startsWith(`..${path.sep}`) || path.isAbsolute(relative)) {
    fail(`${label} escapes its root`);
  }
  return resolvedCandidate;
}

function assertExistingConfinement(root, candidate, label) {
  const resolved = assertStrictDescendant(root, candidate, label);
  const realRoot = fs.realpathSync.native(path.resolve(root));
  const realCandidate = fs.realpathSync.native(resolved);
  const relative = path.relative(realRoot, realCandidate);
  if (!relative || relative === '..' || relative.startsWith(`..${path.sep}`) || path.isAbsolute(relative)) {
    fail(`${label} resolves outside its root`);
  }
  return resolved;
}

function readRegularFile(file, label) {
  if (!fs.existsSync(file)) fail(`${label} is missing`);
  const status = fs.lstatSync(file);
  if (!status.isFile() || status.isSymbolicLink()) fail(`${label} is not a regular file`);
  return fs.readFileSync(file);
}

function assertDirectory(directory, label) {
  if (!fs.existsSync(directory)) fail(`${label} is missing`);
  const status = fs.lstatSync(directory);
  if (!status.isDirectory() || status.isSymbolicLink()) fail(`${label} is not a regular directory`);
}

function sameStringSet(actual, expected) {
  return JSON.stringify([...actual].sort()) === JSON.stringify([...expected].sort());
}


function validateOwnerSymbols(elf, target, ownerSections, linked = false) {
  if (target.atomicText) { atomic.checkFunctions(elf, target, linked); return; }
  const base = linked ? target.vramStartNumber : 0;
  const primaryBytes = primaryCompilerFunctionBytes(target);
  for (const [ownerIndex, record] of ownerSections.entries()) {
    const expectedName = ownerIndex === 0 ? target.symbol : record.owner.symbol;
    const expectedSize = ownerIndex === 0 ? primaryBytes : 0;
    const matches = elf.symbols.filter((symbol) => symbol.name === expectedName);
    if (matches.length !== 1 || matches[0].value !== base
        || matches[0].size !== expectedSize || matches[0].binding !== 1
        || matches[0].symbolType !== 2 || matches[0].sectionIndex !== record.section.index) {
      fail(`target owner symbol drift: ${target.symbol} ${expectedName}`);
    }
  }
}

function inspectOwnerSections(elf, target, label) {
  return atomic.objectOwners(target).map((owner) => {
    const sections = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail(`${label} target section shape drift: ${target.symbol} ${owner.sectionName}`);
    }
    return { owner, section: sections[0], bytes: Buffer.from(elfSectionBytes(elf, sections[0])) };
  });
}

function inspectAuxiliarySections(elf, target, label, sourceObject = false) {
  return (target.auxiliarySections || []).map((auxiliary) => {
    const evidence = sourceObject
      ? verifyAuxiliarySourceObjectSection(
        elf,
        target,
        auxiliary,
        `${target.symbol} ${auxiliary.outputSection} cached ${label}`,
      )
      : verifyAuxiliaryLinkedObjectSection(
        elf,
        target,
        auxiliary,
        `${target.symbol} ${auxiliary.outputSection} cached ${label}`,
      );
    const bytes = sourceObject ? evidence.selectedBytes : evidence.bytes;
    const padding = evidence.padding;
    const relocations = evidence.relocations;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      relocations,
      auxiliary,
      `${target.symbol} ${auxiliary.outputSection} cached ${label}`,
    );
    return {
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: evidence.section.alignment,
      flags: evidence.section.flags,
      relocations,
      ...padding,
      ...(sourceObject && evidence.sourceObjectPrefix !== null ? {
        sourceObjectPrefix: evidence.sourceObjectPrefix,
      } : {}),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
      retainedInteriorBefore: projectInterior(auxiliary),
      ...(auxiliary.preservedPrefix ? {
        preservedPrefix: {
          inputSection: auxiliary.ownerPrefixSection,
          alignment: auxiliary.ownerPrefixAlignment,
          bytes: auxiliary.ownerPrefixBytes,
          sha256: auxiliary.ownerPrefixSha256,
          romStart: auxiliary.ownerPrefixRomStartNumber,
          romEndExclusive: auxiliary.ownerPrefixRomEndNumber,
          vramStart: auxiliary.ownerPrefixVramStartNumber,
          vramEndExclusive: auxiliary.ownerPrefixVramEndNumber,
          ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
        },
      } : {}),
      section: evidence.section,
      rawBytes: bytes,
    };
  });
}

function validateAllocatedSections(elf, target, allowReginfo, label) {
  const { auxiliaryInputSection, isMixedAuxiliary } = require('./active_targets');
  const accepted = new Set([
    ...targetTextOwners(target).map((owner) => textContract.inputSection(target, owner.sectionName)),
    ...(target.auxiliarySections || []).map((auxiliary) => auxiliaryInputSection(auxiliary)),
    ...(allowReginfo ? ['.reginfo'] : []),
  ]);
  const unexpected = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !accepted.has(section.name)
  ));
  if (unexpected.length > 0) {
    fail(`${label} contains an uncontracted allocated section: ${target.symbol} ${unexpected[0].name}`);
  }
  const acceptedWritable = allowReginfo
    ? new Set((target.auxiliarySections || [])
      .filter((auxiliary) => isMixedAuxiliary(auxiliary)
        && auxiliary.sourceObjectPrefix
        && JSON.stringify(auxiliary.sourceObjectPrefix.sectionFlags) === JSON.stringify(['SHF_WRITE']))
      .map((auxiliary) => auxiliaryInputSection(auxiliary)))
    : new Set();
  const unexpectedWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedWritable.has(section.name)
  ));
  if (unexpectedWritable.length > 0) {
    fail(`${label} unexpectedly owns writable bytes: ${target.symbol} ${unexpectedWritable[0].name}`);
  }
  for (const name of ['.data', '.bss']) {
    const section = elf.sections.find((candidate) => candidate.name === name);
    if (section && section.size !== 0) fail(`${label} unexpectedly owns ${name} bytes: ${target.symbol}`);
  }
}

const inspectedArtifactBytes = new WeakMap();
const EXPECTED_ARTIFACT_IDENTITIES = Symbol('expected-artifact-identities');
const ARTIFACT_ROLES = Object.freeze({
  'compilation-input.c': 'compilationInput', 'compiler.s': 'compilerAssembly', 'adjusted.s': 'assemblerInput',
  'raw-compiler-object.o': 'rawCompilerObject',
  'source-object.o': 'rawObject', 'final.o': 'strippedObject', 'assembler-object.o': 'unsplitAssemblerObject',
  'mixed-projected.o':'mixedProjectedObject',
  'literal-projected.o':'literalProjectedObject','strip-intermediate.o':'stripIntermediateObject',
});
function inspectCompiledTargetArtifacts(options) {
  compilationGroups.authenticateLiteralRun(options.target.compilationGroup);
  if (options.target.compilationGroup) {
    const files = options.files;
    if ((compilationGroups.readonlyProducer(options.target.compilationGroup)||options.target.compilationGroup.retainedLiteralReferences)
        && (!files || !sameStringSet(Object.keys(files), artifactSpecifications(options.target).map(spec => spec.name)))) {
      fail('composed group artifact census');
    }
    const classification = options.classification;
    verifyTargetSourceIdentity(options.target, classification);
    const result = compilationGroups.compiledMember(options.target, null, classification, {
      compilationInput: files['compilation-input.c'], compilerAssembly: files['compiler.s'],
      assemblerInput: files['adjusted.s'], rawObject: files['source-object.o'],
      strippedObject: files['final.o'], unsplitAssemblerObject: files['assembler-object.o'],
      ...(compilationGroups.mixedMode(options.target.compilationGroup)?{mixedProjectedObject:files['mixed-projected.o'],stripIntermediateObject:files['strip-intermediate.o']}:{}),
      ...(options.target.compilationGroup.retainedLiteralReferences?{literalProjectedObject:files['literal-projected.o'],stripIntermediateObject:files['strip-intermediate.o']}:{}),
      ...(compilationGroups.readonlyProducer(options.target.compilationGroup) ? { textProjectedObject: files['text-projected.o'] } : {}),
    });
    const input = fs.readFileSync(files['compilation-input.c']);
    if (!input.equals(compilationInputBytes(classification))) fail('group cache compilation input drift');
    return result;
  }
  if (options.target.translationUnit) {
    const files = options.files;
    const specs = artifactSpecifications(options.target);
    if (!files || !sameStringSet(Object.keys(files), specs.map((spec) => spec.name))) {
      fail(`TU artifact census drift: ${options.target.symbol}`);
    }
    const classification = options.classification;
    verifyTargetSourceIdentity(options.target, classification);
    const roleFiles = Object.fromEntries(specs.map((spec) => [ARTIFACT_ROLES[spec.name], files[spec.name]]));
    const result = translationUnits.compiledMember(options.target, null, classification, roleFiles, {
      enforceAcceptedContract: true,
    });
    const input = fs.readFileSync(files['compilation-input.c']);
    if (!input.equals(compilationInputBytes(classification))) fail('TU cache compilation input drift');
    return result;
  }
  const { target, files } = options;
  const specs = artifactSpecifications(target);
  if (!files || !sameStringSet(Object.keys(files), specs.map(spec => spec.name))) fail(`compiled artifact file census drift: ${target.symbol}`);
  const roleFiles = Object.fromEntries(specs.map(spec => [ARTIFACT_ROLES[spec.name], files[spec.name]]));
  return textContract.withObjectArtifactSnapshot(target, null, roleFiles,
    snapshot => inspectCapturedTargetArtifacts(options, snapshot));
}
function inspectCapturedTargetArtifacts(options, snapshot) {
  const { phase8, target, classification, files } = options;
  validateClassification(target, classification);
  const specs = artifactSpecifications(target);
  if (!files || !sameStringSet(Object.keys(files), specs.map((spec) => spec.name))) {
    fail(`compiled artifact file census drift: ${target.symbol}`);
  }
  const captured = textContract.objectArtifactBytes(snapshot);
  const bytesByName = Object.fromEntries(specs.map(spec => [spec.name, captured[ARTIFACT_ROLES[spec.name]]]));
  if (options[EXPECTED_ARTIFACT_IDENTITIES]) {
    for (const [index, spec] of specs.entries()) {
      const bytes = bytesByName[spec.name];
      const identity = { name: spec.name, destination: spec.destination, bytes: bytes.length, sha256: sha256Buffer(bytes) };
      if (!sameValue(identity, options[EXPECTED_ARTIFACT_IDENTITIES][index])) fail(`cache artifact identity drift: ${target.symbol} ${spec.name}`);
    }
  }
  const expectedInput = compilationInputBytes(classification);
  if (!bytesByName['compilation-input.c'].equals(expectedInput)
      || bytesByName['compilation-input.c'].length !== classification.compilationInput.bytes
      || sha256Buffer(bytesByName['compilation-input.c']) !== classification.compilationInput.sha256) {
    fail(`authenticated compilation input drift: ${target.symbol}`);
  }

  const directObject = isDirectObjectProfile(target.compilerProfile);
  if (directObject) {
    verifyRawToRenamedIdoObject(bytesByName['raw-compiler-object.o'], bytesByName['source-object.o'], target);
  } else {
    verifyRetainedAuxiliaryCompilerAssembly(bytesByName['compiler.s'], target);
    const expectedAdjusted = textContract.assemblerInput(bytesByName['compiler.s'], target, adjustSectionAssembly, {
      auxiliarySections: target.auxiliarySections || [],
    });
    if (!bytesByName['adjusted.s'].equals(expectedAdjusted)) {
      fail(`section-adjusted compiler assembly drift: ${target.symbol}`);
    }
  }

  let splitResult = null;
  if(target.retainedLiteralReferences){const projected=require('./retained_literal_references').projectComplete(bytesByName['assembler-object.o'],target);
    if(!projected.referenceProjected.equals(bytesByName['literal-projected.o'])||!projected.buffer.equals(bytesByName['source-object.o']))fail('literal cache reconstruction');splitResult=projected.splitResult;}
  if(physicalInterface(target) && !require('./phase8_matching_c').projectPhysicalInterface(bytesByName['assembler-object.o'],target).buffer.equals(bytesByName['source-object.o']))fail('physical interface cache reconstruction');
  if ((target.auxiliaryProjection || target.atomicText) && !(target.atomicText ? atomic : auxiliaryProjection).project(bytesByName['assembler-object.o'], target).buffer.equals(bytesByName['source-object.o'])) fail('projected source-object bytes drift');
  if (multiOwnerPhysicalInterface(target)) {
    const projected = require('./phase8_matching_c').projectMultiOwnerPhysicalInterface(bytesByName['assembler-object.o'], target);
    if (!projected.buffer.equals(bytesByName['source-object.o'])) fail('multi-owner physical interface cache reconstruction');
    splitResult = projected.splitResult;
  } else if (!target.retainedLiteralReferences && !target.atomicText && targetTextOwners(target).length > 1) {
    splitResult = splitRelocatableTextSection(
      bytesByName['assembler-object.o'],
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.ownerIndex === 0 ? target.symbol : owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    if (!bytesByName['source-object.o'].equals(splitResult.buffer)) {
      fail(`split source-object bytes drift: ${target.symbol}`);
    }
  }

  const objectEvidence = textContract.deriveObjectEvidenceFromSnapshot(target, snapshot);
  const inputs = textContract.objectInputs(objectEvidence);
  const sourceElf = inputs.raw;
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(sourceElf);
  const sourceOwners = inspectOwnerSections(sourceElf, target, 'source object');
  const textBytes = Buffer.concat(sourceOwners.map((record) => record.bytes));
  if (textBytes.length !== target.bytes) fail(`source object text extent drift: ${target.symbol}`);
  const compilerTextFunctions = verifyCompilerTextFunctions(sourceElf, target, sourceOwners[0].section);
  validateOwnerSymbols(sourceElf, target, sourceOwners);
  validateAllocatedSections(sourceElf, target, true, 'source object');
  const relocations = relocationRecords(sourceElf, textContract.inputTarget(target));
  if (!sameValue(relocations, target.expectedRelocations)) {
    fail(`source object relocation contract drift: ${target.symbol}`);
  }
  const sourceAuxiliary = inspectAuxiliarySections(sourceElf, target, 'source object', true);

  const finalElf = inputs.stripped;
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(finalElf, false);
  const forbiddenFinalSections = ['.mdebug', '.options', '.reginfo', '.pdr', '.comment', '.note']
    .filter((name) => finalElf.sections.some((section) => section.name === name));
  if (forbiddenFinalSections.length > 0) {
    fail(`final object retained removed ancillary section: ${target.symbol} ${forbiddenFinalSections[0]}`);
  }
  if (directObject) verifyFinalIdoAncillarySectionsRemoved(finalElf, target);
  const finalOwners = inspectOwnerSections(finalElf, target, 'final object');
  for (const [index, record] of finalOwners.entries()) {
    const source = sourceOwners[index];
    if (record.section.type !== source.section.type || record.section.flags !== source.section.flags
        || record.section.alignment !== source.section.alignment || !record.bytes.equals(source.bytes)) {
      fail(`final object changed target owner evidence: ${target.symbol} ${record.owner.sectionName}`);
    }
  }
  const finalCompilerFunctions = verifyCompilerTextFunctions(finalElf, target, finalOwners[0].section);
  if (!sameValue(finalCompilerFunctions, compilerTextFunctions)) {
    fail(`final object changed compiler text-function evidence: ${target.symbol}`);
  }
  validateOwnerSymbols(finalElf, target, finalOwners);
  validateAllocatedSections(finalElf, target, false, 'final object');
  const finalRelocations = relocationRecords(finalElf, textContract.inputTarget(target));
  if (!sameValue(finalRelocations, relocations)) {
    fail(`final object changed target relocations: ${target.symbol}`);
  }
  if (directObject) {
    verifyIdoTrailingZeroBytes(sourceElf, target, sourceOwners[0].section, relocations);
    verifyIdoTrailingZeroBytes(finalElf, target, finalOwners[0].section, finalRelocations);
  }
  const finalAuxiliary = inspectAuxiliarySections(finalElf, target, 'final object');
  for (const [index, record] of finalAuxiliary.entries()) {
    const source = sourceAuxiliary[index];
    const auxiliary = (target.auxiliarySections || [])[index];
    const expectedFlags = auxiliary && auxiliary.sourceObjectPrefix ? 2 : source.section.flags;
    const expectedAlignment = auxiliary && auxiliary.sourceObjectPrefix ? auxiliary.alignment : source.section.alignment;
    if (record.section.type !== source.section.type || record.section.flags !== expectedFlags
        || record.section.alignment !== expectedAlignment
        || !record.rawBytes.equals(source.rawBytes)
        || !sameValue(record.relocations, source.relocations)) {
      fail(`final object changed auxiliary evidence: ${target.symbol} ${record.outputSection}`);
    }
  }

  const result = {
    textContract: textContract.resolveTextContract(target),
    objectEvidence,
    symbol: target.symbol,
    ...(target.compilerProfileId ? { compilerProfile: target.compilerProfileId } : {}),
    objectRelative: `objects/c/${target.symbol}.o`,
    objectSha256: objectEvidence.artifacts.strippedObject.sha256,
    proofObjectRelative: `objects/c/${target.symbol}.source-object.o`,
    proofObjectSha256: objectEvidence.artifacts.rawObject.sha256,
    ...(directObject ? {
      rawCompilerObjectRelative: `objects/c/${target.symbol}.raw-compiler-object.o`,
      rawCompilerObjectSha256: objectEvidence.artifacts.rawCompilerObject.sha256,
    } : {}),
    assemblerObjectRelative: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? `objects/c/${target.symbol}.assembler-object.o` : null,
    assemblerObjectSha256: !directObject && (physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.atomicText || splitResult) ? objectEvidence.artifacts.unsplitAssemblerObject.sha256 : null,
    compilerAssemblyRelative: directObject ? null : `generated/c/${target.symbol}.compiler.s`,
    compilerAssemblySha256: directObject ? null : objectEvidence.artifacts.compilerAssembly.sha256,
    linkedAssemblyRelative: directObject ? null : `generated/c/${target.symbol}.s`,
    linkedAssemblySha256: directObject ? null : objectEvidence.artifacts.assemblerInput.sha256,
    compilationInput: {
      path: target.source,
      bytes: bytesByName['compilation-input.c'].length,
      sha256: sha256Buffer(bytesByName['compilation-input.c']),
    },
    sourceClass: classification.class,
    sourcePolicyDigest: classification.digest,
    compilerAssemblyRewritten: false,
    textBytes: textBytes.length,
    textSha256: sha256Buffer(textBytes),
    compilerTextFunctions,
    textOwners: sourceOwners.map((record) => ({
      sectionName: record.owner.sectionName,
      logicalOffset: record.owner.logicalOffset,
      bytes: record.bytes.length,
      sha256: sha256Buffer(record.bytes),
    })),
    splitContract: splitResult ? {
      sourceSection: splitResult.sourceSection,
      sourceBytes: splitResult.sourceBytes,
      owners: splitResult.owners,
      relocationSections: splitResult.relocationSections,
    } : null,
    relocations,
    auxiliarySections: sourceAuxiliary.map(({ section, rawBytes, ...record }) => record),
  };
  inspectedArtifactBytes.set(result, bytesByName);
  return result;
}

function artifactIdentity(file, spec) {
  const bytes = readRegularFile(file, `cache artifact ${spec.name}`);
  return {
    name: spec.name,
    destination: spec.destination,
    bytes: bytes.length,
    sha256: sha256Buffer(bytes),
  };
}

function validateEntryDirectory(options) {
  const {
    cacheRoot,
    entry,
    keyMaterial,
    target,
    classification,
    inspectArtifacts = inspectCompiledTargetArtifacts,
    phase8,
  } = options;
  assertDirectory(cacheRoot, 'cache root');
  assertDirectory(entry, 'cache entry');
  assertExistingConfinement(cacheRoot, entry, 'cache entry');
  const names = fs.readdirSync(entry);
  if (!sameStringSet(names, ['artifacts', 'metadata.json'])) fail(`cache entry file census drift: ${target.symbol}`);
  const artifactsDirectory = path.join(entry, 'artifacts');
  assertDirectory(artifactsDirectory, 'cache artifact directory');
  assertExistingConfinement(cacheRoot, artifactsDirectory, 'cache artifact directory');
  const metadataFile = path.join(entry, 'metadata.json');
  const metadataBytes = readRegularFile(metadataFile, 'cache metadata');
  let metadata;
  try {
    metadata = JSON.parse(metadataBytes.toString('utf8'));
  } catch (error) {
    fail(`cache metadata is not JSON: ${error.message}`);
  }
  if (!exactKeys(metadata, ['schemaVersion', 'cacheKey', 'keyMaterial', 'artifacts', 'compiled'])
      || metadata.schemaVersion !== CACHE_SCHEMA_VERSION) {
    fail(`cache metadata schema drift: ${target.symbol}`);
  }
  const key = sha256Value(keyMaterial);
  if (metadata.cacheKey !== key || !sameValue(metadata.keyMaterial, keyMaterial)) {
    fail(`cache metadata key drift: ${target.symbol}`);
  }
  const specs = artifactSpecifications(target);
  const artifactNames = fs.readdirSync(artifactsDirectory);
  if (!sameStringSet(artifactNames, specs.map((spec) => spec.name))) {
    fail(`cache artifact file census drift: ${target.symbol}`);
  }
  if (!Array.isArray(metadata.artifacts) || metadata.artifacts.length !== specs.length) {
    fail(`cache artifact metadata census drift: ${target.symbol}`);
  }
  const files = {};
  const identities = [];
  const captureDuringInspection = inspectArtifacts === inspectCompiledTargetArtifacts && !target.compilationGroup && !target.translationUnit;
  for (const [index, spec] of specs.entries()) {
    const record = metadata.artifacts[index];
    if (!exactKeys(record, ['name', 'destination', 'bytes', 'sha256'])
        || record.name !== spec.name || record.destination !== spec.destination
        || safeRelative(record.destination, 'cache artifact destination') !== spec.destination) {
      fail(`cache artifact metadata path drift: ${target.symbol} ${spec.name}`);
    }
    const file = path.join(artifactsDirectory, spec.name);
    assertExistingConfinement(cacheRoot, file, `cache artifact ${spec.name}`);
    files[spec.name] = file;
    if (!captureDuringInspection) {
      const identity = artifactIdentity(file, spec);
      if (!sameValue(identity, record)) fail(`cache artifact identity drift: ${target.symbol} ${spec.name}`);
      identities.push(identity);
    }
  }
  const compiled = inspectArtifacts({ phase8, target, classification, files,
    ...(captureDuringInspection ? { [EXPECTED_ARTIFACT_IDENTITIES]: metadata.artifacts } : {}) });
  const captured = inspectedArtifactBytes.get(compiled);
  if (captureDuringInspection && !captured) fail('artifact inspection did not produce its private byte snapshot');
  for (const [index, spec] of (captureDuringInspection ? specs : []).entries()) {
    const bytes = captured[spec.name];
    const identity = { name: spec.name, destination: spec.destination, bytes: bytes.length, sha256: sha256Buffer(bytes) };
    if (!sameValue(identity, metadata.artifacts[index])) fail(`cache artifact identity drift: ${target.symbol} ${spec.name}`);
    identities.push(identity);
  }
  if (!sameValue(compiled, metadata.compiled)) fail(`cache compiled metadata drift: ${target.symbol}`);
  const canonicalMetadata = Buffer.from(`${JSON.stringify(metadata, null, 2)}\n`, 'utf8');
  if (!metadataBytes.equals(canonicalMetadata)) fail(`cache metadata encoding drift: ${target.symbol}`);
  return { entry, key, metadata, compiled, identities };
}

function validateCacheEntry(options) {
  const key = sha256Value(options.keyMaterial);
  const entry = cacheEntryPath(options.cacheRoot, options.target, key);
  return validateEntryDirectory({ ...options, key, entry });
}

function tryCacheEntry(options) {
  const key = sha256Value(options.keyMaterial);
  const entry = cacheEntryPath(options.cacheRoot, options.target, key);
  if (!fs.existsSync(entry)) return { hit: false, key, entry, reason: 'absent' };
  try {
    return { hit: true, ...validateEntryDirectory({ ...options, key, entry }) };
  } catch (error) {
    return { hit: false, key, entry, reason: error.message };
  }
}

function ensureDirectory(directory) {
  fs.mkdirSync(directory, { recursive: true });
}

function copyArtifactsToOutput(options) {
  const { cacheRoot, entry, target, output, identities, captured } = options;
  const artifactsDirectory = path.join(entry, 'artifacts');
  const files = {};
  for (const [index, spec] of artifactSpecifications(target).entries()) {
    const source = path.join(artifactsDirectory, spec.name);
    assertExistingConfinement(cacheRoot, source, `cached ${spec.name}`);
    const relative = safeRelative(spec.destination, 'diff artifact destination');
    const destination = assertStrictDescendant(output, path.join(output, ...relative.split('/')), `diff artifact ${spec.name}`);
    ensureDirectory(path.dirname(destination));
    if (fs.existsSync(destination)) fail(`diff artifact destination already exists: ${relative}`);
    if (captured) {
      const bytes = captured[spec.name];
      if (!Buffer.isBuffer(bytes) || bytes.length !== identities[index].bytes || sha256Buffer(bytes) !== identities[index].sha256) {
        fail(`captured diff artifact identity drift: ${target.symbol} ${spec.name}`);
      }
      fs.writeFileSync(destination, bytes, { flag: 'wx' });
    } else fs.copyFileSync(source, destination, fs.constants.COPYFILE_EXCL);
    if (!sameValue(artifactIdentity(destination, spec), identities[index])) {
      fail(`copied diff artifact identity drift: ${target.symbol} ${spec.name}`);
    }
    files[spec.name] = destination;
  }
  return files;
}

// Private to one compileDiffTargets invocation; standalone callers cannot opt
// out of their final identity check through the public seal-management option.
const COPIED_HIT_ARTIFACTS = Symbol('copied-hit-artifacts');
function verifyCopiedArtifacts(record) {
  assertDirectory(record.output, 'diff output');
  for (const identity of record.identities) {
    const file = record.files[identity.name];
    assertExistingConfinement(record.output, file, `copied diff artifact ${identity.name}`);
    if (!sameValue(artifactIdentity(file, identity), identity)) {
      fail(`copied diff artifact final identity drift: ${identity.name}`);
    }
  }
}

function removeCacheDirectory(cacheRoot, directory) {
  assertStrictDescendant(cacheRoot, directory, 'cache removal target');
  if (!fs.existsSync(directory)) return;
  const status = fs.lstatSync(directory);
  if (status.isSymbolicLink()) {
    fs.unlinkSync(directory);
    return;
  }
  if (status.isFile()) {
    fs.unlinkSync(directory);
    return;
  }
  assertExistingConfinement(cacheRoot, directory, 'cache removal target');
  if (!status.isDirectory()) fail('cache removal target is not a directory');
  fs.rmSync(directory, { recursive: true, force: true });
}

function renameCacheDirectory(source, destination, renameEntry = fs.renameSync, wait = null) {
  const pause = wait || ((milliseconds) => {
    Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, milliseconds);
  });
  const retryDelays = [10, 20, 40, 80, 160];
  for (let attempt = 0; ; attempt += 1) {
    try {
      renameEntry(source, destination);
      return;
    } catch (error) {
      const transient = error && ['EPERM', 'EACCES'].includes(error.code)
        && !fs.existsSync(destination) && attempt < retryDelays.length;
      if (!transient) throw error;
      pause(retryDelays[attempt]);
    }
  }
}

function publishCacheEntry(options) {
  const {
    cacheRoot,
    keyMaterial,
    target,
    classification,
    phase8,
    sourceFiles,
    compiled,
    inspectArtifacts = inspectCompiledTargetArtifacts,
    renameEntry = fs.renameSync,
  } = options;
  const key = sha256Value(keyMaterial);
  const entry = cacheEntryPath(cacheRoot, target, key);
  ensureDirectory(cacheRoot);
  assertDirectory(cacheRoot, 'cache root');
  const targetRoot = path.dirname(entry);
  ensureDirectory(targetRoot);
  assertDirectory(targetRoot, 'cache target directory');
  assertExistingConfinement(cacheRoot, targetRoot, 'cache target directory');
  const staging = path.join(targetRoot, `.${key}.tmp-${process.pid}-${crypto.randomBytes(6).toString('hex')}`);
  assertStrictDescendant(cacheRoot, staging, 'cache staging directory');
  try {
    ensureDirectory(path.join(staging, 'artifacts'));
    const identities = [];
    for (const spec of artifactSpecifications(target)) {
      const source = sourceFiles[spec.name];
      readRegularFile(source, `publish source ${spec.name}`);
      const destination = path.join(staging, 'artifacts', spec.name);
      fs.copyFileSync(source, destination, fs.constants.COPYFILE_EXCL);
      identities.push(artifactIdentity(destination, spec));
    }
    const metadata = {
      schemaVersion: CACHE_SCHEMA_VERSION,
      cacheKey: key,
      keyMaterial,
      artifacts: identities,
      compiled,
    };
    fs.writeFileSync(path.join(staging, 'metadata.json'), `${JSON.stringify(metadata, null, 2)}\n`, { flag: 'wx' });
    validateEntryDirectory({
      cacheRoot,
      entry: staging,
      keyMaterial,
      target,
      classification,
      phase8,
      inspectArtifacts,
    });

    if (fs.existsSync(entry)) {
      let existing = null;
      try {
        existing = validateEntryDirectory({
          cacheRoot,
          entry,
          keyMaterial,
          target,
          classification,
          phase8,
          inspectArtifacts,
        });
      } catch (_) {
        removeCacheDirectory(cacheRoot, entry);
      }
      if (existing) {
        if (!sameValue(existing.compiled, compiled)) fail(`concurrent cache entry differs: ${target.symbol}`);
        removeCacheDirectory(cacheRoot, staging);
        return existing;
      }
    }
    try {
      renameCacheDirectory(staging, entry, renameEntry);
    } catch (error) {
      const collision = error && ['EEXIST', 'ENOTEMPTY', 'EPERM', 'EACCES'].includes(error.code) && fs.existsSync(entry);
      if (!collision) throw error;
      const winner = validateEntryDirectory({
        cacheRoot,
        entry,
        keyMaterial,
        target,
        classification,
        phase8,
        inspectArtifacts,
      });
      if (!sameValue(winner.compiled, compiled)) fail(`concurrent cache winner differs: ${target.symbol}`);
      removeCacheDirectory(cacheRoot, staging);
      return winner;
    }
    return validateEntryDirectory({
      cacheRoot,
      entry,
      keyMaterial,
      target,
      classification,
      phase8,
      inspectArtifacts,
    });
  } finally {
    if (fs.existsSync(staging)) removeCacheDirectory(cacheRoot, staging);
  }
}

function loadVerifiedCurrentSeed(statePath = path.join(ROOT, 'build', 'current', 'state.json')) {
  try {
    if (!fs.existsSync(statePath)) return null;
    const state = JSON.parse(fs.readFileSync(statePath, 'utf8'));
    if (!state || state.status !== 'verified' || typeof state.output !== 'string'
        || typeof state.freshCompilationReport !== 'string'
        || typeof state.freshCompilationSha256 !== 'string') {
      return null;
    }
    if (!fs.existsSync(state.output) || !fs.existsSync(state.freshCompilationReport)) return null;
    const fcBytes = fs.readFileSync(state.freshCompilationReport);
    if (sha256Buffer(fcBytes) !== state.freshCompilationSha256) return null;
    const fc = JSON.parse(fcBytes.toString('utf8'));
    if (!fc || fc.status !== 'pass' || !Array.isArray(fc.targets) || typeof fc.compilerSha256 !== 'string') {
      return null;
    }
    const targetsBySymbol = new Map();
    for (const entry of fc.targets) {
      if (entry && typeof entry.symbol === 'string') targetsBySymbol.set(entry.symbol, entry);
    }
    return {
      output: path.resolve(state.output),
      compilerSha256: fc.compilerSha256,
      targetsBySymbol,
    };
  } catch (_) {
    return null;
  }
}

function isFastSeedTarget(target) {
  return Boolean(target) && !target.nativeTextTail && !target.compilationGroup && !target.translationUnit
    && targetCompilerProfileId(target) === DEFAULT_PROFILE_ID
    && !(target.auxiliarySections || []).some((auxiliary) => auxiliary.sourceObjectPrefix);
}

async function tryFastSeedAsync(options) {
  const {
    seedContext,
    verifiedCompiler,
    target,
    classification,
    output,
  } = options;
  if (!seedContext || !verifiedCompiler || seedContext.compilerSha256 !== verifiedCompiler.sha256) return null;
  if (!isFastSeedTarget(target)) return null;
  const record = seedContext.targetsBySymbol.get(target.symbol);
  if (!record || record.source !== target.source || record.sourceSha256 !== target.sourceSha256
      || (record.compilerProfile || DEFAULT_PROFILE_ID) !== targetCompilerProfileId(target)
      || record.sourcePolicyDigest !== classification.digest
      || !record.compilationInput
      || record.compilationInput.sha256 !== classification.compilationInput.sha256
      || record.compilationInput.bytes !== classification.compilationInput.bytes
      || typeof record.objectSha256 !== 'string' || !SHA256.test(record.objectSha256)) {
    return null;
  }
  const seedFiles = outputArtifactFiles(seedContext.output, target);
  const finalSeed = seedFiles['final.o'];
  if (!finalSeed) return null;
  try {
    const bytes = await fs.promises.readFile(finalSeed);
    const actualSha256 = sha256Buffer(bytes);
    if (actualSha256 !== record.objectSha256) return null;
    const spec = artifactSpecifications(target).find((s) => s.name === 'final.o');
    if (!spec) return null;
    const relative = safeRelative(spec.destination, 'diff artifact destination');
    const destination = assertStrictDescendant(output, path.join(output, ...relative.split('/')), `diff artifact ${spec.name}`);
    ensureDirectory(path.dirname(destination));
    await fs.promises.writeFile(destination, bytes, { flag: 'wx' });
    const identity = { name: spec.name, destination: spec.destination, bytes: bytes.length, sha256: actualSha256 };
    return {
      compiled: {
        symbol: target.symbol,
        source: target.source,
        sourceSha256: target.sourceSha256,
        sourceClass: classification.class,
        sourcePolicyDigest: classification.digest,
        compilationInput: classification.compilationInput,
        objectRelative: spec.destination,
        objectSha256: actualSha256,
        textContract: textContract.resolveTextContract(target),
        objectEvidence: {
          artifacts: {
            strippedObject: { path: spec.destination, bytes: bytes.length, sha256: actualSha256 },
          },
        },
      },
      identities: [identity],
      files: { [spec.name]: destination },
      key: actualSha256,
    };
  } catch (_) {
    return null;
  }
}

function isOrdinaryFastSeedTarget(target) {
  return isFastSeedTarget(target);
}

function trySeedFromCurrent(options) {
  const {
    seedContext,
    verifiedCompiler,
    keyMaterial,
    target,
    classification,
    phase8,
    output,
    inspectArtifacts,
    fastDiagnosticSeed = false,
  } = options;
  if (!seedContext || !verifiedCompiler || seedContext.compilerSha256 !== verifiedCompiler.sha256) return null;
  const record = seedContext.targetsBySymbol.get(target.symbol);
  if (!record || record.source !== target.source || record.sourceSha256 !== target.sourceSha256
      || (record.compilerProfile || DEFAULT_PROFILE_ID) !== targetCompilerProfileId(target)
      || record.sourcePolicyDigest !== classification.digest
      || !record.compilationInput
      || record.compilationInput.sha256 !== classification.compilationInput.sha256
      || record.compilationInput.bytes !== classification.compilationInput.bytes) {
    return null;
  }
  const seedFiles = outputArtifactFiles(seedContext.output, target);
  if (fastDiagnosticSeed && isOrdinaryFastSeedTarget(target) && typeof record.objectSha256 === 'string' && SHA256.test(record.objectSha256)) {
    const finalSeed = seedFiles['final.o'];
    if (!finalSeed || !fs.existsSync(finalSeed)) return null;
    try {
      const bytes = fs.readFileSync(finalSeed);
      const actualSha256 = sha256Buffer(bytes);
      if (actualSha256 !== record.objectSha256) return null;
      const spec = artifactSpecifications(target).find((s) => s.name === 'final.o');
      if (!spec) return null;
      const relative = safeRelative(spec.destination, 'diff artifact destination');
      const destination = assertStrictDescendant(output, path.join(output, ...relative.split('/')), `diff artifact ${spec.name}`);
      ensureDirectory(path.dirname(destination));
      if (fs.existsSync(destination)) fail(`diff artifact destination already exists: ${relative}`);
      fs.writeFileSync(destination, bytes, { flag: 'wx' });
      const identity = { name: spec.name, destination: spec.destination, bytes: bytes.length, sha256: actualSha256 };
      return {
        compiled: {
          symbol: target.symbol,
          source: target.source,
          sourceSha256: target.sourceSha256,
          sourceClass: classification.class,
          sourcePolicyDigest: classification.digest,
          compilationInput: classification.compilationInput,
          objectRelative: spec.destination,
          objectSha256: actualSha256,
          textContract: textContract.resolveTextContract(target),
          objectEvidence: {
            artifacts: {
              strippedObject: { path: spec.destination, bytes: bytes.length, sha256: actualSha256 },
            },
          },
        },
        identities: [identity],
        files: { [spec.name]: destination },
        key: sha256Value(keyMaterial),
      };
    } catch (_) {
      return null;
    }
  }
  if (!Object.values(seedFiles).every((file) => fs.existsSync(file))) return null;
  try {
    const inspected = inspectArtifacts({ phase8, target, classification, files: seedFiles });
    const captured = inspectedArtifactBytes.get(inspected);
    const copied = structuredClone(inspected);
    const specs = artifactSpecifications(target);
    const files = {};
    const identities = [];
    for (const spec of specs) {
      const relative = safeRelative(spec.destination, 'diff artifact destination');
      const destination = assertStrictDescendant(output, path.join(output, ...relative.split('/')), `diff artifact ${spec.name}`);
      ensureDirectory(path.dirname(destination));
      if (fs.existsSync(destination)) fail(`diff artifact destination already exists: ${relative}`);
      const bytes = captured && Buffer.isBuffer(captured[spec.name])
        ? captured[spec.name]
        : fs.readFileSync(seedFiles[spec.name]);
      fs.writeFileSync(destination, bytes, { flag: 'wx' });
      identities.push({
        name: spec.name,
        destination: spec.destination,
        bytes: bytes.length,
        sha256: sha256Buffer(bytes),
      });
      files[spec.name] = destination;
    }
    return {
      compiled: copied,
      identities,
      files,
      key: sha256Value(keyMaterial),
    };
  } catch (_) {
    return null;
  }
}

function compileOrReuseTarget(options) {
  const {
    phase8,
    target,
    classification,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    cacheRoot = DEFAULT_CACHE_ROOT,
    compile = compileTarget,
    inspectArtifacts = inspectCompiledTargetArtifacts,
  } = options;
  const seal = options.cacheSeal || profileMeasure(options, 'object-cache.seal-create', () => createCacheSeal(options));
  const verifySeal = options.verifyCacheSeal || verifyCacheSeal;
  const verifySource = options.verifyTargetSource || verifyTargetSourceIdentity;
  const sealManagedByCaller = options.sealManagedByCaller === true;
  const sealedOptions = {
    ...options,
    implementationIdentities: seal.implementationIdentities,
    sourcePolicyConfigIdentity: seal.sourcePolicyConfigIdentity,
  };
  if (!sealManagedByCaller) profileMeasure(options, 'object-cache.seal-verify', () => verifySeal(seal));
  const keyMaterial = profileMeasure(options, 'object-cache.source-and-key', () => {
    verifySource(target, classification);
    return createCacheKeyMaterial(sealedOptions);
  });
  const cached = profileMeasure(options, 'object-cache.entry-validate', () => tryCacheEntry({
    cacheRoot,
    keyMaterial,
    target,
    classification,
    phase8,
    inspectArtifacts,
  }));
  if (cached.hit) {
    // Own a snapshot of independently derived evidence, never metadata.compiled
    // or an object retained by the inspector. Callers may add later proof fields.
    const copied = structuredClone(cached.compiled);
    const identities = structuredClone(cached.identities);
    const files = profileMeasure(options, 'object-cache.artifact-copy', () => copyArtifactsToOutput({
      cacheRoot,
      entry: cached.entry,
      target,
      output,
      identities,
      captured: inspectedArtifactBytes.get(cached.compiled),
    }));
    profileMeasure(options, 'object-cache.source-postcheck', () => verifySource(target, classification));
    if (!sealManagedByCaller) profileMeasure(options, 'object-cache.seal-verify', () => verifySeal(seal));
    const copiedArtifacts = { output: path.resolve(output), files, identities };
    if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
    else profileMeasure(options, 'object-cache.final-artifact-sweep', () => verifyCopiedArtifacts(copiedArtifacts));
    return { compiled: copied, cache: { status: 'hit', key: cached.key, reason: null } };
  }

  if (options.seedContext) {
    const seeded = profileMeasure(options, 'object-cache.seed-from-current', () => trySeedFromCurrent({
      seedContext: options.seedContext,
      verifiedCompiler: options.verifiedCompiler,
      cacheRoot,
      keyMaterial,
      target,
      classification,
      phase8,
      output,
      inspectArtifacts,
      renameEntry: options.renameEntry,
    }));
    if (seeded) {
      profileMeasure(options, 'object-cache.source-postcheck', () => verifySource(target, classification));
      if (!sealManagedByCaller) profileMeasure(options, 'object-cache.seal-verify', () => verifySeal(seal));
      const copiedArtifacts = { output: path.resolve(output), files: seeded.files, identities: seeded.identities };
      if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
      else profileMeasure(options, 'object-cache.final-artifact-sweep', () => verifyCopiedArtifacts(copiedArtifacts));
      return { compiled: seeded.compiled, cache: { status: 'hit', key: seeded.key, reason: 'seeded-from-current' } };
    }
  }

  const freshlyCompiled = profileMeasure(options, 'object-cache.sibling-compile', () => compile(
    phase8,
    target,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    { enforceAcceptedContract: true, classification },
  ));
  profileMeasure(options, 'object-cache.sibling-postcheck', () => {
    verifySource(target, classification);
    verifySeal(seal);
  });
  const sourceFiles = outputArtifactFiles(output, target);
  const inspected = profileMeasure(options, 'object-cache.output-validate', () => {
    const result = inspectArtifacts({ phase8, target, classification, files: sourceFiles });
    if (!sameValue(freshlyCompiled, result)) fail(`fresh compiler artifact metadata drift: ${target.symbol}`);
    return result;
  });
  profileMeasure(options, 'object-cache.entry-publish', () => publishCacheEntry({
    cacheRoot,
    keyMaterial,
    target,
    classification,
    phase8,
    sourceFiles,
    compiled: inspected,
    inspectArtifacts,
    renameEntry: options.renameEntry,
  }));
  profileMeasure(options, 'object-cache.source-postcheck', () => verifySource(target, classification));
  if (!sealManagedByCaller) profileMeasure(options, 'object-cache.seal-verify', () => verifySeal(seal));
  return {
    compiled: inspected,
    cache: {
      status: cached.reason === 'absent' ? 'miss' : 'rebuilt',
      key: cached.key,
      reason: cached.reason,
    },
  };
}

function compileDiffTargets(options) {
  const {
    phase8,
    requestedTarget,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    classificationBySymbol,
    compile = compileTarget,
  } = options;
  const requestedTargets = options.requestedTargets || (requestedTarget ? [requestedTarget] : []);
  if (!phase8 || !Array.isArray(phase8.targets) || phase8.targets.length === 0
      || !Array.isArray(requestedTargets) || !requestedTargets.length || !classificationBySymbol || typeof classificationBySymbol.get !== 'function') {
    fail('diff target compilation inputs are malformed');
  }
  const requestedSymbols = new Set(requestedTargets.map(t => t.symbol));
  if (requestedSymbols.size !== requestedTargets.length || requestedTargets.some(t => !phase8.targets.includes(t))) fail('requested target membership drift');
  const requestedGroups = new Set(requestedTargets.map(t => t.compilationGroup?.id).filter(Boolean));
  const requestedTus = new Set(requestedTargets.map(t => t.translationUnit?.id).filter(Boolean));
  const compiled = new Map();
  const entries = [];
  let requestedCount = 0;
  let compilerInvocations = 0;
  const groupProducers = new Set();
  const tuProducers = new Set();
  const copiedHitArtifacts = [];
  const seal = options.cacheSeal || profileMeasure(options, 'object-cache.seal-create', () => createCacheSeal(options));
  const verifySeal = options.verifyCacheSeal || verifyCacheSeal;
  const verifySource = options.verifyTargetSource || verifyTargetSourceIdentity;
  profileMeasure(options, 'object-cache.seal-initial-verify', () => verifySeal(seal));
  const sealedOptions = {
    ...options,
    cacheSeal: seal,
    sealManagedByCaller: true,
    [COPIED_HIT_ARTIFACTS]: copiedHitArtifacts,
    implementationIdentities: seal.implementationIdentities,
    sourcePolicyConfigIdentity: seal.sourcePolicyConfigIdentity,
  };
  translationUnits.withTuEvidence(() => {
  for (const target of phase8.targets) {
    const classification = classificationBySymbol.get(target.symbol);
    if (target.translationUnit) {
      const id = target.translationUnit.id;
      const enforceAcceptedContract = !requestedTus.has(id);
      if (requestedSymbols.has(target.symbol)) requestedCount++;
      if (tuProducers.has(id)) {
        compiled.set(target.symbol, translationUnits.compiledMember(target, output, classification, null, { enforceAcceptedContract }));
        entries.push({ symbol: target.symbol, status: 'producer-member', key: null, reason: id });
      } else {
        tuProducers.add(id);
        const leader = phase8.targets.find(value => value.symbol === target.translationUnit.members[0].symbol);
        if (!leader || !leader.translationUnit || leader.translationUnit.id !== id) fail('missing translation-unit cache producer');
        const producerClassification = classificationBySymbol.get(leader.symbol);
        verifySource(target, classification);
        if (requestedTus.has(id)) {
          compile(phase8, leader, output, compiler, assemblerPath, objcopyPath, {
            enforceAcceptedContract: false,
            classification: producerClassification,
          });
          compilerInvocations++;
          entries.push({ symbol: target.symbol, status: 'requested-fresh', key: null, reason: id });
        } else {
          const result = compileOrReuseTarget({ ...sealedOptions, target: leader, classification: producerClassification, compile });
          if (result.cache.status !== 'hit') compilerInvocations++;
          entries.push({ symbol: target.symbol, ...result.cache });
        }
        compiled.set(target.symbol, translationUnits.compiledMember(target, output, classification, null, { enforceAcceptedContract }));
        verifySeal(seal);
        verifySource(target, classification);
      }
      continue;
    }
    if (target.compilationGroup) {
      const id = target.compilationGroup.id;
      if (requestedSymbols.has(target.symbol)) requestedCount++;
      if (groupProducers.has(id)) {
        compiled.set(target.symbol, compilationGroups.compiledMember(target, output, classification));
        entries.push({ symbol: target.symbol, status: 'producer-member', key: null, reason: id });
      } else {
        groupProducers.add(id);
        const leader = phase8.targets.find(value => value.symbol === target.compilationGroup.members[0].symbol);
        if (!leader || !leader.compilationGroup || leader.compilationGroup.id !== id) fail('missing group cache producer');
        const producerClassification = classificationBySymbol.get(leader.symbol);
        verifySource(target, classification);
        if (requestedGroups.has(id)) {
          compile(phase8, leader, output, compiler, assemblerPath, objcopyPath, { classification: producerClassification });
          compilerInvocations++;
          entries.push({ symbol: target.symbol, status: 'requested-fresh', key: null, reason: id });
        } else {
          const result = compileOrReuseTarget({ ...sealedOptions, target: leader, classification: producerClassification, compile });
          if (result.cache.status !== 'hit') compilerInvocations++;
          entries.push({ symbol: target.symbol, ...result.cache });
        }
        compiled.set(target.symbol, compilationGroups.compiledMember(target, output, classification));
        verifySeal(seal);
        verifySource(target, classification);
      }
      continue;
    }
    if (requestedSymbols.has(target.symbol)) {
      requestedCount += 1;
      profileMeasure(options, 'object-cache.requested-source-precheck', () => verifySource(target, classification));
      const result = profileMeasure(options, 'object-cache.requested-compile', () => compile(
        phase8,
        target,
        output,
        compiler,
        assemblerPath,
        objcopyPath,
        { enforceAcceptedContract: false, classification },
      ));
      profileMeasure(options, 'object-cache.requested-postcheck', () => {
        verifySource(target, classification);
        verifySeal(seal);
      });
      compiled.set(target.symbol, result);
      compilerInvocations += 1;
      entries.push({ symbol: target.symbol, status: 'requested-fresh', key: null, reason: null });
      continue;
    }
    const result = compileOrReuseTarget({
      ...sealedOptions,
      target,
      classification,
      compile,
    });
    compiled.set(target.symbol, result.compiled);
    if (result.cache.status !== 'hit') compilerInvocations += 1;
    entries.push({ symbol: target.symbol, ...result.cache });
  }
  });
  if (requestedCount !== requestedSymbols.size || compiled.size !== phase8.targets.length) {
    fail('requested target compilation census drift');
  }
  profileMeasure(options, 'object-cache.final-source-sweep', () => {
    for (const target of phase8.targets) verifySource(target, classificationBySymbol.get(target.symbol));
  });
  profileMeasure(options, 'object-cache.final-seal-verify', () => verifySeal(seal));
  profileMeasure(options, 'object-cache.final-artifact-sweep', () => {
    for (const record of copiedHitArtifacts) verifyCopiedArtifacts(record);
  });
  const count = (status) => entries.filter((entry) => entry.status === status).length;
  return {
    compiled,
    cache: {
      schemaVersion: CACHE_SCHEMA_VERSION,
      root: path.resolve(options.cacheRoot || DEFAULT_CACHE_ROOT),
      requestedFresh: count('requested-fresh'),
      hits: count('hit'),
      misses: count('miss'),
      rebuilt: count('rebuilt'),
      compilerInvocations,
      entries,
    },
  };
}


async function compileOrReuseTargetAsync(options) {
  const {
    phase8,
    target,
    classification,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    cacheRoot = DEFAULT_CACHE_ROOT,
    compileAsync = compileTargetAsync,
    inspectArtifacts = inspectCompiledTargetArtifacts,
  } = options;
  const seal = options.cacheSeal || createCacheSeal(options);
  const verifySeal = options.verifyCacheSeal || verifyCacheSeal;
  const verifySource = options.verifyTargetSource || verifyTargetSourceIdentity;
  const sealManagedByCaller = options.sealManagedByCaller === true;
  const sealedOptions = {
    ...options,
    implementationIdentities: seal.implementationIdentities,
    sourcePolicyConfigIdentity: seal.sourcePolicyConfigIdentity,
  };
  if (!sealManagedByCaller) verifySeal(seal);
  if (options.seedContext && options.fastDiagnosticSeed) {
    const fastSeeded = await tryFastSeedAsync({
      seedContext: options.seedContext,
      verifiedCompiler: options.verifiedCompiler,
      target,
      classification,
      output,
    });
    if (fastSeeded) {
      if (!sealManagedByCaller) verifySeal(seal);
      const copiedArtifacts = { output: path.resolve(output), files: fastSeeded.files, identities: fastSeeded.identities };
      if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
      else verifyCopiedArtifacts(copiedArtifacts);
      return { compiled: fastSeeded.compiled, cache: { status: 'hit', key: fastSeeded.key, reason: 'seeded-from-current' } };
    }
  }
  verifySource(target, classification);
  const keyMaterial = createCacheKeyMaterial(sealedOptions);
  if (options.seedContext && options.fastDiagnosticSeed) {
    const seeded = trySeedFromCurrent({
      seedContext: options.seedContext,
      verifiedCompiler: options.verifiedCompiler,
      keyMaterial,
      target,
      classification,
      phase8,
      output,
      inspectArtifacts,
      fastDiagnosticSeed: true,
    });
    if (seeded) {
      verifySource(target, classification);
      if (!sealManagedByCaller) verifySeal(seal);
      const copiedArtifacts = { output: path.resolve(output), files: seeded.files, identities: seeded.identities };
      if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
      else verifyCopiedArtifacts(copiedArtifacts);
      return { compiled: seeded.compiled, cache: { status: 'hit', key: seeded.key, reason: 'seeded-from-current' } };
    }
  }
  const cached = tryCacheEntry({
    cacheRoot,
    keyMaterial,
    target,
    classification,
    phase8,
    inspectArtifacts,
  });
  if (cached.hit) {
    const copied = structuredClone(cached.compiled);
    const identities = structuredClone(cached.identities);
    const files = copyArtifactsToOutput({
      cacheRoot,
      entry: cached.entry,
      target,
      output,
      identities,
      captured: inspectedArtifactBytes.get(cached.compiled),
    });
    verifySource(target, classification);
    if (!sealManagedByCaller) verifySeal(seal);
    const copiedArtifacts = { output: path.resolve(output), files, identities };
    if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
    else verifyCopiedArtifacts(copiedArtifacts);
    return { compiled: copied, cache: { status: 'hit', key: cached.key, reason: null } };
  }

  if (options.seedContext) {
    const seeded = trySeedFromCurrent({
      seedContext: options.seedContext,
      verifiedCompiler: options.verifiedCompiler,
      cacheRoot,
      keyMaterial,
      target,
      classification,
      phase8,
      output,
      inspectArtifacts,
      renameEntry: options.renameEntry,
    });
    if (seeded) {
      verifySource(target, classification);
      if (!sealManagedByCaller) verifySeal(seal);
      const copiedArtifacts = { output: path.resolve(output), files: seeded.files, identities: seeded.identities };
      if (options[COPIED_HIT_ARTIFACTS]) options[COPIED_HIT_ARTIFACTS].push(copiedArtifacts);
      else verifyCopiedArtifacts(copiedArtifacts);
      return { compiled: seeded.compiled, cache: { status: 'hit', key: seeded.key, reason: 'seeded-from-current' } };
    }
  }

  const freshlyCompiled = await compileAsync(
    phase8,
    target,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    { enforceAcceptedContract: true, classification },
  );
  verifySource(target, classification);
  const sourceFiles = outputArtifactFiles(output, target);
  const inspected = inspectArtifacts({ phase8, target, classification, files: sourceFiles });
  if (!sameValue(freshlyCompiled, inspected)) fail(`fresh compiler artifact metadata drift: ${target.symbol}`);
  publishCacheEntry({
    cacheRoot,
    keyMaterial,
    target,
    classification,
    phase8,
    sourceFiles,
    compiled: inspected,
    inspectArtifacts,
    renameEntry: options.renameEntry,
  });
  verifySource(target, classification);
  if (!sealManagedByCaller) verifySeal(seal);
  return {
    compiled: inspected,
    cache: {
      status: cached.reason === 'absent' ? 'miss' : 'rebuilt',
      key: cached.key,
      reason: cached.reason,
    },
  };
}

async function compileDiffTargetsAsync(options) {
  const {
    phase8,
    requestedTarget,
    output,
    compiler,
    assemblerPath,
    objcopyPath,
    classificationBySymbol,
    compileAsync = compileTargetAsync,
  } = options;
  const requestedTargets = options.requestedTargets || (requestedTarget ? [requestedTarget] : []);
  if (!phase8 || !Array.isArray(phase8.targets) || phase8.targets.length === 0
      || !Array.isArray(requestedTargets) || !requestedTargets.length || !classificationBySymbol || typeof classificationBySymbol.get !== 'function') {
    fail('diff target compilation inputs are malformed');
  }
  const requestedSymbols = new Set(requestedTargets.map(t => t.symbol));
  if (requestedSymbols.size !== requestedTargets.length || requestedTargets.some(t => !phase8.targets.includes(t))) fail('requested target membership drift');
  const requestedGroups = new Set(requestedTargets.map(t => t.compilationGroup?.id).filter(Boolean));
  const requestedTus = new Set(requestedTargets.map(t => t.translationUnit?.id).filter(Boolean));
  const copiedHitArtifacts = [];
  const seal = options.cacheSeal || profileMeasure(options, 'object-cache.seal-create', () => createCacheSeal(options));
  const verifySeal = options.verifyCacheSeal || verifyCacheSeal;
  const verifySource = options.verifyTargetSource || verifyTargetSourceIdentity;
  profileMeasure(options, 'object-cache.seal-initial-verify', () => verifySeal(seal));
  const sealedOptions = {
    ...options,
    cacheSeal: seal,
    sealManagedByCaller: true,
    [COPIED_HIT_ARTIFACTS]: copiedHitArtifacts,
    implementationIdentities: seal.implementationIdentities,
    sourcePolicyConfigIdentity: seal.sourcePolicyConfigIdentity,
  };

  const groupProducers = new Set();
  const tuProducers = new Set();
  const primaryJobs = [];
  const secondaryGroupMembers = [];
  let requestedCount = 0;

  for (const target of phase8.targets) {
    if (target.compilationGroup) {
      const id = target.compilationGroup.id;
      if (requestedSymbols.has(target.symbol)) requestedCount += 1;
      if (groupProducers.has(id)) {
        secondaryGroupMembers.push(target);
      } else {
        groupProducers.add(id);
        const leader = phase8.targets.find(value => value.symbol === target.compilationGroup.members[0].symbol);
        if (!leader || !leader.compilationGroup || leader.compilationGroup.id !== id) fail('missing group cache producer');
        primaryJobs.push({ kind: requestedGroups.has(id) ? 'group-requested' : 'group-sibling', target, leader, id });
      }
      continue;
    }
    if (target.translationUnit) {
      const id = target.translationUnit.id;
      if (requestedSymbols.has(target.symbol)) requestedCount += 1;
      if (tuProducers.has(id)) {
        secondaryGroupMembers.push(target);
      } else {
        tuProducers.add(id);
        const leader = phase8.targets.find(value => value.symbol === target.translationUnit.members[0].symbol);
        if (!leader || !leader.translationUnit || leader.translationUnit.id !== id) fail('missing translation-unit cache producer');
        primaryJobs.push({ kind: requestedTus.has(id) ? 'tu-requested' : 'tu-sibling', target, leader, id });
      }
      continue;
    }
    if (requestedSymbols.has(target.symbol)) {
      requestedCount += 1;
      primaryJobs.push({ kind: 'requested', target });
    } else {
      primaryJobs.push({ kind: 'sibling', target });
    }
  }

  const jobResults = await mapConcurrent(primaryJobs, options.concurrency || defaultConcurrency(), async (job) => {
    const target = job.target;
    const classification = classificationBySymbol.get(target.symbol);
    if (job.kind === 'group-requested') {
      const producerClassification = classificationBySymbol.get(job.leader.symbol);
      verifySource(target, classification);
      await compileAsync(phase8, job.leader, output, compiler, assemblerPath, objcopyPath, { classification: producerClassification });
      const memberCompiled = compilationGroups.compiledMember(target, output, classification);
      verifySource(target, classification);
      return {
        symbol: target.symbol,
        compiled: memberCompiled,
        entry: { symbol: target.symbol, status: 'requested-fresh', key: null, reason: job.id },
        invocations: 1,
      };
    }
    if (job.kind === 'tu-requested') {
      const producerClassification = classificationBySymbol.get(job.leader.symbol);
      verifySource(target, classification);
      await compileAsync(phase8, job.leader, output, compiler, assemblerPath, objcopyPath, {
        enforceAcceptedContract: false,
        classification: producerClassification,
      });
      const memberCompiled = translationUnits.compiledMember(target, output, classification, null, {
        enforceAcceptedContract: false,
      });
      verifySource(target, classification);
      return {
        symbol: target.symbol,
        compiled: memberCompiled,
        entry: { symbol: target.symbol, status: 'requested-fresh', key: null, reason: job.id },
        invocations: 1,
      };
    }
    if (job.kind === 'tu-sibling') {
      const producerClassification = classificationBySymbol.get(job.leader.symbol);
      if (options.seedContext && options.fastDiagnosticSeed
          && targetCompilerProfileId(job.leader) === DEFAULT_PROFILE_ID
          && !job.leader.translationUnit.auxiliaries.some((a) => a.auxiliary.sourceObjectPrefix)) {
        const record = options.seedContext.targetsBySymbol.get(job.leader.symbol);
        if (options.verifiedCompiler && options.seedContext.compilerSha256 === options.verifiedCompiler.sha256
            && record && record.source === job.leader.source && record.sourceSha256 === job.leader.sourceSha256
            && (record.compilerProfile || DEFAULT_PROFILE_ID) === DEFAULT_PROFILE_ID
            && record.sourcePolicyDigest === producerClassification.digest
            && record.compilationInput
            && record.compilationInput.sha256 === producerClassification.compilationInput.sha256
            && record.compilationInput.bytes === producerClassification.compilationInput.bytes
            && typeof record.objectSha256 === 'string' && SHA256.test(record.objectSha256)) {
          const objRel = translationUnits.objectPath(job.leader);
          const seedObj = path.join(options.seedContext.output, ...objRel.split('/'));
          if (fs.existsSync(seedObj)) {
            const bytes = await fs.promises.readFile(seedObj);
            const actualSha256 = sha256Buffer(bytes);
            if (actualSha256 === record.objectSha256) {
              const destination = assertStrictDescendant(output, path.join(output, ...objRel.split('/')), `diff TU object ${job.id}`);
              ensureDirectory(path.dirname(destination));
              await fs.promises.writeFile(destination, bytes, { flag: 'wx' });
              const identity = { name: 'final.o', destination: objRel, bytes: bytes.length, sha256: actualSha256 };
              copiedHitArtifacts.push({ output: path.resolve(output), files: { 'final.o': destination }, identities: [identity] });
              const fastCompiled = (member) => {
                const mc = classificationBySymbol.get(member.symbol);
                return {
                  symbol: member.symbol,
                  source: member.source,
                  sourceSha256: member.sourceSha256,
                  sourceClass: mc.class,
                  sourcePolicyDigest: mc.digest,
                  compilationInput: { path: member.source, ...mc.compilationInput },
                  objectRelative: objRel,
                  objectSha256: actualSha256,
                  textContract: translationUnits.contract(member),
                  objectEvidence: {
                    artifacts: {
                      strippedObject: { path: objRel, bytes: bytes.length, sha256: actualSha256 },
                    },
                  },
                };
              };
              return {
                symbol: target.symbol,
                compiled: fastCompiled(target),
                fastTuCompiled: fastCompiled,
                entry: { symbol: target.symbol, status: 'hit', key: actualSha256, reason: 'seeded-from-current' },
                invocations: 0,
              };
            }
          }
        }
      }
      verifySource(target, classification);
      const result = await compileOrReuseTargetAsync({ ...sealedOptions, target: job.leader, classification: producerClassification, compileAsync });
      const memberCompiled = translationUnits.compiledMember(target, output, classification, null, { enforceAcceptedContract: true });
      verifySource(target, classification);
      return {
        symbol: target.symbol,
        compiled: memberCompiled,
        entry: { symbol: target.symbol, ...result.cache },
        invocations: result.cache.status === 'hit' ? 0 : 1,
      };
    }
    if (job.kind === 'group-sibling') {
      const producerClassification = classificationBySymbol.get(job.leader.symbol);
      if (options.seedContext && options.fastDiagnosticSeed
          && !(job.leader.auxiliarySections || []).some((a) => a.sourceObjectPrefix)) {
        const record = options.seedContext.targetsBySymbol.get(job.leader.symbol);
        if (options.verifiedCompiler && options.seedContext.compilerSha256 === options.verifiedCompiler.sha256
            && record && record.source === job.leader.source && record.sourceSha256 === job.leader.sourceSha256
            && record.sourcePolicyDigest === producerClassification.digest
            && record.compilationInput
            && record.compilationInput.sha256 === producerClassification.compilationInput.sha256
            && record.compilationInput.bytes === producerClassification.compilationInput.bytes
            && typeof record.objectSha256 === 'string' && SHA256.test(record.objectSha256)) {
          const objRel = compilationGroups.objectPath(job.leader);
          const seedObj = path.join(options.seedContext.output, ...objRel.split('/'));
          if (fs.existsSync(seedObj)) {
            const bytes = await fs.promises.readFile(seedObj);
            const actualSha256 = sha256Buffer(bytes);
            if (actualSha256 === record.objectSha256) {
              const destination = assertStrictDescendant(output, path.join(output, ...objRel.split('/')), `diff group object ${job.id}`);
              ensureDirectory(path.dirname(destination));
              await fs.promises.writeFile(destination, bytes, { flag: 'wx' });
              const identity = { name: 'final.o', destination: objRel, bytes: bytes.length, sha256: actualSha256 };
              copiedHitArtifacts.push({ output: path.resolve(output), files: { 'final.o': destination }, identities: [identity] });
              const fastCompiled = (member) => {
                const mc = classificationBySymbol.get(member.symbol);
                return {
                  symbol: member.symbol,
                  source: member.source,
                  sourceSha256: member.sourceSha256,
                  sourceClass: mc.class,
                  sourcePolicyDigest: mc.digest,
                  compilationInput: { path: member.source, ...mc.compilationInput },
                  objectRelative: objRel,
                  objectSha256: actualSha256,
                  textContract: compilationGroups.contract(member),
                  objectEvidence: {
                    artifacts: {
                      strippedObject: { path: objRel, bytes: bytes.length, sha256: actualSha256 },
                    },
                  },
                };
              };
              return {
                symbol: target.symbol,
                compiled: fastCompiled(target),
                fastGroupCompiled: fastCompiled,
                entry: { symbol: target.symbol, status: 'hit', key: actualSha256, reason: 'seeded-from-current' },
                invocations: 0,
              };
            }
          }
        }
      }
      verifySource(target, classification);
      const result = await compileOrReuseTargetAsync({ ...sealedOptions, target: job.leader, classification: producerClassification, compileAsync });
      const memberCompiled = compilationGroups.compiledMember(target, output, classification);
      verifySource(target, classification);
      return {
        symbol: target.symbol,
        compiled: memberCompiled,
        entry: { symbol: target.symbol, ...result.cache },
        invocations: result.cache.status === 'hit' ? 0 : 1,
      };
    }
    if (job.kind === 'requested') {
      verifySource(target, classification);
      const result = await compileAsync(
        phase8,
        target,
        output,
        compiler,
        assemblerPath,
        objcopyPath,
        { enforceAcceptedContract: false, classification },
      );
      verifySource(target, classification);
      return {
        symbol: target.symbol,
        compiled: result,
        entry: { symbol: target.symbol, status: 'requested-fresh', key: null, reason: null },
        invocations: 1,
      };
    }
    const result = await compileOrReuseTargetAsync({
      ...sealedOptions,
      target,
      classification,
      compileAsync,
    });
    return {
      symbol: target.symbol,
      compiled: result.compiled,
      entry: { symbol: target.symbol, ...result.cache },
      invocations: result.cache.status === 'hit' ? 0 : 1,
    };
  });

  const resultBySymbol = new Map(jobResults.map((r) => [r.symbol, r]));
  const fastGroupById = new Map();
  const fastTuById = new Map();
  for (const r of jobResults) {
    if (r.fastGroupCompiled) {
      const t = phase8.targets.find((x) => x.symbol === r.symbol);
      if (t && t.compilationGroup) fastGroupById.set(t.compilationGroup.id, r.fastGroupCompiled);
    }
    if (r.fastTuCompiled) {
      const t = phase8.targets.find((x) => x.symbol === r.symbol);
      if (t && t.translationUnit) fastTuById.set(t.translationUnit.id, r.fastTuCompiled);
    }
  }
  const compiled = new Map();
  const entries = [];
  let compilerInvocations = 0;

  translationUnits.withTuEvidence(() => {
    for (const target of phase8.targets) {
      const primary = resultBySymbol.get(target.symbol);
      if (primary) {
        compiled.set(target.symbol, primary.compiled);
        entries.push(primary.entry);
        compilerInvocations += primary.invocations;
      } else if (target.compilationGroup) {
        const fastFn = fastGroupById.get(target.compilationGroup.id);
        if (fastFn) {
          compiled.set(target.symbol, fastFn(target));
        } else {
          const classification = classificationBySymbol.get(target.symbol);
          compiled.set(target.symbol, compilationGroups.compiledMember(target, output, classification));
        }
        entries.push({ symbol: target.symbol, status: 'producer-member', key: null, reason: target.compilationGroup.id });
      } else if (target.translationUnit) {
        const fastFn = fastTuById.get(target.translationUnit.id);
        if (fastFn) {
          compiled.set(target.symbol, fastFn(target));
        } else {
          const classification = classificationBySymbol.get(target.symbol);
          compiled.set(target.symbol, translationUnits.compiledMember(target, output, classification, null, {
            enforceAcceptedContract: !requestedTus.has(target.translationUnit.id),
          }));
        }
        entries.push({ symbol: target.symbol, status: 'producer-member', key: null, reason: target.translationUnit.id });
      } else {
        fail(`missing compiled result for target: ${target.symbol}`);
      }
    }
  });

  if (requestedCount !== requestedSymbols.size || compiled.size !== phase8.targets.length) {
    fail('requested target compilation census drift');
  }
  profileMeasure(options, 'object-cache.final-source-sweep', () => {
    for (const target of phase8.targets) verifySource(target, classificationBySymbol.get(target.symbol));
  });
  profileMeasure(options, 'object-cache.final-seal-verify', () => verifySeal(seal));
  profileMeasure(options, 'object-cache.final-artifact-sweep', () => {
    for (const record of copiedHitArtifacts) verifyCopiedArtifacts(record);
  });
  const count = (status) => entries.filter((entry) => entry.status === status).length;
  return {
    compiled,
    cache: {
      schemaVersion: CACHE_SCHEMA_VERSION,
      root: path.resolve(options.cacheRoot || DEFAULT_CACHE_ROOT),
      requestedFresh: count('requested-fresh'),
      hits: count('hit'),
      misses: count('miss'),
      rebuilt: count('rebuilt'),
      compilerInvocations,
      entries,
    },
  };
}

module.exports = {
  ACTIVE_CONFIGURATION_FILES,
  CACHE_SCHEMA_VERSION,
  DEFAULT_CACHE_ROOT,
  IMPLEMENTATION_FILES,
  OBJCOPY_FLAGS,
  artifactSpecifications,
  cacheEntryPath,
  canonicalJson,
  compileDiffTargets,
  compileDiffTargetsAsync,
  compileOrReuseTarget,
  createCacheSeal,
  createCacheKeyMaterial,
  defaultImplementationIdentities,
  defaultConfigurationIdentities,
  defaultSourcePolicyConfigIdentity,
  inspectCompiledTargetArtifacts,
  loadVerifiedCurrentSeed,
  outputArtifactFiles,
  projectTargetContract,
  publishCacheEntry,
  renameCacheDirectory,
  sha256Value,
  tryCacheEntry,
  validateCacheEntry,
  verifyCacheSeal,
  verifyTargetSourceIdentity,
};
