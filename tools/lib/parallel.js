'use strict';

const childProcess = require('child_process');
const os = require('os');

function defaultConcurrency() {
  const override = process.env.OB64_JOBS;
  if (override !== undefined && override !== '') {
    const parsed = Number.parseInt(override, 10);
    if (Number.isInteger(parsed) && parsed >= 1 && parsed <= 64) return parsed;
  }
  const cpus = typeof os.availableParallelism === 'function'
    ? os.availableParallelism()
    : (os.cpus() || []).length;
  const available = cpus || 1;
  return available > 4 ? Math.min(available - 2, 12) : Math.max(1, available);
}

async function mapConcurrent(items, concurrency, workerFn) {
  if (!Array.isArray(items)) throw new Error('mapConcurrent items must be an array');
  if (items.length === 0) return [];
  const limit = Math.max(1, Math.min(Number.isInteger(concurrency) ? concurrency : defaultConcurrency(), items.length));
  const results = new Array(items.length);
  let nextIndex = 0;
  let failure = null;

  async function worker() {
    while (!failure) {
      const index = nextIndex;
      if (index >= items.length) return;
      nextIndex += 1;
      try {
        results[index] = await workerFn(items[index], index);
      } catch (error) {
        if (!failure) failure = error;
        return;
      }
    }
  }

  const workers = [];
  for (let i = 0; i < limit; i += 1) workers.push(worker());
  await Promise.all(workers);
  if (failure) throw failure;
  return results;
}

function spawnAsync(executable, args, options = {}) {
  return new Promise((resolve) => {
    const encoding = options.encoding === undefined ? null : options.encoding;
    const maxBuffer = options.maxBuffer || 64 * 1024 * 1024;
    const child = childProcess.spawn(executable, args, {
      cwd: options.cwd,
      env: options.env,
      windowsHide: options.windowsHide !== false,
      stdio: ['ignore', 'pipe', 'pipe'],
    });
    const stdoutChunks = [];
    const stderrChunks = [];
    let stdoutLength = 0;
    let stderrLength = 0;
    let settled = false;
    let spawnError = null;

    function finish(status, signal) {
      if (settled) return;
      settled = true;
      const stdoutBuf = Buffer.concat(stdoutChunks, stdoutLength);
      const stderrBuf = Buffer.concat(stderrChunks, stderrLength);
      resolve({
        status,
        signal,
        error: spawnError,
        stdout: encoding ? stdoutBuf.toString(encoding) : stdoutBuf,
        stderr: encoding ? stderrBuf.toString(encoding) : stderrBuf,
      });
    }

    function onChunk(chunks, lengthSetter, lengthGetter, chunk) {
      const next = lengthGetter() + chunk.length;
      if (next > maxBuffer) {
        spawnError = new Error(`spawnAsync maxBuffer (${maxBuffer}) exceeded for ${executable}`);
        try { child.kill(); } catch (_) { /* ignore */ }
        finish(null, 'SIGTERM');
        return;
      }
      chunks.push(chunk);
      lengthSetter(next);
    }

    child.stdout.on('data', (chunk) => onChunk(stdoutChunks, (v) => { stdoutLength = v; }, () => stdoutLength, chunk));
    child.stderr.on('data', (chunk) => onChunk(stderrChunks, (v) => { stderrLength = v; }, () => stderrLength, chunk));
    child.on('error', (error) => {
      spawnError = error;
      finish(null, null);
    });
    child.on('close', (code, signal) => {
      finish(code, signal);
    });
  });
}

async function runAsync(executable, args, options = {}) {
  const result = await spawnAsync(executable, args, {
    cwd: options.cwd,
    encoding: 'utf8',
    windowsHide: true,
    maxBuffer: options.maxBuffer || 128 * 1024 * 1024,
    env: options.env || process.env,
  });
  if (result.error) throw result.error;
  if (result.status !== 0) {
    const output = [result.stdout, result.stderr].filter(Boolean).join('\n');
    throw new Error(`Phase 7 conventional build failure: command exited ${result.status}: ${executable} ${args.join(' ')}\n${output}`);
  }
  return result;
}

module.exports = {
  defaultConcurrency,
  mapConcurrent,
  spawnAsync,
  runAsync,
};
