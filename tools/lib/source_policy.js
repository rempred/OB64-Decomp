'use strict';
const inputSet = require('./matching/input_set');

const childProcess = require('child_process');
const crypto = require('crypto');
const fs = require('fs');
const os = require('os');
const path = require('path');

const { ROOT } = require('./execution_paths');
const { defaultConcurrency, mapConcurrent, spawnAsync } = require('./parallel');
const REAL_ROOT = fs.realpathSync.native(ROOT);
const POLICY_CONFIG_PATH = path.join(ROOT, 'config', 'source-policy.json');
const COMPILATION_INPUT_BYTES = Symbol('ob64CompilationInputBytes');
const SHA256 = /^[0-9A-F]{64}$/;
const SOURCE_CLASSES = Object.freeze({
  PURE_C: 'PURE_C',
  HYBRID_C: 'HYBRID_C',
  ASM: 'ASM',
  UNKNOWN: 'UNKNOWN',
});

function sha256Buffer(value) {
  return crypto.createHash('sha256').update(value).digest('hex').toUpperCase();
}

function sha256File(file) {
  return sha256Buffer(fs.readFileSync(file));
}

function profileMeasure(options, name, callback) {
  const profile = options && options.profile;
  if (profile === undefined || profile === null) return callback();
  if (!profile || typeof profile.measure !== 'function') {
    throw new Error('source-policy profile is malformed');
  }
  return profile.measure(name, callback);
}

function readJson(file) {
  return JSON.parse(fs.readFileSync(file, 'utf8'));
}

function normalizePath(value) {
  return value.replace(/\\/g, '/');
}

function displayPath(file) {
  const relative = path.relative(ROOT, file);
  if (relative && !relative.startsWith('..') && !path.isAbsolute(relative)) return normalizePath(relative);
  return path.resolve(file);
}

function validPinnedExecutable(record, requireDriverProgram = false) {
  return record
    && typeof record.role === 'string'
    && record.role.length > 0
    && typeof record.path === 'string'
    && record.path.length > 0
    && Number.isInteger(record.bytes)
    && record.bytes > 0
    && typeof record.sha256 === 'string'
    && /^[0-9A-F]{64}$/.test(record.sha256)
    && (!requireDriverProgram || (typeof record.driverProgram === 'string' && /^[A-Za-z0-9_.+-]+$/.test(record.driverProgram)));
}

function loadPolicyConfig(inputs) {
  const config = JSON.parse(inputSet.read(inputs, POLICY_CONFIG_PATH).toString("utf8"));
  const preprocessor = config.preprocessor;
  const requiredExecutables = preprocessor && preprocessor.requiredExecutables;
  if (config.schemaVersion !== 3 || !config.matchingCompiler || !preprocessor
      || typeof preprocessor.path !== 'string' || preprocessor.path.length === 0
      || !Number.isInteger(preprocessor.bytes) || preprocessor.bytes <= 0
      || typeof preprocessor.sha256 !== 'string' || !/^[0-9A-F]{64}$/.test(preprocessor.sha256)
      || typeof preprocessor.version !== 'string' || preprocessor.version.length === 0
      || !Array.isArray(requiredExecutables) || requiredExecutables.length === 0
      || requiredExecutables.some((record) => !validPinnedExecutable(record, true))
      || !Array.isArray(preprocessor.flags) || !preprocessor.flags.every((item) => typeof item === 'string')
      || !Array.isArray(preprocessor.includeDirectories)
      || !preprocessor.includeDirectories.every((item) => typeof item === 'string' && item.length > 0)
      || preprocessor.dependencyMode !== 'authenticated-depfile'
      || preprocessor.dependencyRoot !== '.'
      || typeof preprocessor.dependencyTarget !== 'string'
      || !/^[A-Za-z0-9_.+-]+$/.test(preprocessor.dependencyTarget)) {
    throw new Error('source-policy configuration schema drift');
  }
  const roles = ['driver', ...requiredExecutables.map((record) => record.role)];
  const paths = [preprocessor.path, ...requiredExecutables.map((record) => record.path)].map((item) => normalizePath(item).toLowerCase());
  if (new Set(roles).size !== roles.length || new Set(paths).size !== paths.length
      || !requiredExecutables.some((record) => record.role === 'preprocessing-engine' && record.driverProgram === 'cc1')) {
    throw new Error('source-policy executable closure schema drift');
  }
  return config;
}

function resolvePinnedExecutable(record) {
  const file = path.resolve(ROOT, record.path);
  if (!fs.existsSync(file) || !fs.statSync(file).isFile()) {
    throw new Error(`source-policy ${record.role} is missing: ${file}`);
  }
  const bytes = fs.statSync(file).size;
  if (bytes !== record.bytes) {
    throw new Error(`source-policy ${record.role} byte-size drift: ${bytes}`);
  }
  const actualSha256 = sha256File(file);
  if (actualSha256 !== record.sha256) {
    throw new Error(`source-policy ${record.role} SHA-256 drift: ${actualSha256}`);
  }
  return {
    absolutePath: file,
    identity: {
      role: record.role,
      path: displayPath(file),
      bytes,
      sha256: actualSha256,
    },
  };
}

function sameExecutablePath(left, right) {
  const normalize = (file) => fs.realpathSync.native(path.resolve(file)).toLowerCase();
  return normalize(left) === normalize(right);
}

function preprocessorIdentity(preprocessor) {
  return {
    config: { ...preprocessor.configIdentity },
    sha256: preprocessor.sha256,
    version: preprocessor.version,
    executables: preprocessor.executables.map((record) => ({ ...record })),
    flags: [...preprocessor.flags],
    includeDirectories: preprocessor.includeDirectories.map((directory) => inputSet.context(preprocessor)?.logicalDirectory(directory) || displayPath(directory)),
    dependencyMode: preprocessor.dependencyMode,
    dependencyRoot: '.',
    dependencyTarget: preprocessor.dependencyTarget,
    matchingCompiler: { ...preprocessor.matchingCompiler },
  };
}

