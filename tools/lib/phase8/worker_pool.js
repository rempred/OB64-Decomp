'use strict';

const path = require('path');
const { Worker } = require('worker_threads');
const textContract = require('../text_contract');
const auxiliaryProjection = require('../auxiliary_projection');
const inputSet = require('../matching/input_set');
const { fail } = require('../phase7_conventional');
const { defaultConcurrency } = require('../parallel');
const { targetTextOwners } = require('./common');
const { DEFAULT_PROFILE_ID, targetCompilerProfileId } = require('../compiler_profiles');
const { physicalInterface, multiOwnerPhysicalInterface, edgePadding } = require('./physical_interface');

function isProofWorkerEligible(target) {
  if (!target || typeof target !== 'object') return false;
  inputSet.assertProduction(inputSet.context(target));
  inputSet.assertProduction(inputSet.context(target.model));
  return !target.compilationGroup
    && !target.translationUnit
    && targetCompilerProfileId(target) === DEFAULT_PROFILE_ID
    && !target.compilerTextTrailingZeroBytes
    && !target.atomicText
    && !target.nativeTextTail
    && !target.auxiliaryProjection
    && !target.retainedLiteralReferences
    && !target.row?.retainedPadding
    && !(target.rows || []).some((row) => row?.retainedPadding)
    && !(target.textOwners || []).some((owner) => owner?.row?.retainedPadding)
    && !edgePadding(target)
    && !physicalInterface(target)
    && !multiOwnerPhysicalInterface(target)
    && targetTextOwners(target).length === 1
    && (target.row?.slices?.length || 1) === 1
    && (target.auxiliarySections || []).length === 0;
}

function cloneWorkerTarget(target) {
  const excluded = new Set(['model', 'descriptor', 'multiOwnerContract']);
  const cloned = {};
  for (const [key, value] of Object.entries(target)) {
    if (excluded.has(key)) continue;
    cloned[key] = value;
  }
  return cloned;
}

function defaultProofWorkerCount(itemCount, options = {}) {
  if (Number.isInteger(options.workerCount) && options.workerCount >= 1) {
    return Math.min(options.workerCount, itemCount);
  }
  return Math.max(1, Math.min(6, defaultConcurrency(), itemCount));
}

function buildWorkerShards(entries, workerCount, fieldName) {
  const count = Math.max(1, Math.min(workerCount, entries.length));
  const shards = Array.from({ length: count }, () => []);
  for (let i = 0; i < entries.length; i += 1) {
    shards[i % count].push(entries[i]);
  }
  return shards.filter((shard) => shard.length > 0).map((shard) => ({ [fieldName]: shard }));
}

function runProofWorkers(mode, expectedSymbols, shards, sharedPayload, options = {}) {
  if (shards.length === 0) return Promise.resolve(new Map());
  const { WORKER_SCRIPT } = require('../proof_worker');
  const expectedSet = new Set(expectedSymbols);
  if (expectedSet.size !== expectedSymbols.length) fail('duplicate expected proof worker target');
  const workers = [];
  let failing = false;
  let settled = false;
  return new Promise((resolve, reject) => {
    const resultsBySymbol = new Map();
    const states = [];
    function drainAndReject(error) {
      if (failing || settled) return;
      failing = true;
      const err = error instanceof Error ? error : new Error(String(error));
      Promise.allSettled(workers.map((worker) => {
        try { return worker.terminate(); } catch (_) { return Promise.resolve(); }
      })).then(() => {
        settled = true;
        reject(err);
      });
    }
    function maybeResolve() {
      if (failing || settled) return;
      if (states.length !== shards.length || !states.every((s) => s.gotMessage && s.exitedClean)) return;
      if (resultsBySymbol.size !== expectedSymbols.length) {
        drainAndReject(new Error(`proof worker omitted expected targets (${mode})`));
        return;
      }
      settled = true;
      resolve(resultsBySymbol);
    }
    const orderedShards = options.reverseShardOrder ? [...shards].reverse() : shards;
    try {
      for (const shard of orderedShards) {
        const worker = new Worker(WORKER_SCRIPT, {
          workerData: { ...sharedPayload, mode, ...shard },
        });
        workers.push(worker);
        const state = { gotMessage: false, exitedClean: false };
        states.push(state);
        worker.on('message', (message) => {
          if (failing || settled) return;
          if (state.gotMessage) {
            drainAndReject(new Error(`proof worker sent duplicate message (${mode})`));
            return;
          }
          state.gotMessage = true;
          if (!message || message.ok !== true || !Array.isArray(message.results)) {
            drainAndReject(new Error(message && message.error ? message.error : `proof worker failed (${mode})`));
            return;
          }
          for (const entry of message.results) {
            if (!entry || typeof entry.symbol !== 'string' || !expectedSet.has(entry.symbol) || resultsBySymbol.has(entry.symbol)) {
              drainAndReject(new Error(`proof worker target census drift (${mode}): ${entry && entry.symbol}`));
              return;
            }
            resultsBySymbol.set(entry.symbol, entry);
          }
          maybeResolve();
        });
        worker.on('error', (error) => drainAndReject(error));
        worker.on('exit', (code) => {
          if (failing || settled) return;
          if (!state.gotMessage || code !== 0) {
            drainAndReject(new Error(`proof worker exited abnormally (${mode}, code ${code})`));
            return;
          }
          state.exitedClean = true;
          maybeResolve();
        });
      }
    } catch (error) {
      drainAndReject(error);
    }
  });
}

function verifyDeferredCompileRecords(target, compiled, workerRecord) {
  if (!workerRecord || !workerRecord.textContract || !workerRecord.objectEvidence
      || !workerRecord.objectEvidence.artifacts) {
    fail('deferred compile evidence is malformed: ' + target.symbol);
  }
  const artifacts = workerRecord.objectEvidence.artifacts;
  if (!artifacts.compilationInput
      || artifacts.compilationInput.path !== compiled.compilationInput.path
      || artifacts.compilationInput.bytes !== compiled.compilationInput.bytes
      || artifacts.compilationInput.sha256 !== compiled.compilationInput.sha256
      || !artifacts.compilerAssembly
      || artifacts.compilerAssembly.path !== compiled.compilerAssemblyRelative
      || artifacts.compilerAssembly.sha256 !== compiled.compilerAssemblySha256
      || !artifacts.assemblerInput
      || artifacts.assemblerInput.path !== compiled.linkedAssemblyRelative
      || artifacts.assemblerInput.sha256 !== compiled.linkedAssemblySha256
      || !artifacts.rawObject
      || artifacts.rawObject.path !== compiled.proofObjectRelative
      || artifacts.rawObject.sha256 !== compiled.proofObjectSha256
      || !artifacts.strippedObject
      || artifacts.strippedObject.path !== compiled.objectRelative
      || artifacts.strippedObject.sha256 !== compiled.objectSha256
      || artifacts.unsplitAssemblerObject !== null) {
    fail('deferred compile artifact identity drift: ' + target.symbol);
  }
}

module.exports = {
  isProofWorkerEligible,
  cloneWorkerTarget,
  defaultProofWorkerCount,
  buildWorkerShards,
  runProofWorkers,
  verifyDeferredCompileRecords,
};