function resolvePreprocessor(config, inputs) {
  if (config === undefined) config = loadPolicyConfig(inputs);
  if (inputSet.isResearch(inputs)) {
    const trusted = loadPolicyConfig();
    if (JSON.stringify(config.matchingCompiler) !== JSON.stringify(trusted.matchingCompiler)
        || JSON.stringify(config.preprocessor) !== JSON.stringify(trusted.preprocessor)) {
      const error = new Error("research preprocessor differs from trusted shared contract"); error.code = "OB64_SELECTED_INPUT"; throw error;
    }
    for (const directory of config.preprocessor.includeDirectories) inputs.directoryClosure(path.resolve(ROOT, directory));
  }
  const compilerManifest = inputSet.resolve(inputs, path.resolve(ROOT, config.matchingCompiler.manifest));
  if (!fs.existsSync(compilerManifest) || sha256File(compilerManifest) !== config.matchingCompiler.manifestSha256) {
    throw new Error('source-policy matching compiler manifest drift');
  }
  const compiler = JSON.parse(inputSet.read(inputs, compilerManifest).toString("utf8"));
  if (compiler.schemaVersion !== 1 || !compiler.compiler
      || compiler.compiler.executableSha256 !== config.matchingCompiler.executableSha256
      || config.matchingCompiler.preprocessingMode !== 'authenticated-external-companion') {
    throw new Error('source-policy matching compiler contract drift');
  }
  const driver = resolvePinnedExecutable({
    role: 'driver',
    path: config.preprocessor.path,
    bytes: config.preprocessor.bytes,
    sha256: config.preprocessor.sha256,
  });
  const dependencies = config.preprocessor.requiredExecutables.map((record) => ({
    config: record,
    resolved: resolvePinnedExecutable(record),
  }));
  if (inputSet.isResearch(inputs)) for (const file of [driver.absolutePath, ...dependencies.map(dependency => dependency.resolved.absolutePath)]) inputs.resolve(file);
  for (const dependency of dependencies) {
    const probe = childProcess.spawnSync(driver.absolutePath, [`-print-prog-name=${dependency.config.driverProgram}`], {
      cwd: ROOT,
      encoding: 'utf8',
      windowsHide: true,
    });
    const reported = String(probe.stdout || '').split(/\r?\n/).find((line) => line.trim()) || '';
    const reportedPath = path.isAbsolute(reported.trim())
      ? path.resolve(reported.trim())
      : path.resolve(path.dirname(driver.absolutePath), reported.trim());
    if (probe.status !== 0 || probe.error || !reported.trim() || !fs.existsSync(reportedPath)
        || !sameExecutablePath(reportedPath, dependency.resolved.absolutePath)) {
      throw new Error(`source-policy ${dependency.config.role} dependency closure drift: ${reported.trim() || '<not resolved>'}`);
    }
  }
  const versionResult = childProcess.spawnSync(driver.absolutePath, ['--version'], {
    cwd: ROOT,
    encoding: 'utf8',
    windowsHide: true,
  });
  const version = String(versionResult.stdout || versionResult.stderr || '').split(/\r?\n/, 1)[0].trim();
  if (versionResult.status !== 0 || version !== config.preprocessor.version) {
    throw new Error(`source-policy preprocessor version drift: ${version || '<no version>'}`);
  }
  const dependencyRoot = path.resolve(ROOT, config.preprocessor.dependencyRoot);
  const realRoot = fs.realpathSync.native(ROOT);
  if (!sameExecutablePath(dependencyRoot, realRoot)) {
    throw new Error('source-policy dependency root drift');
  }
  const includeDirectories = config.preprocessor.includeDirectories.map((item) => inputSet.resolve(inputs, path.resolve(ROOT, item)));
  for (const directory of includeDirectories) {
    if (!fs.existsSync(directory) || !fs.statSync(directory).isDirectory()) {
      throw new Error(`source-policy include directory is missing: ${directory}`);
    }
    const relative = inputs ? inputs.logicalDirectory(directory) : path.relative(realRoot, fs.realpathSync.native(directory));
    if (!relative || relative === '..' || relative.startsWith(`..${path.sep}`) || path.isAbsolute(relative)) {
      throw new Error(`source-policy include directory escapes the repository: ${directory}`);
    }
  }
  return inputSet.bind({
    path: driver.absolutePath,
    sha256: driver.identity.sha256,
    version,
    executables: [
      { ...driver.identity, version },
      ...dependencies.map((dependency) => ({ ...dependency.resolved.identity })),
    ],
    flags: [...config.preprocessor.flags],
    includeDirectories,
    dependencyMode: config.preprocessor.dependencyMode,
    dependencyRoot,
    dependencyTarget: config.preprocessor.dependencyTarget,
    configIdentity: {
      path: displayPath(POLICY_CONFIG_PATH),
      bytes: fs.statSync(inputSet.resolve(inputs, POLICY_CONFIG_PATH)).size,
      sha256: sha256File(inputSet.resolve(inputs, POLICY_CONFIG_PATH)),
    },
    matchingCompiler: {
      executableSha256: compiler.compiler.executableSha256,
      manifestSha256: config.matchingCompiler.manifestSha256,
      preprocessingMode: config.matchingCompiler.preprocessingMode,
    },
  }, inputs);
}

function isIdentifierStart(char) {
  return /[A-Za-z_$]/.test(char);
}

function isIdentifierPart(char) {
  return /[A-Za-z0-9_$]/.test(char);
}

function tokenizeC(source) {
  const tokens = [];
  let index = 0;
  let line = 1;
  let column = 1;

  function advance() {
    const char = source[index++];
    if (char === '\n') {
      line += 1;
      column = 1;
    } else {
      column += 1;
    }
    return char;
  }

  while (index < source.length) {
    const char = source[index];
    const next = source[index + 1];
    if (/\s/.test(char)) {
      advance();
      continue;
    }
    if (char === '/' && next === '/') {
      advance();
      advance();
      while (index < source.length && source[index] !== '\n') advance();
      continue;
    }
    if (char === '/' && next === '*') {
      const startLine = line;
      advance();
      advance();
      let closed = false;
      while (index < source.length) {
        if (source[index] === '*' && source[index + 1] === '/') {
          advance();
          advance();
          closed = true;
          break;
        }
        advance();
      }
      if (!closed) throw new Error(`unterminated block comment at line ${startLine}`);
      continue;
    }
    if (char === '"' || char === "'") {
      const quote = char;
      const start = index;
      const startLine = line;
      const startColumn = column;
      advance();
      let closed = false;
      while (index < source.length) {
        if (source[index] === '\\') {
          advance();
          if (index < source.length) advance();
          continue;
        }
        if (source[index] === quote) {
          advance();
          closed = true;
          break;
        }
        advance();
      }
      if (!closed) throw new Error(`unterminated literal at line ${startLine}`);
      tokens.push({ kind: quote === '"' ? 'string' : 'character', value: source.slice(start, index), line: startLine, column: startColumn });
      continue;
    }
    if (isIdentifierStart(char)) {
      const start = index;
      const startLine = line;
      const startColumn = column;
      advance();
      while (index < source.length && isIdentifierPart(source[index])) advance();
      tokens.push({ kind: 'identifier', value: source.slice(start, index), line: startLine, column: startColumn });
      continue;
    }
    tokens.push({ kind: 'punctuator', value: char, line, column });
    advance();
  }
  return tokens;
}

function stripComments(source) {
  let result = '';
  let index = 0;
  let state = 'normal';
  while (index < source.length) {
    const char = source[index];
    const next = source[index + 1];
    if (state === 'normal' && char === '/' && next === '/') {
      result += '  ';
      index += 2;
      state = 'line-comment';
      continue;
    }
    if (state === 'normal' && char === '/' && next === '*') {
      result += '  ';
      index += 2;
      state = 'block-comment';
      continue;
    }
    if (state === 'line-comment') {
      if (char === '\n') {
        result += '\n';
        state = 'normal';
      } else {
        result += ' ';
      }
      index += 1;
      continue;
    }
    if (state === 'block-comment') {
      if (char === '*' && next === '/') {
        result += '  ';
        index += 2;
        state = 'normal';
      } else {
        result += char === '\n' ? '\n' : ' ';
        index += 1;
      }
      continue;
    }
    if (state === 'string' || state === 'character') {
      result += char;
      index += 1;
      if (char === '\\' && index < source.length) {
        result += source[index++];
      } else if ((state === 'string' && char === '"') || (state === 'character' && char === "'")) {
        state = 'normal';
      }
      continue;
    }
    result += char;
    index += 1;
    if (char === '"') state = 'string';
    if (char === "'") state = 'character';
  }
  return result;
}

function attributeIdentifiers(tokens, startIndex) {
  let cursor = startIndex + 1;
  while (cursor < tokens.length && tokens[cursor].value !== '(') cursor += 1;
  if (cursor >= tokens.length) return [];
  let depth = 0;
  const identifiers = [];
  for (; cursor < tokens.length; cursor += 1) {
    const token = tokens[cursor];
    if (token.value === '(') depth += 1;
    if (token.value === ')') {
      depth -= 1;
      if (depth === 0) break;
    }
    if (depth > 0 && token.kind === 'identifier') identifiers.push(token.value.toLowerCase());
  }
  return identifiers;
}

function scanSource(source, stage) {
  const tokens = tokenizeC(source);
  const reasons = [];
  const asmKeywords = new Set(['asm', '__asm', '__asm__']);
  const attributeKeywords = new Set(['__attribute', '__attribute__', '__declspec']);
  const injectionAttributes = new Set(['naked', 'section', 'alias', 'code_seg', 'allocate']);

  for (let index = 0; index < tokens.length; index += 1) {
    const token = tokens[index];
    if (token.kind !== 'identifier') continue;
    const lowered = token.value.toLowerCase();
    if (asmKeywords.has(lowered)) {
      reasons.push({ stage, code: 'assembler-keyword', token: token.value, line: token.line, column: token.column });
      continue;
    }
    if (attributeKeywords.has(lowered)) {
      const identifiers = attributeIdentifiers(tokens, index);
      const prohibited = identifiers.find((item) => injectionAttributes.has(item));
      if (prohibited) {
        reasons.push({ stage, code: 'executable-injection-attribute', token: prohibited, line: token.line, column: token.column });
      }
    }
  }

  const withoutComments = stripComments(source);
  const includePattern = /^\s*#\s*include\s*[<"]([^>"]+)[>"]/gmi;
  for (const match of withoutComments.matchAll(includePattern)) {
    if (/(?:^|[\\/])[^\\/]+\.(?:s|asm|inc)(?:\.[A-Za-z0-9_]+)?$/i.test(match[1])) {
      const line = withoutComments.slice(0, match.index).split('\n').length;
      reasons.push({ stage, code: 'assembler-source-include', token: match[1], line, column: 1 });
    }
  }
  const pragmaPattern = /^\s*#\s*pragma\s+.*\b(?:code_seg|section|naked)\b/gmi;
  for (const match of withoutComments.matchAll(pragmaPattern)) {
    const line = withoutComments.slice(0, match.index).split('\n').length;
    reasons.push({ stage, code: 'executable-injection-pragma', token: match[0].trim(), line, column: 1 });
  }
  return reasons;
}

function repositoryRelative(file, label) {
  const resolved = path.resolve(file);
  const relative = path.relative(ROOT, resolved);
  if (!relative || relative === '..' || relative.startsWith(`..${path.sep}`) || path.isAbsolute(relative)) {
    throw new Error(`${label} escapes the repository: ${resolved}`);
  }
  return normalizePath(relative);
}

function regularRepositoryFile(file, label) {
  const resolved = path.resolve(file);
  const relative = repositoryRelative(resolved, label);
  if (!fs.existsSync(resolved)) throw new Error(`${label} is missing: ${resolved}`);
  const status = fs.lstatSync(resolved);
  if (!status.isFile() || status.isSymbolicLink()) throw new Error(`${label} is not a regular file: ${resolved}`);
  const realRoot = REAL_ROOT;
  const realFile = fs.realpathSync.native(resolved);
  const realRelative = path.relative(realRoot, realFile);
  if (!realRelative || realRelative === '..' || realRelative.startsWith(`..${path.sep}`) || path.isAbsolute(realRelative)) {
    throw new Error(`${label} resolves outside the repository: ${resolved}`);
  }
  return {
    file: resolved,
    identity: { path: relative, bytes: status.size, sha256: sha256File(resolved) },
  };
}

function parseDependencyFile(text, expectedTarget) {
  if (typeof text !== 'string' || typeof expectedTarget !== 'string') {
    throw new Error('source-policy dependency output is malformed');
  }
  const logical = text.replace(/\\\r?\n/g, ' ').trim();
  const prefix = `${expectedTarget}:`;
  if (!logical.startsWith(prefix)) throw new Error('source-policy dependency target drift');
  const body = logical.slice(prefix.length);
  const tokens = [];
  let token = '';
  for (let index = 0; index < body.length; index += 1) {
    const char = body[index];
    if (/\s/.test(char)) {
      if (token) {
        tokens.push(token);
        token = '';
      }
      continue;
    }
    if (char === '\\' && /\s/.test(body[index + 1] || '')) {
      token += body[++index];
      continue;
    }
    token += char;
  }
  if (token) tokens.push(token);
  if (tokens.length === 0) throw new Error('source-policy dependency list is empty');
  return tokens;
}

function dependencyIdentities(dependencyPaths, sourceFile, inputs) {
  const records = [];
  const seen = new Set();
  for (const dependency of dependencyPaths) {
    const resolved = path.isAbsolute(dependency) ? path.resolve(dependency) : path.resolve(ROOT, dependency);
    const record = inputs ? { identity: { path: inputs.logical(resolved), ...inputSet.identity(resolved) } }
      : regularRepositoryFile(resolved, 'source-policy dependency');
    const key = record.identity.path.toLowerCase();
    if (seen.has(key)) {
      throw new Error(`source-policy dependency identity is duplicated: ${record.identity.path}`);
    }
    seen.add(key);
    records.push(record.identity);
  }
  const sourceRelative = inputs ? inputs.logical(sourceFile) : repositoryRelative(sourceFile, 'source-policy source');
  if (!seen.has(sourceRelative.toLowerCase())) {
    throw new Error('source-policy dependency list omits the authored source');
  }
  records.sort((left, right) => left.path.localeCompare(right.path));
  return records;
}

function safeTemporaryDirectory(prefix) {
  const temporaryRoot = path.resolve(os.tmpdir());
  const directory = fs.mkdtempSync(path.join(temporaryRoot, prefix));
  if (path.dirname(path.resolve(directory)).toLowerCase() !== temporaryRoot.toLowerCase()) {
    throw new Error('source-policy temporary directory escaped the system temporary root');
  }
  return directory;
}

function preprocessSource(sourceFile, preprocessor, extraIncludeDirectories = [], options = {}) {
  const inputs = inputSet.context(preprocessor);
  let source;
  try {
    source = profileMeasure(options, 'source-policy.source-precheck', () => (
      inputs ? { file: inputs.source(sourceFile), identity: { path: inputs.logical(inputs.source(sourceFile)), ...inputSet.identity(inputs.source(sourceFile)) } }
        : regularRepositoryFile(sourceFile, 'source-policy source')
    ));
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args: [] };
  }
  const includeDirectories = [path.dirname(source.file), ...preprocessor.includeDirectories, ...extraIncludeDirectories]
    .map((item) => path.resolve(item));
  let normalizedIncludeDirectories;
  try {
    normalizedIncludeDirectories = profileMeasure(options, 'source-policy.include-authentication', () => (
      [...new Set(includeDirectories.map((directory) => {
        if (inputs) { if (inputSet.isResearch(inputs)) inputs.directoryClosure(directory); inputs.logicalDirectory(directory); return directory; }
        const relative = repositoryRelative(directory, 'source-policy include directory');
        if (!fs.existsSync(directory) || !fs.lstatSync(directory).isDirectory() || fs.lstatSync(directory).isSymbolicLink()) {
          throw new Error(`source-policy include directory is not a regular directory: ${directory}`);
        }
        const realRoot = fs.realpathSync.native(ROOT);
        const realDirectory = fs.realpathSync.native(directory);
        const realRelative = path.relative(realRoot, realDirectory);
        if (!realRelative || realRelative === '..' || realRelative.startsWith(`..${path.sep}`) || path.isAbsolute(realRelative)) {
          throw new Error(`source-policy include directory resolves outside the repository: ${directory}`);
        }
        return relative;
      }))]
    ));
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args: [] };
  }
  const scratch = profileMeasure(options, 'source-policy.workspace-create', () => (
    safeTemporaryDirectory('ob64-source-policy-')
  ));
  const dependencyFile = path.join(scratch, 'dependencies.d');
  const args = [
    ...preprocessor.flags,
    '-MD', '-MF', dependencyFile,
    '-MT', preprocessor.dependencyTarget,
    ...normalizedIncludeDirectories.flatMap((item) => ['-I', item]),
    inputs ? source.file : source.identity.path,
  ];
  try {
    const result = profileMeasure(options, 'source-policy.preprocessor', () => (
      childProcess.spawnSync(preprocessor.path, args, {
        cwd: ROOT,
        encoding: null,
        windowsHide: true,
        maxBuffer: 64 * 1024 * 1024,
      })
    ));
    if (result.status !== 0 || result.error || !fs.existsSync(dependencyFile)) {
      return {
        ok: false,
        error: result.error
          ? String(result.error)
          : Buffer.concat([result.stderr || Buffer.alloc(0), result.stdout || Buffer.alloc(0)]).toString('utf8').trim()
            || `exit ${result.status}`,
        args,
      };
    }
    const bytes = profileMeasure(options, 'source-policy.capture-output', () => (
      Buffer.from(result.stdout || Buffer.alloc(0))
    ));
    if (bytes.length === 0) return { ok: false, error: 'preprocessor produced an empty compilation input', args };
    const dependencyPaths = profileMeasure(options, 'source-policy.depfile-parse', () => (
      parseDependencyFile(fs.readFileSync(dependencyFile, 'utf8'), preprocessor.dependencyTarget)
    ));
    const dependencies = profileMeasure(options, 'source-policy.dependency-authentication', () => (
      dependencyIdentities(dependencyPaths, source.file, inputs)
    ));
    const sourceUnchanged = profileMeasure(options, 'source-policy.source-postcheck', () => {
      const currentSource = dependencies.find((record) => record.path.toLowerCase() === source.identity.path.toLowerCase());
      return Boolean(currentSource && currentSource.bytes === source.identity.bytes
        && currentSource.sha256 === source.identity.sha256);
    });
    if (!sourceUnchanged) return { ok: false, error: 'authored source changed during preprocessing', args };
    return {
      ok: true,
      bytes,
      text: bytes.toString('utf8'),
      stderr: Buffer.from(result.stderr || Buffer.alloc(0)).toString('utf8'),
      args,
      source: source.identity,
      dependencies,
    };
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args };
  } finally {
    profileMeasure(options, 'source-policy.workspace-cleanup', () => {
      if (path.dirname(path.resolve(scratch)).toLowerCase() !== path.resolve(os.tmpdir()).toLowerCase()) {
        throw new Error('source-policy temporary cleanup target escaped the system temporary root');
      }
      fs.rmSync(scratch, { recursive: true, force: true });
    });
  }
}

function attachCompilationInput(result, bytes) {
  Object.defineProperty(result, COMPILATION_INPUT_BYTES, {
    configurable: false,
    enumerable: false,
    writable: false,
    value: Buffer.from(bytes),
  });
  return result;
}

function compilationInputBytes(classification) {
  const bytes = classification && classification[COMPILATION_INPUT_BYTES];
  const identity = classification && classification.compilationInput;
  if (!Buffer.isBuffer(bytes) || !identity || !Number.isInteger(identity.bytes)
      || identity.bytes <= 0 || typeof identity.sha256 !== 'string' || !SHA256.test(identity.sha256)
      || bytes.length !== identity.bytes || sha256Buffer(bytes) !== identity.sha256) {
    throw new Error('source-policy compilation input bytes are missing or malformed');
  }
  return Buffer.from(bytes);
}

function verifyRecordedInput(record, label, inputs) {
  if (!record || typeof record.path !== 'string' || !Number.isInteger(record.bytes) || record.bytes < 0
      || typeof record.sha256 !== 'string' || !SHA256.test(record.sha256)) {
    throw new Error(`${label} identity is malformed`);
  }
  const file = path.join(ROOT, ...record.path.split('/'));
  const actual = inputs ? { path: record.path, ...inputSet.identity(inputs.source(file)) } : regularRepositoryFile(file, label).identity;
  if (actual.path !== record.path || actual.bytes !== record.bytes || actual.sha256 !== record.sha256) {
    throw new Error(`${label} identity drift: ${record.path}`);
  }
  return actual;
}

function verifyClassificationInputs(classification, options = {}) {
  if (!classification || typeof classification.source !== 'string'
      || !Number.isInteger(classification.sourceBytes) || classification.sourceBytes < 0
      || typeof classification.sourceSha256 !== 'string' || !SHA256.test(classification.sourceSha256)
      || !Array.isArray(classification.dependencies)
      || !classification.compilationInput || !Number.isInteger(classification.compilationInput.bytes)
      || classification.compilationInput.bytes <= 0
      || typeof classification.compilationInput.sha256 !== 'string'
      || !SHA256.test(classification.compilationInput.sha256)) {
    throw new Error('source-policy classification input contract is malformed');
  }
  verifyRecordedInput({
    path: classification.source,
    bytes: classification.sourceBytes,
    sha256: classification.sourceSha256,
  }, 'authored source', options.inputs || inputSet.context(classification));
  const seen = new Set([classification.source.toLowerCase()]);
  for (const dependency of classification.dependencies) {
    if (seen.has(String(dependency && dependency.path).toLowerCase())) {
      throw new Error('source-policy dependency identity is duplicated');
    }
    verifyRecordedInput(dependency, 'source dependency', options.inputs || inputSet.context(classification));
    seen.add(dependency.path.toLowerCase());
  }
  if (options.requireBytes !== false) compilationInputBytes(classification);
  return true;
}

function resultDigest(result) {
  const stable = {
    class: result.class,
    source: result.source,
    sourceBytes: result.sourceBytes || null,
    sourceSha256: result.sourceSha256 || null,
    preprocessedSha256: result.preprocessedSha256 || null,
    compilationInput: result.compilationInput || null,
    dependencies: result.dependencies || [],
    reasons: result.reasons || [],
    error: result.error || null,
    preprocessorIdentity: result.preprocessor || null,
  };
  return sha256Buffer(Buffer.from(JSON.stringify(stable), 'utf8'));
}

function classifySource(source, options = {}) {
  const sourceFile = path.resolve(options.root || ROOT, source);
  const inputs = options.inputs || inputSet.context(options.preprocessor);
  const readSource = () => inputs ? inputs.source(sourceFile) : sourceFile;
  const shownSource = displayPath(sourceFile);
  const extension = path.extname(sourceFile).toLowerCase();
  if (['.s', '.asm'].includes(extension)) {
    const result = { class: SOURCE_CLASSES.ASM, source: shownSource, reasons: [] };
    result.digest = resultDigest(result);
    return result;
  }
  if (extension !== '.c') {
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: `unsupported source extension: ${extension || '<none>'}` };
    result.digest = resultDigest(result);
    return result;
  }
  const sourceExists = profileMeasure(options, 'source-policy.source-existence', () => (
    fs.existsSync(readSource()) && fs.statSync(readSource()).isFile()
  ));
  if (!sourceExists) {
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: 'source file is missing' };
    result.digest = resultDigest(result);
    return result;
  }

  let preprocessor;
  try {
    preprocessor = options.preprocessor || resolvePreprocessor(options.config, inputs);
  } catch (error) {
    inputSet.rethrow(error, inputs);
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: error.message };
    result.digest = resultDigest(result);
    return result;
  }

  const authored = profileMeasure(options, 'source-policy.authored-read-hash', () => {
    const rawBytes = inputSet.isResearch(inputs) ? inputs.readResearch(sourceFile) : fs.readFileSync(readSource());
    return {
      rawBytes,
      rawText: rawBytes.toString('utf8'),
      sourceSha256: sha256Buffer(rawBytes),
    };
  });
  const { rawBytes, rawText, sourceSha256 } = authored;
  let rawReasons;
  try {
    rawReasons = profileMeasure(options, 'source-policy.raw-scan', () => scanSource(rawText, 'raw'));
  } catch (error) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: [],
      error: `raw source classification failed: ${error.message}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }

  // A focused diff may supply authenticated sibling preprocessing bytes. The
  // ordinary build/verifier path always uses fresh preprocessing. Classification
  // (both raw and preprocessed scans) is still performed in this invocation.
  const preprocessed = (options.preprocess || preprocessSource)(
    sourceFile,
    preprocessor,
    options.includeDirectories || [],
    { profile: options.profile },
  );
  if (!preprocessed.ok) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: rawReasons,
      error: `preprocessing failed: ${preprocessed.error}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }

  const exactUtf8 = profileMeasure(options, 'source-policy.utf8-validation', () => (
    Buffer.from(preprocessed.text, 'utf8').equals(preprocessed.bytes)
  ));
  if (!exactUtf8) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: rawReasons,
      error: 'preprocessed compilation input is not exact UTF-8',
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }

  let preprocessedReasons;
  try {
    preprocessedReasons = profileMeasure(options, 'source-policy.preprocessed-scan', () => (
      scanSource(preprocessed.text, 'preprocessed')
    ));
  } catch (error) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      preprocessedSha256: sha256Buffer(preprocessed.bytes),
      reasons: rawReasons,
      error: `preprocessed source classification failed: ${error.message}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }
  return profileMeasure(options, 'source-policy.result-construction', () => {
    const reasons = [...rawReasons, ...preprocessedReasons];
    const compilationInput = {
      bytes: preprocessed.bytes.length,
      sha256: sha256Buffer(preprocessed.bytes),
    };
    const dependencies = preprocessed.dependencies.filter((record) => (
      record.path.toLowerCase() !== shownSource.toLowerCase()
    ));
    const result = {
      class: reasons.length > 0 ? SOURCE_CLASSES.HYBRID_C : SOURCE_CLASSES.PURE_C,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      preprocessedSha256: compilationInput.sha256,
      compilationInput,
      dependencies,
      reasons,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return inputSet.bind(attachCompilationInput(result, preprocessed.bytes), inputs);
  });
}

function classifyTargetSources(targets, options = {}) {
  if (!Array.isArray(targets) || targets.length === 0) throw new Error('active target source list is missing');
  const preprocessor = profileMeasure(options, 'source-policy.resolve-preprocessor', () => (
    options.preprocessor || resolvePreprocessor(options.config, options.inputs)
  ));
  const symbols = new Set();
  const producers = new Map();
  const records = targets.map((target) => profileMeasure(options, 'source-policy.classify-target', () => {
    if (!target || typeof target.symbol !== 'string' || typeof target.source !== 'string'
        || !Number.isInteger(target.bytes) || target.bytes <= 0) {
      throw new Error('active target source metadata is malformed');
    }
    const resolvedSource = path.resolve(ROOT, target.source);
    const relativeSource = path.relative(ROOT, resolvedSource);
    if (path.isAbsolute(target.source) || !relativeSource || relativeSource === '..'
        || relativeSource.startsWith(`..${path.sep}`) || path.isAbsolute(relativeSource)) {
      throw new Error(`active target source escapes the repository: ${target.source}`);
    }
    const key = target.symbol.toLowerCase();
    if (symbols.has(key)) throw new Error(`active target source is duplicated: ${target.symbol}`);
    symbols.add(key);
    const producer = target.compilationGroup ? target.compilationGroup.id : null;
    const prior = producer && producers.get(producer);
    const groupIdentity = producer ? JSON.stringify(target.compilationGroup) : null;
    if (prior && (prior.source !== target.source || prior.groupIdentity !== groupIdentity)) throw new Error('compilation group source/contract drift');
    const classification = prior?.classification || classifySource(target.source, {
      preprocessor, profile: options.profile, preprocess: options.preprocess,
    });
    if (producer && !prior) producers.set(producer, { source: target.source, classification, groupIdentity });
    const record = {
      symbol: target.symbol,
      bytes: target.bytes,
      ...classification,
    };
    if (classification[COMPILATION_INPUT_BYTES]) {
      attachCompilationInput(record, classification[COMPILATION_INPUT_BYTES]);
    }
    return inputSet.bind(record, inputSet.context(preprocessor));
  }));
  const { counts, bytes } = profileMeasure(options, 'source-policy.census', () => {
    const resultCounts = {};
    const resultBytes = {};
    for (const name of Object.values(SOURCE_CLASSES)) {
      const selected = records.filter((target) => target.class === name);
      resultCounts[name] = selected.length;
      resultBytes[name] = selected.reduce((sum, target) => sum + target.bytes, 0);
    }
    return { counts: resultCounts, bytes: resultBytes };
  });
  const unknown = records.filter((target) => target.class === SOURCE_CLASSES.UNKNOWN);
  if (unknown.length > 0) {
    throw new Error(`active target source classification is UNKNOWN: ${unknown.map((target) => target.symbol).join(', ')}`);
  }
  const assembly = records.filter((target) => target.class === SOURCE_CLASSES.ASM);
  if (assembly.length > 0) {
    throw new Error(`active C target has ASM source class: ${assembly.map((target) => target.symbol).join(', ')}`);
  }
  return {
    schemaVersion: 2,
    status: 'pass',
    preprocessor: preprocessorIdentity(preprocessor),
    counts,
    bytes,
    targets: records,
  };
}

async function preprocessSourceAsync(sourceFile, preprocessor, extraIncludeDirectories = [], options = {}) {
  const inputs = inputSet.context(preprocessor);
  let source;
  try {
    source = inputs
      ? { file: inputs.source(sourceFile), identity: { path: inputs.logical(inputs.source(sourceFile)), ...inputSet.identity(inputs.source(sourceFile)) } }
      : regularRepositoryFile(sourceFile, 'source-policy source');
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args: [] };
  }
  const includeDirectories = [path.dirname(source.file), ...preprocessor.includeDirectories, ...extraIncludeDirectories]
    .map((item) => path.resolve(item));
  let normalizedIncludeDirectories;
  try {
    normalizedIncludeDirectories = [...new Set(includeDirectories.map((directory) => {
      if (inputs) { if (inputSet.isResearch(inputs)) inputs.directoryClosure(directory); inputs.logicalDirectory(directory); return directory; }
      const relative = repositoryRelative(directory, 'source-policy include directory');
      if (!fs.existsSync(directory) || !fs.lstatSync(directory).isDirectory() || fs.lstatSync(directory).isSymbolicLink()) {
        throw new Error(`source-policy include directory is not a regular directory: ${directory}`);
      }
      const realDirectory = fs.realpathSync.native(directory);
      const realRelative = path.relative(REAL_ROOT, realDirectory);
      if (!realRelative || realRelative === '..' || realRelative.startsWith(`..${path.sep}`) || path.isAbsolute(realRelative)) {
        throw new Error(`source-policy include directory resolves outside the repository: ${directory}`);
      }
      return relative;
    }))];
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args: [] };
  }
  const scratch = safeTemporaryDirectory('ob64-source-policy-');
  const dependencyFile = path.join(scratch, 'dependencies.d');
  const args = [
    ...preprocessor.flags,
    '-MD', '-MF', dependencyFile,
    '-MT', preprocessor.dependencyTarget,
    ...normalizedIncludeDirectories.flatMap((item) => ['-I', item]),
    inputs ? source.file : source.identity.path,
  ];
  try {
    const result = await spawnAsync(preprocessor.path, args, {
      cwd: ROOT,
      encoding: null,
      windowsHide: true,
      maxBuffer: 64 * 1024 * 1024,
    });
    if (result.status !== 0 || result.error || !fs.existsSync(dependencyFile)) {
      return {
        ok: false,
        error: result.error
          ? String(result.error)
          : Buffer.concat([result.stderr || Buffer.alloc(0), result.stdout || Buffer.alloc(0)]).toString('utf8').trim()
            || `exit ${result.status}`,
        args,
      };
    }
    const bytes = Buffer.from(result.stdout || Buffer.alloc(0));
    if (bytes.length === 0) return { ok: false, error: 'preprocessor produced an empty compilation input', args };
    const dependencyPaths = parseDependencyFile(fs.readFileSync(dependencyFile, 'utf8'), preprocessor.dependencyTarget);
    const dependencies = dependencyIdentities(dependencyPaths, source.file, inputs);
    const currentSource = dependencies.find((record) => record.path.toLowerCase() === source.identity.path.toLowerCase());
    const sourceUnchanged = Boolean(currentSource && currentSource.bytes === source.identity.bytes
      && currentSource.sha256 === source.identity.sha256);
    if (!sourceUnchanged) return { ok: false, error: 'authored source changed during preprocessing', args };
    return {
      ok: true,
      bytes,
      text: bytes.toString('utf8'),
      stderr: Buffer.from(result.stderr || Buffer.alloc(0)).toString('utf8'),
      args,
      source: source.identity,
      dependencies,
    };
  } catch (error) {
    inputSet.rethrow(error, inputs);
    return { ok: false, error: error.message, args };
  } finally {
    if (path.dirname(path.resolve(scratch)).toLowerCase() !== path.resolve(os.tmpdir()).toLowerCase()) {
      throw new Error('source-policy temporary cleanup target escaped the system temporary root');
    }
    fs.rmSync(scratch, { recursive: true, force: true });
  }
}

async function classifySourceAsync(source, options = {}) {
  const sourceFile = path.resolve(options.root || ROOT, source);
  const inputs = options.inputs || inputSet.context(options.preprocessor);
  const readSource = () => inputs ? inputs.source(sourceFile) : sourceFile;
  const shownSource = displayPath(sourceFile);
  const extension = path.extname(sourceFile).toLowerCase();
  if (['.s', '.asm'].includes(extension)) {
    const result = { class: SOURCE_CLASSES.ASM, source: shownSource, reasons: [] };
    result.digest = resultDigest(result);
    return result;
  }
  if (extension !== '.c') {
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: `unsupported source extension: ${extension || '<none>'}` };
    result.digest = resultDigest(result);
    return result;
  }
  if (!fs.existsSync(readSource()) || !fs.statSync(readSource()).isFile()) {
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: 'source file is missing' };
    result.digest = resultDigest(result);
    return result;
  }
  let preprocessor;
  try {
    preprocessor = options.preprocessor || resolvePreprocessor(options.config, inputs);
  } catch (error) {
    inputSet.rethrow(error, inputs);
    const result = { class: SOURCE_CLASSES.UNKNOWN, source: shownSource, reasons: [], error: error.message };
    result.digest = resultDigest(result);
    return result;
  }
  const rawBytes = inputSet.isResearch(inputs) ? inputs.readResearch(sourceFile) : fs.readFileSync(readSource());
  const rawText = rawBytes.toString('utf8');
  const sourceSha256 = sha256Buffer(rawBytes);
  let rawReasons;
  try {
    rawReasons = scanSource(rawText, 'raw');
  } catch (error) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: [],
      error: `raw source classification failed: ${error.message}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }
  const preprocessed = options.preprocessAsync
    ? await options.preprocessAsync(sourceFile, preprocessor, options.includeDirectories || [], { profile: options.profile })
    : options.preprocess
      ? await options.preprocess(sourceFile, preprocessor, options.includeDirectories || [], { profile: options.profile })
      : await preprocessSourceAsync(sourceFile, preprocessor, options.includeDirectories || [], { profile: options.profile });
  if (!preprocessed.ok) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: rawReasons,
      error: `preprocessing failed: ${preprocessed.error}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }
  if (!Buffer.from(preprocessed.text, 'utf8').equals(preprocessed.bytes)) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      reasons: rawReasons,
      error: 'preprocessed compilation input is not exact UTF-8',
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }
  let preprocessedReasons;
  try {
    preprocessedReasons = scanSource(preprocessed.text, 'preprocessed');
  } catch (error) {
    const result = {
      class: SOURCE_CLASSES.UNKNOWN,
      source: shownSource,
      sourceBytes: rawBytes.length,
      sourceSha256,
      preprocessedSha256: sha256Buffer(preprocessed.bytes),
      reasons: rawReasons,
      error: `preprocessed source classification failed: ${error.message}`,
      preprocessor: preprocessorIdentity(preprocessor),
    };
    result.digest = resultDigest(result);
    return result;
  }
  const reasons = [...rawReasons, ...preprocessedReasons];
  const compilationInput = {
    bytes: preprocessed.bytes.length,
    sha256: sha256Buffer(preprocessed.bytes),
  };
  const dependencies = preprocessed.dependencies.filter((record) => (
    record.path.toLowerCase() !== shownSource.toLowerCase()
  ));
  const result = {
    class: reasons.length > 0 ? SOURCE_CLASSES.HYBRID_C : SOURCE_CLASSES.PURE_C,
    source: shownSource,
    sourceBytes: rawBytes.length,
    sourceSha256,
    preprocessedSha256: compilationInput.sha256,
    compilationInput,
    dependencies,
    reasons,
    preprocessor: preprocessorIdentity(preprocessor),
  };
  result.digest = resultDigest(result);
  return inputSet.bind(attachCompilationInput(result, preprocessed.bytes), inputs);
}

async function classifyTargetSourcesAsync(targets, options = {}) {
  if (!Array.isArray(targets) || targets.length === 0) throw new Error('active target source list is missing');
  const preprocessor = options.preprocessor || resolvePreprocessor(options.config, options.inputs);
  const symbols = new Set();
  const producers = new Map();
  const uniqueJobs = [];
  const targetMeta = [];
  for (const target of targets) {
    if (!target || typeof target.symbol !== 'string' || typeof target.source !== 'string'
        || !Number.isInteger(target.bytes) || target.bytes <= 0) {
      throw new Error('active target source metadata is malformed');
    }
    const resolvedSource = path.resolve(ROOT, target.source);
    const relativeSource = path.relative(ROOT, resolvedSource);
    if (path.isAbsolute(target.source) || !relativeSource || relativeSource === '..'
        || relativeSource.startsWith(`..${path.sep}`) || path.isAbsolute(relativeSource)) {
      throw new Error(`active target source escapes the repository: ${target.source}`);
    }
    const key = target.symbol.toLowerCase();
    if (symbols.has(key)) throw new Error(`active target source is duplicated: ${target.symbol}`);
    symbols.add(key);
    const producer = target.compilationGroup ? target.compilationGroup.id : null;
    const prior = producer && producers.get(producer);
    const groupIdentity = producer ? JSON.stringify(target.compilationGroup) : null;
    if (prior && (prior.source !== target.source || prior.groupIdentity !== groupIdentity)) {
      throw new Error('compilation group source/contract drift');
    }
    let jobIndex;
    if (prior) {
      jobIndex = prior.jobIndex;
    } else {
      jobIndex = uniqueJobs.length;
      uniqueJobs.push({ source: target.source });
      if (producer) producers.set(producer, { source: target.source, groupIdentity, jobIndex });
    }
    targetMeta.push({ target, jobIndex });
  }
  const concurrency = (options.preprocess && !options.preprocessAsync) ? 1 : (options.concurrency || defaultConcurrency());
  const classifications = await mapConcurrent(uniqueJobs, concurrency, (job) => classifySourceAsync(job.source, {
    preprocessor,
    preprocess: options.preprocess,
    preprocessAsync: options.preprocessAsync,
  }));
  const preprocessorCtx = inputSet.context(preprocessor);
  const records = targetMeta.map(({ target, jobIndex }) => {
    const classification = classifications[jobIndex];
    const record = {
      symbol: target.symbol,
      bytes: target.bytes,
      ...classification,
    };
    if (classification[COMPILATION_INPUT_BYTES]) {
      attachCompilationInput(record, classification[COMPILATION_INPUT_BYTES]);
    }
    return inputSet.bind(record, preprocessorCtx);
  });
  const counts = {};
  const bytes = {};
  for (const name of Object.values(SOURCE_CLASSES)) {
    const selected = records.filter((target) => target.class === name);
    counts[name] = selected.length;
    bytes[name] = selected.reduce((sum, target) => sum + target.bytes, 0);
  }
  const unknown = records.filter((target) => target.class === SOURCE_CLASSES.UNKNOWN);
  if (unknown.length > 0) {
    throw new Error(`active target source classification is UNKNOWN: ${unknown.map((target) => target.symbol).join(', ')}`);
  }
  const assembly = records.filter((target) => target.class === SOURCE_CLASSES.ASM);
  if (assembly.length > 0) {
    throw new Error(`active C target has ASM source class: ${assembly.map((target) => target.symbol).join(', ')}`);
  }
  return {
    schemaVersion: 2,
    status: 'pass',
    preprocessor: preprocessorIdentity(preprocessor),
    counts,
    bytes,
    targets: records,
  };
}

function includeDirectoryInventory(preprocessor) {
  const results = [];
  for (const directory of preprocessor.includeDirectories) {
    const resolved = path.resolve(directory);
    const entries = [];
    function visit(dir) {
      for (const name of fs.readdirSync(dir).sort()) {
        const full = path.join(dir, name);
        const stat = fs.lstatSync(full);
        const rel = normalizePath(path.relative(resolved, full));
        if (stat.isSymbolicLink()) throw new Error(`source-policy include tree contains symlink: ${full}`);
        entries.push([rel, stat.isDirectory() ? 'd' : 'f']);
        if (stat.isDirectory()) visit(full);
      }
    }
    visit(resolved);
    results.push({ root: displayPath(resolved), sha256: sha256Buffer(Buffer.from(JSON.stringify(entries), 'utf8')) });
  }
  return results;
}

function writePreparedClassificationBundle(file, sourcePolicy) {
  if (!sourcePolicy || sourcePolicy.schemaVersion !== 2 || !Array.isArray(sourcePolicy.targets)) {
    throw new Error('prepared source-policy classification is malformed');
  }
  const inputBytesBySha = {};
  for (const record of sourcePolicy.targets) {
    const sha = record.compilationInput.sha256;
    if (!inputBytesBySha[sha]) {
      inputBytesBySha[sha] = compilationInputBytes(record).toString('base64');
    }
  }
  const payload = {
    schemaVersion: 1,
    sourcePolicy,
    inputBytesBySha,
  };
  fs.mkdirSync(path.dirname(file), { recursive: true });
  fs.writeFileSync(file, JSON.stringify(payload));
  return { path: file, sha256: sha256File(file) };
}

function readPreparedClassificationBundle(file, targets, expectedSha256 = null) {
  if (expectedSha256 && sha256File(file) !== expectedSha256) {
    throw new Error('prepared source-policy classification bundle identity drift');
  }
  const payload = JSON.parse(fs.readFileSync(file, 'utf8'));
  if (!payload || payload.schemaVersion !== 1 || !payload.sourcePolicy || !payload.inputBytesBySha) {
    throw new Error('prepared source-policy classification bundle is malformed');
  }
  const preprocessor = resolvePreprocessor();
  const expectedPre = preprocessorIdentity(preprocessor);
  if (JSON.stringify(payload.sourcePolicy.preprocessor) !== JSON.stringify(expectedPre)) {
    throw new Error('prepared source-policy preprocessor identity drift');
  }
  const sourcePolicy = payload.sourcePolicy;
  if (sourcePolicy.schemaVersion !== 2 || sourcePolicy.status !== 'pass'
      || !Array.isArray(sourcePolicy.targets) || sourcePolicy.targets.length !== targets.length) {
    throw new Error('prepared source-policy target census drift');
  }
  const verifiedFiles = new Map();
  function verifyUniqueFile(record, label) {
    const key = record.path.toLowerCase();
    const prior = verifiedFiles.get(key);
    if (prior) {
      if (prior.bytes !== record.bytes || prior.sha256 !== record.sha256) {
        throw new Error(`${label} identity drift: ${record.path}`);
      }
      return;
    }
    const actual = verifyRecordedInput(record, label);
    verifiedFiles.set(key, actual);
  }
  for (let i = 0; i < targets.length; i += 1) {
    const target = targets[i];
    const record = sourcePolicy.targets[i];
    if (!record || record.symbol !== target.symbol || record.source !== target.source
        || record.bytes !== target.bytes || record.sourceSha256 !== target.sourceSha256) {
      throw new Error(`prepared source-policy target mismatch: ${target.symbol}`);
    }
    verifyUniqueFile({ path: record.source, bytes: record.sourceBytes, sha256: record.sourceSha256 }, 'authored source');
    for (const dep of record.dependencies || []) verifyUniqueFile(dep, 'source dependency');
    const b64 = payload.inputBytesBySha[record.compilationInput.sha256];
    if (typeof b64 !== 'string') throw new Error(`prepared source-policy missing input bytes: ${target.symbol}`);
    const buf = Buffer.from(b64, 'base64');
    attachCompilationInput(record, buf);
    compilationInputBytes(record);
    if (resultDigest(record) !== record.digest) {
      throw new Error(`prepared source-policy digest drift: ${target.symbol}`);
    }
  }
  return sourcePolicy;
}

module.exports = {
  COMPILATION_INPUT_BYTES,
  POLICY_CONFIG_PATH,
  ROOT,
  SOURCE_CLASSES,
  classifySource,
  classifySourceAsync,
  classifyTargetSources,
  classifyTargetSourcesAsync,
  compilationInputBytes,
  dependencyIdentities,
  includeDirectoryInventory,
  loadPolicyConfig,
  parseDependencyFile,
  preprocessorIdentity,
  preprocessSource,
  preprocessSourceAsync,
  readPreparedClassificationBundle,
  resolvePreprocessor,
  scanSource,
  sha256Buffer,
  sha256File,
  tokenizeC,
  verifyClassificationInputs,
  writePreparedClassificationBundle,
};
