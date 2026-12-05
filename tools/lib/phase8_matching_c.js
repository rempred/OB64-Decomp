'use strict';

const fs = require('fs');
const path = require('path');
const { isDeepStrictEqual } = require('util');
const {
  projectInterior, interiorRecord, interiorRecords, buildInteriorObject, verifyInteriorArtifacts,
} = require('./auxiliary_interior');
const textContract = require('./text_contract');
const preparedLink = require('./prepared_link_view');
const { targetStage } = require('./verification_profile');
const auxiliaryProjection = require('./auxiliary_projection');
const literals = require('./retained_literal_references');
const compilationGroups = require('./compilation_groups');
const atomic = require('./atomic_owner_union');
const {
  ROOT,
  SHIM_TEXT,
  OBJDUMP_SHIM_TEXT,
  elfSectionBytes,
  elfStructuralReport,
  ensureDir,
  fail,
  hex,
  normalizePath,
  parseElf32BigEndian,
  parseElfFile,
  readJson,
  renderLinkerScript,
  run,
  sha256Buffer,
  sha256File,
  verifyElfAgainstModel,
  verifyMap,
  verifyRom,
  verifyRuntimeTools,
  writeJson,
} = require('./phase7_conventional');
const {
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  MULTI_OWNER_CONFIG_PATH,
  auxiliaryInputSection,
  isMixedAuxiliary,
  loadActiveTargetModel,
  compilerOccurrencePaddingBytes,
  validateAuxiliaryOwnerGroups,
} = require('./active_targets');
const { splitRelocatableTextSection, validateCompilerFunctionPartition } = require('./elf_text_split');
const {
  POLICY_CONFIG_PATH,
  SOURCE_CLASSES,
  classifyTargetSources,
  classifyTargetSourcesAsync,
  compilationInputBytes,
  createVerifiedInputPass,
  verifyClassificationInputs,
  verifyRecordedInputsFresh,
} = require('./source_policy');
const { defaultConcurrency, mapConcurrent, runAsync } = require('./parallel');
const { measureAsync } = require('./verification_profile');
const { Worker } = require('worker_threads');
const inputSet = require('./matching/input_set');

const constructionRepresentations = new WeakMap();

function isProofWorkerEligible(target) {
  if (!target || typeof target !== 'object') return false;
  inputSet.assertProduction(inputSet.context(target));
  inputSet.assertProduction(inputSet.context(target.model));
  return !target.compilationGroup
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
  const { WORKER_SCRIPT } = require('./proof_worker');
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

function legalizeCop1BinaryAssembly(text) {
  const functions = Object.freeze({
    'add.s': 0x00,
    'sub.s': 0x01,
    'mul.s': 0x02,
    'div.s': 0x03,
  });
  return text.replace(
    /^([ \t]*)(add\.s|sub\.s|mul\.s|div\.s)[ \t]+\$f(\d+)[ \t]*,[ \t]*\$f(\d+)[ \t]*,[ \t]*\$f(\d+)[ \t]*(\r?)$/gm,
    (line, indent, mnemonic, fdText, fsText, ftText, carriageReturn) => {
      const fd = Number(fdText);
      const fs = Number(fsText);
      const ft = Number(ftText);
      if (fd > 31 || fs > 31 || ft > 31) fail(`KMC compiler emitted a malformed ${mnemonic} register`);
      const word = (0x46000000 | (ft << 16) | (fs << 11) | (fd << 6) | functions[mnemonic]) >>> 0;
      return `${indent}.word\t0x${word.toString(16).toUpperCase().padStart(8, '0')}${carriageReturn}`;
    },
  );
}

function adjustSectionAssembly(compilerAssembly, sectionName, options = {}) {
  if (!Buffer.isBuffer(compilerAssembly)) fail('compiler assembly is not a byte buffer');
  if (typeof sectionName !== 'string' || !/^\.ob64\.r[0-9]+(?:\.s[0-9]+)?$/.test(sectionName)) {
    fail('target section name is malformed');
  }
  const text = compilerAssembly.toString('utf8');
  if (!Buffer.from(text, 'utf8').equals(compilerAssembly)) fail('compiler assembly is not exact UTF-8');
  const textMatches = [...text.matchAll(/^[ \t]*\.text[ \t]*(\r?)$/gm)];
  const broadTextMatches = text.match(/^[ \t]*\.text\b[^\r\n]*$/gm) || [];
  const explicitSectionLines = [...text.matchAll(/^[ \t]*\.section\b([^\r\n]*)(\r?)$/gm)];
  const shorthandDataSections = text.match(/^[ \t]*\.(?:data|bss|rdata|sdata|sbss)\b[^\r\n]*$/gm) || [];
  const allowAuxiliaryReadOnlySections = options.allowAuxiliaryReadOnlySections === true;
  const auxiliarySections = options.auxiliarySections === undefined ? [] : options.auxiliarySections;
  if (!Array.isArray(auxiliarySections)) fail('KMC auxiliary-section contract is malformed');
  if (allowAuxiliaryReadOnlySections && auxiliarySections.length > 0) {
    fail('KMC scratch and canonical auxiliary-section policies cannot be combined');
  }
  const composedGroup = options.composedGroup;
  if (composedGroup !== undefined) {
    const projection = auxiliaryProjection.groupContract(composedGroup);
    const tables = projection.segments.filter(segment => segment.kind === 'payload');
    let end = 0;
    const occurrences = auxiliaryProjection.groupOccurrences(composedGroup).map(segment => {
      const record = { label: segment.label, offset: '0x' + segment.offset.toString(16).toUpperCase().padStart(8, '0'),
        bytes: segment.bytes, entries: segment.bytes / 4, alignment: projection.alignment,
        alignmentDirectives: segment.alignmentDirectives,
        ...(segment.offset > end ? { paddingBefore: { offset: '0x' + end.toString(16).toUpperCase().padStart(8, '0'),
          bytes: segment.offset - end, expectedSha256: sha256Buffer(Buffer.alloc(segment.offset - end)) } } : {}) };
      end = segment.offset + segment.bytes; return record;
    });
    if (allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions
        || composedGroup.owners?.[0]?.sectionName !== sectionName
        || !sameJson(auxiliarySections, [{ compilerSection: '.rodata', outputSection: tables[0].outputSection,
          bytes: end, compilerOccurrences: occurrences }])) fail('composed auxiliary grammar context drift');
  }
  let adjusted = text;
  if (auxiliarySections.length > 0) {
    const auxiliary = auxiliarySections[0];
    const isMixed = isMixedAuxiliary(auxiliary);
    const compilerOccurrences = auxiliary && auxiliary.compilerOccurrences;
    const hasSourceObjectPrefix = auxiliary && Object.prototype.hasOwnProperty.call(
      auxiliary,
      'sourceObjectPrefix',
    );
    if ((hasSourceObjectPrefix || isMixed) && compilerOccurrences === undefined) {
      fail('KMC target source-object prefix compiler grammar is missing: ' + sectionName);
    }
    const occurrenceCount = compilerOccurrences === undefined ? 1 : compilerOccurrences.length;
    const minimumCompilerOccurrences = isMixed || hasSourceObjectPrefix || composedGroup !== undefined ? 1 : 2;
    if (auxiliarySections.length !== 1
        || auxiliary.compilerSection !== '.rodata'
        || typeof auxiliary.outputSection !== 'string'
        || !/^\.ob64\.r[0-9]+(?:\.s[0-9]+)?$/.test(auxiliary.outputSection)
        || auxiliarySections[0].outputSection === sectionName
        || options.legalizeCop1BinaryInstructions === true
        || (compilerOccurrences !== undefined && (
          !Array.isArray(compilerOccurrences)
            || compilerOccurrences.length < minimumCompilerOccurrences
        ))
        || textMatches.length !== occurrenceCount + 1
        || broadTextMatches.length !== textMatches.length
        || explicitSectionLines.length !== occurrenceCount
        || shorthandDataSections.length !== 0) {
      fail('KMC target auxiliary-section grammar drift: ' + sectionName);
    }
    if (isMixed && hasSourceObjectPrefix && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE'])) {
      const beforeFirstRodata = text.slice(0, explicitSectionLines[0].index);
      if (!/^[ \t]+li\.[ds]\b/m.test(beforeFirstRodata)) {
        fail('KMC mixed auxiliary SHF_WRITE requires li.d/li.s before first .section .rodata: ' + sectionName);
      }
    }
    let occurrenceCursor = 0;
    for (const [occurrenceIndex, explicit] of explicitSectionLines.entries()) {
      const exactSection = /^[ \t]+(\.[A-Za-z0-9_.]+)[ \t]*$/.exec(explicit[1]);
      if (!exactSection
          || exactSection[1] !== auxiliary.compilerSection
          || !(textMatches[occurrenceIndex].index < explicit.index
            && explicit.index < textMatches[occurrenceIndex + 1].index)) {
        fail('KMC target auxiliary-section grammar drift: ' + sectionName);
      }
      if (compilerOccurrences === undefined) continue;
      const occurrence = compilerOccurrences[occurrenceIndex];
      if (!occurrence || typeof occurrence.label !== 'string' || !/^\.L[0-9]+$/.test(occurrence.label)
          || !Array.isArray(occurrence.alignmentDirectives)
          || !Number.isInteger(occurrence.entries) || occurrence.entries <= 0
          || occurrence.bytes !== occurrence.entries * 4) {
        fail('KMC target auxiliary occurrence contract drift: ' + sectionName);
      }
      const block = text.slice(explicit.index + explicit[0].length, textMatches[occurrenceIndex + 1].index);
      const meaningfulLines = block.split(/\r?\n/).map((line) => line.trim())
        .filter((line) => line.length > 0 && !line.startsWith('#'));
      const labelLine = occurrence.label + ':';
      const labelIndex = meaningfulLines.indexOf(labelLine);
      const declarationMatches = text.match(new RegExp(
        '^[ \\t]*' + occurrence.label.replace('.', '\\.') + ':[ \\t]*(?:\\r)?$',
        'gm',
      )) || [];
      const alignmentDirectives = meaningfulLines.slice(0, labelIndex).map((line) => {
        const match = /^\.align[ \t]+([0-9]+)$/.exec(line);
        return match ? Number.parseInt(match[1], 10) : null;
      });
      const words = meaningfulLines.slice(labelIndex + 1);
      if (labelIndex < 0
          || declarationMatches.length !== 1
          || !sameJson(alignmentDirectives, occurrence.alignmentDirectives)
          || words.length !== occurrence.entries
          || words.some((line) => !/^\.word[ \t]+\.L[0-9]+$/.test(line))) {
        fail('KMC target auxiliary occurrence grammar drift: ' + sectionName + ' ' + occurrence.label);
      }
      if (isMixed) {
        if (Object.prototype.hasOwnProperty.call(occurrence, 'paddingBefore')
            || !Number.isInteger(occurrence.offsetNumber)
            || !Number.isInteger(occurrence.endOffsetNumber)
            || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
            || occurrence.offsetNumber < occurrenceCursor
            || occurrence.endOffsetNumber > auxiliary.bytes) {
          fail('KMC target mixed auxiliary occurrence layout drift: ' + sectionName + ' ' + occurrence.label);
        }
        occurrenceCursor = occurrence.endOffsetNumber;
      } else {
        const paddingBytes = compilerOccurrencePaddingBytes(occurrence, occurrenceCursor, sectionName);
        occurrenceCursor += paddingBytes + occurrence.bytes;
      }
    }
    if (compilerOccurrences !== undefined && !isMixed && occurrenceCursor !== auxiliary.bytes) {
      fail('KMC target auxiliary occurrence extent drift: ' + sectionName);
    }
    if (!isMixed) {
      adjusted = adjusted.replace(
        /^[ \t]*\.section\b[^\r\n]*(\r?)$/gm,
        (_, carriageReturn) => `.section ${auxiliary.outputSection},"a",@progbits${carriageReturn}`,
      );
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/gm,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  } else if (!allowAuxiliaryReadOnlySections) {
    if (textMatches.length !== 1
        || broadTextMatches.length !== textMatches.length
        || explicitSectionLines.length !== 0
        || shorthandDataSections.length !== 0) {
      fail('KMC target assembly section grammar drift: ' + sectionName);
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/m,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  } else {
    if (textMatches.length === 0) fail('KMC scratch assembly section grammar drift: ' + sectionName);
    const explicitSections = explicitSectionLines.map((match) => {
      const exact = /^[ \t]+(\.[A-Za-z0-9_.]+)[ \t]*$/.exec(match[1]);
      return exact ? exact[1] : null;
    });
    if (broadTextMatches.length !== textMatches.length
        || shorthandDataSections.length !== 0
        || explicitSections.some((name) => name !== '.rodata')) {
      fail('KMC scratch assembly owns a non-read-only auxiliary section');
    }
    adjusted = adjusted.replace(
      /^[ \t]*\.text[ \t]*(\r?)$/gm,
      (_, carriageReturn) => `.section ${sectionName},"ax",@progbits${carriageReturn}`,
    );
  }
  return Buffer.from(options.legalizeCop1BinaryInstructions === true
    ? legalizeCop1BinaryAssembly(adjusted)
    : adjusted, 'utf8');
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

function edgeInterfaceSymbols(phase8) {
  return [...new Set([...Object.keys(phase8.linkSymbols || {}), ...phase8.targets.flatMap(target =>
    [...(target.expectedRelocations || []).map(r=>r.symbol), ...(target.auxiliarySections || []).flatMap(a=>(a.expectedRelocations || []).map(r=>r.symbol))])])];
}
function physicalInterface(target) { return require('./logical_functions').physicalInterface(target); }
function multiOwnerPhysicalInterface(target) { return require('./logical_functions').multiOwnerPhysicalInterface(target); }
function verifyMultiOwnerPhysicalInterface(elf, target, linked = false) {
  const descriptor = multiOwnerPhysicalInterface(target);
  if (!descriptor) return null;
  const owner = target.textOwners[0], sections = elf.sections.filter(s => s.name === descriptor.sectionName);
  const symbols = elf.symbols.filter(s => s.name === descriptor.symbol);
  if (sections.length !== 1 || symbols.length !== 1 || symbols[0].sectionIndex !== sections[0].index
      || symbols[0].value !== (linked ? owner.vramStartNumber : 0) || symbols[0].size !== 0
      || symbols[0].binding !== 1 || symbols[0].symbolType !== 2 || symbols[0].visibility !== 0) {
    fail('multi-owner physical interface metadata drift');
  }
  return symbols[0];
}
function projectMultiOwnerPhysicalInterface(buffer, target) {
  const descriptor = multiOwnerPhysicalInterface(target);
  if (!descriptor) fail('multi-owner physical interface derivation not admitted');
  const parse = require('./phase7_conventional').parseElf32BigEndian;
  const native = parse(buffer), owners = targetTextOwners(target);
  const source = native.sections.filter(s => s.name === target.sectionName);
  const functions = native.symbols.filter(s => s.symbolType === 2 && s.sectionIndex !== 0);
  const fn = functions[0];
  if (source.length !== 1 || source[0].size !== descriptor.logicalBytes || source[0].type !== 1
      || source[0].flags !== 6 || source[0].address !== 0 || functions.length !== 1
      || fn.name !== descriptor.primary || fn.value !== 0 || fn.size !== descriptor.logicalBytes
      || fn.binding !== 1 || fn.visibility !== 0 || fn.sectionIndex !== source[0].index
      || native.symbols.some(s => owners.some(owner => owner.symbol === s.name))) {
    fail('multi-owner physical interface raw compiler census');
  }
  // This is a compiler partition, not a replacement of accepted owner identity.
  const split = splitRelocatableTextSection(buffer, target.sectionName, owners.map((owner, i) => ({
    sectionName: owner.sectionName, bytes: owner.bytes, symbol: i === 0 ? target.symbol : owner.symbol,
    symbolSize: i === 0 ? descriptor.logicalBytes : 0,
  })));
  const intermediate = parse(split.buffer);
  const sections = owners.map(owner => intermediate.sections.find(s => s.name === owner.sectionName));
  const splitFunctions = intermediate.symbols.filter(s => sections.some(section => section.index === s.sectionIndex) && s.symbolType === 2);
  if (splitFunctions.length !== owners.length || intermediate.symbols.some(s => s.name === descriptor.symbol)) {
    fail('multi-owner physical interface split census');
  }
  for (const [i, owner] of owners.entries()) {
    const matches = splitFunctions.filter(s => s.name === (i === 0 ? target.symbol : owner.symbol));
    if (matches.length !== 1 || matches[0].sectionIndex !== sections[i].index || matches[0].value !== 0
        || matches[0].size !== (i === 0 ? descriptor.logicalBytes : 0) || matches[0].binding !== 1
        || matches[0].visibility !== 0) fail('multi-owner physical interface split symbol drift');
  }
  const beforeRelocations = relocationRecords(intermediate, target);
  if (!sameJson(beforeRelocations, target.expectedRelocations)) fail('multi-owner physical interface relocation contract drift');
  const appended = require('./elf_text_split').appendPhysicalInterface(split.buffer, {
    schemaVersion: 1, kind: 'registered-primary-physical-interface', symbol: descriptor.symbol,
    primary: descriptor.primary, sectionName: descriptor.sectionName, offset: 0, bytes: 0,
    binding: 1, symbolType: 2, visibility: 0,
  });
  const derived = parse(appended.buffer);
  verifyMultiOwnerPhysicalInterface(derived, target);
  verifyCompilerTextFunctions(derived, target, derived.sections.find(s => s.name === target.sectionName));
  if (!sameJson(relocationRecords(derived, target), beforeRelocations)) fail('multi-owner physical interface changed relocations');
  return { ...appended, splitResult: split, splitIntermediateSha256: sha256Buffer(split.buffer),
    nativeFunctions: functions, splitFunctions, normalizedRelocations: beforeRelocations };
}
function verifyPhysicalInterface(elf, target, linked=false) {
  const d=physicalInterface(target);if(!d)return null;
  const sections=elf.sections.filter(s=>s.name===d.sectionName),symbols=elf.symbols.filter(s=>s.name===d.symbol);
  if(sections.length!==1||symbols.length!==1||symbols[0].sectionIndex!==sections[0].index
      ||symbols[0].value!==(linked?target.vramStartNumber:0)||symbols[0].size!==0||symbols[0].binding!==1||symbols[0].symbolType!==2||symbols[0].visibility!==0)fail('derived physical interface metadata');
  return symbols[0];
}
function projectPhysicalInterface(buffer,target) {
  const d=physicalInterface(target);if(!d)fail('physical interface derivation not admitted');
  const elf=require('./phase7_conventional').parseElf32BigEndian(buffer),section=elf.sections.find(s=>s.name===target.sectionName);
  verifyCompilerTextFunctions(elf,target,section,false,true);
  const result=require('./elf_text_split').appendPhysicalInterface(buffer,d);
  verifyPhysicalInterface(require('./phase7_conventional').parseElf32BigEndian(result.buffer),target);
  return result;
}
function edgePadding(target) { return target.row?.retainedPadding ? require('./phase7_conventional').retainedPaddingSlices(target.row) : null; }

// Authenticated literal fallback only: no relocation is silently removed with a cut.
function edgeFixedReferenceRecords(target,elf){
  const records=[],body=edgePadding(target)?.body;if(!body)return records;
  const expected=require('./logical_functions').fixedEntryInterfaces(target);
  if(expected.length){const parsed=parseElf32BigEndian(elf.buffer);if(!sameJson(parsed.header,elf.header)||!sameJson(parsed.sections,elf.sections)||!sameJson(parsed.symbols,elf.symbols))fail('fixed entry original native census drift');}
  for(const symbol of elf.symbols.filter(s=>elf.sections[s.sectionIndex]?.name===body.sectionName)){
    const binding=require('./logical_functions').fixedEntryInterface(target,symbol.name);if(!binding)continue;
    const section=elf.sections[symbol.sectionIndex];
    if(elf.symbols.filter(s=>s.name===symbol.name).length!==1||!section||section.name!==body.sectionName
      ||symbol.binding!==0||![0,1].includes(symbol.symbolType)||symbol.value!==0||symbol.size!==0||symbol.visibility!==0)fail('fixed entry original marker census');
    const source=fs.readFileSync(path.join(ROOT,binding.originalAssembly),'utf8'),original=require('./word_asm').assembleWordAsmText(source).bytes;
    const pieces=target.row.slices.map(slice=>{const matches=elf.sections.filter(s=>s.name===slice.sectionName);if(matches.length!==1||matches[0].size!==slice.bytes)fail('fixed entry complete original section census');return Buffer.from(elfSectionBytes(elf,matches[0]));});
    if(!Buffer.concat(pieces).equals(original))fail('fixed entry original physical bytes');
    records.push({binding,originalMarker:{name:symbol.name,value:symbol.value,size:symbol.size,binding:symbol.binding,symbolType:symbol.symbolType,visibility:symbol.visibility,sectionName:section.name}});
  }
  if(records.length!==expected.length)fail('fixed entry original marker missing');
  return records;
}
function verifyEdgeFallback(target, elf, interfaces = []) {
  const edge = edgePadding(target);
  if (!edge) return null;
  if (elf.sections.some(s => [4,9].includes(s.type) && s.size)) fail('retained padding fallback has relocations');
  const body=elf.sections.filter(s=>s.name===edge.body.sectionName), kept=elf.sections.filter(s=>s.name===edge.retained.sectionName);
  if(body.length!==1||kept.length!==1||body[0].size!==edge.body.bytes||kept[0].size!==edge.retained.bytes)fail('retained padding fallback section census');
  const functions = new Set(target.compilerTextFunctions.map(fn=>fn.symbol));
  const physical=elf.symbols.filter(s=>s.name===target.row.part.name);
  const originalSymbolSlice=target.row.slices.find(s=>target.row.romStart+target.row.part.symbolByteOffset>=s.romStart&&target.row.romStart+target.row.part.symbolByteOffset<s.romEndExclusive);
  const physicalSection=elf.sections.find(s=>s.name===originalSymbolSlice?.sectionName);
  if(physical.length!==1||physical[0].binding!==1||physical[0].symbolType!==2||physical[0].size!==0||physical[0].visibility!==0
      ||physical[0].sectionIndex!==physicalSection?.index||physical[0].value!==target.row.romStart+target.row.part.symbolByteOffset-originalSymbolSlice.romStart)fail('retained padding physical symbol drift');
  const fixedReferences=edgeFixedReferenceRecords(target,elf);
  const omitted=[];
  for(const sym of elf.symbols.filter(s=>s.sectionIndex===body[0].index)) {
    if(sym.symbolType===3&&!sym.name&&sym.value===0&&sym.size===0&&sym.binding===0&&sym.visibility===0)continue;
    if(functions.has(sym.name)) {
      const fn=target.compilerTextFunctions.find(fn=>fn.symbol===sym.name);
      if(sym.value!==fn.offsetNumber||sym.size!==0||sym.visibility!==0 || (sym.name===target.row.part.name ? sym.binding!==1||sym.symbolType!==2 : sym.binding!==0||![0,1].includes(sym.symbolType)))fail('retained padding original body marker drift');
      continue;
    }
    if(sym===physical[0]) continue; // Exact independently authenticated physical interface, not an omitted LOCAL.
    if(fixedReferences.some(record=>record.originalMarker.name===sym.name))continue;
    // The existing source splitter creates this untyped entry, not a callable.
    const sliceMarker='__ob64_row_'+String(target.row.index).padStart(4,'0')+'_slice_'+edge.body.sliceIndex;
    if(sym.name===sliceMarker&&sym.binding===1&&[0,1].includes(sym.symbolType)&&sym.value===0&&sym.size===0&&sym.visibility===0)continue;
    if(sym.binding!==0||![0,1].includes(sym.symbolType)||sym.size!==0||sym.visibility!==0||sym.value<0||sym.value>=body[0].size
        ||interfaces.includes(sym.name))fail('retained padding referenced or significant original symbol');
    omitted.push({name:sym.name,value:sym.value,binding:sym.binding,symbolType:sym.symbolType,size:sym.size,visibility:sym.visibility});
  }
  return omitted;
}
function verifyEdgePhysicalOwner(target, fallback, pruned, cObject, linked, baserom, interfaces = []) {
  const edge=edgePadding(target); if(!edge)return null;
  const omitted=verifyEdgeFallback(target,fallback,interfaces), chunks=[];
  if(physicalInterface(target)) {
    verifyPhysicalInterface(cObject,target);verifyPhysicalInterface(linked,target,true);
    if(pruned.symbols.some(s=>s.name===target.row.part.name))fail('removed physical interface survived pruning');
  }
  for(const slice of target.row.slices) {
    const section=(elf)=>{const found=elf.sections.filter(s=>s.name===slice.sectionName);if(found.length!==1||found[0].size!==slice.bytes||found[0].type!==1||found[0].flags!==6)fail('retained padding physical section shape');return found[0];};
    const originalSection=section(fallback), linkedSection=section(linked);
    // Reconstruct the same full slice mapping required by the generic verifier.
    const loads=linked.programHeaders.filter(h=>h.type===1 && h.vaddr===slice.vramStart
      && h.paddr===slice.romStart && h.fileSize===slice.bytes && h.memorySize===slice.bytes);
    if(linkedSection.address!==slice.vramStart || loads.length!==1 || loads[0].flags!==5
        || loads[0].offset!==linkedSection.offset
        || loads[0].offset+loads[0].fileSize>linked.buffer.length)fail('retained padding physical load mapping');
    const containing=linked.programHeaders.filter(h=>h.type===1 && h.fileSize>0
      && h.offset<linkedSection.offset+linkedSection.size && linkedSection.offset<h.offset+h.fileSize);
    if(containing.length!==1 || containing[0]!==loads[0])fail('retained padding physical load containment');
    const original=Buffer.from(elfSectionBytes(fallback,originalSection)), result=Buffer.from(elfSectionBytes(linked,linkedSection));
    if(!original.equals(result)||!result.equals(baserom.subarray(slice.romStart,slice.romEndExclusive)))fail('retained padding complete physical bytes');
    const keeper=slice.retainedPaddingId?pruned:cObject, forbidden=slice.retainedPaddingId?cObject:pruned;
    const keptSection=section(keeper);
    if(forbidden.sections.some(s=>s.name===slice.sectionName))fail('retained padding mixed section custody');
    if(slice.retainedPaddingId) {
      if(!Buffer.from(elfSectionBytes(pruned,keptSection)).equals(original))fail('retained padding pruned payload drift');
      // Literal fallback admission rejects relocations throughout this chunk.
      // Objcopy may renumber sections/symbols, but must conserve retained semantics.
      if(pruned.sections.some(s=>[4,9].includes(s.type)&&s.size))fail('retained padding pruned relocations');
      const census=(elf,sh)=>elf.symbols.filter(s=>s.sectionIndex===sh.index).map(s=>({
        name:s.name,value:s.value,size:s.size,binding:s.binding,symbolType:s.symbolType,visibility:s.visibility,
      })).sort((a,b)=>JSON.stringify(a).localeCompare(JSON.stringify(b)));
      if(!sameJson(census(fallback,originalSection),census(pruned,keptSection)))fail('retained padding pruned symbol provenance');
    }
    chunks.push(result);
  }
  const expected=baserom.subarray(target.row.romStart,target.row.romEndExclusive), bytes=Buffer.concat(chunks);
  if(!bytes.equals(expected)||bytes.length!==target.row.bytes)fail('retained padding full owner union');
  const physical=linked.symbols.filter(s=>s.name===target.row.part.name&&s.sectionIndex!==0);
  const physicalAddress=target.row.slices[0].vramStart+target.row.part.symbolByteOffset;
  if(physical.length!==1||physical[0].value!==physicalAddress||physical[0].binding!==1||physical[0].symbolType!==2||physical[0].visibility!==0
      ||physical[0].size!==(target.symbol===target.row.part.name?primaryCompilerFunctionBytes(target):0))fail('retained padding linked physical interface');
  const stem='__ob64_r'+String(target.row.index).padStart(4,'0');
  for(const [suffix,value] of Object.entries({rom_start:target.row.romStart,rom_end:target.row.romEndExclusive,vram_start:target.row.slices[0].vramStart,vram_end:target.row.slices.at(-1).vramEndExclusive})) {
    const matches=linked.symbols.filter(s=>s.name===stem+'_'+suffix);
    if(matches.length!==1||matches[0].value!==value||matches[0].binding!==1)fail('retained padding envelope interface');
  }
  const fixedEntryReferences=edgeFixedReferenceRecords(target,fallback).map(record=>{
    const d=record.binding,name=d.name,matches=linked.symbols.filter(s=>s.name===name);
    const parsed=parseElf32BigEndian(linked.buffer);if(!sameJson(parsed.symbols,linked.symbols)||!sameJson(parsed.sections,linked.sections))fail('fixed entry linked native census drift');
    if(pruned.symbols.some(s=>s.name===name)||cObject.symbols.some(s=>s.name===name)
      ||matches.length!==1||matches[0].value!==d.address||Object.entries(d.linkedMetadata).some(([key,value])=>matches[0][key]!==value))fail('fixed entry linked ABS custody');
    return {...record,originalLocalRemoved:true,externalNameServedBy:'existing-canonical-fixed-ABS',linkedAlias:{name,value:matches[0].value,...d.linkedMetadata}};
  });
  return {...(fixedEntryReferences.length?{fixedEntryReferences}:{}),rowIndex:target.row.index,bytes:target.row.bytes,romStart:target.row.romStart,romEndExclusive:target.row.romEndExclusive,
    originalAssembly:target.originalAssembly,originalAssemblySha256:target.originalAssemblySha256,sha256:sha256Buffer(bytes),rawBytesExact:true,
    retainedPadding:edge.record,omittedLocalSymbols:omitted,...(physicalInterface(target)?{physicalInterface:physicalInterface(target)}:{})};
}
function targetRetainedAssemblySlices(target) {
  const ownersByRow = new Map();
  for (const owner of targetTextOwners(target)) {
    const row = owner.row
      || (Array.isArray(target.rows) ? target.rows.find((candidate) => candidate.index === owner.rowIndex) : null)
      || (target.row && target.row.index === owner.rowIndex ? target.row : null);
    if (!row || row.index !== owner.rowIndex || row.primaryId !== owner.primaryId
        || row.inputKind !== 'tracked-assembly' || !row.part
        || row.part.chunkIndex !== owner.chunkIndex
        || row.part.file !== owner.originalAssembly
        || row.part.sha256 !== owner.originalAssemblySha256
        || !Array.isArray(row.slices)) {
      fail('target accepted-row provenance is malformed: ' + target.symbol + ' ' + owner.sectionName);
    }
    const ownerSlices = row.slices.filter((slice) => slice.sectionName === owner.sectionName);
    if (ownerSlices.length !== 1 || !ownerSlices[0].executable
        || ownerSlices[0].romStart !== owner.romStartNumber
        || ownerSlices[0].romEndExclusive !== owner.romEndNumber
        || ownerSlices[0].vramStart !== owner.vramStartNumber
        || ownerSlices[0].vramEndExclusive !== owner.vramEndNumber
        || ownerSlices[0].bytes !== owner.bytes) {
      fail('target accepted executable slice is malformed: ' + target.symbol + ' ' + owner.sectionName);
    }
    if (!ownersByRow.has(row.index)) ownersByRow.set(row.index, { row, owners: [] });
    ownersByRow.get(row.index).owners.push(owner);
  }

  const retained = [];
  for (const { row, owners } of ownersByRow.values()) {
    const replacedSections = new Set(owners.map((owner) => owner.sectionName));
    for (const slice of row.slices) {
      if (replacedSections.has(slice.sectionName)) continue;
      const edge = edgePadding(target);
      if ((slice.executable !== false && (!edge || slice.sectionName !== edge.retained.sectionName)) || !Number.isInteger(slice.bytes) || slice.bytes <= 0
          || slice.romEndExclusive - slice.romStart !== slice.bytes
          || slice.vramEndExclusive - slice.vramStart !== slice.bytes) {
        fail('target retained assembly slice is malformed: ' + target.symbol + ' ' + slice.sectionName);
      }
      retained.push({
        rowIndex: row.index,
        primaryId: row.primaryId,
        chunkIndex: row.part.chunkIndex,
        sectionName: slice.sectionName,
        romStartNumber: slice.romStart,
        romEndNumber: slice.romEndExclusive,
        vramStartNumber: slice.vramStart,
        vramEndNumber: slice.vramEndExclusive,
        bytes: slice.bytes,
        executable: slice.executable,
        ...(slice.retainedPaddingId ? { retainedPaddingId: slice.retainedPaddingId } : {}),
        originalAssembly: row.part.file,
        originalAssemblySha256: row.part.sha256,
        row,
      });
    }
  }
  return retained;
}

function primaryCompilerFunctionBytes(target) {
  const functions = target && target.compilerTextFunctions;
  if (!Array.isArray(functions) || functions.length === 0
      || functions[0].symbol !== target.symbol
      || !Number.isInteger(functions[0].bytes) || functions[0].bytes <= 0) {
    fail('primary compiler text-function contract is malformed: ' + (target && target.symbol));
  }
  if (targetTextOwners(target).length > 1) {
    validateCompilerFunctionPartition(functions, target.bytes, target.symbol);
    let end = 0;
    for (const [index, owner] of targetTextOwners(target).entries()) {
      if (owner.ownerIndex !== index || owner.logicalOffset !== end || !Number.isSafeInteger(owner.bytes)
          || owner.bytes <= 0 || owner.bytes % 4 || owner.logicalEnd !== end + owner.bytes) {
        fail('multi-owner compiler producer span drift: ' + target.symbol);
      }
      end += owner.bytes;
    }
    if (end !== target.bytes) fail('multi-owner compiler producer coverage drift: ' + target.symbol);
  }
  return functions[0].bytes;
}

function compareLinkedTargetBytes(target, linkedElf, canonicalBaserom) {
  if (!target || typeof target.symbol !== 'string' || typeof target.sectionName !== 'string') {
    fail('raw linked-target comparison metadata is malformed');
  }
  if (!Number.isInteger(target.bytes) || target.bytes <= 0 || target.bytes % 4 !== 0
      || !Number.isInteger(target.romStartNumber) || !Number.isInteger(target.romEndNumber)
      || target.romEndNumber - target.romStartNumber !== target.bytes
      || !Number.isInteger(target.vramStartNumber)
      || typeof target.expectedTextSha256 !== 'string' || !/^[0-9A-F]{64}$/.test(target.expectedTextSha256)) {
    fail('raw linked-target comparison contract is malformed: ' + target.symbol);
  }
  if (!linkedElf || !Buffer.isBuffer(linkedElf.buffer)
      || !Array.isArray(linkedElf.sections) || !Array.isArray(linkedElf.programHeaders)) {
    fail('raw linked-target ELF is malformed: ' + target.symbol);
  }
  if (!Buffer.isBuffer(canonicalBaserom)
      || target.romStartNumber < 0
      || target.romEndNumber > canonicalBaserom.length) {
    fail('raw linked-target baserom range is malformed: ' + target.symbol);
  }

  const owners = targetTextOwners(target);
  if (owners.length === 0
      || owners[0].logicalOffset !== 0
      || owners[owners.length - 1].logicalEnd !== target.bytes) {
    fail('raw linked-target owner census drift: ' + target.symbol);
  }
  const ownerComparisons = owners.map((owner, ownerIndex) => {
    if (owner.ownerIndex !== ownerIndex
        || owner.logicalEnd - owner.logicalOffset !== owner.bytes
        || owner.romEndNumber - owner.romStartNumber !== owner.bytes
        || owner.vramEndNumber - owner.vramStartNumber !== owner.bytes
        || (ownerIndex > 0 && (
          owner.logicalOffset !== owners[ownerIndex - 1].logicalEnd
          || owner.romStartNumber !== owners[ownerIndex - 1].romEndNumber
          || owner.vramStartNumber !== owners[ownerIndex - 1].vramEndNumber
        ))) {
      fail('raw linked-target owner extent drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const elfIdx = getElfIndex(linkedElf);
    const storedOwner = target.atomicText ? atomic.storageOwner(target) : owner;
    const sections = elfIdx.sectionsByName.get(storedOwner.sectionName) || [];
    if (sections.length !== 1) fail('raw linked-target section count drift: ' + target.symbol + ' ' + owner.sectionName);
    const section = sections[0];
    if (section.type !== 1
        || !Number.isInteger(section.flags) || (section.flags & 2) === 0 || (section.flags & 4) === 0
        || section.address !== storedOwner.vramStartNumber
        || section.size !== storedOwner.bytes
        || !Number.isInteger(section.offset) || section.offset < 0) {
      fail('raw linked-target section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    // Overlays may share VRAM; identify the load by ROM or file position, then
    // validate every placement field below. Either identity must remain unique.
    const loadSet = new Set([
      ...(elfIdx.loadHeadersByPaddr.get(storedOwner.romStartNumber) || []),
      ...(elfIdx.loadHeadersByOffset.get(section.offset) || []),
    ]);
    const targetLoads = [...loadSet];
    if (targetLoads.length !== 1) fail('raw linked-target load-header count drift: ' + target.symbol + ' ' + owner.sectionName);
    const load = targetLoads[0];
    if (load.offset !== section.offset
        || load.vaddr !== storedOwner.vramStartNumber
        || load.paddr !== storedOwner.romStartNumber
        || load.fileSize !== storedOwner.bytes
        || load.memorySize !== storedOwner.bytes
        || !Number.isInteger(load.flags) || (load.flags & 1) === 0) {
      fail('raw linked-target load placement drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const linkedOwnerBytes = target.atomicText ? atomic.ownerBytes(linkedElf, target, owner, true) : Buffer.from(elfSectionBytes(linkedElf, section));
    const expectedOwnerBytes = Buffer.from(canonicalBaserom.subarray(owner.romStartNumber, owner.romEndNumber));
    const expectedOwnerSha256 = sha256Buffer(expectedOwnerBytes);
    if (linkedOwnerBytes.length !== owner.bytes || expectedOwnerBytes.length !== owner.bytes
        || (owner.expectedTextSha256 && expectedOwnerSha256 !== owner.expectedTextSha256)) {
      fail('raw linked-target owner identity drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    let differingByteCount = 0;
    let firstDifferenceOffset = null;
    const differingWords = new Set();
    for (let offset = 0; offset < linkedOwnerBytes.length; offset += 1) {
      if (linkedOwnerBytes[offset] === expectedOwnerBytes[offset]) continue;
      differingByteCount += 1;
      differingWords.add(Math.floor(offset / 4));
      if (firstDifferenceOffset === null) firstDifferenceOffset = offset;
    }
    return {
      ownerIndex,
      sectionName: owner.sectionName,
      bytes: owner.bytes,
      linkedSha256: sha256Buffer(linkedOwnerBytes),
      expectedSha256: expectedOwnerSha256,
      rawBytesExact: differingByteCount === 0,
      linkedTargetSha256: sha256Buffer(linkedOwnerBytes),
      expectedTargetSha256: expectedOwnerSha256,
      differingByteCount,
      differingInstructionWordCount: differingWords.size,
      firstDifferenceOffset,
      linkedBytes: linkedOwnerBytes,
      expectedBytes: expectedOwnerBytes,
    };
  });
  const linkedBytes = Buffer.concat(ownerComparisons.map((owner) => owner.linkedBytes));
  if (linkedBytes.length !== target.bytes) fail('raw linked-target section size drift: ' + target.symbol);
  const expectedBytes = Buffer.from(canonicalBaserom.subarray(target.romStartNumber, target.romEndNumber));
  if (expectedBytes.length !== target.bytes) fail('raw linked-target expected size drift: ' + target.symbol);
  const expectedTargetSha256 = sha256Buffer(expectedBytes);
  if (expectedTargetSha256 !== target.expectedTextSha256) fail('raw linked-target expected identity drift: ' + target.symbol);

  let differingByteCount = 0;
  let firstDifferenceOffset = null;
  const differingWords = new Set();
  for (let offset = 0; offset < linkedBytes.length; offset += 1) {
    if (linkedBytes[offset] === expectedBytes[offset]) continue;
    differingByteCount += 1;
    differingWords.add(Math.floor(offset / 4));
    if (firstDifferenceOffset === null) firstDifferenceOffset = offset;
  }
  return {
    rawBytesExact: differingByteCount === 0,
    linkedTargetSha256: sha256Buffer(linkedBytes),
    expectedTargetSha256,
    differingByteCount,
    differingInstructionWordCount: differingWords.size,
    firstDifferenceOffset,
    owners: ownerComparisons,
    linkedBytes,
    expectedBytes,
  };
}

function verifyAuxiliaryPaddingBytes(bytes, auxiliary, label) {
  if (isMixedAuxiliary(auxiliary)) {
    if (!Buffer.isBuffer(bytes)
        || !Array.isArray(auxiliary.compilerOccurrences) || auxiliary.compilerOccurrences.length === 0
        || !Number.isInteger(auxiliary.bytes) || !Number.isInteger(auxiliary.entryBytes)
        || auxiliary.entryBytes <= 0 || auxiliary.entryBytes >= auxiliary.bytes
        || auxiliary.trailingPaddingBytes !== 0
        || bytes.length !== auxiliary.bytes
        || auxiliary.expectedTrailingPaddingSha256 !== sha256Buffer(Buffer.alloc(0))) {
      fail('mixed auxiliary metadata is malformed: ' + label);
    }
    let cursor = 0;
    for (const occurrence of auxiliary.compilerOccurrences) {
      if (occurrence.paddingBefore
          || !Number.isInteger(occurrence.offsetNumber)
          || !Number.isInteger(occurrence.endOffsetNumber)
          || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
          || occurrence.offsetNumber < cursor
          || occurrence.endOffsetNumber > auxiliary.bytes) {
        fail('mixed auxiliary compiler-occurrence bounds drift: ' + label);
      }
      cursor = occurrence.endOffsetNumber;
    }
    return {
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: 0,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
    };
  }
  let internalPaddingBytes = 0;
  if (auxiliary && Array.isArray(auxiliary.compilerOccurrences)) {
    let cursor = 0;
    for (const occurrence of auxiliary.compilerOccurrences) {
      const size = compilerOccurrencePaddingBytes(occurrence, cursor, label);
      if (size > 0 && (!Buffer.isBuffer(bytes)
          || !bytes.subarray(cursor, cursor + size).equals(Buffer.alloc(size))
          || sha256Buffer(bytes.subarray(cursor, cursor + size)) !== occurrence.paddingBefore.expectedSha256)) {
        fail('auxiliary internal alignment padding bytes drift: ' + label);
      }
      internalPaddingBytes += size;
      cursor += size + occurrence.bytes;
    }
    if (cursor !== auxiliary.bytes || auxiliary.trailingPaddingBytes !== 0) {
      fail('auxiliary compiler-occurrence padding coverage drift: ' + label);
    }
  }
  if (!Buffer.isBuffer(bytes)
      || !auxiliary
      || !Number.isInteger(auxiliary.bytes)
      || !Number.isInteger(auxiliary.entryBytes)
      || !Number.isInteger(auxiliary.trailingPaddingBytes)
      || auxiliary.entryBytes < 0
      || auxiliary.trailingPaddingBytes < 0
      || auxiliary.entryBytes + internalPaddingBytes + auxiliary.trailingPaddingBytes !== auxiliary.bytes
      || bytes.length !== auxiliary.bytes
      || typeof auxiliary.expectedTrailingPaddingSha256 !== 'string') {
    fail('auxiliary trailing-padding metadata is malformed: ' + label);
  }
  const padding = Buffer.from(bytes.subarray(auxiliary.bytes - auxiliary.trailingPaddingBytes));
  const expectedPadding = Buffer.alloc(auxiliary.trailingPaddingBytes);
  const paddingSha256 = sha256Buffer(padding);
  if (padding.length !== auxiliary.trailingPaddingBytes
      || !padding.equals(expectedPadding)
      || paddingSha256 !== auxiliary.expectedTrailingPaddingSha256) {
    fail('auxiliary trailing-padding bytes drift: ' + label);
  }
  return {
    entryBytes: auxiliary.entryBytes,
    trailingPaddingBytes: padding.length,
    trailingPaddingSha256: paddingSha256,
  };
}

function projectAuxiliarySourceObjectPrefix(auxiliary) {
  const selection = auxiliary && auxiliary.sourceObjectPrefix;
  if (!selection) return null;
  return {
    ...(selection.discardedTerminalAlignment === true ? { discardedTerminalAlignment: true } : {}),
    sectionType: selection.sectionType,
    sectionFlags: selection.sectionFlags,
    alignment: selection.alignment,
    bytes: selection.bytes,
    expectedSha256: selection.expectedSha256,
    prefixOffset: selection.prefixOffset,
    prefixBytes: selection.prefixBytes,
    expectedPrefixSha256: selection.expectedPrefixSha256,
    trailingPaddingOffset: selection.trailingPaddingOffset,
    trailingPaddingBytes: selection.trailingPaddingBytes,
    expectedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
  };
}

function expectedAuxiliarySourceObjectPrefixEvidence(auxiliary) {
  const selection = projectAuxiliarySourceObjectPrefix(auxiliary);
  if (!selection) return undefined;
  return {
    ...(selection.discardedTerminalAlignment === true ? { discardedTerminalAlignment: true } : {}),
    sectionType: selection.sectionType,
    sectionFlags: selection.sectionFlags,
    alignment: selection.alignment,
    bytes: selection.bytes,
    sha256: selection.expectedSha256,
    acceptedSha256: selection.expectedSha256,
    prefixOffset: selection.prefixOffset,
    prefixBytes: selection.prefixBytes,
    prefixSha256: selection.expectedPrefixSha256,
    acceptedPrefixSha256: selection.expectedPrefixSha256,
    trailingPaddingOffset: selection.trailingPaddingOffset,
    trailingPaddingBytes: selection.trailingPaddingBytes,
    trailingPaddingSha256: selection.expectedTrailingPaddingSha256,
    acceptedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
    relocationSection: '.rel' + auxiliaryInputSection(auxiliary),
    relocationCount: auxiliary.expectedRelocations.length,
    relocationsWithinPrefix: true,
  };
}

function auxiliaryRelocationSection(elf, section, auxiliary, label) {
  const expectedName = '.rel' + auxiliaryInputSection(auxiliary);
  const named = elf.sections.filter((candidate) => candidate.name === expectedName);
  const owners = elf.sections.filter((candidate) => candidate.type === 9 && candidate.info === section.index);
  if (named.length !== 1 || owners.length !== 1 || named[0] !== owners[0]
      || named[0].type !== 9 || named[0].entrySize !== 8
      || named[0].size !== auxiliary.expectedRelocations.length * 8
      || named[0].link <= 0 || !elf.sections[named[0].link]
      || elf.sections[named[0].link].type !== 2) {
    fail('auxiliary relocation-section placement drift: ' + label);
  }
  const raw = rawRelocationRecords(elf).filter((record) => record.section === expectedName);
  if (raw.length !== auxiliary.expectedRelocations.length
      || raw.some((record, index) => record.offset !== auxiliary.expectedRelocations[index].offset)) {
    fail('auxiliary relocation-section order drift: ' + label);
  }
  return named[0];
}


// This stronger provenance check belongs only to the retained-text composition.
// It neither authorizes an ordinary auxiliary contract nor changes compiler bytes.
function retainedAuxiliaryContract(target, auxiliary = null) {
  if (!target.row?.retainedPadding || !(target.auxiliarySections || []).length) return null;
  require('./active_targets').validateRetainedAuxiliaryComposition(target);
  const bound = target.auxiliarySections[0];
  if (auxiliary !== null && auxiliary !== bound) fail('retained auxiliary contract identity');
  return bound;
}

function verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target) {
  const auxiliary = retainedAuxiliaryContract(target);
  if (!auxiliary) return;
  if (!Buffer.isBuffer(compilerBytes)) fail('retained auxiliary compiler buffer');
  const text = compilerBytes.toString('utf8');
  if (!Buffer.from(text, 'utf8').equals(compilerBytes)) fail('retained auxiliary compiler encoding');
  const sections = [...text.matchAll(/^[ \t]*\.section\b([^\r\n]*)(?:\r?)$/gm)];
  const texts = [...text.matchAll(/^[ \t]*\.text[ \t]*(?:\r?)$/gm)];
  if (sections.length !== 1 || !/^[ \t]+\.rodata[ \t]*$/.test(sections[0][1])
      || texts.length !== 2 || !(texts[0].index < sections[0].index && sections[0].index < texts[1].index)) {
    fail('retained auxiliary compiler block');
  }
  const start = sections[0].index + sections[0][0].length, end = texts[1].index;
  const lines = text.slice(start, end).split(/\r?\n/).map(line => line.trim())
    .filter(line => line && !line.startsWith('#'));
  let cursor = 0, alignment = 1;
  while (cursor < lines.length && /^\.align[ \t]+[234]$/.test(lines[cursor])) {
    alignment = Math.max(alignment, 2 ** Number(lines[cursor++].split(/\s+/)[1]));
  }
  const label = /^\.L[0-9]+:$/.test(lines[cursor] || '') ? lines[cursor++].slice(0, -1) : null;
  const words = lines.slice(cursor);
  if (!label || alignment !== auxiliary.alignment || words.length !== auxiliary.entries
      || words.some(line => !/^\.word[ \t]+\.L[0-9]+$/.test(line))) fail('retained auxiliary native table grammar');
  const definitions = [...text.matchAll(/^[ \t]*(\.L[0-9]+):[ \t]*(?:\r?)$/gm)];
  const declarations = name => definitions.filter(match => match[1] === name);
  if (declarations(label).length !== 1) fail('retained auxiliary table label');
  for (const word of words) {
    const matches = declarations(word.split(/\s+/)[1]);
    if (matches.length !== 1 || matches[0].index < texts[0].index
        || (matches[0].index >= sections[0].index && matches[0].index < end)) {
      fail('retained auxiliary destination label');
    }
  }
}

function verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection) {
  if (!retainedAuxiliaryContract(target, auxiliary)) return;
  if (section.link !== 0 || section.info !== 0 || section.entrySize !== 0
      || elf.symbols.some(symbol => symbol.sectionIndex === section.index
        && (symbol.value >= auxiliary.entryBytes || symbol.value + symbol.size > auxiliary.entryBytes))) {
    fail('retained auxiliary alignment symbol or header');
  }
  // Resolve each serialized r_info against its own symbol table. Only references
  // to this auxiliary section receive the additional addend/type restrictions.
  for (const carrier of elf.sections.filter(value => value.type === 9 || value.type === 4)) {
    const width = carrier.type === 9 ? 8 : 12;
    const owner = elf.sections[carrier.info], symbols = elf.sections[carrier.link];
    if (!owner || !symbols || symbols.type !== 2 || carrier.entrySize !== width || carrier.size % width
        || carrier.offset + carrier.size > elf.buffer.length
        || (owner.index === section.index && carrier !== relocationSection)) {
      fail('retained auxiliary relocation carrier');
    }
    const pending = new Map();
    for (let offset = 0; offset < carrier.size; offset += width) {
      const place = elf.buffer.readUInt32BE(carrier.offset + offset);
      const info = elf.buffer.readUInt32BE(carrier.offset + offset + 4), index = info >>> 8, type = info & 255;
      const matches = elf.symbols.filter(symbol => symbol.symbolTableIndex === carrier.link && symbol.symbolIndex === index);
      if (matches.length !== 1 || place % 4 || place + 4 > owner.size
          || owner.type === 8 || owner.offset + place + 4 > elf.buffer.length) {
        fail('retained auxiliary relocation attribution');
      }
      const symbol = matches[0];
      if (symbol.sectionIndex !== section.index) continue;
      if (carrier.type !== 9) fail('retained auxiliary incoming RELA');
      const word = elf.buffer.readUInt32BE(owner.offset + place);
      const check = addend => {
        const destination = symbol.value + addend;
        if (!Number.isSafeInteger(destination) || destination < 0 || destination > 0xFFFFFFFF
            || destination % 4 || destination + 4 > auxiliary.entryBytes) {
          fail('retained auxiliary reference into alignment or outside entries');
        }
      };
      if (type === 2) check(word);
      else if (type === 4) check((word & 0x03FFFFFF) * 4);
      else if (type === 5) {
        if (!pending.has(index)) pending.set(index, []);
        pending.get(index).push(word & 0xFFFF);
      } else if (type === 6) {
        if (!pending.has(index)) fail('retained auxiliary unpaired LO16');
        for (const high of pending.get(index)) check(high * 65536 + (word << 16 >> 16));
        pending.delete(index);
      } else fail('retained auxiliary unsupported incoming relocation');
    }
    if (pending.size) fail('retained auxiliary unpaired HI16');
  }
}

function verifyAuxiliarySourceObjectSection(elf, target, auxiliary, label) {
  const selection = auxiliary.sourceObjectPrefix || null;
  const isMixed = isMixedAuxiliary(auxiliary);
  const expectedBytes = selection ? selection.bytes : auxiliary.bytes;
  const expectedFlags = selection && isMixed && sameJson(selection.sectionFlags, ['SHF_WRITE']) ? 1 : 2;
  const expectedAlignment = selection ? selection.alignment : auxiliary.alignment;
  const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== expectedFlags
      || sections[0].address !== 0
      || sections[0].alignment !== expectedAlignment
      || sections[0].size !== expectedBytes) {
    fail('KMC auxiliary source-object section shape drift: ' + label);
  }
  const section = sections[0];
  const sourceBytes = Buffer.from(elfSectionBytes(elf, section));
  const relocationSection = auxiliaryRelocationSection(elf, section, auxiliary, label);
  verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection);
  const relocations = auxiliaryRelocationRecords(elf, target, auxiliary);
  if (!sameJson(relocations, auxiliary.expectedRelocations)) {
    fail('KMC auxiliary source-object relocation contract drift: ' + label);
  }
  if (!selection) {
    const padding = verifyAuxiliaryPaddingBytes(sourceBytes, auxiliary, label);
    if (sha256Buffer(sourceBytes) !== auxiliary.expectedObjectSha256) {
      fail('KMC auxiliary source-object bytes drift: ' + label);
    }
    return {
      section,
      sourceBytes,
      selectedBytes: sourceBytes,
      relocations,
      relocationSection,
      padding,
      sourceObjectPrefix: null,
    };
  }
  const hasDiscardedAlignment = Object.prototype.hasOwnProperty.call(selection, 'discardedTerminalAlignment');
  const allowMixedSourceShape = isMixed && hasDiscardedAlignment && selection.discardedTerminalAlignment === true;
  const validSourceFlags = sameJson(selection.sectionFlags, auxiliary.sectionFlags)
    || (allowMixedSourceShape && sameJson(selection.sectionFlags, ['SHF_WRITE']));
  const validSourceAlignment = selection.alignment === auxiliary.alignment
    || (allowMixedSourceShape && Number.isInteger(selection.alignment)
      && selection.alignment >= auxiliary.alignment && selection.alignment <= 16
      && (selection.alignment & (selection.alignment - 1)) === 0);
  const allowMixedZeroPadding = allowMixedSourceShape
    && (selection.alignment > auxiliary.alignment || sameJson(selection.sectionFlags, ['SHF_WRITE']));
  const requiredSourcePadding = (selection.alignment - (auxiliary.bytes % selection.alignment)) % selection.alignment;
  if ((hasDiscardedAlignment && selection.discardedTerminalAlignment !== true)
      || selection.sectionType !== auxiliary.sectionType
      || !validSourceFlags
      || !validSourceAlignment
      || selection.prefixOffsetNumber !== 0
      || selection.prefixBytes !== auxiliary.bytes
      || selection.trailingPaddingOffsetNumber !== selection.prefixBytes
      || selection.bytes !== selection.prefixBytes + selection.trailingPaddingBytes
      || (allowMixedZeroPadding ? selection.trailingPaddingBytes < 0 : selection.trailingPaddingBytes <= 0)
      || selection.trailingPaddingBytes !== requiredSourcePadding
      || auxiliary.trailingPaddingBytes !== 0
      || selection.bytes % selection.alignment !== 0) {
    fail('auxiliary source-object prefix contract drift: ' + label);
  }
  const selectedBytes = Buffer.from(sourceBytes.subarray(
    selection.prefixOffsetNumber,
    selection.prefixOffsetNumber + selection.prefixBytes,
  ));
  const trailingPadding = Buffer.from(sourceBytes.subarray(selection.trailingPaddingOffsetNumber));
  if (hasDiscardedAlignment) {
    // Terminal assembler alignment has no linked owner. Reject every symbol
    // touching the discarded interval and every additional REL/RELA carrier;
    // the accepted table relocation census already confines all stores to the
    // prefix. The unchanged compiler grammar separately forbids explicit data,
    // labels or directives after the final contracted table word.
    if (section.link !== 0 || section.info !== 0 || section.entrySize !== 0
        || elf.symbols.some(symbol => symbol.sectionIndex === section.index
        && (symbol.value >= selection.prefixBytes
          || symbol.value + symbol.size > selection.prefixBytes))
        || elf.sections.some(candidate => [4, 9].includes(candidate.type)
          && candidate.info === section.index && candidate !== relocationSection)) {
      fail('discarded auxiliary alignment owns a symbol or relocation: ' + label);
    }
  }
  const padding = verifyAuxiliaryPaddingBytes(selectedBytes, auxiliary, label + ' linked prefix');
  if (sourceBytes.length !== selection.bytes
      || sha256Buffer(sourceBytes) !== selection.expectedSha256
      || selectedBytes.length !== selection.prefixBytes
      || sha256Buffer(selectedBytes) !== selection.expectedPrefixSha256
      || selection.expectedPrefixSha256 !== auxiliary.expectedObjectSha256
      || trailingPadding.length !== selection.trailingPaddingBytes
      || !trailingPadding.equals(Buffer.alloc(selection.trailingPaddingBytes))
      || sha256Buffer(trailingPadding) !== selection.expectedTrailingPaddingSha256
      || (!hasDiscardedAlignment && (auxiliary.ownerTailBytes !== selection.trailingPaddingBytes
        || auxiliary.ownerTailSha256 !== selection.expectedTrailingPaddingSha256))) {
    fail('auxiliary source-object prefix bytes drift: ' + label);
  }
  return {
    section,
    sourceBytes,
    selectedBytes,
    relocations,
    relocationSection,
    padding,
    sourceObjectPrefix: {
      ...(hasDiscardedAlignment ? { discardedTerminalAlignment: true } : {}),
      sectionType: selection.sectionType,
      sectionFlags: selection.sectionFlags,
      alignment: selection.alignment,
      bytes: sourceBytes.length,
      sha256: sha256Buffer(sourceBytes),
      acceptedSha256: selection.expectedSha256,
      prefixOffset: selection.prefixOffset,
      prefixBytes: selectedBytes.length,
      prefixSha256: sha256Buffer(selectedBytes),
      acceptedPrefixSha256: selection.expectedPrefixSha256,
      trailingPaddingOffset: selection.trailingPaddingOffset,
      trailingPaddingBytes: trailingPadding.length,
      trailingPaddingSha256: sha256Buffer(trailingPadding),
      acceptedTrailingPaddingSha256: selection.expectedTrailingPaddingSha256,
      relocationSection: relocationSection.name,
      relocationCount: relocations.length,
      relocationsWithinPrefix: true,
    },
  };
}

function verifyAuxiliaryLinkedObjectSection(elf, target, auxiliary, label) {
  const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== 2
      || sections[0].address !== 0
      || sections[0].alignment !== auxiliary.alignment
      || sections[0].size !== auxiliary.bytes) {
    fail('linked auxiliary object section shape drift: ' + label);
  }
  const section = sections[0];
  const bytes = Buffer.from(elfSectionBytes(elf, section));
  const relocationSection = auxiliaryRelocationSection(elf, section, auxiliary, label);
  verifyRetainedAuxiliaryObject(elf, target, auxiliary, section, relocationSection);
  const relocations = auxiliaryRelocationRecords(elf, target, auxiliary);
  const padding = verifyAuxiliaryPaddingBytes(bytes, auxiliary, label);
  if (sha256Buffer(bytes) !== auxiliary.expectedObjectSha256
      || !sameJson(relocations, auxiliary.expectedRelocations)) {
    fail('linked auxiliary object bytes or relocations drift: ' + label);
  }
  return { section, bytes, relocations, relocationSection, padding };
}

function selectAuxiliarySourceObjectPrefixes(input, target) {
  if (!Buffer.isBuffer(input) || !target || !Array.isArray(target.auxiliarySections)) {
    fail('auxiliary source-object prefix selection input is malformed');
  }
  const selected = target.auxiliarySections.filter((auxiliary) => auxiliary.sourceObjectPrefix);
  if (selected.length === 0) return { buffer: Buffer.from(input), selections: [] };
  const sourceElf = parseElf32BigEndian(input);
  if (sourceElf.header.type !== 1 || sourceElf.header.phnum !== 0 || sourceElf.header.phoff !== 0) {
    fail('auxiliary source-object prefix selection requires one relocatable ELF object');
  }
  const output = Buffer.from(input);
  const headers = new Set();
  const sourceEvidence = selected.map((auxiliary) => {
    const evidence = verifyAuxiliarySourceObjectSection(
      sourceElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' prefix-selection source',
    );
    if (headers.has(evidence.section.headerOffset)) {
      fail('auxiliary source-object prefix selection is ambiguous: ' + target.symbol);
    }
    headers.add(evidence.section.headerOffset);
    const sourceStart = evidence.section.offset;
    const sourceEnd = sourceStart + evidence.sourceBytes.length;
    const overlaps = sourceElf.sections.filter((section) => (
      section.index !== evidence.section.index
      && section.type !== 8
      && section.size > 0
      && section.offset < sourceEnd
      && section.offset + section.size > sourceStart
    ));
    if (overlaps.length !== 0) {
      fail('auxiliary source-object prefix selection overlaps another section: ' + target.symbol);
    }
    if (evidence.section.flags !== 2) {
      output.writeUInt32BE(2, evidence.section.headerOffset + 8);
    }
    output.writeUInt32BE(auxiliary.bytes, evidence.section.headerOffset + 20);
    if (evidence.section.alignment !== auxiliary.alignment) {
      output.writeUInt32BE(auxiliary.alignment, evidence.section.headerOffset + 32);
    }
    return { auxiliary, evidence };
  });
  const linkedElf = parseElf32BigEndian(output);
  const selections = sourceEvidence.map(({ auxiliary, evidence }) => {
    const linked = verifyAuxiliaryLinkedObjectSection(
      linkedElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' selected link object',
    );
    if (!linked.bytes.equals(evidence.selectedBytes)
        || !sameJson(linked.relocations, evidence.relocations)) {
      fail('auxiliary source-object prefix selection changed accepted prefix evidence: ' + target.symbol);
    }
    return {
      outputSection: auxiliary.outputSection,
      sourceObjectPrefix: evidence.sourceObjectPrefix,
      linkedBytes: linked.bytes.length,
      linkedSha256: sha256Buffer(linked.bytes),
      loadRelevantRelocationsNormalized: linked.relocations,
    };
  });
  return { buffer: output, selections };
}

function verifyAuxiliaryCompilerOccurrences(bytes, relocations, auxiliary, label, linkedBytes = null) {
  if (auxiliary.compilerOccurrences === undefined) return null;
  const isMixed = isMixedAuxiliary(auxiliary);
  const minimumCompilerOccurrences = isMixed || auxiliary.sourceObjectPrefix ? 1 : 2;
  if (!Buffer.isBuffer(bytes) || bytes.length !== auxiliary.bytes
      || !Array.isArray(relocations)
      || (linkedBytes !== null && (!Buffer.isBuffer(linkedBytes) || linkedBytes.length !== auxiliary.bytes))
      || !Array.isArray(auxiliary.compilerOccurrences)
      || auxiliary.compilerOccurrences.length < minimumCompilerOccurrences) {
    fail('auxiliary compiler-occurrence metadata is malformed: ' + label);
  }
  let cursor = 0;
  let entryCount = 0;
  const labels = new Set();
  verifyAuxiliaryPaddingBytes(bytes, auxiliary, label);
  if (linkedBytes !== null) verifyAuxiliaryPaddingBytes(linkedBytes, auxiliary, label + ' linked');
  const evidence = auxiliary.compilerOccurrences.map((occurrence, occurrenceIndex) => {
    const paddingBytes = isMixed ? 0 : compilerOccurrencePaddingBytes(occurrence, cursor, label);
    if (!occurrence || typeof occurrence.label !== 'string' || !/^\.L[0-9]+$/.test(occurrence.label)
        || labels.has(occurrence.label)
        || (isMixed ? (Boolean(occurrence.paddingBefore) || occurrence.offsetNumber < cursor || occurrence.endOffsetNumber > auxiliary.bytes)
          : occurrence.offsetNumber !== cursor + paddingBytes)
        || occurrence.endOffsetNumber !== occurrence.offsetNumber + occurrence.bytes
        || occurrence.offsetNumber % occurrence.alignment !== 0
        || occurrence.bytes !== occurrence.entries * 4
        || !Array.isArray(occurrence.expectedRelocations)) {
      fail(`auxiliary compiler occurrence ${occurrenceIndex} contract drift: ${label}`);
    }
    const occurrenceBytes = Buffer.from(bytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
    const linkedOccurrenceBytes = linkedBytes === null
      ? null
      : Buffer.from(linkedBytes.subarray(occurrence.offsetNumber, occurrence.endOffsetNumber));
    const occurrenceRelocations = relocations.filter((relocation) => {
      const offset = Number.parseInt(relocation.offset.slice(2), 16);
      return offset >= occurrence.offsetNumber && offset < occurrence.endOffsetNumber;
    });
    if (occurrenceBytes.length !== occurrence.bytes
        || sha256Buffer(occurrenceBytes) !== occurrence.expectedObjectSha256
        || (linkedOccurrenceBytes !== null && (
          linkedOccurrenceBytes.length !== occurrence.bytes
          || sha256Buffer(linkedOccurrenceBytes) !== occurrence.expectedLinkedSha256
        ))
        || occurrenceRelocations.length !== occurrence.entries
        || !sameJson(occurrenceRelocations, occurrence.expectedRelocations)) {
      fail(`auxiliary compiler occurrence ${occurrence.label} bytes or relocations drift: ${label}`);
    }
    labels.add(occurrence.label);
    cursor = occurrence.endOffsetNumber;
    entryCount += occurrence.entries;
    return {
      label: occurrence.label,
      offset: occurrence.offset,
      bytes: occurrence.bytes,
      entries: occurrence.entries,
      alignment: occurrence.alignment,
      alignmentDirectives: occurrence.alignmentDirectives,
      ...(occurrence.paddingBefore ? { paddingBefore: { ...occurrence.paddingBefore } } : {}),
      objectSha256: sha256Buffer(occurrenceBytes),
      acceptedObjectSha256: occurrence.expectedObjectSha256,
      expectedLinkedSha256: occurrence.expectedLinkedSha256,
      ...(linkedOccurrenceBytes === null ? {} : {
        linkedSha256: sha256Buffer(linkedOccurrenceBytes),
        rawLinkedBytesExact: true,
      }),
      loadRelevantRelocationsNormalized: occurrenceRelocations,
    };
  });
  if ((!isMixed && cursor !== auxiliary.bytes)
      || entryCount !== auxiliary.entries || relocations.length !== entryCount) {
    fail('auxiliary compiler occurrences do not exactly cover the logical section: ' + label);
  }
  return evidence;
}

function compareLinkedAuxiliaryBytes(target, auxiliary, linkedElf, canonicalBaserom) {
  if (!auxiliary || (auxiliary.kind !== 'switch-table' && !isMixedAuxiliary(auxiliary))
      || !Number.isInteger(auxiliary.ownerSectionBytes)
      || !Number.isInteger(auxiliary.ownerRomStartNumber)
      || !Number.isInteger(auxiliary.ownerVramStartNumber)
      || !Buffer.isBuffer(canonicalBaserom)) {
    fail('raw linked-auxiliary comparison metadata is malformed: ' + target.symbol);
  }
  const sections = linkedElf.sections.filter((section) => section && section.name === auxiliary.outputSection);
  if (sections.length !== 1) fail('raw linked-auxiliary section count drift: ' + target.symbol);
  const section = sections[0];
  if (section.type !== 1
      || section.flags !== 2
      || section.address !== auxiliary.ownerVramStartNumber
      || section.size !== auxiliary.ownerSectionBytes
      || section.alignment !== auxiliary.alignment
      || !Number.isInteger(section.offset) || section.offset < 0) {
    fail('raw linked-auxiliary section shape drift: ' + target.symbol);
  }
  // Overlays may share VRAM; retain conflicting ROM/file identities as failures.
  const loads = linkedElf.programHeaders.filter((header) => header && header.type === 1 && (
    header.paddr === auxiliary.ownerRomStartNumber
    || header.offset === section.offset
  ));
  if (loads.length !== 1) fail('raw linked-auxiliary load-header count drift: ' + target.symbol);
  const load = loads[0];
  if (load.offset !== section.offset
      || load.vaddr !== auxiliary.ownerVramStartNumber
      || load.paddr !== auxiliary.ownerRomStartNumber
      || load.fileSize !== auxiliary.ownerSectionBytes
      || load.memorySize !== auxiliary.ownerSectionBytes
      || load.flags !== 4) {
    fail('raw linked-auxiliary load placement drift: ' + target.symbol);
  }
  const ownerSymbols = linkedElf.symbols.filter((symbol) => (
    symbol.name === auxiliary.ownerSymbol && symbol.sectionIndex !== 0
  ));
  if (ownerSymbols.length !== 1
      || ownerSymbols[0].value !== auxiliary.ownerSymbolVram
      || ownerSymbols[0].binding !== 1) {
    fail('raw linked-auxiliary owner symbol drift: ' + target.symbol);
  }
  const ownerBytes = Buffer.from(elfSectionBytes(linkedElf, section));
  const offsetInOwner = auxiliary.vramStartNumber - auxiliary.ownerVramStartNumber;
  if (offsetInOwner < 0 || offsetInOwner + auxiliary.bytes > ownerBytes.length) {
    fail('raw linked-auxiliary owner range drift: ' + target.symbol);
  }
  const linkedBytes = Buffer.from(ownerBytes.subarray(offsetInOwner, offsetInOwner + auxiliary.bytes));
  const expectedBytes = Buffer.from(canonicalBaserom.subarray(auxiliary.romStartNumber, auxiliary.romEndNumber));
  const linkedPadding = verifyAuxiliaryPaddingBytes(
    linkedBytes,
    auxiliary,
    target.symbol + ' ' + auxiliary.outputSection + ' linked bytes',
  );
  verifyAuxiliaryPaddingBytes(
    expectedBytes,
    auxiliary,
    target.symbol + ' ' + auxiliary.outputSection + ' retail bytes',
  );
  const linkedSha256 = sha256Buffer(linkedBytes);
  const expectedSha256 = sha256Buffer(expectedBytes);
  return {
    rawBytesExact: linkedBytes.equals(expectedBytes),
    linkedSha256,
    expectedSha256,
    linkedBytes,
    expectedBytes,
    ownerSectionBytes: ownerBytes.length,
    ownerSectionSha256: sha256Buffer(ownerBytes),
    ownerSymbol: auxiliary.ownerSymbol,
    ownerSymbolValue: ownerSymbols[0].value,
    ...linkedPadding,
  };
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

function verifyPhase7Input(phase8, phase7Output) {
  const files = {
    elf: path.join(phase7Output, 'phase7.elf'),
    map: path.join(phase7Output, 'phase7.map'),
    rom: path.join(phase7Output, 'phase7.us_rev0.z64'),
    layout: path.join(phase7Output, 'layout.json'),
    report: path.join(phase7Output, 'build-report.json'),
    objectManifest: path.join(phase7Output, 'objects', 'manifest.json'),
    linkerScript: path.join(phase7Output, 'linker', 'phase7.ld'),
  };
  for (const file of Object.values(files)) if (!fs.existsSync(file)) fail('Phase 7 input is incomplete: ' + file);

  verifyElfAgainstModel(phase8.model, parseElfFile(files.elf));
  verifyMap(phase8.model, fs.readFileSync(files.map, 'utf8'));
  const romResult = verifyRom(phase8.model, fs.readFileSync(files.rom));
  const report = readJson(files.report);
  if (report.schemaVersion !== 1 || report.status !== 'pass') fail('Phase 7 input build report did not pass');
  const expectedOutputs = {
    elf: sha256File(files.elf),
    map: sha256File(files.map),
    rom: sha256File(files.rom),
    layout: sha256File(files.layout),
  };
  for (const [name, hash] of Object.entries(expectedOutputs)) {
    if (report.verification.outputs[name].sha256 !== hash) fail('Phase 7 recorded ' + name + ' identity drift');
  }
  const renderedLinker = Buffer.from(renderLinkerScript(phase8.model), 'utf8');
  if (!fs.readFileSync(files.linkerScript).equals(renderedLinker)) fail('Phase 7 linker script differs from the accepted model');

  const objectManifest = readJson(files.objectManifest);
  if (objectManifest.schemaVersion !== 1 || !Array.isArray(objectManifest.objects) || objectManifest.objects.length === 0) {
    fail('Phase 7 object manifest schema drift');
  }
  for (const record of objectManifest.objects) {
    const objectFile = resolveRelative(phase7Output, record.path, 'Phase 7 object path');
    if (!fs.existsSync(objectFile) || fs.statSync(objectFile).size !== record.bytes || sha256File(objectFile) !== record.sha256) {
      fail('Phase 7 object identity drift: ' + record.path);
    }
  }
  return {
    files,
    objectManifest,
    identity: {
      buildReportSha256: sha256File(files.report),
      objectManifestSha256: sha256File(files.objectManifest),
      linkerScriptSha256: sha256File(files.linkerScript),
      outputs: {
        elf: { bytes: fs.statSync(files.elf).size, sha256: expectedOutputs.elf },
        map: { bytes: fs.statSync(files.map).size, sha256: expectedOutputs.map },
        rom: { bytes: romResult.bytes, sha256: romResult.romSha256 },
        layout: { bytes: fs.statSync(files.layout).size, sha256: expectedOutputs.layout },
      },
    },
  };
}

function targetsByChunk(phase8) {
  const result = new Map();
  for (const target of phase8.targets) {
    const chunkIndices = new Set([
      ...targetTextOwners(target).map((owner) => owner.chunkIndex),
      ...(target.auxiliarySections || []).map((auxiliary) => auxiliary.ownerChunkIndex),
    ]);
    for (const chunkIndex of chunkIndices) {
      if (!result.has(chunkIndex)) result.set(chunkIndex, []);
      result.get(chunkIndex).push(target);
    }
  }
  return result;
}

function auxiliaryRetainedRelative(chunkIndex, outputSection, kind, extension) {
  if (!['prefix', 'tail'].includes(kind)) fail('auxiliary retained-fragment kind is malformed');
  const chunkName = String(chunkIndex).padStart(3, '0');
  const suffix = outputSection.replace(/^\.ob64\./, '').replace(/\./g, '_');
  return 'objects/assembly/auxiliary/chunk_' + chunkName + '_' + suffix + '_' + kind + '.' + extension;
}

function auxiliaryTailRelative(chunkIndex, outputSection, extension) {
  return auxiliaryRetainedRelative(chunkIndex, outputSection, 'tail', extension);
}

function auxiliaryRetainedContract(auxiliary, kind) {
  if (!auxiliary || !['prefix', 'tail'].includes(kind)) {
    fail('auxiliary retained-fragment contract is malformed');
  }
  const capitalized = kind[0].toUpperCase() + kind.slice(1);
  const bytes = auxiliary[`owner${capitalized}Bytes`] || 0;
  const boundaryRom = kind === 'prefix' ? auxiliary.romStartNumber : auxiliary.romEndNumber;
  const boundaryVram = kind === 'prefix' ? auxiliary.vramStartNumber : auxiliary.vramEndNumber;
  return {
    kind,
    inputSection: bytes > 0 ? auxiliary[`owner${capitalized}Section`] : null,
    alignment: bytes > 0 ? auxiliary[`owner${capitalized}Alignment`] : 1,
    bytes,
    sha256: bytes > 0 ? auxiliary[`owner${capitalized}Sha256`] : sha256Buffer(Buffer.alloc(0)),
    romStart: bytes > 0 ? auxiliary[`owner${capitalized}RomStartNumber`] : boundaryRom,
    romEndExclusive: bytes > 0 ? auxiliary[`owner${capitalized}RomEndNumber`] : boundaryRom,
    vramStart: bytes > 0 ? auxiliary[`owner${capitalized}VramStartNumber`] : boundaryVram,
    vramEndExclusive: bytes > 0 ? auxiliary[`owner${capitalized}VramEndNumber`] : boundaryVram,
  };
}

function validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, kind) {
  const retained = auxiliaryRetainedContract(auxiliary, kind);
  if (!Buffer.isBuffer(expectedBytes)
      || retained.bytes <= 0
      || expectedBytes.length !== retained.bytes
      || sha256Buffer(expectedBytes) !== retained.sha256
      || retained.inputSection !== auxiliary.outputSection + '.' + kind
      || ['.data', '.bss', '.text', '.rodata'].includes(retained.inputSection)) {
    fail(`auxiliary preserved-${kind} contract drift: ` + auxiliary.outputSection);
  }
  if (elf.sections.some((section) => ['.data', '.bss'].includes(section.name))) {
    fail(`auxiliary preserved-${kind} object contains a forbidden conventional data section: ` + auxiliary.outputSection);
  }
  const sections = elf.sections.filter((section) => section.name === retained.inputSection);
  const unexpectedAllocated = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && section.name !== retained.inputSection
  ));
  if (sections.length !== 1
      || sections[0].type !== 1
      || sections[0].flags !== 2
      || sections[0].alignment !== retained.alignment
      || sections[0].size !== retained.bytes
      || unexpectedAllocated.length !== 0) {
    fail(`auxiliary preserved-${kind} object shape drift: ` + auxiliary.outputSection);
  }
  const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
  if (!bytes.equals(expectedBytes) || sha256Buffer(bytes) !== retained.sha256) {
    fail(`auxiliary preserved-${kind} object bytes drift: ` + auxiliary.outputSection);
  }
  return {
    inputSection: retained.inputSection,
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: sections[0].alignment,
    bytes: bytes.length,
    sha256: sha256Buffer(bytes),
  };
}

function validateAuxiliaryPrefixObject(elf, auxiliary, expectedBytes) {
  return validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, 'prefix');
}

function validateAuxiliaryTailObject(elf, auxiliary, expectedBytes) {
  return validateAuxiliaryRetainedObject(elf, auxiliary, expectedBytes, 'tail');
}

function copyPhase7Objects(phase8, phase7, output, objcopy) {
  const linkedObjects = [];
  for (const record of phase7.objectManifest.objects) {
    const relative = safeRelative(record.path, 'Phase 7 object path');
    const source = resolveRelative(path.dirname(phase7.files.objectManifest), relative.replace(/^objects\//, ''), 'Phase 7 object source');
    const destination = resolveRelative(output, relative, 'Phase 8 object destination');
    ensureDir(path.dirname(destination));
    fs.copyFileSync(source, destination);
    if (fs.statSync(destination).size !== record.bytes || sha256File(destination) !== record.sha256) {
      fail('copied Phase 7 object drift: ' + relative);
    }
    linkedObjects.push(relative);
  }

  const replacements = new Map();
  for (const [chunkIndex, chunkTargets] of targetsByChunk(phase8)) {
    const chunkName = String(chunkIndex).padStart(3, '0');
    const chunkRelative = 'objects/assembly/chunk_' + chunkName + '.o';
    if (!linkedObjects.includes(chunkRelative)) fail('target Phase 7 chunk is absent: ' + chunkRelative);
    const linkedChunk = resolveRelative(output, chunkRelative, 'linked target chunk');
    const fallbackRelative = 'comparison/original/chunk_' + chunkName + '.o';
    const fallbackObject = resolveRelative(output, fallbackRelative, 'fallback object');
    ensureDir(path.dirname(fallbackObject));
    fs.copyFileSync(linkedChunk, fallbackObject);

    const originalElf = parseElfFile(fallbackObject);
    const originalTargets = [];
    const auxiliaryGroups = new Map();
    for (const target of chunkTargets) {
      const chunkOwners = targetTextOwners(target).filter((owner) => owner.chunkIndex === chunkIndex);
      for (const textOwner of chunkOwners) {
        const matches = originalElf.sections.filter((section) => section.name === textOwner.sectionName);
        if (matches.length !== 1 || matches[0].size !== textOwner.bytes) {
          fail('original fallback target section drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
        if (sha256Buffer(originalBytes) !== textOwner.expectedTextSha256) {
          fail('original fallback target bytes drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const ownerSymbols = originalElf.symbols.filter((symbol) => symbol.name === textOwner.symbol);
        if (edgePadding(target)) verifyEdgeFallback(target, originalElf, edgeInterfaceSymbols(phase8));
        if (!edgePadding(target) && (ownerSymbols.length !== 1 || ownerSymbols[0].value !== 0 || ownerSymbols[0].size !== 0
            || ownerSymbols[0].binding !== 1 || ownerSymbols[0].symbolType !== 2
            || ownerSymbols[0].sectionIndex !== matches[0].index)) {
          fail('original fallback target symbol drift: ' + target.symbol + ' ' + textOwner.symbol);
        }
        originalTargets.push({ target, textOwner, section: matches[0], bytes: originalBytes });
      }
      for (const auxiliary of (target.auxiliarySections || []).filter((candidate) => candidate.ownerChunkIndex === chunkIndex)) {
        if (!auxiliaryGroups.has(auxiliary.ownerRowIndex)) auxiliaryGroups.set(auxiliary.ownerRowIndex, []);
        auxiliaryGroups.get(auxiliary.ownerRowIndex).push({ target, auxiliary });
      }
    }
    const originalAuxiliaryOwners = [];
    for (const unorderedMembers of auxiliaryGroups.values()) {
      const members = [...unorderedMembers].sort((left, right) => (
        left.auxiliary.ownerFragmentIndex - right.auxiliary.ownerFragmentIndex
      ));
      const first = members[0];
      const auxiliaryMatches = originalElf.sections.filter((section) => section.name === first.auxiliary.outputSection);
      if (auxiliaryMatches.length !== 1
          || auxiliaryMatches[0].type !== 1
          || auxiliaryMatches[0].flags !== 2
          || auxiliaryMatches[0].size !== first.auxiliary.ownerSectionBytes) {
        fail('original fallback auxiliary section drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const ownerBytes = Buffer.from(elfSectionBytes(originalElf, auxiliaryMatches[0]));
      for (const member of members) {
        const offset = member.auxiliary.romStartNumber - member.auxiliary.ownerRomStartNumber;
        const tableBytes = Buffer.from(ownerBytes.subarray(offset, offset + member.auxiliary.bytes));
        verifyAuxiliaryPaddingBytes(
          tableBytes,
          member.auxiliary,
          member.target.symbol + ' ' + member.auxiliary.outputSection + ' original fallback bytes',
        );
        if (tableBytes.length !== member.auxiliary.bytes
            || sha256Buffer(tableBytes) !== member.auxiliary.expectedLinkedSha256) {
          fail('original fallback auxiliary bytes drift: ' + member.target.symbol + ' ' + member.auxiliary.outputSection);
        }
      }
      const prefixContract = auxiliaryRetainedContract(first.auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - first.auxiliary.ownerRomStartNumber;
      const prefixBytes = Buffer.from(ownerBytes.subarray(prefixOffset, prefixOffset + prefixContract.bytes));
      if (prefixBytes.length !== prefixContract.bytes
          || sha256Buffer(prefixBytes) !== prefixContract.sha256) {
        fail('original fallback shared auxiliary prefix drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const final = members[members.length - 1];
      const tailOffset = final.auxiliary.ownerTailRomStartNumber - final.auxiliary.ownerRomStartNumber;
      const tailBytes = Buffer.from(ownerBytes.subarray(tailOffset));
      if (tailBytes.length !== final.auxiliary.ownerTailBytes
          || sha256Buffer(tailBytes) !== final.auxiliary.ownerTailSha256) {
        fail('original fallback shared auxiliary tail drift: ' + final.target.symbol + ' ' + final.auxiliary.outputSection);
      }
      originalAuxiliaryOwners.push({
        members,
        target: final.target,
        auxiliary: final.auxiliary,
        section: auxiliaryMatches[0],
        ownerBytes,
        prefixTarget: first.target,
        prefixAuxiliary: first.auxiliary,
        prefixBytes,
        tailBytes,
      });
    }

    const objcopyArgs = [];
    for (const owner of originalTargets) {
      objcopyArgs.push('--remove-section=' + owner.textOwner.sectionName);
      if (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) objcopyArgs.push('--strip-symbol=' + owner.textOwner.symbol);
    }
    for (const owner of originalAuxiliaryOwners) {
      objcopyArgs.push('--remove-section=' + owner.auxiliary.outputSection);
    }
    run(objcopy, [...objcopyArgs, linkedChunk]);
    const prunedElf = parseElfFile(linkedChunk);
    for (const owner of originalTargets) {
      if (prunedElf.sections.some((section) => section.name === owner.textOwner.sectionName)) {
        fail('target section survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.sectionName);
      }
      if ((!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.textOwner.symbol)) {
        fail('target symbol survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.symbol);
      }
    }
    for (const owner of originalAuxiliaryOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.auxiliary.outputSection)) {
        fail('auxiliary original owner survived fallback pruning: ' + owner.target.symbol + ' ' + owner.auxiliary.outputSection);
      }
    }

    const excludedSections = new Set([
      ...originalTargets.map((owner) => owner.textOwner.sectionName),
      ...originalAuxiliaryOwners.map((owner) => owner.auxiliary.outputSection),
    ]);
    const originalSections = originalElf.sections.filter((section) => (
      /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name) && !excludedSections.has(section.name)
    ));
    const prunedSections = prunedElf.sections.filter((section) => /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name));
    if (originalSections.length !== prunedSections.length) fail('fallback pruning changed another accepted owner section');
    const prunedByName = new Map(prunedSections.map((section) => [section.name, section]));
    for (const section of originalSections) {
      const candidate = prunedByName.get(section.name);
      if (!candidate || candidate.size !== section.size || !Buffer.from(elfSectionBytes(prunedElf, candidate)).equals(elfSectionBytes(originalElf, section))) {
        fail('fallback pruning changed accepted owner bytes: ' + section.name);
      }
    }

    const auxiliaryPrefixes = [];
    const auxiliaryTails = [];
    const auxiliaryInteriors = [];
    for (const owner of originalAuxiliaryOwners) {
      for (const member of owner.members.filter(({ auxiliary }) => auxiliary.preservedInteriorBefore)) {
        auxiliaryInteriors.push(buildInteriorObject(member.target, member.auxiliary, output,
          fallbackObject, objcopy, loadCanonicalBaserom(phase8)));
      }
      const firstMember = owner.members[0];
      const prefixContract = auxiliaryRetainedContract(firstMember.auxiliary, 'prefix');
      let prefixArtifacts = {
        inputSection: null,
        sectionType: 'SHT_PROGBITS',
        sectionFlags: ['SHF_ALLOC'],
        alignment: prefixContract.alignment,
        binaryRelative: null,
        binarySha256: null,
        objectRelative: null,
        objectSha256: null,
      };
      if (owner.prefixBytes.length > 0) {
        const retainedRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
        ensureDir(retainedRoot);
        const binaryRelative = auxiliaryRetainedRelative(
          chunkIndex,
          firstMember.auxiliary.outputSection,
          'prefix',
          'bin',
        );
        const objectRelative = auxiliaryRetainedRelative(
          chunkIndex,
          firstMember.auxiliary.outputSection,
          'prefix',
          'o',
        );
        const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-prefix binary');
        const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-prefix object');
        fs.writeFileSync(binaryFile, owner.prefixBytes);
        fs.copyFileSync(fallbackObject, objectFile);
        const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
        const seedRemovals = originalElf.sections
          .filter((section) => section.name && !retainedElfMetadata.has(section.name))
          .map((section) => '--remove-section=' + section.name);
        run(objcopy, [
          '--strip-all',
          ...seedRemovals,
          objectRelative,
        ], { cwd: output });
        run(objcopy, [
          '--add-section=' + prefixContract.inputSection + '=' + binaryRelative,
          '--set-section-flags=' + prefixContract.inputSection + '=alloc,load,readonly,data,contents',
          objectRelative,
        ], { cwd: output });
        const prefixElf = parseElfFile(objectFile);
        const prefixEvidence = validateAuxiliaryPrefixObject(prefixElf, firstMember.auxiliary, owner.prefixBytes);
        prefixArtifacts = {
          ...prefixEvidence,
          binaryRelative,
          binarySha256: sha256File(binaryFile),
          objectRelative,
          objectSha256: sha256File(objectFile),
        };
      }
      auxiliaryPrefixes.push({
        symbol: firstMember.target.symbol,
        outputSection: firstMember.auxiliary.outputSection,
        inputSection: prefixArtifacts.inputSection,
        sectionType: prefixArtifacts.sectionType,
        sectionFlags: prefixArtifacts.sectionFlags,
        alignment: prefixArtifacts.alignment,
        prefixBytes: owner.prefixBytes.length,
        prefixSha256: prefixContract.sha256,
        romStart: prefixContract.romStart,
        romEndExclusive: prefixContract.romEndExclusive,
        vramStart: prefixContract.vramStart,
        vramEndExclusive: prefixContract.vramEndExclusive,
        ownerOriginalAssembly: firstMember.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: firstMember.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative: prefixArtifacts.binaryRelative,
        binarySha256: prefixArtifacts.binarySha256,
        objectRelative: prefixArtifacts.objectRelative,
        objectSha256: prefixArtifacts.objectSha256,
      });
      for (const member of owner.members.slice(1)) {
        const emptyPrefix = auxiliaryRetainedContract(member.auxiliary, 'prefix');
        auxiliaryPrefixes.push({
          symbol: member.target.symbol,
          outputSection: member.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: emptyPrefix.alignment,
          prefixBytes: 0,
          prefixSha256: emptyPrefix.sha256,
          romStart: emptyPrefix.romStart,
          romEndExclusive: emptyPrefix.romEndExclusive,
          vramStart: emptyPrefix.vramStart,
          vramEndExclusive: emptyPrefix.vramEndExclusive,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
      }
      for (const member of owner.members.slice(0, -1)) {
        auxiliaryTails.push({
          symbol: member.target.symbol,
          outputSection: member.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: member.auxiliary.ownerTailAlignment,
          tableBytes: member.auxiliary.bytes,
          entryBytes: member.auxiliary.entryBytes,
          trailingPaddingBytes: member.auxiliary.trailingPaddingBytes,
          trailingPaddingSha256: member.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0,
          tailSha256: member.auxiliary.ownerTailSha256,
          romStart: member.auxiliary.ownerTailRomStartNumber,
          romEndExclusive: member.auxiliary.ownerTailRomEndNumber,
          vramStart: member.auxiliary.ownerTailVramStartNumber,
          vramEndExclusive: member.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
      }
      if (owner.tailBytes.length === 0) {
        auxiliaryTails.push({
          symbol: owner.target.symbol,
          outputSection: owner.auxiliary.outputSection,
          inputSection: null,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: owner.auxiliary.ownerTailAlignment,
          tableBytes: owner.auxiliary.bytes,
          entryBytes: owner.auxiliary.entryBytes,
          trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes,
          trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0,
          tailSha256: owner.auxiliary.ownerTailSha256,
          romStart: owner.auxiliary.ownerTailRomStartNumber,
          romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
          vramStart: owner.auxiliary.ownerTailVramStartNumber,
          vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null,
          binarySha256: null,
          objectRelative: null,
          objectSha256: null,
        });
        continue;
      }
      const tailRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
      ensureDir(tailRoot);
      const binaryRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'bin');
      const objectRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'o');
      const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-tail binary');
      const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-tail object');
      fs.writeFileSync(binaryFile, owner.tailBytes);
      fs.copyFileSync(fallbackObject, objectFile);
      const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
      const seedRemovals = originalElf.sections
        .filter((section) => section.name && !retainedElfMetadata.has(section.name))
        .map((section) => '--remove-section=' + section.name);
      run(objcopy, [
        '--strip-all',
        ...seedRemovals,
        objectRelative,
      ], { cwd: output });
      run(objcopy, [
        '--add-section=' + owner.auxiliary.ownerTailSection + '=' + binaryRelative,
        '--set-section-flags=' + owner.auxiliary.ownerTailSection + '=alloc,load,readonly,data,contents',
        objectRelative,
      ], { cwd: output });
      const tailElf = parseElfFile(objectFile);
      const tailEvidence = validateAuxiliaryTailObject(tailElf, owner.auxiliary, owner.tailBytes);
      auxiliaryTails.push({
        symbol: owner.target.symbol,
        outputSection: owner.auxiliary.outputSection,
        inputSection: tailEvidence.inputSection,
        sectionType: tailEvidence.sectionType,
        sectionFlags: tailEvidence.sectionFlags,
        alignment: tailEvidence.alignment,
        tableBytes: owner.auxiliary.bytes,
        entryBytes: owner.auxiliary.entryBytes,
        trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes,
        trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
        tailBytes: owner.tailBytes.length,
        tailSha256: sha256Buffer(owner.tailBytes),
        romStart: owner.auxiliary.ownerTailRomStartNumber,
        romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
        vramStart: owner.auxiliary.ownerTailVramStartNumber,
        vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
        ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative,
        binarySha256: sha256File(binaryFile),
        objectRelative,
        objectSha256: sha256File(objectFile),
      });
    }

    const replacement = {
      chunkIndex,
      linkedChunkRelative: chunkRelative,
      fallbackRelative,
      fallbackSha256: sha256File(fallbackObject),
      prunedSha256: sha256File(linkedChunk),
      preservedTargetChunkSections: originalSections.length,
      targets: chunkTargets,
      auxiliaryPrefixes,
      auxiliaryTails,
      auxiliaryInteriors,
    };
    replacements.set(chunkIndex, replacement);
  }
  return { linkedObjects, replacements };
}

async function copyPhase7ObjectsAsync(phase8, phase7, output, objcopy, options = {}) {
  const concurrency = options.concurrency || defaultConcurrency();
  const linkedObjects = await mapConcurrent(phase7.objectManifest.objects, concurrency, async (record) => {
    const relative = safeRelative(record.path, 'Phase 7 object path');
    const source = resolveRelative(path.dirname(phase7.files.objectManifest), relative.replace(/^objects\//, ''), 'Phase 7 object source');
    const destination = resolveRelative(output, relative, 'Phase 8 object destination');
    ensureDir(path.dirname(destination));
    await fs.promises.copyFile(source, destination);
    const bytes = await fs.promises.readFile(destination);
    if (bytes.length !== record.bytes || sha256Buffer(bytes) !== record.sha256) {
      fail('copied Phase 7 object drift: ' + relative);
    }
    return relative;
  });
  const linkedSet = new Set(linkedObjects);
  const chunkEntries = [...targetsByChunk(phase8).entries()];
  const baserom = chunkEntries.some(([, ts]) => ts.some((t) => (t.auxiliarySections || []).some((a) => a.preservedInteriorBefore)))
    ? loadCanonicalBaserom(phase8) : null;
  const chunkResults = await mapConcurrent(chunkEntries, concurrency, async ([chunkIndex, chunkTargets]) => {
    const chunkName = String(chunkIndex).padStart(3, '0');
    const chunkRelative = 'objects/assembly/chunk_' + chunkName + '.o';
    if (!linkedSet.has(chunkRelative)) fail('target Phase 7 chunk is absent: ' + chunkRelative);
    const linkedChunk = resolveRelative(output, chunkRelative, 'linked target chunk');
    const fallbackRelative = 'comparison/original/chunk_' + chunkName + '.o';
    const fallbackObject = resolveRelative(output, fallbackRelative, 'fallback object');
    ensureDir(path.dirname(fallbackObject));
    await fs.promises.copyFile(linkedChunk, fallbackObject);

    const originalElf = parseElfFile(fallbackObject);
    const originalTargets = [];
    const auxiliaryGroups = new Map();
    for (const target of chunkTargets) {
      const chunkOwners = targetTextOwners(target).filter((owner) => owner.chunkIndex === chunkIndex);
      for (const textOwner of chunkOwners) {
        const matches = originalElf.sections.filter((section) => section.name === textOwner.sectionName);
        if (matches.length !== 1 || matches[0].size !== textOwner.bytes) {
          fail('original fallback target section drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const originalBytes = Buffer.from(elfSectionBytes(originalElf, matches[0]));
        if (sha256Buffer(originalBytes) !== textOwner.expectedTextSha256) {
          fail('original fallback target bytes drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        const ownerSymbols = originalElf.symbols.filter((symbol) => symbol.name === textOwner.symbol);
        if (edgePadding(target)) verifyEdgeFallback(target, originalElf, edgeInterfaceSymbols(phase8));
        if (!edgePadding(target) && (ownerSymbols.length !== 1 || ownerSymbols[0].value !== 0 || ownerSymbols[0].size !== 0
            || ownerSymbols[0].binding !== 1 || ownerSymbols[0].symbolType !== 2
            || ownerSymbols[0].sectionIndex !== matches[0].index)) {
          fail('original fallback target symbol drift: ' + target.symbol + ' ' + textOwner.symbol);
        }
        originalTargets.push({ target, textOwner, section: matches[0], bytes: originalBytes });
      }
      for (const auxiliary of (target.auxiliarySections || []).filter((candidate) => candidate.ownerChunkIndex === chunkIndex)) {
        if (!auxiliaryGroups.has(auxiliary.ownerRowIndex)) auxiliaryGroups.set(auxiliary.ownerRowIndex, []);
        auxiliaryGroups.get(auxiliary.ownerRowIndex).push({ target, auxiliary });
      }
    }
    const originalAuxiliaryOwners = [];
    for (const unorderedMembers of auxiliaryGroups.values()) {
      const members = [...unorderedMembers].sort((left, right) => (
        left.auxiliary.ownerFragmentIndex - right.auxiliary.ownerFragmentIndex
      ));
      const first = members[0];
      const auxiliaryMatches = originalElf.sections.filter((section) => section.name === first.auxiliary.outputSection);
      if (auxiliaryMatches.length !== 1
          || auxiliaryMatches[0].type !== 1
          || auxiliaryMatches[0].flags !== 2
          || auxiliaryMatches[0].size !== first.auxiliary.ownerSectionBytes) {
        fail('original fallback auxiliary section drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const ownerBytes = Buffer.from(elfSectionBytes(originalElf, auxiliaryMatches[0]));
      for (const member of members) {
        const offset = member.auxiliary.romStartNumber - member.auxiliary.ownerRomStartNumber;
        const tableBytes = Buffer.from(ownerBytes.subarray(offset, offset + member.auxiliary.bytes));
        verifyAuxiliaryPaddingBytes(
          tableBytes,
          member.auxiliary,
          member.target.symbol + ' ' + member.auxiliary.outputSection + ' original fallback bytes',
        );
        if (tableBytes.length !== member.auxiliary.bytes
            || sha256Buffer(tableBytes) !== member.auxiliary.expectedLinkedSha256) {
          fail('original fallback auxiliary bytes drift: ' + member.target.symbol + ' ' + member.auxiliary.outputSection);
        }
      }
      const prefixContract = auxiliaryRetainedContract(first.auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - first.auxiliary.ownerRomStartNumber;
      const prefixBytes = Buffer.from(ownerBytes.subarray(prefixOffset, prefixOffset + prefixContract.bytes));
      if (prefixBytes.length !== prefixContract.bytes
          || sha256Buffer(prefixBytes) !== prefixContract.sha256) {
        fail('original fallback shared auxiliary prefix drift: ' + first.target.symbol + ' ' + first.auxiliary.outputSection);
      }
      const final = members[members.length - 1];
      const tailOffset = final.auxiliary.ownerTailRomStartNumber - final.auxiliary.ownerRomStartNumber;
      const tailBytes = Buffer.from(ownerBytes.subarray(tailOffset));
      if (tailBytes.length !== final.auxiliary.ownerTailBytes
          || sha256Buffer(tailBytes) !== final.auxiliary.ownerTailSha256) {
        fail('original fallback shared auxiliary tail drift: ' + final.target.symbol + ' ' + final.auxiliary.outputSection);
      }
      originalAuxiliaryOwners.push({
        members, target: final.target, auxiliary: final.auxiliary, section: auxiliaryMatches[0],
        ownerBytes, prefixTarget: first.target, prefixAuxiliary: first.auxiliary, prefixBytes, tailBytes,
      });
    }

    const objcopyArgs = [];
    for (const owner of originalTargets) {
      objcopyArgs.push('--remove-section=' + owner.textOwner.sectionName);
      if (!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) objcopyArgs.push('--strip-symbol=' + owner.textOwner.symbol);
    }
    for (const owner of originalAuxiliaryOwners) {
      objcopyArgs.push('--remove-section=' + owner.auxiliary.outputSection);
    }
    await runAsync(objcopy, [...objcopyArgs, linkedChunk]);
    const prunedElf = parseElfFile(linkedChunk);
    for (const owner of originalTargets) {
      if (prunedElf.sections.some((section) => section.name === owner.textOwner.sectionName)) {
        fail('target section survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.sectionName);
      }
      if ((!edgePadding(owner.target) || owner.target.symbol === owner.textOwner.symbol || Boolean(physicalInterface(owner.target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.textOwner.symbol)) {
        fail('target symbol survived fallback pruning: ' + owner.target.symbol + ' ' + owner.textOwner.symbol);
      }
    }
    for (const owner of originalAuxiliaryOwners) {
      if (prunedElf.sections.some((section) => section.name === owner.auxiliary.outputSection)) {
        fail('auxiliary original owner survived fallback pruning: ' + owner.target.symbol + ' ' + owner.auxiliary.outputSection);
      }
    }

    const excludedSections = new Set([
      ...originalTargets.map((owner) => owner.textOwner.sectionName),
      ...originalAuxiliaryOwners.map((owner) => owner.auxiliary.outputSection),
    ]);
    const originalSections = originalElf.sections.filter((section) => (
      /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name) && !excludedSections.has(section.name)
    ));
    const prunedSections = prunedElf.sections.filter((section) => /^\.ob64\.r\d{4}(?:\.s\d+)?$/.test(section.name));
    if (originalSections.length !== prunedSections.length) fail('fallback pruning changed another accepted owner section');
    const prunedByName = new Map(prunedSections.map((section) => [section.name, section]));
    for (const section of originalSections) {
      const candidate = prunedByName.get(section.name);
      if (!candidate || candidate.size !== section.size || !Buffer.from(elfSectionBytes(prunedElf, candidate)).equals(elfSectionBytes(originalElf, section))) {
        fail('fallback pruning changed accepted owner bytes: ' + section.name);
      }
    }

    const auxiliaryPrefixes = [];
    const auxiliaryTails = [];
    const auxiliaryInteriors = [];
    for (const owner of originalAuxiliaryOwners) {
      for (const member of owner.members.filter(({ auxiliary }) => auxiliary.preservedInteriorBefore)) {
        auxiliaryInteriors.push(buildInteriorObject(member.target, member.auxiliary, output, fallbackObject, objcopy, baserom));
      }
      const firstMember = owner.members[0];
      const prefixContract = auxiliaryRetainedContract(firstMember.auxiliary, 'prefix');
      let prefixArtifacts = {
        inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: prefixContract.alignment,
        binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
      };
      if (owner.prefixBytes.length > 0) {
        const retainedRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
        ensureDir(retainedRoot);
        const binaryRelative = auxiliaryRetainedRelative(chunkIndex, firstMember.auxiliary.outputSection, 'prefix', 'bin');
        const objectRelative = auxiliaryRetainedRelative(chunkIndex, firstMember.auxiliary.outputSection, 'prefix', 'o');
        const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-prefix binary');
        const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-prefix object');
        await fs.promises.writeFile(binaryFile, owner.prefixBytes);
        await fs.promises.copyFile(fallbackObject, objectFile);
        const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
        const seedRemovals = originalElf.sections
          .filter((section) => section.name && !retainedElfMetadata.has(section.name))
          .map((section) => '--remove-section=' + section.name);
        await runAsync(objcopy, ['--strip-all', ...seedRemovals, objectRelative], { cwd: output });
        await runAsync(objcopy, [
          '--add-section=' + prefixContract.inputSection + '=' + binaryRelative,
          '--set-section-flags=' + prefixContract.inputSection + '=alloc,load,readonly,data,contents',
          objectRelative,
        ], { cwd: output });
        const prefixElf = parseElfFile(objectFile);
        const prefixEvidence = validateAuxiliaryPrefixObject(prefixElf, firstMember.auxiliary, owner.prefixBytes);
        prefixArtifacts = { ...prefixEvidence, binaryRelative, binarySha256: sha256File(binaryFile), objectRelative, objectSha256: sha256File(objectFile) };
      }
      auxiliaryPrefixes.push({
        symbol: firstMember.target.symbol, outputSection: firstMember.auxiliary.outputSection,
        inputSection: prefixArtifacts.inputSection, sectionType: prefixArtifacts.sectionType,
        sectionFlags: prefixArtifacts.sectionFlags, alignment: prefixArtifacts.alignment,
        prefixBytes: owner.prefixBytes.length, prefixSha256: prefixContract.sha256,
        romStart: prefixContract.romStart, romEndExclusive: prefixContract.romEndExclusive,
        vramStart: prefixContract.vramStart, vramEndExclusive: prefixContract.vramEndExclusive,
        ownerOriginalAssembly: firstMember.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: firstMember.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative: prefixArtifacts.binaryRelative, binarySha256: prefixArtifacts.binarySha256,
        objectRelative: prefixArtifacts.objectRelative, objectSha256: prefixArtifacts.objectSha256,
      });
      for (const member of owner.members.slice(1)) {
        const emptyPrefix = auxiliaryRetainedContract(member.auxiliary, 'prefix');
        auxiliaryPrefixes.push({
          symbol: member.target.symbol, outputSection: member.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: emptyPrefix.alignment,
          prefixBytes: 0, prefixSha256: emptyPrefix.sha256,
          romStart: emptyPrefix.romStart, romEndExclusive: emptyPrefix.romEndExclusive,
          vramStart: emptyPrefix.vramStart, vramEndExclusive: emptyPrefix.vramEndExclusive,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
      }
      for (const member of owner.members.slice(0, -1)) {
        auxiliaryTails.push({
          symbol: member.target.symbol, outputSection: member.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: member.auxiliary.ownerTailAlignment,
          tableBytes: member.auxiliary.bytes, entryBytes: member.auxiliary.entryBytes,
          trailingPaddingBytes: member.auxiliary.trailingPaddingBytes, trailingPaddingSha256: member.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0, tailSha256: member.auxiliary.ownerTailSha256,
          romStart: member.auxiliary.ownerTailRomStartNumber, romEndExclusive: member.auxiliary.ownerTailRomEndNumber,
          vramStart: member.auxiliary.ownerTailVramStartNumber, vramEndExclusive: member.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: member.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: member.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
      }
      if (owner.tailBytes.length === 0) {
        auxiliaryTails.push({
          symbol: owner.target.symbol, outputSection: owner.auxiliary.outputSection,
          inputSection: null, sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: owner.auxiliary.ownerTailAlignment,
          tableBytes: owner.auxiliary.bytes, entryBytes: owner.auxiliary.entryBytes,
          trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes, trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
          tailBytes: 0, tailSha256: owner.auxiliary.ownerTailSha256,
          romStart: owner.auxiliary.ownerTailRomStartNumber, romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
          vramStart: owner.auxiliary.ownerTailVramStartNumber, vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
          ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: null, binarySha256: null, objectRelative: null, objectSha256: null,
        });
        continue;
      }
      const tailRoot = path.join(output, 'objects', 'assembly', 'auxiliary');
      ensureDir(tailRoot);
      const binaryRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'bin');
      const objectRelative = auxiliaryTailRelative(chunkIndex, owner.auxiliary.outputSection, 'o');
      const binaryFile = resolveRelative(output, binaryRelative, 'auxiliary preserved-tail binary');
      const objectFile = resolveRelative(output, objectRelative, 'auxiliary preserved-tail object');
      await fs.promises.writeFile(binaryFile, owner.tailBytes);
      await fs.promises.copyFile(fallbackObject, objectFile);
      const retainedElfMetadata = new Set(['.symtab', '.strtab', '.shstrtab']);
      const seedRemovals = originalElf.sections
        .filter((section) => section.name && !retainedElfMetadata.has(section.name))
        .map((section) => '--remove-section=' + section.name);
      await runAsync(objcopy, ['--strip-all', ...seedRemovals, objectRelative], { cwd: output });
      await runAsync(objcopy, [
        '--add-section=' + owner.auxiliary.ownerTailSection + '=' + binaryRelative,
        '--set-section-flags=' + owner.auxiliary.ownerTailSection + '=alloc,load,readonly,data,contents',
        objectRelative,
      ], { cwd: output });
      const tailElf = parseElfFile(objectFile);
      const tailEvidence = validateAuxiliaryTailObject(tailElf, owner.auxiliary, owner.tailBytes);
      auxiliaryTails.push({
        symbol: owner.target.symbol, outputSection: owner.auxiliary.outputSection,
        inputSection: tailEvidence.inputSection, sectionType: tailEvidence.sectionType,
        sectionFlags: tailEvidence.sectionFlags, alignment: tailEvidence.alignment,
        tableBytes: owner.auxiliary.bytes, entryBytes: owner.auxiliary.entryBytes,
        trailingPaddingBytes: owner.auxiliary.trailingPaddingBytes, trailingPaddingSha256: owner.auxiliary.expectedTrailingPaddingSha256,
        tailBytes: owner.tailBytes.length, tailSha256: sha256Buffer(owner.tailBytes),
        romStart: owner.auxiliary.ownerTailRomStartNumber, romEndExclusive: owner.auxiliary.ownerTailRomEndNumber,
        vramStart: owner.auxiliary.ownerTailVramStartNumber, vramEndExclusive: owner.auxiliary.ownerTailVramEndNumber,
        ownerOriginalAssembly: owner.auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: owner.auxiliary.ownerOriginalAssemblySha256,
        binaryRelative, binarySha256: sha256File(binaryFile),
        objectRelative, objectSha256: sha256File(objectFile),
      });
    }
    return [chunkIndex, {
      chunkIndex, linkedChunkRelative: chunkRelative, fallbackRelative,
      fallbackSha256: sha256File(fallbackObject), prunedSha256: sha256File(linkedChunk),
      preservedTargetChunkSections: originalSections.length,
      targets: chunkTargets, auxiliaryPrefixes, auxiliaryTails, auxiliaryInteriors,
    }];
  });
  const replacements = new Map(chunkResults);
  return { linkedObjects, replacements };
}

function rawRelocationRecords(elf) {
  const typeNames = {
    2: 'R_MIPS_32',
    4: 'R_MIPS_26',
    5: 'R_MIPS_HI16',
    6: 'R_MIPS_LO16',
  };
  const symbolTables = new Map();
  for (const symbol of elf.symbols) {
    if (!Number.isInteger(symbol.symbolTableIndex) || !Number.isInteger(symbol.symbolIndex)) continue;
    if (!symbolTables.has(symbol.symbolTableIndex)) symbolTables.set(symbol.symbolTableIndex, new Map());
    symbolTables.get(symbol.symbolTableIndex).set(symbol.symbolIndex, symbol);
  }
  const records = [];
  for (const section of elf.sections.filter((candidate) => candidate.type === 9)) {
    if (section.entrySize !== 8 || section.offset + section.size > elf.buffer.length) fail('ELF relocation section is invalid: ' + section.name);
    const symbols = symbolTables.get(section.link);
    if (!symbols) fail('ELF relocation symbol table is missing: ' + section.name);
    const count = section.size / section.entrySize;
    for (let index = 0; index < count; index += 1) {
      const offset = section.offset + index * section.entrySize;
      const relocationOffset = elf.buffer.readUInt32BE(offset);
      const info = elf.buffer.readUInt32BE(offset + 4);
      const symbol = symbols.get(info >>> 8);
      const type = typeNames[info & 0xff];
      if (!symbol || type === undefined) fail('unsupported ELF relocation entry: ' + section.name);
      records.push({
        offset: hex(relocationOffset),
        type,
        symbol: symbol.name,
        symbolSectionIndex: symbol.sectionIndex,
        symbolType: symbol.symbolType,
        symbolValue: symbol.value,
        section: section.name,
      });
    }
  }
  return records;
}

function sortRelocationRecords(records) {
  return records.sort((left, right) => {
    const leftRank = left.section === '.rel.text' ? 0 : 1;
    const rightRank = right.section === '.rel.text' ? 0 : 1;
    if (leftRank !== rightRank) return leftRank - rightRank;
    return Number.parseInt(left.offset.slice(2), 16) - Number.parseInt(right.offset.slice(2), 16);
  });
}

function expectedCompilerTextFunctionEvidence(target, linked = false) {
  const base = linked ? target.vramStartNumber : 0;
  return target.compilerTextFunctions.map((expected) => ({
    symbol: expected.symbol,
    offset: expected.offset,
    bytes: expected.bytes,
    binding: expected.binding,
    entryEvidence: expected.entryEvidence,
    value: hex(base + expected.offsetNumber),
  }));
}

function verifyCompilerTextFunctions(elf, target, section, linked = false, nativeInterface = false) {
  if (target.atomicText) { atomic.checkFunctions(elf, target, linked); return expectedCompilerTextFunctionEvidence(target, linked); }
  if (!section || !Array.isArray(target.compilerTextFunctions) || target.compilerTextFunctions.length === 0) {
    fail('compiler text-function verification metadata is malformed: ' + target.symbol);
  }
  const base = linked ? target.vramStartNumber : 0;
  const owners = targetTextOwners(target);
  let sections = [section];
  const boundarySymbols = new Set();
  if (multiOwnerPhysicalInterface(target)) boundarySymbols.add(verifyMultiOwnerPhysicalInterface(elf, target, linked));
  if(physicalInterface(target)) {
    if(nativeInterface) { if(elf.symbols.some(s=>s.name===physicalInterface(target).symbol))fail('native object contains physical interface'); }
    else boundarySymbols.add(verifyPhysicalInterface(elf,target,linked));
  }
  if (owners.length > 1) {
    primaryCompilerFunctionBytes(target); // Authenticate both complete partitions.
    sections = owners.map(owner => {
      const matches = elf.sections.filter(candidate => candidate.name === textContract.inputSection(target, owner.sectionName));
      if (matches.length !== 1 || matches[0].size !== owner.bytes
          || (linked && matches[0].address !== owner.vramStartNumber)) fail('compiler text-function owner section drift: ' + target.symbol);
      return matches[0];
    });
    if (section.index !== sections[0].index) fail('compiler text-function first owner drift: ' + target.symbol);
    for (const [index, owner] of owners.entries()) {
      if (index === 0) continue;
      if (target.compilerTextFunctions.some(fn => fn.symbol === owner.symbol)) fail('compiler function collides with physical boundary symbol');
      const matches = elf.symbols.filter(symbol => symbol.name === owner.symbol);
      if (matches.length !== 1 || matches[0].sectionIndex !== sections[index].index
          || matches[0].value !== (linked ? owner.vramStartNumber : 0) || matches[0].size !== 0
          || matches[0].binding !== 1 || matches[0].symbolType !== 2 || matches[0].visibility !== 0) {
        fail('compiler text-function physical boundary symbol drift: ' + target.symbol);
      }
      boundarySymbols.add(matches[0]);
    }
  }
  const elfIdx = getElfIndex(elf);
  const allFunctions = [];
  for (const candidate of sections) {
    for (const symbol of elfIdx.symbolsBySectionIndex.get(candidate.index) || []) {
      if (symbol.symbolType === 2 && !boundarySymbols.has(symbol)) allFunctions.push(symbol);
    }
  }
  const actual = target.compilerTextFunctionsExplicit || owners.length > 1
    ? allFunctions
    : allFunctions.filter((symbol) => symbol.name === target.symbol);
  if (actual.length !== target.compilerTextFunctions.length) {
    fail('compiler text-function symbol census drift: ' + target.symbol);
  }
  const evidence = expectedCompilerTextFunctionEvidence(target, linked);
  for (const expected of target.compilerTextFunctions) {
    const matches = actual.filter((symbol) => symbol.name === expected.symbol);
    const expectedBinding = expected.binding === 'GLOBAL' ? 1 : 0;
    const ownerIndex = owners.length === 1 ? 0 : owners.findIndex(owner => (
      expected.offsetNumber >= owner.logicalOffset && expected.offsetNumber < owner.logicalEnd
    ));
    const expectedValue = linked || owners.length === 1 ? base + expected.offsetNumber
      : expected.offsetNumber - owners[ownerIndex].logicalOffset;
    if (matches.length !== 1
        || matches[0].sectionIndex !== sections[ownerIndex].index
        || matches[0].value !== expectedValue
        || matches[0].size !== expected.bytes
        || matches[0].binding !== expectedBinding
        || matches[0].visibility !== 0) {
      fail('compiler text-function symbol placement drift: ' + target.symbol + ' ' + expected.symbol);
    }
  }
  return evidence;
}

function relocationRecords(elf, target) {
  auxiliaryProjection.validateOccurrenceObject(elf,target);
  if (target.compilationGroup) return compilationGroups.memberRelocations(target, elf);
  const owners = atomic.objectOwners(target);
  const targetSections = owners.map((owner) => {
    const matches = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (matches.length !== 1) fail('target relocation section owner drift: ' + target.symbol + ' ' + owner.sectionName);
    return { owner, section: matches[0] };
  });
  const targetBySectionIndex = new Map(targetSections.map((record) => [record.section.index, record.owner]));
  const compilerTextFunctions = Array.isArray(target.compilerTextFunctions)
    ? target.compilerTextFunctions
    : [{ symbol: target.symbol, offsetNumber: 0 }];
  const auxiliaryBySectionIndex = new Map();
  for (const auxiliary of target.auxiliarySections || []) {
    const sections = elf.sections.filter((section) => section.name === auxiliaryInputSection(auxiliary));
    if (sections.length !== 1) fail('auxiliary relocation section owner drift: ' + target.symbol);
    auxiliaryBySectionIndex.set(sections[0].index, auxiliary);
  }
  const relocationOwners = new Map(owners.map((owner) => ['.rel' + textContract.inputSection(target, owner.sectionName), owner]));
  const records = rawRelocationRecords(elf)
    .filter((record) => relocationOwners.has(record.section))
    .map((record) => {
      const relocationOwner = relocationOwners.get(record.section);
      let symbol = record.symbol;
      const contractedFunction = compilerTextFunctions.find((entry) => entry.symbol === record.symbol);
      if ((contractedFunction
            && record.symbolType === 2
            && targetBySectionIndex.has(record.symbolSectionIndex)
            && record.symbolValue + targetBySectionIndex.get(record.symbolSectionIndex).logicalOffset
              === contractedFunction.offsetNumber)
          || (record.symbolType === 3 && targetBySectionIndex.has(record.symbolSectionIndex) && record.symbolValue === 0)) {
        symbol = '.text';
      } else if (record.symbolType === 3
          && record.symbolValue === 0
          && auxiliaryBySectionIndex.has(record.symbolSectionIndex)) {
        symbol = auxiliaryBySectionIndex.get(record.symbolSectionIndex).compilerSection;
      }
      return {
        offset: hex(Number.parseInt(record.offset.slice(2), 16) + relocationOwner.logicalOffset),
        type: record.type,
        symbol,
        section: '.rel.text',
      };
    });
  return sortRelocationRecords(records);
}

function auxiliaryRelocationRecords(elf, target, auxiliary) {
  const auxiliaryTextOwners = compilationGroups.readonlyProducer(target.compilationGroup)
    ? target.compilationGroup.owners.map(owner => ({ ...owner, logicalOffset: owner.groupOffset })) : atomic.objectOwners(target);
  const targetSections = auxiliaryTextOwners.map((owner) => {
    const matches = elf.sections.filter((section) => section.name === owner.sectionName);
    if (matches.length !== 1) return null;
    return { owner, section: matches[0] };
  });
  const inputSection = auxiliaryInputSection(auxiliary);
  const auxiliarySections = elf.sections.filter((section) => section.name === inputSection);
  if (targetSections.some((record) => !record) || auxiliarySections.length !== 1) {
    fail('auxiliary relocation owner drift: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const targetBySectionIndex = new Map(targetSections.map((record) => [record.section.index, record.owner]));
  const auxiliarySection = auxiliarySections[0];
  const auxiliaryBytes = Buffer.from(elfSectionBytes(elf, auxiliarySection));
  const records = rawRelocationRecords(elf)
    .filter((record) => record.section === '.rel' + inputSection)
    .map((record) => {
      const offset = Number.parseInt(record.offset.slice(2), 16);
      const isEntry = auxiliary.compilerOccurrences
        ? auxiliary.compilerOccurrences.some((occurrence) => offset >= occurrence.offsetNumber
          && offset + 4 <= occurrence.endOffsetNumber)
        : offset + 4 <= auxiliary.entryBytes;
      if (offset < 0 || !isEntry || offset + 4 > auxiliaryBytes.length || offset % 4 !== 0
          || record.type !== 'R_MIPS_32'
          || record.symbolType !== 3
          || !targetBySectionIndex.has(record.symbolSectionIndex)
          || record.symbolValue !== 0) {
        fail('auxiliary local-label relocation drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      return {
        offset: record.offset,
        type: record.type,
        symbol: '.text',
        addend: hex(auxiliaryBytes.readUInt32BE(offset) + targetBySectionIndex.get(record.symbolSectionIndex).logicalOffset),
        section: '.rel.rodata',
      };
    });
  return records.sort((left, right) => (
    Number.parseInt(left.offset.slice(2), 16) - Number.parseInt(right.offset.slice(2), 16)
  ));
}

function validateTargetClassification(target, classification, options = {}) {
  if (!classification || typeof classification !== 'object'
      || classification.symbol !== target.symbol
      || classification.source !== target.source
      || classification.bytes !== target.bytes
      || classification.sourceSha256 !== target.sourceSha256
      || !Number.isInteger(classification.sourceBytes) || classification.sourceBytes <= 0
      || !classification.compilationInput || !Number.isInteger(classification.compilationInput.bytes)
      || classification.compilationInput.bytes <= 0
      || typeof classification.compilationInput.sha256 !== 'string'
      || !/^[0-9A-F]{64}$/.test(classification.compilationInput.sha256)
      || classification.preprocessedSha256 !== classification.compilationInput.sha256
      || !Array.isArray(classification.dependencies)
      || !classification.preprocessor || !classification.preprocessor.config
      || typeof classification.digest !== 'string'
      || !/^[0-9A-F]{64}$/.test(classification.digest)
      || ![SOURCE_CLASSES.PURE_C, SOURCE_CLASSES.HYBRID_C].includes(classification.class)) {
    fail('active target source classification drift: ' + target.symbol);
  }
  try {
    verifyClassificationInputs(classification, options.verifiedPass ? { verifiedPass: options.verifiedPass } : {});
  } catch (error) {
    fail(error.message + ': ' + target.symbol);
  }
  return classification;
}

function validateTargetClassifications(phase8, sourcePolicy, options = {}) {
  if (!sourcePolicy || sourcePolicy.schemaVersion !== 2 || sourcePolicy.status !== 'pass'
      || !Array.isArray(sourcePolicy.targets) || sourcePolicy.targets.length !== phase8.targets.length) {
    fail('active target source-classification census drift');
  }
  const bySymbol = new Map();
  for (const classification of sourcePolicy.targets) {
    if (!classification || typeof classification.symbol !== 'string' || bySymbol.has(classification.symbol)) {
      fail('active target source-classification symbol drift');
    }
    bySymbol.set(classification.symbol, classification);
  }
  for (const target of phase8.targets) validateTargetClassification(target, bySymbol.get(target.symbol), options);
  const expectedCounts = Object.fromEntries(Object.values(SOURCE_CLASSES).map((name) => [
    name,
    sourcePolicy.targets.filter((classification) => classification.class === name).length,
  ]));
  const expectedBytes = Object.fromEntries(Object.values(SOURCE_CLASSES).map((name) => [
    name,
    sourcePolicy.targets.filter((classification) => classification.class === name).reduce((sum, classification) => sum + classification.bytes, 0),
  ]));
  if (!sameJson(sourcePolicy.counts, expectedCounts) || !sameJson(sourcePolicy.bytes, expectedBytes)) {
    fail('active target source-classification aggregate drift');
  }
  return bySymbol;
}

function compileTarget(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  require('./active_targets').validateRetainedAuxiliaryComposition(target);
  if (target.compilationGroup) return compilationGroups.compile(phase8, target, output, compiler, assembler, objcopy, options);
  const enforceAcceptedContract = options.enforceAcceptedContract !== false;
  const acceptedAuxiliarySections = target.auxiliarySections || [];
  const classification = validateTargetClassification(target, options.classification, options);
  const generatedRoot = path.join(output, 'generated', 'c');
  const objectRoot = path.join(output, 'objects', 'c');
  ensureDir(generatedRoot);
  ensureDir(objectRoot);
  const compilerAssembly = path.join(generatedRoot, target.symbol + '.compiler.s');
  const linkedAssembly = path.join(generatedRoot, target.symbol + '.s');
  const objectFile = path.join(objectRoot, target.symbol + '.o');
  const proofObjectFile = path.join(objectRoot, target.symbol + '.source-object.o');
  const assemblerObjectFile = physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || targetTextOwners(target).length > 1
    ? path.join(objectRoot, target.symbol + '.assembler-object.o')
    : proofObjectFile;
  for (const file of new Set([compilerAssembly, linkedAssembly, objectFile, proofObjectFile, assemblerObjectFile])) {
    if (fs.existsSync(file)) fail('fresh compiler output already exists: ' + target.symbol);
  }
  const sourceRelative = safeRelative(target.source, 'target source');
  const compilerInputFile = resolveRelative(output, sourceRelative, 'compiler input');
  ensureDir(path.dirname(compilerInputFile));
  if (fs.existsSync(compilerInputFile)) fail('KMC compiler input already exists: ' + target.symbol);
  const compilerInputBytes = compilationInputBytes(classification);
  fs.writeFileSync(compilerInputFile, compilerInputBytes, { flag: 'wx' });
  if (fs.statSync(compilerInputFile).size !== classification.compilationInput.bytes
      || sha256File(compilerInputFile) !== classification.compilationInput.sha256) {
    fail('KMC compiler input identity drift: ' + target.symbol);
  }
  run(compiler, [...phase8.config.compiler.compileFlags, '-o', compilerAssembly, sourceRelative], { cwd: output });
  try {
    verifyClassificationInputs(classification);
  } catch (error) {
    fail(error.message + ': ' + target.symbol);
  }

  const compilerBytes = fs.readFileSync(compilerAssembly);
  verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
  const linkedBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
    allowAuxiliaryReadOnlySections: options.allowAuxiliaryReadOnlySections === true,
    auxiliarySections: acceptedAuxiliarySections,
    legalizeCop1BinaryInstructions: options.legalizeCop1BinaryInstructions === true,
  });
  fs.writeFileSync(linkedAssembly, linkedBytes);
  run(assembler, [
    ...phase8.model.config.binutils.compilerAssemblerFlags,
    '-o',
    normalizePath(path.relative(output, assemblerObjectFile)),
    normalizePath(path.relative(output, linkedAssembly)),
  ], { cwd: output });

  let splitResult = null;
  let literalProjection = null;
  if (target.retainedLiteralReferences) {
    literalProjection = literals.projectComplete(fs.readFileSync(assemblerObjectFile), target);
    fs.writeFileSync(path.join(objectRoot, target.symbol + '.literal-projected.o'), literalProjection.referenceProjected);
    fs.writeFileSync(proofObjectFile, literalProjection.buffer);
    splitResult = literalProjection.splitResult || null;
  }
  if(physicalInterface(target)) fs.writeFileSync(proofObjectFile,projectPhysicalInterface(fs.readFileSync(assemblerObjectFile),target).buffer);
  if (target.auxiliaryProjection) {
    fs.writeFileSync(proofObjectFile, (target.atomicText ? atomic : auxiliaryProjection).project(fs.readFileSync(assemblerObjectFile), target).buffer);
  }
  if (multiOwnerPhysicalInterface(target)) {
    const projected = projectMultiOwnerPhysicalInterface(fs.readFileSync(assemblerObjectFile), target);
    splitResult = projected.splitResult;
    fs.writeFileSync(proofObjectFile, projected.buffer);
  } else if (!target.retainedLiteralReferences && !target.atomicText && targetTextOwners(target).length > 1) {
    splitResult = splitRelocatableTextSection(
      fs.readFileSync(assemblerObjectFile),
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    fs.writeFileSync(proofObjectFile, splitResult.buffer);
  }
  const elf = parseElfFile(proofObjectFile);
  const ownerSectionRecords = atomic.objectOwners(target).map((owner) => {
    const sections = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail('KMC target object section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
    return { owner, section: sections[0], bytes };
  });
  const textBytes = Buffer.concat(ownerSectionRecords.map((record) => record.bytes));
  if (enforceAcceptedContract && textBytes.length !== target.bytes) {
    fail('KMC target object logical text extent drift: ' + target.symbol);
  }
  const compilerTextFunctions = verifyCompilerTextFunctions(elf, target, ownerSectionRecords[0].section);
  const primaryFunctionBytes = primaryCompilerFunctionBytes(target);
  const symbols = elf.symbols.filter((symbol) => symbol.name === target.symbol && symbol.sectionIndex !== 0);
  if (symbols.length !== 1 || symbols[0].value !== 0 || symbols[0].size !== primaryFunctionBytes || symbols[0].binding !== 1
      || symbols[0].symbolType !== 2 || symbols[0].sectionIndex !== ownerSectionRecords[0].section.index
      || (enforceAcceptedContract && primaryFunctionBytes > target.bytes)) {
    fail('KMC target object symbol drift: ' + target.symbol);
  }
  for (const record of ownerSectionRecords.slice(1)) {
    const boundarySymbols = elf.symbols.filter((symbol) => symbol.name === record.owner.symbol);
    if (boundarySymbols.length !== 1 || boundarySymbols[0].value !== 0 || boundarySymbols[0].size !== 0
        || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
        || boundarySymbols[0].sectionIndex !== record.section.index) {
      fail('KMC target object continuation symbol drift: ' + target.symbol + ' ' + record.owner.symbol);
    }
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(elf);
  for (const name of ['.data', '.bss']) {
    const section = elf.sections.find((candidate) => candidate.name === name);
    if (section && section.size !== 0) fail('KMC target unexpectedly owns ' + name + ' bytes: ' + target.symbol);
  }
  const auxiliaryRecords = [];
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const auxiliaryRelocations = sourceEvidence.relocations;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      auxiliaryRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    auxiliaryRecords.push({
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: auxiliary.alignment,
      flags: 2,
      relocations: auxiliaryRelocations,
      ...paddingEvidence,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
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
      retainedInteriorBefore: projectInterior(auxiliary),
    });
  }
  const acceptedAllocSections = new Set([
    ...atomic.objectOwners(target).map((owner) => textContract.inputSection(target, owner.sectionName)),
    ...acceptedAuxiliarySections.map((auxiliary) => auxiliaryInputSection(auxiliary)),
    '.reginfo',
  ]);
  const unexpectedAllocSections = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !acceptedAllocSections.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedAllocSections.length > 0) {
    fail('KMC target owns an uncontracted allocated section: ' + target.symbol + ' ' + unexpectedAllocSections[0].name);
  }
  const acceptedSourceWritable = new Set(acceptedAuxiliarySections
    .filter((auxiliary) => isMixedAuxiliary(auxiliary) && auxiliary.sourceObjectPrefix
      && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE']))
    .map((auxiliary) => auxiliaryInputSection(auxiliary)));
  const unexpectedSourceWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedSourceWritable.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedSourceWritable.length > 0) {
    fail('KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedSourceWritable[0].name);
  }
  const relocations = relocationRecords(elf, textContract.inputTarget(target));
  if (enforceAcceptedContract && !sameJson(relocations, target.expectedRelocations)) {
    fail('KMC target relocation contract drift: ' + target.symbol);
  }
  run(objcopy, [
    '--remove-section=.reginfo',
    '--remove-section=.pdr',
    '--remove-section=.comment',
    '--remove-section=.note',
    normalizePath(path.relative(output, proofObjectFile)),
    normalizePath(path.relative(output, target.retainedLiteralReferences ? path.join(objectRoot, target.symbol + '.strip-intermediate.o') : objectFile)),
  ], { cwd: output });
  if (target.retainedLiteralReferences) {
    const intermediate = fs.readFileSync(path.join(objectRoot, target.symbol + '.strip-intermediate.o'));
    fs.writeFileSync(objectFile, literals.correctStrip(fs.readFileSync(proofObjectFile), intermediate, target, literalProjection.evidence).buffer);
  }
  if (acceptedAuxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix)) {
    const selection = selectAuxiliarySourceObjectPrefixes(fs.readFileSync(objectFile), target);
    if (selection.selections.length !== acceptedAuxiliarySections.filter((auxiliary) => (
      auxiliary.sourceObjectPrefix
    )).length) {
      fail('auxiliary source-object prefix selection census drift: ' + target.symbol);
    }
    fs.writeFileSync(objectFile, selection.buffer);
  }
  const linkedObjectElf = parseElfFile(objectFile);
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(linkedObjectElf, false);
  const linkedTextBytes = Buffer.concat(atomic.objectOwners(target).map((owner) => {
    const linkedSections = linkedObjectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (linkedSections.length !== 1 || linkedSections[0].size !== owner.bytes) {
      fail('ancillary-section removal changed target owner shape: ' + target.symbol + ' ' + owner.sectionName);
    }
    return Buffer.from(elfSectionBytes(linkedObjectElf, linkedSections[0]));
  }));
  if (!linkedTextBytes.equals(textBytes)) {
    fail('ancillary-section removal changed target bytes: ' + target.symbol);
  }
  const linkedPrimarySection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
  if (!sameJson(
    verifyCompilerTextFunctions(linkedObjectElf, target, linkedPrimarySection),
    compilerTextFunctions,
  )) {
    fail('ancillary-section removal changed compiler text-function evidence: ' + target.symbol);
  }
  for (const [ownerIndex, owner] of atomic.objectOwners(target).entries()) {
    const linkedSection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, owner.sectionName));
    const expectedSymbol = ownerIndex === 0 ? target.symbol : owner.symbol;
    const linkedSymbols = linkedObjectElf.symbols.filter((symbol) => symbol.name === expectedSymbol);
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (!linkedSection || linkedSymbols.length !== 1 || linkedSymbols[0].value !== 0
        || linkedSymbols[0].size !== expectedSize || linkedSymbols[0].binding !== 1
        || linkedSymbols[0].symbolType !== 2 || linkedSymbols[0].sectionIndex !== linkedSection.index) {
      fail('ancillary-section removal changed target owner symbol: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const unexpectedLinkedWritable = linkedObjectElf.sections.filter((section) => section.size > 0 && (section.flags & 1) !== 0);
  if (enforceAcceptedContract && unexpectedLinkedWritable.length > 0) {
    fail('linked KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedLinkedWritable[0].name);
  }
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object after ancillary removal',
    );
    const linkedEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' final link object',
    );
    const expectedLinkedFlags = auxiliary.sourceObjectPrefix ? 2 : sourceEvidence.section.flags;
    const expectedLinkedAlignment = auxiliary.sourceObjectPrefix ? auxiliary.alignment : sourceEvidence.section.alignment;
    if (linkedEvidence.section.type !== sourceEvidence.section.type
        || linkedEvidence.section.flags !== expectedLinkedFlags
        || linkedEvidence.section.alignment !== expectedLinkedAlignment
        || !linkedEvidence.bytes.equals(sourceEvidence.selectedBytes)
        || !sameJson(linkedEvidence.relocations, sourceEvidence.relocations)) {
      fail('ancillary-section removal changed auxiliary evidence: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  }
  return {
    ...textContract.recordsForTarget(target, output),
    symbol: target.symbol,
    objectRelative: compilationGroups.objectPath(target),
    objectSha256: sha256File(objectFile),
    proofObjectRelative: compilationGroups.objectPath(target, '.source-object.o'),
    proofObjectSha256: sha256File(proofObjectFile),
    assemblerObjectRelative: physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || splitResult ? compilationGroups.objectPath(target, '.assembler-object.o') : null,
    assemblerObjectSha256: physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || splitResult ? sha256File(assemblerObjectFile) : null,
    compilerAssemblyRelative: compilationGroups.assemblyPath(target),
    compilerAssemblySha256: sha256File(compilerAssembly),
    linkedAssemblyRelative: compilationGroups.assemblyPath(target, '.s'),
    linkedAssemblySha256: sha256File(linkedAssembly),
    compilationInput: {
      path: sourceRelative,
      bytes: compilerInputBytes.length,
      sha256: sha256Buffer(compilerInputBytes),
    },
    sourceClass: classification.class,
    sourcePolicyDigest: classification.digest,
    compilerAssemblyRewritten: false,
    textBytes: textBytes.length,
    textSha256: sha256Buffer(textBytes),
    compilerTextFunctions,
    textOwners: ownerSectionRecords.map((record) => ({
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
    auxiliarySections: auxiliaryRecords,
  };
}

async function compileTargetAsync(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  require('./active_targets').validateRetainedAuxiliaryComposition(target);
  if (target.compilationGroup) return compilationGroups.compileAsync(phase8, target, output, compiler, assembler, objcopy, options);
  const enforceAcceptedContract = options.enforceAcceptedContract !== false;
  const acceptedAuxiliarySections = target.auxiliarySections || [];
  const classification = validateTargetClassification(target, options.classification, options);
  const generatedRoot = path.join(output, 'generated', 'c');
  const objectRoot = path.join(output, 'objects', 'c');
  ensureDir(generatedRoot);
  ensureDir(objectRoot);
  const compilerAssembly = path.join(generatedRoot, target.symbol + '.compiler.s');
  const linkedAssembly = path.join(generatedRoot, target.symbol + '.s');
  const objectFile = path.join(objectRoot, target.symbol + '.o');
  const proofObjectFile = path.join(objectRoot, target.symbol + '.source-object.o');
  const assemblerObjectFile = physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || targetTextOwners(target).length > 1
    ? path.join(objectRoot, target.symbol + '.assembler-object.o')
    : proofObjectFile;
  for (const file of new Set([compilerAssembly, linkedAssembly, objectFile, proofObjectFile, assemblerObjectFile])) {
    if (fs.existsSync(file)) fail('fresh compiler output already exists: ' + target.symbol);
  }
  const sourceRelative = safeRelative(target.source, 'target source');
  const compilerInputFile = resolveRelative(output, sourceRelative, 'compiler input');
  ensureDir(path.dirname(compilerInputFile));
  if (fs.existsSync(compilerInputFile)) fail('KMC compiler input already exists: ' + target.symbol);
  const compilerInputBytes = compilationInputBytes(classification);
  fs.writeFileSync(compilerInputFile, compilerInputBytes, { flag: 'wx' });
  if (fs.statSync(compilerInputFile).size !== classification.compilationInput.bytes
      || sha256File(compilerInputFile) !== classification.compilationInput.sha256) {
    fail('KMC compiler input identity drift: ' + target.symbol);
  }
  await runAsync(compiler, [...phase8.config.compiler.compileFlags, '-o', compilerAssembly, sourceRelative], { cwd: output });
  if (!options.verifiedPass) {
    try {
      verifyClassificationInputs(classification);
    } catch (error) {
      fail(error.message + ': ' + target.symbol);
    }
  }

  const compilerBytes = fs.readFileSync(compilerAssembly);
  verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
  const linkedBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
    allowAuxiliaryReadOnlySections: options.allowAuxiliaryReadOnlySections === true,
    auxiliarySections: acceptedAuxiliarySections,
    legalizeCop1BinaryInstructions: options.legalizeCop1BinaryInstructions === true,
  });
  fs.writeFileSync(linkedAssembly, linkedBytes);
  await runAsync(assembler, [
    ...phase8.model.config.binutils.compilerAssemblerFlags,
    '-o',
    normalizePath(path.relative(output, assemblerObjectFile)),
    normalizePath(path.relative(output, linkedAssembly)),
  ], { cwd: output });

  let splitResult = null;
  let literalProjection = null;
  if (target.retainedLiteralReferences) {
    literalProjection = literals.projectComplete(fs.readFileSync(assemblerObjectFile), target);
    fs.writeFileSync(path.join(objectRoot, target.symbol + '.literal-projected.o'), literalProjection.referenceProjected);
    fs.writeFileSync(proofObjectFile, literalProjection.buffer);
    splitResult = literalProjection.splitResult || null;
  }
  if(physicalInterface(target)) fs.writeFileSync(proofObjectFile,projectPhysicalInterface(fs.readFileSync(assemblerObjectFile),target).buffer);
  if (target.auxiliaryProjection) {
    fs.writeFileSync(proofObjectFile, (target.atomicText ? atomic : auxiliaryProjection).project(fs.readFileSync(assemblerObjectFile), target).buffer);
  }
  if (multiOwnerPhysicalInterface(target)) {
    const projected = projectMultiOwnerPhysicalInterface(fs.readFileSync(assemblerObjectFile), target);
    splitResult = projected.splitResult;
    fs.writeFileSync(proofObjectFile, projected.buffer);
  } else if (!target.retainedLiteralReferences && !target.atomicText && targetTextOwners(target).length > 1) {
    splitResult = splitRelocatableTextSection(
      fs.readFileSync(assemblerObjectFile),
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    fs.writeFileSync(proofObjectFile, splitResult.buffer);
  }
  const elf = parseElfFile(proofObjectFile);
  const ownerSectionRecords = atomic.objectOwners(target).map((owner) => {
    const sections = elf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail('KMC target object section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(elf, sections[0]));
    return { owner, section: sections[0], bytes };
  });
  const textBytes = Buffer.concat(ownerSectionRecords.map((record) => record.bytes));
  if (enforceAcceptedContract && textBytes.length !== target.bytes) {
    fail('KMC target object logical text extent drift: ' + target.symbol);
  }
  const compilerTextFunctions = verifyCompilerTextFunctions(elf, target, ownerSectionRecords[0].section);
  const primaryFunctionBytes = primaryCompilerFunctionBytes(target);
  const symbols = elf.symbols.filter((symbol) => symbol.name === target.symbol && symbol.sectionIndex !== 0);
  if (symbols.length !== 1 || symbols[0].value !== 0 || symbols[0].size !== primaryFunctionBytes || symbols[0].binding !== 1
      || symbols[0].symbolType !== 2 || symbols[0].sectionIndex !== ownerSectionRecords[0].section.index
      || (enforceAcceptedContract && primaryFunctionBytes > target.bytes)) {
    fail('KMC target object symbol drift: ' + target.symbol);
  }
  for (const record of ownerSectionRecords.slice(1)) {
    const boundarySymbols = elf.symbols.filter((symbol) => symbol.name === record.owner.symbol);
    if (boundarySymbols.length !== 1 || boundarySymbols[0].value !== 0 || boundarySymbols[0].size !== 0
        || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
        || boundarySymbols[0].sectionIndex !== record.section.index) {
      fail('KMC target object continuation symbol drift: ' + target.symbol + ' ' + record.owner.symbol);
    }
  }
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(elf);
  for (const name of ['.data', '.bss']) {
    const section = elf.sections.find((candidate) => candidate.name === name);
    if (section && section.size !== 0) fail('KMC target unexpectedly owns ' + name + ' bytes: ' + target.symbol);
  }
  const auxiliaryRecords = [];
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const auxiliaryRelocations = sourceEvidence.relocations;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      auxiliaryRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object',
    );
    auxiliaryRecords.push({
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: auxiliary.alignment,
      flags: 2,
      relocations: auxiliaryRelocations,
      ...paddingEvidence,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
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
      retainedInteriorBefore: projectInterior(auxiliary),
    });
  }
  const acceptedAllocSections = new Set([
    ...atomic.objectOwners(target).map((owner) => textContract.inputSection(target, owner.sectionName)),
    ...acceptedAuxiliarySections.map((auxiliary) => auxiliaryInputSection(auxiliary)),
    '.reginfo',
  ]);
  const unexpectedAllocSections = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !acceptedAllocSections.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedAllocSections.length > 0) {
    fail('KMC target owns an uncontracted allocated section: ' + target.symbol + ' ' + unexpectedAllocSections[0].name);
  }
  const acceptedSourceWritable = new Set(acceptedAuxiliarySections
    .filter((auxiliary) => isMixedAuxiliary(auxiliary) && auxiliary.sourceObjectPrefix
      && sameJson(auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE']))
    .map((auxiliary) => auxiliaryInputSection(auxiliary)));
  const unexpectedSourceWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedSourceWritable.has(section.name)
  ));
  if (enforceAcceptedContract && unexpectedSourceWritable.length > 0) {
    fail('KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedSourceWritable[0].name);
  }
  const relocations = relocationRecords(elf, textContract.inputTarget(target));
  if (enforceAcceptedContract && !sameJson(relocations, target.expectedRelocations)) {
    fail('KMC target relocation contract drift: ' + target.symbol);
  }
  await runAsync(objcopy, [
    '--remove-section=.reginfo',
    '--remove-section=.pdr',
    '--remove-section=.comment',
    '--remove-section=.note',
    normalizePath(path.relative(output, proofObjectFile)),
    normalizePath(path.relative(output, target.retainedLiteralReferences ? path.join(objectRoot, target.symbol + '.strip-intermediate.o') : objectFile)),
  ], { cwd: output });
  if (target.retainedLiteralReferences) {
    const intermediate = fs.readFileSync(path.join(objectRoot, target.symbol + '.strip-intermediate.o'));
    fs.writeFileSync(objectFile, literals.correctStrip(fs.readFileSync(proofObjectFile), intermediate, target, literalProjection.evidence).buffer);
  }
  if (acceptedAuxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix)) {
    const selection = selectAuxiliarySourceObjectPrefixes(fs.readFileSync(objectFile), target);
    if (selection.selections.length !== acceptedAuxiliarySections.filter((auxiliary) => (
      auxiliary.sourceObjectPrefix
    )).length) {
      fail('auxiliary source-object prefix selection census drift: ' + target.symbol);
    }
    fs.writeFileSync(objectFile, selection.buffer);
  }
  const linkedObjectElf = parseElfFile(objectFile);
  if (target.nativeTextTail) textContract.nativeObjectAllocationEvidence(linkedObjectElf, false);
  const linkedTextBytes = Buffer.concat(atomic.objectOwners(target).map((owner) => {
    const linkedSections = linkedObjectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (linkedSections.length !== 1 || linkedSections[0].size !== owner.bytes) {
      fail('ancillary-section removal changed target owner shape: ' + target.symbol + ' ' + owner.sectionName);
    }
    return Buffer.from(elfSectionBytes(linkedObjectElf, linkedSections[0]));
  }));
  if (!linkedTextBytes.equals(textBytes)) {
    fail('ancillary-section removal changed target bytes: ' + target.symbol);
  }
  const linkedPrimarySection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
  if (!sameJson(
    verifyCompilerTextFunctions(linkedObjectElf, target, linkedPrimarySection),
    compilerTextFunctions,
  )) {
    fail('ancillary-section removal changed compiler text-function evidence: ' + target.symbol);
  }
  for (const [ownerIndex, owner] of atomic.objectOwners(target).entries()) {
    const linkedSection = linkedObjectElf.sections.find((section) => section.name === textContract.inputSection(target, owner.sectionName));
    const expectedSymbol = ownerIndex === 0 ? target.symbol : owner.symbol;
    const linkedSymbols = linkedObjectElf.symbols.filter((symbol) => symbol.name === expectedSymbol);
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (!linkedSection || linkedSymbols.length !== 1 || linkedSymbols[0].value !== 0
        || linkedSymbols[0].size !== expectedSize || linkedSymbols[0].binding !== 1
        || linkedSymbols[0].symbolType !== 2 || linkedSymbols[0].sectionIndex !== linkedSection.index) {
      fail('ancillary-section removal changed target owner symbol: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const unexpectedLinkedWritable = linkedObjectElf.sections.filter((section) => section.size > 0 && (section.flags & 1) !== 0);
  if (enforceAcceptedContract && unexpectedLinkedWritable.length > 0) {
    fail('linked KMC target unexpectedly owns writable bytes: ' + target.symbol + ' ' + unexpectedLinkedWritable[0].name);
  }
  for (const auxiliary of acceptedAuxiliarySections) {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      elf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source object after ancillary removal',
    );
    const linkedEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' final link object',
    );
    const expectedLinkedFlags = auxiliary.sourceObjectPrefix ? 2 : sourceEvidence.section.flags;
    const expectedLinkedAlignment = auxiliary.sourceObjectPrefix ? auxiliary.alignment : sourceEvidence.section.alignment;
    if (linkedEvidence.section.type !== sourceEvidence.section.type
        || linkedEvidence.section.flags !== expectedLinkedFlags
        || linkedEvidence.section.alignment !== expectedLinkedAlignment
        || !linkedEvidence.bytes.equals(sourceEvidence.selectedBytes)
        || !sameJson(linkedEvidence.relocations, sourceEvidence.relocations)) {
      fail('ancillary-section removal changed auxiliary evidence: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  }
  if (options.deferRecordsForTarget && !isProofWorkerEligible(target)) {
    fail('deferred compile records requested for ineligible target: ' + target.symbol);
  }
  return {
    ...(options.deferRecordsForTarget ? {} : textContract.recordsForTarget(target, output)),
    symbol: target.symbol,
    objectRelative: compilationGroups.objectPath(target),
    objectSha256: sha256File(objectFile),
    proofObjectRelative: compilationGroups.objectPath(target, '.source-object.o'),
    proofObjectSha256: sha256File(proofObjectFile),
    assemblerObjectRelative: physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || splitResult ? compilationGroups.objectPath(target, '.assembler-object.o') : null,
    assemblerObjectSha256: physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || splitResult ? sha256File(assemblerObjectFile) : null,
    compilerAssemblyRelative: compilationGroups.assemblyPath(target),
    compilerAssemblySha256: sha256File(compilerAssembly),
    linkedAssemblyRelative: compilationGroups.assemblyPath(target, '.s'),
    linkedAssemblySha256: sha256File(linkedAssembly),
    compilationInput: {
      path: sourceRelative,
      bytes: compilerInputBytes.length,
      sha256: sha256Buffer(compilerInputBytes),
    },
    sourceClass: classification.class,
    sourcePolicyDigest: classification.digest,
    compilerAssemblyRewritten: false,
    textBytes: textBytes.length,
    textSha256: sha256Buffer(textBytes),
    compilerTextFunctions,
    textOwners: ownerSectionRecords.map((record) => ({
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
    auxiliarySections: auxiliaryRecords,
  };
}

async function compileTargetsParallel(phase8, output, compiler, assembler, objcopy, classificationBySymbol, options = {}) {
  const seenGroups = new Set();
  const primaryJobs = [];
  const secondaryMembers = [];
  for (const target of phase8.targets) {
    if (target.compilationGroup) {
      if (seenGroups.has(target.compilationGroup.id)) {
        secondaryMembers.push(target);
        continue;
      }
      seenGroups.add(target.compilationGroup.id);
    }
    primaryJobs.push(target);
  }
  const verifiedPass = createVerifiedInputPass();
  const deferredTargets = [];
  const primaryResults = await mapConcurrent(primaryJobs, options.concurrency || defaultConcurrency(), (target) => {
    const deferRecordsForTarget = isProofWorkerEligible(target);
    if (deferRecordsForTarget) deferredTargets.push(target);
    return compileTargetAsync(phase8, target, output, compiler, assembler, objcopy, {
      classification: classificationBySymbol.get(target.symbol),
      verifiedPass,
      deferRecordsForTarget,
    });
  });
  const compiled = new Map();
  for (let i = 0; i < primaryJobs.length; i += 1) {
    compiled.set(primaryJobs[i].symbol, primaryResults[i]);
  }
  for (const target of secondaryMembers) {
    compiled.set(target.symbol, compilationGroups.compile(phase8, target, output, compiler, assembler, objcopy, {
      classification: classificationBySymbol.get(target.symbol),
      verifiedPass,
    }));
  }
  if (deferredTargets.length > 0) {
    const workerCount = defaultProofWorkerCount(deferredTargets.length, options);
    let recordsBySymbol;
    if (workerCount > 1 && (deferredTargets.length >= 8 || options.forceWorkers)) {
      const shards = buildWorkerShards(deferredTargets.map(cloneWorkerTarget), workerCount, 'targets');
      recordsBySymbol = await runProofWorkers(
        'compile-records',
        deferredTargets.map((target) => target.symbol),
        shards,
        { output: path.resolve(output) },
        options,
      );
    } else {
      recordsBySymbol = require('./current_workflow').withCanonicalRoot(output, () => {
        const map = new Map();
        for (const target of deferredTargets) {
          map.set(target.symbol, { symbol: target.symbol, ...textContract.recordsForTarget(target, output) });
        }
        return map;
      });
    }
    for (const target of deferredTargets) {
      const compiledRecord = compiled.get(target.symbol);
      const workerRecord = recordsBySymbol.get(target.symbol);
      verifyDeferredCompileRecords(target, compiledRecord, workerRecord);
      compiledRecord.textContract = workerRecord.textContract;
      compiledRecord.objectEvidence = workerRecord.objectEvidence;
    }
  }
  verifyRecordedInputsFresh(verifiedPass);
  // Preserve canonical phase8.targets iteration order in the returned Map.
  const ordered = new Map();
  for (const target of phase8.targets) ordered.set(target.symbol, compiled.get(target.symbol));
  return ordered;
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

let activeIndependentProof = null;
function deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, sharedLinkContext = null, proofOptions = null) {
  const active = activeIndependentProof;
  if (active && active.phase8 === phase8 && active.target === target && path.resolve(output) === active.output
      && classification.digest === active.classificationDigest) {
    // Only an independently derived in-flight proof can seed this scope. A
    // validator may request reconstruction again, but cannot supply its authority.
    return { proof: JSON.parse(active.bytes), proofBytes: Buffer.from(active.bytes) };
  }
  const resolvedElf = linkedElf || parseElfFile(path.join(path.resolve(output), 'phase8.elf'));
  return deriveSourceObjectProofUncached(phase8, target, output, classification, resolvedElf, canonicalBaserom, sharedLinkContext, proofOptions);
}
function deriveSourceObjectProofUncached(phase8, target, output, classification, linkedElf, canonicalBaserom, sharedLinkContext = null, proofOptions = null) {
  require('./active_targets').validateRetainedAuxiliaryComposition(target);
  if (sharedLinkContext && (sharedLinkContext.elf !== linkedElf || sharedLinkContext.canonicalBaserom !== canonicalBaserom)) fail('shared source proof link inputs differ');
  validateTargetClassification(target, classification, proofOptions || {});
  if (target.atomicText) atomic.registerClassification(target,classification);
  const compilerInputRelative = target.source;
  const compilerRelative = compilationGroups.assemblyPath(target);
  const sectionRelative = compilationGroups.assemblyPath(target, '.s');
  const objectRelative = compilationGroups.objectPath(target, '.source-object.o');
  const linkedObjectRelative = compilationGroups.objectPath(target);
  const compilerInputArtifact = fileIdentity(output, compilerInputRelative, 'KMC compilation input');
  if (!sameJson(compilerInputArtifact, {
    path: target.source,
    bytes: classification.compilationInput.bytes,
    sha256: classification.compilationInput.sha256,
  })) {
    fail('classified and compiled translation-unit bytes differ: ' + target.symbol);
  }
  const compilerArtifact = fileIdentity(output, compilerRelative, 'compiler assembly');
  const sectionArtifact = fileIdentity(output, sectionRelative, 'section-adjusted assembly');
  const objectArtifact = fileIdentity(output, objectRelative, 'matching C object');
  const linkedObjectArtifact = fileIdentity(output, linkedObjectRelative, 'linked matching C object');
  const assemblerRelative = physicalInterface(target) || target.retainedLiteralReferences || target.auxiliaryProjection || target.compilationGroup || targetTextOwners(target).length > 1
    ? compilationGroups.objectPath(target, '.assembler-object.o')
    : null;
  const assemblerArtifact = assemblerRelative
    ? fileIdentity(output, assemblerRelative, 'unsplit assembler object')
    : null;
  const compilerBytes = fs.readFileSync(resolveRelative(output, compilerRelative, 'compiler assembly'));
  verifyRetainedAuxiliaryCompilerAssembly(compilerBytes, target);
  const expectedSectionBytes = textContract.assemblerInput(compilerBytes, target, adjustSectionAssembly, {
    auxiliarySections: target.auxiliarySections || [],
  });
  const actualSectionBytes = fs.readFileSync(resolveRelative(output, sectionRelative, 'section-adjusted assembly'));
  if (!expectedSectionBytes.equals(actualSectionBytes)) {
    fail('section-adjusted assembly differs from untouched compiler output plus the accepted section change: ' + target.symbol);
  }

  if (assemblerArtifact) {
    const reproduced = multiOwnerPhysicalInterface(target) ? projectMultiOwnerPhysicalInterface(fs.readFileSync(resolveRelative(output,assemblerRelative,'multi-owner native assembler object')),target) : target.retainedLiteralReferences ? literals.projectComplete(fs.readFileSync(resolveRelative(output, assemblerRelative, 'literal native object')), target) : physicalInterface(target) ? projectPhysicalInterface(fs.readFileSync(resolveRelative(output,assemblerRelative,'native interface assembler object')),target) : target.auxiliaryProjection ? (target.atomicText ? atomic : auxiliaryProjection).project(
      fs.readFileSync(resolveRelative(output, assemblerRelative, 'native auxiliary assembler object')), target)
      : target.compilationGroup ? compilationGroups.project(
      fs.readFileSync(resolveRelative(output, assemblerRelative, 'native assembler object')), target.compilationGroup)
      : splitRelocatableTextSection(
      fs.readFileSync(resolveRelative(output, assemblerRelative, 'unsplit assembler object')),
      target.sectionName,
      targetTextOwners(target).map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        symbol: owner.symbol,
        symbolSize: owner.ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0,
      })),
      target.compilerTextFunctions.length > 1 ? target.compilerTextFunctions : null,
    );
    if (!reproduced.buffer.equals(fs.readFileSync(resolveRelative(output, objectRelative, 'matching C object')))) {
      fail('source-to-object accepted-owner split is not independently reproducible: ' + target.symbol);
    }
  }
  const objectElf = parseElfFile(resolveRelative(output, objectRelative, 'matching C object'));
  const linkedObjectElf = parseElfFile(resolveRelative(output, linkedObjectRelative, 'linked matching C object'));
  const objectOwnerSections = atomic.objectOwners(target).map((owner) => {
    const objectSections = objectElf.sections.filter((section) => section.name === textContract.inputSection(target, owner.sectionName));
    if (objectSections.length !== 1 || objectSections[0].type !== 1 || (objectSections[0].flags & 6) !== 6
        || objectSections[0].size !== owner.bytes) {
      fail('source-to-object proof section shape drift: ' + target.symbol + ' ' + owner.sectionName);
    }
    const bytes = Buffer.from(elfSectionBytes(objectElf, objectSections[0]));
    return { owner, section: objectSections[0], bytes };
  });
  for (const [ownerIndex, record] of objectOwnerSections.entries()) {
    const expectedSymbol = ownerIndex === 0 ? target.symbol : record.owner.symbol;
    const ownerSymbols = objectElf.symbols.filter((symbol) => symbol.name === expectedSymbol);
    const expectedSize = ownerIndex === 0 ? primaryCompilerFunctionBytes(target) : 0;
    if (ownerSymbols.length !== 1 || ownerSymbols[0].value !== 0 || ownerSymbols[0].size !== expectedSize
        || ownerSymbols[0].binding !== 1 || ownerSymbols[0].symbolType !== 2
        || ownerSymbols[0].sectionIndex !== record.section.index) {
      fail('source-to-object proof owner symbol drift: ' + target.symbol + ' ' + expectedSymbol);
    }
  }
  const objectText = Buffer.concat(objectOwnerSections.map((record) => record.bytes));
  const objectTextFunctions = verifyCompilerTextFunctions(
    objectElf,
    target,
    objectOwnerSections[0].section,
  );
  const allRelocations = rawRelocationRecords(objectElf);
  const loadRelocationSections = new Set(targetTextOwners(target).map((owner) => '.rel' + textContract.inputSection(target, owner.sectionName)));
  const rawLoadRelevant = allRelocations.filter((record) => loadRelocationSections.has(record.section));
  const normalizedLoadRelevant = relocationRecords(objectElf, textContract.inputTarget(target));
  if (!sameJson(normalizedLoadRelevant, target.expectedRelocations)) {
    fail('source-to-object load-relevant relocation drift: ' + target.symbol);
  }
  const rawComparison = compareLinkedTargetBytes(target, linkedElf, canonicalBaserom);
  const linkedTextSections = linkedElf.sections.filter((section) => section.name === target.sectionName);
  if (linkedTextSections.length !== 1) fail('source-to-object linked text owner drift: ' + target.symbol);
  const linkedTextFunctions = verifyCompilerTextFunctions(linkedElf, target, linkedTextSections[0], true);
  const auxiliaryProofs = (target.auxiliarySections || []).map((auxiliary) => {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      objectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' proof object',
    );
    const linkedObjectEvidence = verifyAuxiliaryLinkedObjectSection(
      linkedObjectElf,
      target,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' linked proof object',
    );
    const bytes = sourceEvidence.selectedBytes;
    const paddingEvidence = sourceEvidence.padding;
    const relocationSection = '.rel' + auxiliaryInputSection(auxiliary);
    loadRelocationSections.add(relocationSection);
    const rawRelocations = allRelocations.filter((record) => record.section === relocationSection);
    const normalizedRelocations = sourceEvidence.relocations;
    const linkedComparison = compareLinkedAuxiliaryBytes(target, auxiliary, linkedElf, canonicalBaserom);
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      normalizedRelocations,
      auxiliary,
      target.symbol + ' ' + auxiliary.outputSection + ' source-object proof',
      linkedComparison.linkedBytes,
    );
    if (sha256Buffer(bytes) !== auxiliary.expectedObjectSha256
        || !sameJson(normalizedRelocations, auxiliary.expectedRelocations)
        || !linkedObjectEvidence.bytes.equals(bytes)
        || !sameJson(linkedObjectEvidence.relocations, normalizedRelocations)
        || linkedComparison.linkedSha256 !== auxiliary.expectedLinkedSha256
        || linkedComparison.expectedSha256 !== auxiliary.expectedLinkedSha256
        || linkedComparison.rawBytesExact !== true) {
      fail('source-to-object auxiliary evidence drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    return {
      kind: auxiliary.kind,
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      sectionType: auxiliary.sectionType,
      sectionFlags: auxiliary.sectionFlags,
      alignment: auxiliary.alignment,
      objectBytes: bytes.length,
      objectSha256: sha256Buffer(bytes),
      acceptedObjectSha256: auxiliary.expectedObjectSha256,
      entryBytes: paddingEvidence.entryBytes,
      trailingPaddingBytes: paddingEvidence.trailingPaddingBytes,
      trailingPaddingSha256: paddingEvidence.trailingPaddingSha256,
      acceptedTrailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      loadRelevantRelocationsRaw: rawRelocations,
      loadRelevantRelocationsNormalized: normalizedRelocations,
      acceptedLoadRelevantRelocations: auxiliary.expectedRelocations,
      ...(sourceEvidence.sourceObjectPrefix === null ? {} : {
        sourceObjectPrefix: sourceEvidence.sourceObjectPrefix,
        linkedObjectSection: {
          sectionType: auxiliary.sectionType,
          sectionFlags: auxiliary.sectionFlags,
          alignment: linkedObjectEvidence.section.alignment,
          bytes: linkedObjectEvidence.bytes.length,
          sha256: sha256Buffer(linkedObjectEvidence.bytes),
          loadRelevantRelocationsNormalized: linkedObjectEvidence.relocations,
        },
      }),
      ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
      finalPlacement: {
        romStart: auxiliary.romStart,
        romEndExclusive: auxiliary.romEndExclusive,
        vramStart: auxiliary.vramStart,
        vramEndExclusive: auxiliary.vramEndExclusive,
        bytes: auxiliary.bytes,
        entryBytes: auxiliary.entryBytes,
        trailingPaddingBytes: auxiliary.trailingPaddingBytes,
        ownerRowIndex: auxiliary.ownerRowIndex,
        ownerSection: auxiliary.outputSection,
        ownerSectionBytes: auxiliary.ownerSectionBytes,
        ownerSymbol: auxiliary.ownerSymbol,
        ownerSymbolVram: hex(auxiliary.ownerSymbolVram),
        ...(auxiliary.preservedInteriorBefore ? {
          retainedInteriorBefore: verifyInteriorArtifacts(target, auxiliary, output, canonicalBaserom, linkedElf),
        } : {}),
        ...(auxiliary.preservedPrefix ? {
          retainedPrefix: {
            inputSection: auxiliary.ownerPrefixSection,
            sectionType: 'SHT_PROGBITS',
            sectionFlags: ['SHF_ALLOC'],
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
      },
      linkedSha256: linkedComparison.linkedSha256,
      expectedLinkedSha256: auxiliary.expectedLinkedSha256,
      rawBytesExact: linkedComparison.rawBytesExact,
    };
  });
  const ancillary = allRelocations.filter((record) => !loadRelocationSections.has(record.section)
    && !(target.compilationGroup && target.compilationGroup.owners.some(owner => record.section === '.rel' + owner.sectionName))
    && !(compilationGroups.readonlyProducer(target.compilationGroup) && target.compilationGroup.auxiliary.sections.some(section => record.section === '.rel' + section.outputSection)));
  const basePermittedAdjustment = auxiliaryProofs.length === 0
    ? 'replace the sole .text directive with the accepted target section directive'
    : auxiliaryProofs.some((auxiliary) => Array.isArray(auxiliary.compilerOccurrences))
      ? 'assign each ordered .text region and repeated contracted .rodata occurrence to their accepted logical output sections'
      : 'assign the two .text regions and sole contracted .rodata region to their accepted output sections';
  const sourceObjectPrefixSelections = auxiliaryProofs.filter((auxiliary) => auxiliary.sourceObjectPrefix).length;
  const linkContext = sharedLinkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const proof = {
    ...textContract.recordsForTarget(target, output, linkContext),
    schemaVersion: 4,
    kind: 'ob64-source-to-object-load-evidence',
    target: {
      ...(target.auxiliaryProjection ? { auxiliaryProjection: target.auxiliaryProjection } : {}),
      ...(target.retainedLiteralReferences ? { retainedLiteralReferences: target.retainedLiteralReferences } : {}),
      symbol: target.symbol,
      sectionName: target.sectionName,
      ownerSections: targetTextOwners(target).map((owner) => owner.sectionName),
      source: target.source,
      sourceBytes: classification.sourceBytes,
      sourceSha256: target.sourceSha256,
      dependencies: classification.dependencies,
      compilationInput: classification.compilationInput,
      sourceClass: classification.class,
      sourcePolicyDigest: classification.digest,
      relocationContractSource: target.relocationContractSource,
    },
    toolchain: {
      compiler: {
        manifestPath: phase8.config.compiler.manifest,
        manifestSha256: phase8.config.compiler.manifestSha256,
        executableSha256: phase8.config.compiler.executableSha256,
        flags: phase8.config.compiler.compileFlags,
      },
      preprocessor: classification.preprocessor,
      assembler: phase8.toolchain.identity,
    },
    assemblyContract: {
      compilerAssemblyRewritten: false,
      permittedAdjustment: auxiliaryProjection.occurrenceMode(target.auxiliaryProjection) ? 'assign native sections; project exact readonly occurrences with derived local anchors and paired symbol retargeting; preserve instruction and addend bytes'
        : target.auxiliaryProjection?.schemaVersion === 3 ? 'none in compiler assembly; project fixed read-only rows and omit authenticated unowned native terminal text alignment'
        : target.atomicText ? 'assign complete compiler text to one atomic owner union at alignment four; project authentic read-only occurrence bundles and their native alignment zeros to complete original rows; preserve non-function boundary markers'
        : target.auxiliaryProjection ? 'assign native compiler occurrences to the first auxiliary anchor; project complete payload rows while retaining original ASM padding'
        : target.nativeTextTail || target.compilationGroup ? 'none; untouched native compiler assembly'
        : sourceObjectPrefixSelections > 0
          ? basePermittedAdjustment + '; authenticate the complete aligned auxiliary source-object section and select only its declared zero-offset prefix for linkage'
          : basePermittedAdjustment,
      ...(physicalInterface(target)?{physicalInterfaceDerivation:1}:{}),
      ...(multiOwnerPhysicalInterface(target) ? { multiOwnerPhysicalInterfaceDerivation: 'split-then-append' } : {}),
      auxiliarySectionCount: auxiliaryProofs.length,
      ...(target.auxiliaryProjection ? { auxiliaryProjection: true } : {}),
      ...(sourceObjectPrefixSelections > 0 ? { sourceObjectPrefixSelections } : {}),
      relocatableContainerSplit: Boolean(target.auxiliaryProjection) || Boolean(target.compilationGroup) || targetTextOwners(target).length > 1,
      splitInstructionBytesRewritten: false,
      classifiedBytesAreCompilerInput: true,
    },
    artifacts: {
      compilationInput: compilerInputArtifact,
      compilerAssembly: compilerArtifact,
      sectionAdjustedAssembly: sectionArtifact,
      assemblerObject: assemblerArtifact,
      object: objectArtifact,
      linkedObjectAfterAncillaryRemoval: linkedObjectArtifact,
    },
    finalObject: {
      sectionName: target.sectionName,
      textOwners: objectOwnerSections.map((record) => ({
        sectionName: record.owner.sectionName,
        logicalOffset: record.owner.logicalOffset,
        bytes: record.bytes.length,
        sha256: sha256Buffer(record.bytes),
      })),
      textBytes: objectText.length,
      textSha256: sha256Buffer(objectText),
      compilerTextFunctions: objectTextFunctions,
      loadRelevantRelocationsRaw: rawLoadRelevant,
      loadRelevantRelocationsNormalized: normalizedLoadRelevant,
      acceptedLoadRelevantRelocations: target.expectedRelocations,
      auxiliarySections: auxiliaryProofs,
      ancillaryDiscardedRelocations: ancillary,
      legacyPdrRelocationsRetired: target.legacyAncillaryRelocations,
      linkedAncillarySectionsRemoved: ['.reginfo', '.pdr', '.comment', '.note'],
    },
    finalTarget: {
      path: 'phase8.elf',
      sectionName: target.sectionName,
      textOwners: rawComparison.owners.map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        linkedSha256: owner.linkedSha256,
        expectedSha256: owner.expectedSha256,
        rawBytesExact: owner.rawBytesExact,
      })),
      romStart: target.romStart,
      romEndExclusive: target.romEndExclusive,
      vramStart: target.vramStart,
      bytes: target.bytes,
      linkedSha256: rawComparison.linkedTargetSha256,
      expectedSha256: rawComparison.expectedTargetSha256,
      rawBytesExact: rawComparison.rawBytesExact,
      compilerTextFunctions: linkedTextFunctions,
      auxiliarySections: auxiliaryProofs.map((auxiliary) => ({
        compilerSection: auxiliary.compilerSection,
        outputSection: auxiliary.outputSection,
        ...auxiliary.finalPlacement,
        linkedSha256: auxiliary.linkedSha256,
        expectedLinkedSha256: auxiliary.expectedLinkedSha256,
        rawBytesExact: auxiliary.rawBytesExact,
      })),
    },
  };
  const proofBytes = Buffer.from(`${JSON.stringify(proof, null, 2)}\n`, 'utf8');
  if (target.atomicText) atomic.registerProofContext(phase8,target,output,proof);
  compilationGroups.registerBundleProofContext(phase8, target, output, classification, canonicalBaserom, proof);
  if (!sharedLinkContext) textContract.finishLinkContext(linkContext);
  return { proof, proofBytes, rawComparison };
}

function writeSourceObjectProofs(phase8, options) {
  const output = path.resolve(options.output);
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, options.sourcePolicy, { verifiedPass });
  if (!(options.compiled instanceof Map) || options.compiled.size !== phase8.targets.length) {
    fail('compiled target census is missing before source-to-object proof generation');
  }
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofs = new Map();
  const nativeContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const proofOptions = { verifiedPass };
  for (const target of phase8.targets.filter(value => value.nativeTextTail)) {
    textContract.recordsForTarget(target, output, nativeContext);
  }
  for (const target of phase8.targets) {
    const compiled = options.compiled.get(target.symbol);
    const classification = classificationBySymbol.get(target.symbol);
    if (!compiled || compiled.sourceClass !== classification.class || compiled.sourcePolicyDigest !== classification.digest) {
      fail('compiled target classification provenance drift: ' + target.symbol);
    }
    const derived = deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, nativeContext, proofOptions);
    const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
    const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
    textContract.validateRecords(derived.proof, { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence }, 'compile/proof equality');
    fs.writeFileSync(proofFile, derived.proofBytes);
    const record = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
    proofs.set(target.symbol, record);
    compiled.sourceObjectProofRelative = record.path;
    compiled.sourceObjectProofBytes = record.bytes;
    compiled.sourceObjectProofSha256 = record.sha256;
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(nativeContext);
  return proofs;
}

async function writeSourceObjectProofsAsync(phase8, options) {
  const output = path.resolve(options.output);
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, options.sourcePolicy, { verifiedPass });
  if (!(options.compiled instanceof Map) || options.compiled.size !== phase8.targets.length) {
    fail('compiled target census is missing before source-to-object proof generation');
  }
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const nativeContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  preparedLink.assertContext(nativeContext, output);
  if (nativeContext.elf !== linkedElf || nativeContext.canonicalBaserom !== canonicalBaserom) {
    fail('shared source proof link inputs differ');
  }
  const proofOptions = { verifiedPass };
  const targetSnapshots = phase8.targets.map((target) => ({
    target,
    symbol: target.symbol,
    source: target.source,
    sourceSha256: target.sourceSha256,
    textContractSha256: textContract.hash(textContract.resolveTextContract(target)),
  }));
  const eligibleItems = [];
  const ineligibleTargets = [];
  for (const { target } of targetSnapshots) {
    const compiled = options.compiled.get(target.symbol);
    const classification = classificationBySymbol.get(target.symbol);
    if (!compiled || compiled.sourceClass !== classification.class || compiled.sourcePolicyDigest !== classification.digest) {
      fail('compiled target classification provenance drift: ' + target.symbol);
    }
    if (isProofWorkerEligible(target)) {
      eligibleItems.push({
        target: cloneWorkerTarget(target),
        classification,
        compilationInputBytes: compilationInputBytes(classification),
        compiled: { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence },
      });
    } else {
      ineligibleTargets.push(target);
    }
  }
  const workerCount = defaultProofWorkerCount(eligibleItems.length, options);
  const useWorkers = eligibleItems.length > 0 && workerCount > 1 && (eligibleItems.length >= 8 || options.forceWorkers);
  const workerPromise = useWorkers
    ? runProofWorkers(
      'write-proofs',
      eligibleItems.map((item) => item.target.symbol),
      buildWorkerShards(eligibleItems, workerCount, 'items'),
      {
        output,
        phase8Meta: { config: { compiler: phase8.config.compiler }, toolchain: { identity: phase8.toolchain.identity } },
        baserom: canonicalBaserom,
        expectedRomSha256: sha256Buffer(canonicalBaserom),
        expectedElfSha256: nativeContext.elfSha256,
        expectedMapSha256: nativeContext.mapSha256,
      },
      options,
    )
    : Promise.resolve(new Map());
  workerPromise.catch(() => {});

  const mainResults = new Map();
  const mainTargets = useWorkers ? ineligibleTargets : phase8.targets;
  const { withCanonicalRoot } = require('./current_workflow');
  try {
    withCanonicalRoot(output, () => {
      for (const target of mainTargets) {
        const compiled = options.compiled.get(target.symbol);
        const classification = classificationBySymbol.get(target.symbol);
        const derived = deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, nativeContext, proofOptions);
        const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
        const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
        textContract.validateRecords(derived.proof, { textContract: compiled.textContract, objectEvidence: compiled.objectEvidence }, 'compile/proof equality');
        fs.writeFileSync(proofFile, derived.proofBytes);
        mainResults.set(target.symbol, {
          symbol: target.symbol,
          record: { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) },
          representation: {
            textContract: derived.proof.textContract,
            objectEvidence: derived.proof.objectEvidence,
            linkEvidence: derived.proof.linkEvidence,
          },
        });
      }
    });
  } catch (error) {
    await workerPromise.catch(() => {});
    throw error;
  }

  const workerResults = await workerPromise;
  if (phase8.targets.length !== targetSnapshots.length) fail('source-to-object proof generation target census drift');
  const proofs = new Map();
  const representationsBySymbol = new Map();
  for (let i = 0; i < targetSnapshots.length; i += 1) {
    const snap = targetSnapshots[i];
    const currentTarget = phase8.targets[i];
    if (currentTarget !== snap.target || currentTarget.symbol !== snap.symbol
        || currentTarget.source !== snap.source || currentTarget.sourceSha256 !== snap.sourceSha256
        || textContract.hash(textContract.resolveTextContract(currentTarget)) !== snap.textContractSha256) {
      fail('source-to-object proof generation target mutated during execution: ' + snap.symbol);
    }
    const inMain = mainResults.has(snap.symbol);
    const inWorker = workerResults.has(snap.symbol);
    if (inMain === inWorker) fail('source-to-object proof generation target census drift: ' + snap.symbol);
    const entry = inMain ? mainResults.get(snap.symbol) : workerResults.get(snap.symbol);
    if (textContract.hash(entry.representation.textContract) !== snap.textContractSha256) {
      fail('source-to-object proof generation representation contract drift: ' + snap.symbol);
    }
    proofs.set(snap.symbol, entry.record);
    representationsBySymbol.set(snap.symbol, {
      target: snap.target,
      source: snap.source,
      sourceSha256: snap.sourceSha256,
      textContractSha256: snap.textContractSha256,
      representation: entry.representation,
    });
    const compiled = options.compiled.get(snap.symbol);
    compiled.sourceObjectProofRelative = entry.record.path;
    compiled.sourceObjectProofBytes = entry.record.bytes;
    compiled.sourceObjectProofSha256 = entry.record.sha256;
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (options.linkContext) {
    constructionRepresentations.set(proofs, {
      phase8,
      output,
      linkContext: nativeContext,
      bySymbol: representationsBySymbol,
    });
  } else {
    textContract.finishLinkContext(nativeContext);
  }
  return proofs;
}

function validateSourceObjectProofBytes(actualBytes, expectedBytes) {
  if (!Buffer.isBuffer(actualBytes) || !Buffer.isBuffer(expectedBytes)) fail('source-to-object proof validation requires byte buffers');
  let actual;
  try {
    actual = JSON.parse(actualBytes.toString('utf8'));
  } catch (_) {
    fail('source-to-object proof is not valid JSON');
  }
  if (!actual || actual.schemaVersion !== 4 || actual.kind !== 'ob64-source-to-object-load-evidence'
      || !actual.textContract || !actual.objectEvidence || !actual.linkEvidence
      || !actual.target || !actual.toolchain || !actual.assemblyContract || !actual.artifacts
      || !actual.finalObject || !actual.finalTarget || actual.assemblyContract.compilerAssemblyRewritten !== false
      || actual.assemblyContract.classifiedBytesAreCompilerInput !== true
      || !actual.target.compilationInput || !Array.isArray(actual.target.dependencies)
      || !actual.toolchain.preprocessor || !actual.artifacts.compilationInput
      || !Number.isInteger(actual.assemblyContract.auxiliarySectionCount)
      || typeof actual.assemblyContract.relocatableContainerSplit !== 'boolean'
      || actual.assemblyContract.splitInstructionBytesRewritten !== false
      || !Array.isArray(actual.target.ownerSections)
      || !Array.isArray(actual.finalObject.textOwners)
      || !Array.isArray(actual.finalTarget.textOwners)
      || !Array.isArray(actual.finalObject.auxiliarySections)
      || !Array.isArray(actual.finalTarget.auxiliarySections)
      || Object.prototype.hasOwnProperty.call(actual.assemblyContract, 'adapterApplied')) {
    fail('source-to-object proof schema drift');
  }
  compilationGroups.validateFunctionGroupProof(actual);
  compilationGroups.validateComposedProof(actual);

  atomic.validateProof(actual);
  literals.validateProof(actual);
  const projected = actual.target.auxiliaryProjection;
  const projectionEvidence = actual.objectEvidence.auxiliaryProjection;
  if (projected || projectionEvidence || actual.assemblyContract.auxiliaryProjection || [4, 6, 8, 17].includes(actual.objectEvidence.schemaVersion)) {
    const occurrenceProjection = auxiliaryProjection.occurrenceMode(projected);
    const bundleProjection = projected?.schemaVersion === 4;
    const paddedProjection = projected?.schemaVersion === 2 || bundleProjection;
    const nativeFunctionsProjection = projected?.schemaVersion === 3;
    const projectionKeys = ['schemaVersion', 'contract', 'retained', 'implementationSha256',
      'nativeSections', 'nativeSymbols', 'nativeRelocationSections', 'nativeObjectSha256',
      'projectedObjectSha256', 'nativeSectionSha256', 'nativeRelocations', 'references',
      'payloadBytes', 'checkOnlyBytes', ...(paddedProjection ? ['payloadSlices'] : []), ...(nativeFunctionsProjection ? ['nativeText'] : []), ...(occurrenceProjection ? ['occurrence'] : [])];
    const projectionHashes = ['implementationSha256', 'nativeObjectSha256', 'projectedObjectSha256', 'nativeSectionSha256'];
    if (!projected || ![1, 2, 3, 4, 6].includes(projected.schemaVersion) || actual.assemblyContract.auxiliaryProjection !== true
        || actual.objectEvidence.schemaVersion !== (occurrenceProjection ? 17 : bundleProjection ? 11 : nativeFunctionsProjection ? 8 : paddedProjection ? 6 : 4)
        || !textContract.exactKeys(projectionEvidence, projectionKeys) || projectionEvidence.schemaVersion !== projected.schemaVersion
        || projectionHashes.some(key => typeof projectionEvidence[key] !== 'string' || !/^[0-9A-F]{64}$/.test(projectionEvidence[key]))
        || !isDeepStrictEqual(projected, projectionEvidence.contract)
        || !Array.isArray(projectionEvidence.nativeRelocations) || !Array.isArray(projectionEvidence.references)
        || !Array.isArray(projectionEvidence.retained) || !Array.isArray(projectionEvidence.nativeSections)
        || !Array.isArray(projectionEvidence.nativeSymbols) || !Array.isArray(projectionEvidence.nativeRelocationSections)
        || !actual.artifacts.assemblerObject || !actual.artifacts.object || !actual.objectEvidence.artifacts
        || projectionEvidence.nativeObjectSha256 !== actual.artifacts.assemblerObject.sha256
        || projectionEvidence.projectedObjectSha256 !== actual.artifacts.object.sha256
        || projectionEvidence.nativeSectionSha256 !== projected.expectedObjectSha256
        || !isDeepStrictEqual(actual.artifacts.assemblerObject, actual.objectEvidence.artifacts.unsplitAssemblerObject)
        || !isDeepStrictEqual(actual.artifacts.object, actual.objectEvidence.artifacts.rawObject)
        || !Array.isArray(actual.linkEvidence.auxiliaryProjectionRetained)
        || actual.assemblyContract.relocatableContainerSplit !== true
        || projectionEvidence.payloadBytes !== actual.finalObject.auxiliarySections.reduce((sum, row) => sum + row.objectBytes, 0)
        || projectionEvidence.payloadBytes + projectionEvidence.checkOnlyBytes !== projected.bytes) {
      fail('source-to-object auxiliary projection evidence schema drift');
    }
    if(occurrenceProjection) auxiliaryProjection.validateOccurrenceProof(actual);
    auxiliaryProjection.validateRetainedProof(actual);
    if (nativeFunctionsProjection) {
      const native = projectionEvidence.nativeText;
      if (!textContract.exactKeys(native, ['bytes', 'alignment', 'outputAlignment', 'terminal', 'nativeSha256', 'projectedSha256', 'functions', 'tableAttribution'])
          || !isDeepStrictEqual({ bytes: native.bytes, alignment: native.alignment, outputAlignment: native.outputAlignment, terminal: native.terminal }, projected.nativeText)
          || !/^[A-F0-9]{64}$/.test(native.nativeSha256) || !/^[A-F0-9]{64}$/.test(native.projectedSha256)
          || native.projectedSha256 !== actual.finalObject.textSha256
          || !Array.isArray(native.functions)
          || !isDeepStrictEqual(native.functions.map(({ offsetNumber, ...fn }) => ({ ...fn, value: fn.offset })), actual.finalObject.compilerTextFunctions)
          || !isDeepStrictEqual(native.tableAttribution, projected.segments.filter(s => s.kind === 'payload').map(s => ({ outputSection: s.outputSection, dispatchSymbol: s.dispatchSymbol })))) fail('native text projection proof drift');
    }
    if (paddedProjection) {
      const rows = actual.finalObject.auxiliarySections;
      const tables = projected.segments.filter(segment => segment.kind === 'payload');
      const slices = projectionEvidence.payloadSlices;
      if (!Array.isArray(slices) || slices.length !== tables.length || slices.length !== rows.length) fail('padded projection slice census');
      for (const [index, slice] of slices.entries()) {
        const row = rows[index], table = tables[index];
        if (!textContract.exactKeys(slice, ['outputSection', 'offset', 'bytes', 'entryBytes', 'paddingBytes', 'nativeSha256', 'paddingSha256'])
            || slice.outputSection !== table.outputSection || slice.outputSection !== row.outputSection
            || slice.offset !== table.offset || slice.bytes !== table.bytes || slice.bytes !== row.objectBytes
            || !Number.isSafeInteger(slice.entryBytes) || slice.entryBytes <= 0 || slice.entryBytes % 4
            || slice.entryBytes !== row.entryBytes || slice.paddingBytes !== row.trailingPaddingBytes
            || slice.bytes !== slice.entryBytes + slice.paddingBytes || !Number.isSafeInteger(slice.paddingBytes) || slice.paddingBytes < 0
            || slice.paddingBytes >= projected.alignment
            || (slice.paddingBytes && slice.paddingBytes !== (projected.alignment - slice.entryBytes % projected.alignment) % projected.alignment)
            || (!bundleProjection && index === slices.length - 1 && slice.paddingBytes !== 0)
            || slice.nativeSha256 !== row.objectSha256 || slice.nativeSha256 !== row.acceptedObjectSha256
            || !/^[0-9A-F]{64}$/.test(slice.nativeSha256)
            || slice.paddingSha256 !== sha256Buffer(Buffer.alloc(slice.paddingBytes))
            || slice.paddingSha256 !== row.trailingPaddingSha256 || slice.paddingSha256 !== row.acceptedTrailingPaddingSha256) fail('padded projection native slice binding');
      }
    }
  }
  const selectedAuxiliary = actual.finalObject.auxiliarySections.filter((record) => (
    record && Object.prototype.hasOwnProperty.call(record, 'sourceObjectPrefix')
  ));
  const hasSelectionCount = Object.prototype.hasOwnProperty.call(
    actual.assemblyContract,
    'sourceObjectPrefixSelections',
  );
  if ((selectedAuxiliary.length === 0 && hasSelectionCount)
      || (selectedAuxiliary.length > 0 && (
        !hasSelectionCount
        || actual.assemblyContract.sourceObjectPrefixSelections !== selectedAuxiliary.length
        || selectedAuxiliary.some((record) => (
          !record.sourceObjectPrefix
          || (Object.prototype.hasOwnProperty.call(record.sourceObjectPrefix, 'discardedTerminalAlignment')
            && record.sourceObjectPrefix.discardedTerminalAlignment !== true)
          || record.sourceObjectPrefix.prefixOffset !== '0x00000000'
          || record.sourceObjectPrefix.prefixBytes !== record.objectBytes
          || record.sourceObjectPrefix.trailingPaddingOffset
            !== `0x${record.objectBytes.toString(16).toUpperCase().padStart(8, '0')}`
          || record.sourceObjectPrefix.bytes
            !== record.objectBytes + record.sourceObjectPrefix.trailingPaddingBytes
          || record.sourceObjectPrefix.relocationsWithinPrefix !== true
          || !record.linkedObjectSection
          || record.linkedObjectSection.bytes !== record.objectBytes
          || record.linkedObjectSection.sha256 !== record.objectSha256
        ))
      ))) {
    fail('source-to-object proof prefix-selection schema drift');
  }
  if (!actualBytes.equals(expectedBytes)) fail('source-to-object proof differs from independent reconstruction');
  return actual;
}

const verifiedSourceProofs = new WeakMap();
const verifiedOutputs = new WeakMap();
function verifySourceObjectProofs(phase8, options) {
  const output = path.resolve(options.output);
  const sourcePolicy = options.sourcePolicy || classifyTargetSources(phase8.targets, { profile: options.profile });
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, sourcePolicy, { verifiedPass });
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofLinkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  const records = [];
  const representations = new Map();
  const layout = readJson(path.join(output, 'layout.json'));
  const members = compilationGroups.manifestMembers(readJson(path.join(output, 'objects/manifest.json')).linkedObjects, phase8);
  const layoutTargetBySymbol = new Map();
  for (const record of layout.phase8MatchingCTargets || []) {
    if (!layoutTargetBySymbol.has(record.symbol)) layoutTargetBySymbol.set(record.symbol, record);
  }
  const memberBySymbol = new Map();
  for (const record of members) {
    if (record.ownerKind === 'matching-c-target' && !memberBySymbol.has(record.targetSymbol)) memberBySymbol.set(record.targetSymbol, record);
  }
  for (const target of phase8.targets) {
    const classification = classificationBySymbol.get(target.symbol);
    const derive = () => deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, proofLinkContext, { verifiedPass });
    const derived = options.profile ? options.profile.measure(targetStage('source-proof', target.symbol), derive) : derive();
    const representation = { textContract: derived.proof.textContract, objectEvidence: derived.proof.objectEvidence, linkEvidence: derived.proof.linkEvidence };
    textContract.validateRecords(layoutTargetBySymbol.get(target.symbol), representation, 'layout');
    textContract.validateRecords(memberBySymbol.get(target.symbol),
      { textContract: representation.textContract, objectEvidence: representation.objectEvidence }, 'manifest');
    representations.set(target.symbol, { representationSha256: textContract.representationDigest(representation),
      objectRepresentationSha256: textContract.representationDigest(representation, false) });
    const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
    const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
    if (!fs.existsSync(proofFile)) fail('source-to-object proof is missing: ' + target.symbol);
    const descriptor = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
    if (activeIndependentProof) fail('nested independent proof scope');
    activeIndependentProof = { phase8, target, output, classificationDigest: classification.digest, bytes: Buffer.from(derived.proofBytes) };
    try {
      textContract.withSourceObjectProof(output, target, { ...derived.proof.target, proof: descriptor }, (proof, bytes) => {
        validateSourceObjectProofBytes(bytes, derived.proofBytes);
        textContract.validateRecords(proof, representation, 'derived proof');
      });
    } finally { activeIndependentProof = null; }
    records.push({
      symbol: target.symbol,
      sourceClass: classification.class,
      sourcePolicyDigest: classification.digest,
      compilationInput: classification.compilationInput,
      dependencies: classification.dependencies,
      compilerAssemblyRewritten: false,
      auxiliarySections: derived.proof.finalObject.auxiliarySections.length,
      loadRelevantRelocations: derived.proof.finalObject.loadRelevantRelocationsNormalized.length
        + derived.proof.finalObject.auxiliarySections.reduce((sum, auxiliary) => (
          sum + auxiliary.loadRelevantRelocationsNormalized.length
        ), 0),
      relocationContractSource: target.relocationContractSource,
      ancillaryRelocations: derived.proof.finalObject.ancillaryDiscardedRelocations.length,
      retiredPdrRelocations: target.legacyAncillaryRelocations.length,
      proof: { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) },
    });
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(proofLinkContext);
  const result = {
    identity: phase8.toolchain.identity,
    sourcePolicy: {
      config: { path: normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH)), sha256: sha256File(POLICY_CONFIG_PATH) },
      preprocessor: sourcePolicy.preprocessor,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
    },
    counts: {
      proofTargets: records.length,
      pureTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.PURE_C).length,
      hybridTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.HYBRID_C).length,
      compilerAssemblyRewrites: 0,
      auxiliarySections: records.reduce((sum, record) => sum + record.auxiliarySections, 0),
      loadRelevantRelocations: records.reduce((sum, record) => sum + record.loadRelevantRelocations, 0),
      ancillaryRelocations: records.reduce((sum, record) => sum + record.ancillaryRelocations, 0),
      retiredPdrRelocations: records.reduce((sum, record) => sum + record.retiredPdrRelocations, 0),
    },
    targets: records,
  };
  verifiedSourceProofs.set(result, { phase8, output, representations });
  return result;
}

async function verifySourceObjectProofsAsync(phase8, options) {
  const output = path.resolve(options.output);
  const sourcePolicy = options.sourcePolicy || await classifyTargetSourcesAsync(phase8.targets, { profile: options.profile });
  const verifiedPass = createVerifiedInputPass();
  const classificationBySymbol = validateTargetClassifications(phase8, sourcePolicy, { verifiedPass });
  const linkedElf = options.linkedElf || parseElfFile(path.join(output, 'phase8.elf'));
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const proofLinkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom, linkedElf);
  preparedLink.assertContext(proofLinkContext, output);
  if (proofLinkContext.elf !== linkedElf || proofLinkContext.canonicalBaserom !== canonicalBaserom) {
    fail('shared source proof link inputs differ');
  }
  const { withCanonicalRoot, confinedArtifactContents } = require('./current_workflow');

  const { layoutArtifact, manifestArtifact, layoutTargetBySymbol, memberBySymbol } = withCanonicalRoot(output, () => {
    const layoutArt = confinedArtifactContents(output, 'layout.json', 'Phase 8 layout');
    const manifestArt = confinedArtifactContents(output, 'objects/manifest.json', 'Phase 8 object manifest');
    const layout = JSON.parse(layoutArt.contents.toString('utf8'));
    const members = compilationGroups.manifestMembers(JSON.parse(manifestArt.contents.toString('utf8')).linkedObjects, phase8);
    const layoutMap = new Map();
    for (const record of layout.phase8MatchingCTargets || []) {
      if (!layoutMap.has(record.symbol)) layoutMap.set(record.symbol, record);
    }
    const memberMap = new Map();
    for (const record of members) {
      if (record.ownerKind === 'matching-c-target' && !memberMap.has(record.targetSymbol)) memberMap.set(record.targetSymbol, record);
    }
    return { layoutArtifact: layoutArt, manifestArtifact: manifestArt, layoutTargetBySymbol: layoutMap, memberBySymbol: memberMap };
  });

  const eligibleItems = [];
  const ineligibleTargets = [];
  for (const target of phase8.targets) {
    const classification = classificationBySymbol.get(target.symbol);
    if (isProofWorkerEligible(target)) {
      eligibleItems.push({
        target: cloneWorkerTarget(target),
        classification,
        compilationInputBytes: compilationInputBytes(classification),
      });
    } else {
      ineligibleTargets.push(target);
    }
  }
  const workerCount = defaultProofWorkerCount(eligibleItems.length, options);
  const useWorkers = eligibleItems.length > 0 && workerCount > 1 && (eligibleItems.length >= 8 || options.forceWorkers);
  const workerPromise = useWorkers
    ? runProofWorkers(
      'verify-proofs',
      eligibleItems.map((item) => item.target.symbol),
      buildWorkerShards(eligibleItems, workerCount, 'items'),
      {
        output,
        phase8Meta: { config: { compiler: phase8.config.compiler }, toolchain: { identity: phase8.toolchain.identity } },
        baserom: canonicalBaserom,
        expectedRomSha256: sha256Buffer(canonicalBaserom),
        expectedElfSha256: proofLinkContext.elfSha256,
        expectedMapSha256: proofLinkContext.mapSha256,
        expectedLayoutSha256: layoutArtifact.sha256,
        expectedManifestSha256: manifestArtifact.sha256,
      },
      options,
    )
    : Promise.resolve(new Map());
  workerPromise.catch(() => {});

  const mainResults = new Map();
  const mainTargets = useWorkers ? ineligibleTargets : phase8.targets;
  try {
    withCanonicalRoot(output, () => {
      for (const target of mainTargets) {
        const classification = classificationBySymbol.get(target.symbol);
        const derive = () => deriveSourceObjectProof(phase8, target, output, classification, linkedElf, canonicalBaserom, proofLinkContext, { verifiedPass });
        const derived = options.profile ? options.profile.measure(targetStage('source-proof', target.symbol), derive) : derive();
        const representation = { textContract: derived.proof.textContract, objectEvidence: derived.proof.objectEvidence, linkEvidence: derived.proof.linkEvidence };
        textContract.validateRecords(layoutTargetBySymbol.get(target.symbol), representation, 'layout');
        textContract.validateRecords(memberBySymbol.get(target.symbol),
          { textContract: representation.textContract, objectEvidence: representation.objectEvidence }, 'manifest');
        const representationDigest = {
          representationSha256: textContract.representationDigest(representation),
          objectRepresentationSha256: textContract.representationDigest(representation, false),
        };
        const proofRelative = 'generated/c/' + target.symbol + '.source-object-proof.json';
        const proofFile = resolveRelative(output, proofRelative, 'source-to-object proof');
        if (!fs.existsSync(proofFile)) fail('source-to-object proof is missing: ' + target.symbol);
        const descriptor = { path: proofRelative, bytes: derived.proofBytes.length, sha256: sha256Buffer(derived.proofBytes) };
        if (activeIndependentProof) fail('nested independent proof scope');
        activeIndependentProof = { phase8, target, output, classificationDigest: classification.digest, bytes: Buffer.from(derived.proofBytes) };
        try {
          textContract.withSourceObjectProof(output, target, { ...derived.proof.target, proof: descriptor }, (proof, bytes) => {
            validateSourceObjectProofBytes(bytes, derived.proofBytes);
            textContract.validateRecords(proof, representation, 'derived proof');
          });
        } finally { activeIndependentProof = null; }
        mainResults.set(target.symbol, {
          symbol: target.symbol,
          representation: representationDigest,
          record: {
            symbol: target.symbol,
            sourceClass: classification.class,
            sourcePolicyDigest: classification.digest,
            compilationInput: classification.compilationInput,
            dependencies: classification.dependencies,
            compilerAssemblyRewritten: false,
            auxiliarySections: derived.proof.finalObject.auxiliarySections.length,
            loadRelevantRelocations: derived.proof.finalObject.loadRelevantRelocationsNormalized.length
              + derived.proof.finalObject.auxiliarySections.reduce((sum, auxiliary) => (
                sum + auxiliary.loadRelevantRelocationsNormalized.length
              ), 0),
            relocationContractSource: target.relocationContractSource,
            ancillaryRelocations: derived.proof.finalObject.ancillaryDiscardedRelocations.length,
            retiredPdrRelocations: target.legacyAncillaryRelocations.length,
            proof: descriptor,
          },
        });
      }
    });
  } catch (error) {
    await workerPromise.catch(() => {});
    throw error;
  }

  const workerResults = await workerPromise;
  const records = [];
  const representations = new Map();
  for (const target of phase8.targets) {
    const inMain = mainResults.has(target.symbol);
    const inWorker = workerResults.has(target.symbol);
    if (inMain === inWorker) fail('verified source-to-object proof target census drift: ' + target.symbol);
    const entry = inMain ? mainResults.get(target.symbol) : workerResults.get(target.symbol);
    representations.set(target.symbol, entry.representation);
    records.push(entry.record);
  }
  verifyRecordedInputsFresh(verifiedPass);
  if (!options.linkContext) textContract.finishLinkContext(proofLinkContext);
  const result = {
    identity: phase8.toolchain.identity,
    sourcePolicy: {
      config: { path: normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH)), sha256: sha256File(POLICY_CONFIG_PATH) },
      preprocessor: sourcePolicy.preprocessor,
      counts: sourcePolicy.counts,
      bytes: sourcePolicy.bytes,
    },
    counts: {
      proofTargets: records.length,
      pureTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.PURE_C).length,
      hybridTargets: records.filter((record) => record.sourceClass === SOURCE_CLASSES.HYBRID_C).length,
      compilerAssemblyRewrites: 0,
      auxiliarySections: records.reduce((sum, record) => sum + record.auxiliarySections, 0),
      loadRelevantRelocations: records.reduce((sum, record) => sum + record.loadRelevantRelocations, 0),
      ancillaryRelocations: records.reduce((sum, record) => sum + record.ancillaryRelocations, 0),
      retiredPdrRelocations: records.reduce((sum, record) => sum + record.retiredPdrRelocations, 0),
    },
    targets: records,
  };
  verifiedSourceProofs.set(result, { phase8, output, representations });
  return result;
}

function writeObjectManifest(output, linkedObjects, phase8, replacements, compiledBySymbol) {
  for (const target of phase8.targets.filter(value => value.nativeTextTail)) {
    textContract.validateRecords(compiledBySymbol.get(target.symbol), textContract.recordsForTarget(target, output), 'native manifest');
  }
  const objects = [];
  const addedCTargets = new Set();
  const chunkTargets = targetsByChunk(phase8);
  for (const relative of linkedObjects) {
    const file = resolveRelative(output, relative, 'linked object');
    const replacement = [...replacements.values()].find((candidate) => candidate.linkedChunkRelative === relative);
    objects.push({
      path: relative,
      bytes: fs.statSync(file).size,
      sha256: sha256File(file),
      ownerKind: replacement ? 'accepted-assembly-chunk-with-targets-removed' : 'accepted-phase7-object',
    });
    if (replacement) {
      for (const target of chunkTargets.get(replacement.chunkIndex)) {
        if (addedCTargets.has(target.symbol)) continue;
        addedCTargets.add(target.symbol);
        const compiled = compiledBySymbol.get(target.symbol);
        const cFile = resolveRelative(output, compiled.objectRelative, 'matching C object');
        const cSha256 = sha256File(cFile);
        if (cSha256 !== compiled.objectSha256 || cSha256 !== compiled.objectEvidence?.artifacts?.strippedObject?.sha256) {
          fail('matching C object changed before manifest: ' + target.symbol);
        }
        objects.push({
          path: compiled.objectRelative,
          bytes: fs.statSync(cFile).size,
          sha256: cSha256,
          ownerKind: 'matching-c-target',
          textContract: compiled.textContract,
          objectEvidence: compiled.objectEvidence,
          targetSection: target.sectionName,
          targetSections: targetTextOwners(target).map((owner) => owner.sectionName),
          ownerRows: targetTextOwners(target).map((owner) => owner.rowIndex),
          targetSymbol: target.symbol,
          auxiliarySections: target.auxiliarySections.map((auxiliary) => auxiliary.outputSection),
          ...(target.auxiliarySections.some((auxiliary) => auxiliary.sourceObjectPrefix) ? {
            auxiliarySourceObjectPrefixes: target.auxiliarySections
              .filter((auxiliary) => auxiliary.sourceObjectPrefix)
              .map((auxiliary) => ({
                outputSection: auxiliary.outputSection,
                sourceObject: compiled.proofObjectRelative,
                sourceObjectSha256: compiled.proofObjectSha256,
                linkedObject: compiled.objectRelative,
                linkedObjectSha256: compiled.objectSha256,
                ...projectAuxiliarySourceObjectPrefix(auxiliary),
              })),
          } : {}),
        });
      }
      for (const prefix of replacement.auxiliaryPrefixes || []) {
        if (!prefix.objectRelative) continue;
        const prefixFile = resolveRelative(output, prefix.objectRelative, 'auxiliary preserved-prefix object');
        objects.push({
          path: prefix.objectRelative,
          bytes: fs.statSync(prefixFile).size,
          sha256: sha256File(prefixFile),
          ownerKind: 'accepted-assembly-auxiliary-prefix',
          targetSymbol: prefix.symbol,
          outputSection: prefix.outputSection,
          inputSection: prefix.inputSection,
          sectionType: prefix.sectionType,
          sectionFlags: prefix.sectionFlags,
          alignment: prefix.alignment,
          prefixBytes: prefix.prefixBytes,
          prefixSha256: prefix.prefixSha256,
          romStart: prefix.romStart,
          romEndExclusive: prefix.romEndExclusive,
          vramStart: prefix.vramStart,
          vramEndExclusive: prefix.vramEndExclusive,
          ownerOriginalAssembly: prefix.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: prefix.ownerOriginalAssemblySha256,
        });
      }
      for (const interior of replacement.auxiliaryInteriors || []) {
        const file = resolveRelative(output, interior.objectRelative, 'retained interior object');
        objects.push({ path: interior.objectRelative, bytes: fs.statSync(file).size, sha256: sha256File(file),
          ownerKind: 'accepted-assembly-auxiliary-interior', targetSymbol: interior.symbol,
          retainedInterior: interior });
      }
      for (const tail of replacement.auxiliaryTails) {
        if (!tail.objectRelative) continue;
        const tailFile = resolveRelative(output, tail.objectRelative, 'auxiliary preserved-tail object');
        objects.push({
          path: tail.objectRelative,
          bytes: fs.statSync(tailFile).size,
          sha256: sha256File(tailFile),
          ownerKind: 'accepted-assembly-auxiliary-tail',
          targetSymbol: tail.symbol,
          outputSection: tail.outputSection,
          inputSection: tail.inputSection,
          sectionType: tail.sectionType,
          sectionFlags: tail.sectionFlags,
          alignment: tail.alignment,
          tailBytes: tail.tailBytes,
          tailSha256: tail.tailSha256,
          romStart: tail.romStart,
          romEndExclusive: tail.romEndExclusive,
          vramStart: tail.vramStart,
          vramEndExclusive: tail.vramEndExclusive,
          ownerOriginalAssembly: tail.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: tail.ownerOriginalAssemblySha256,
        });
      }
    }
  }
  const comparisonObjects = [...replacements.values()].map((replacement) => {
    const file = resolveRelative(output, replacement.fallbackRelative, 'fallback object');
    return {
      path: replacement.fallbackRelative,
      bytes: fs.statSync(file).size,
      sha256: replacement.fallbackSha256,
      ownerKind: 'original-assembly-fallback-and-comparison',
    };
  });
  const manifestFile = path.join(output, 'objects', 'manifest.json');
  const producerObjects = compilationGroups.collapseManifest(objects, phase8);
  writeJson(manifestFile, {
    schemaVersion: 5,
    generator: 'tools/build_phase8_matching_c.js',
    targets: phase8.targets.map((target) => target.symbol),
    linkedObjects: producerObjects,
    comparisonObjects,
  });
  return {
    file: manifestFile,
    linkedObjects: producerObjects,
    comparisonObjects,
    sha256: sha256File(manifestFile),
    bytes: fs.statSync(manifestFile).size,
  };
}

function writeLayout(phase8, phase7, output, replacements, options = {}) {
  const layout = readJson(phase7.files.layout);
  const textLinkContext = options.linkContext || textContract.linkContext(output, loadCanonicalBaserom(phase8));
  preparedLink.assertContext(textLinkContext, output);
  const layoutOwnerByIndex = new Map();
  for (const item of layout.owners || []) {
    if (!layoutOwnerByIndex.has(item.index)) layoutOwnerByIndex.set(item.index, item);
  }
  const diagnosticSubset = options.diagnosticTargetSymbols instanceof Set ? options.diagnosticTargetSymbols : null;
  if (diagnosticSubset) {
    for (const target of phase8.targets) {
      if (!diagnosticSubset.has(target.symbol)) continue;
      const representation = textContract.recordsForTarget(target, output, textLinkContext);
      if (options.compiledBySymbol) {
        textContract.validateRecords(options.compiledBySymbol.get(target.symbol), {
          textContract: representation.textContract, objectEvidence: representation.objectEvidence,
        }, 'diff layout compiled artifacts');
      }
    }
    return;
  }
  let constructionHandoff = null;
  if (options.constructionProofs !== undefined) {
    constructionHandoff = constructionRepresentations.get(options.constructionProofs);
    if (!constructionHandoff || constructionHandoff.phase8 !== phase8
        || constructionHandoff.output !== path.resolve(output)
        || constructionHandoff.linkContext !== textLinkContext
        || constructionHandoff.bySymbol.size !== phase8.targets.length) {
      fail('construction representation handoff is foreign or inactive');
    }
  }
  const representations = new Map();
  for (const target of phase8.targets) {
    let representation;
    if (constructionHandoff) {
      const bound = constructionHandoff.bySymbol.get(target.symbol);
      if (!bound || bound.target !== target || bound.source !== target.source
          || bound.sourceSha256 !== target.sourceSha256
          || bound.textContractSha256 !== textContract.hash(textContract.resolveTextContract(target))) {
        fail('construction representation target binding drift: ' + target.symbol);
      }
      representation = bound.representation;
    } else {
      representation = textContract.recordsForTarget(target, output, textLinkContext);
    }
    if (options.compiledBySymbol) {
      textContract.validateRecords(options.compiledBySymbol.get(target.symbol), {
        textContract: representation.textContract, objectEvidence: representation.objectEvidence,
      }, 'diff layout compiled artifacts');
    }
    representations.set(target, representation);
    const retainedAssemblySlices = targetRetainedAssemblySlices(target);
    for (const textOwner of targetTextOwners(target)) {
      const owner = layoutOwnerByIndex.get(textOwner.rowIndex);
      const matchingSlices = owner && Array.isArray(owner.slices)
        ? owner.slices.filter((slice) => slice.sectionName === textOwner.sectionName)
        : [];
      const retainedForOwner = retainedAssemblySlices.filter((slice) => slice.rowIndex === textOwner.rowIndex);
      if (!owner || owner.primaryId !== textOwner.primaryId || owner.inputKind !== 'tracked-assembly'
          || matchingSlices.length !== 1
          || matchingSlices[0].romStart !== textOwner.romStartNumber
          || matchingSlices[0].romEndExclusive !== textOwner.romEndNumber
          || matchingSlices[0].vramStart !== textOwner.vramStartNumber
          || matchingSlices[0].vramEndExclusive !== textOwner.vramEndNumber
          || matchingSlices[0].executable !== true
          || owner.slices.length !== retainedForOwner.length + 1) {
        fail('Phase 7 target layout row drift: ' + target.symbol + ' ' + textOwner.sectionName);
      }
      const ownerIndex = target.atomicText ? 0 : targetTextOwners(target).findIndex(record => record.sectionName === textOwner.sectionName);
      const ownerRepresentation = { textContract: representation.textContract.owners[ownerIndex],
        objectEvidence: { raw: representation.objectEvidence.rawOwners[ownerIndex], stripped: representation.objectEvidence.strippedOwners[ownerIndex] },
        linkEvidence: { owner: representation.linkEvidence.owners[ownerIndex], map: representation.linkEvidence.mapContributions[ownerIndex] } };
      owner.textRepresentations = [...(owner.textRepresentations || []), ownerRepresentation];
      Object.assign(matchingSlices[0], ownerRepresentation);
      owner.baseInputKind = owner.inputKind;
      owner.inputKind = retainedForOwner.length > 0 ? 'mixed-matching-c-and-assembly' : 'matching-c';
      owner.source = target.source;
      owner.originalAssemblyFallback = textOwner.originalAssembly;
      owner.matchingCSymbol = target.symbol;
      owner.matchingCLogicalOffset = textOwner.logicalOffset;
      if (retainedForOwner.length > 0) {
        const replacement = replacements.get(textOwner.chunkIndex);
        if (!replacement) fail('Phase 8 target replacement is missing while writing mixed layout: ' + target.symbol);
        owner.slices = owner.slices.map((slice) => {
          if (slice.sectionName === textOwner.sectionName) {
            return {
              ...slice,
              baseInputKind: 'tracked-assembly',
              inputKind: 'matching-c',
              source: target.source,
              originalAssemblyFallback: textOwner.originalAssembly,
              matchingCSymbol: target.symbol,
              matchingCLogicalOffset: textOwner.logicalOffset,
              linkedOwner: compilationGroups.objectPath(target),
            };
          }
          const retained = retainedForOwner.find((candidate) => candidate.sectionName === slice.sectionName);
          if (!retained) fail('Phase 8 mixed layout retained-slice census drift: ' + target.symbol + ' ' + slice.sectionName);
          return {
            ...slice,
            baseInputKind: 'tracked-assembly',
            inputKind: 'tracked-assembly',
            originalAssembly: retained.originalAssembly,
            originalAssemblySha256: retained.originalAssemblySha256,
            linkedOwner: replacement.linkedChunkRelative,
          };
        });
      }
    }
  }
  layout.schemaVersion = 2;
  layout.generator = 'tools/build_phase8_matching_c.js';
  layout.phase8MatchingCTargets = phase8.targets.map((target) => {
    return {
      ...representations.get(target),
      symbol: target.symbol,
      rowIndex: target.rowIndex,
      sectionName: target.sectionName,
      romStart: target.romStartNumber,
      romEndExclusive: target.romEndNumber,
      vramStart: target.vramStartNumber,
      bytes: target.bytes,
      owners: targetTextOwners(target).map((owner) => ({
        rowIndex: owner.rowIndex,
        primaryId: owner.primaryId,
        chunkIndex: owner.chunkIndex,
        sectionName: owner.sectionName,
        logicalOffset: owner.logicalOffset,
        bytes: owner.bytes,
        romStart: owner.romStartNumber,
        romEndExclusive: owner.romEndNumber,
        vramStart: owner.vramStartNumber,
        vramEndExclusive: owner.vramEndNumber,
        originalAssemblyFallback: owner.originalAssembly,
        fallbackObject: replacements.get(owner.chunkIndex).fallbackRelative,
      })),
      auxiliarySections: target.auxiliarySections.map((auxiliary) => auxiliary.outputSection),
    };
  });
  layout.phase8AuxiliarySections = phase8.targets.flatMap((target) => target.auxiliarySections.map((auxiliary) => {
    const replacement = replacements.get(auxiliary.ownerChunkIndex);
    const prefix = replacement.auxiliaryPrefixes.find((record) => (
      record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
    ));
    const tail = replacement.auxiliaryTails.find((record) => (
      record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
    ));
    if (!prefix || !tail) fail('Phase 8 auxiliary retained-fragment record is missing: ' + target.symbol);
    return {
      symbol: target.symbol,
      compilerSection: auxiliary.compilerSection,
      ...(auxiliary.compilerOccurrences ? { compilerOccurrences: auxiliary.compilerOccurrences } : {}),
      retainedInteriorBefore: interiorRecord(target, auxiliary),
      ...(auxiliary.sourceObjectPrefix ? {
        sourceObjectPrefix: projectAuxiliarySourceObjectPrefix(auxiliary),
      } : {}),
      outputSection: auxiliary.outputSection,
      ownerRowIndex: auxiliary.ownerRowIndex,
      romStart: auxiliary.romStartNumber,
      romEndExclusive: auxiliary.romEndNumber,
      vramStart: auxiliary.vramStartNumber,
      vramEndExclusive: auxiliary.vramEndNumber,
      bytes: auxiliary.bytes,
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: auxiliary.trailingPaddingBytes,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      acceptedAssemblyPrefixBytes: prefix.prefixBytes,
      acceptedAssemblyPrefixObject: prefix.objectRelative,
      acceptedAssemblyPrefixInputSection: prefix.inputSection,
      acceptedAssemblyPrefixSha256: prefix.prefixSha256,
      acceptedAssemblyPrefixRomStart: prefix.romStart,
      acceptedAssemblyPrefixRomEndExclusive: prefix.romEndExclusive,
      acceptedAssemblyPrefixVramStart: prefix.vramStart,
      acceptedAssemblyPrefixVramEndExclusive: prefix.vramEndExclusive,
      acceptedAssemblyTailBytes: tail.tailBytes,
      acceptedAssemblyTailObject: tail.objectRelative,
      acceptedAssemblyTailInputSection: tail.inputSection,
      acceptedAssemblyTailSha256: tail.tailSha256,
      acceptedAssemblyTailRomStart: tail.romStart,
      acceptedAssemblyTailRomEndExclusive: tail.romEndExclusive,
      acceptedAssemblyTailVramStart: tail.vramStart,
      acceptedAssemblyTailVramEndExclusive: tail.vramEndExclusive,
    };
  }));
  if (!options.linkContext) textContract.finishLinkContext(textLinkContext);
  writeJson(path.join(output, 'layout.json'), layout);
}

function uniqueAcceptedRowSlice(row, sectionName) {
  if (!row || !Array.isArray(row.slices)) return null;
  const matches = row.slices.filter((slice) => slice.sectionName === sectionName);
  return matches.length === 1 ? matches[0] : null;
}

const ACCEPTED_LAYOUT_SLICE_STRUCTURAL_FIELDS = [
  'sectionName',
  'romStart',
  'romEndExclusive',
  'vramStart',
  'vramEndExclusive',
  'placementKind',
  'overlayDescriptorId',
  'loadSlabId',
  'overlaySection',
  'executable',
  'executableRangeId',
  'nonExecutableRangeId',
  'retainedPaddingId',
];

function sameAcceptedLayoutSliceStructure(layoutSlice, acceptedSlice, expectedInputKind) {
  if (!layoutSlice || !acceptedSlice || acceptedSlice.inputKind !== 'tracked-assembly'
      || layoutSlice.inputKind !== expectedInputKind
      || layoutSlice.baseInputKind !== acceptedSlice.inputKind) {
    return false;
  }
  return ACCEPTED_LAYOUT_SLICE_STRUCTURAL_FIELDS.every((field) => (
    sameJson(layoutSlice[field], acceptedSlice[field])
  ));
}

function verifyPhase8Layout(phase8, layout, replacements) {
  if (layout.schemaVersion !== 2
      || layout.rows !== phase8.model.rows.length
      || layout.slices !== phase8.model.slices.length
      || layout.representedBytes !== phase8.model.config.rom.bytes
      || !Array.isArray(layout.owners)
      || !Array.isArray(layout.phase8MatchingCTargets)
      || !Array.isArray(layout.phase8AuxiliarySections)
      || layout.phase8AuxiliarySections.length !== phase8.targets.reduce((sum, target) => sum + target.auxiliarySections.length, 0)
      || !sameJson(layout.phase8MatchingCTargets.map((target) => target.symbol), phase8.targets.map((target) => target.symbol))) {
    fail('Phase 8 external layout summary drift');
  }
  const expectedFixedOverlayNonExecutableRanges = phase8.model.fixedOverlayNonExecutableRanges.map((range) => ({
    id: range.id,
    overlayDescriptorId: range.overlayDescriptorId,
    overlaySection: range.overlaySection,
    romStart: range.romStart,
    romEndExclusive: range.romEndExclusive,
  }));
  if (!sameJson(layout.fixedOverlayNonExecutableRanges, expectedFixedOverlayNonExecutableRanges)) {
    fail('Phase 8 external fixed-overlay non-executable-range summary drift');
  }
  const layoutTargetBySymbol = new Map();
  for (const record of layout.phase8MatchingCTargets) {
    if (!layoutTargetBySymbol.has(record.symbol)) layoutTargetBySymbol.set(record.symbol, record);
  }
  const layoutOwnerByIndex = new Map();
  for (const owner of layout.owners) {
    if (!layoutOwnerByIndex.has(owner.index)) layoutOwnerByIndex.set(owner.index, owner);
  }
  for (const target of phase8.targets) {
    const textOwners = targetTextOwners(target);
    const retainedAssemblySlices = targetRetainedAssemblySlices(target);
    const layoutTarget = layoutTargetBySymbol.get(target.symbol);
    if (!layoutTarget || !Array.isArray(layoutTarget.owners)
        || layoutTarget.owners.length !== textOwners.length) {
      fail('Phase 8 external layout target owner census drift: ' + target.symbol);
    }
    for (const textOwner of textOwners) {
      const retainedForOwner = retainedAssemblySlices.filter((slice) => slice.rowIndex === textOwner.rowIndex);
      const layoutOwner = layoutOwnerByIndex.get(textOwner.rowIndex);
      const layoutTargetOwner = layoutTarget.owners.find((owner) => owner.rowIndex === textOwner.rowIndex);
      const expectedInputKind = retainedForOwner.length > 0
        ? 'mixed-matching-c-and-assembly'
        : 'matching-c';
      if (!layoutOwner
          || layoutOwner.inputKind !== expectedInputKind
          || layoutOwner.baseInputKind !== 'tracked-assembly'
          || layoutOwner.source !== target.source
          || layoutOwner.matchingCSymbol !== target.symbol
          || layoutOwner.matchingCLogicalOffset !== textOwner.logicalOffset
          || layoutOwner.originalAssemblyFallback !== textOwner.originalAssembly
          || !layoutTargetOwner
          || layoutTargetOwner.sectionName !== textOwner.sectionName
          || layoutTargetOwner.chunkIndex !== textOwner.chunkIndex
          || layoutTargetOwner.logicalOffset !== textOwner.logicalOffset
          || layoutTargetOwner.bytes !== textOwner.bytes
          || layoutTargetOwner.romStart !== textOwner.romStartNumber
          || layoutTargetOwner.romEndExclusive !== textOwner.romEndNumber
          || layoutTargetOwner.vramStart !== textOwner.vramStartNumber
          || layoutTargetOwner.vramEndExclusive !== textOwner.vramEndNumber
          || layoutTargetOwner.originalAssemblyFallback !== textOwner.originalAssembly
          || layoutTargetOwner.fallbackObject !== replacements.get(textOwner.chunkIndex).fallbackRelative) {
        fail('Phase 8 external layout target drift: ' + target.symbol + ' ' + textOwner.sectionName);
      }
      const ownerIndex = target.atomicText ? 0 : textOwners.findIndex(owner => owner.sectionName === textOwner.sectionName);
      const expectedRepresentation = { textContract: layoutTarget.textContract?.owners[ownerIndex],
        objectEvidence: { raw: layoutTarget.objectEvidence?.rawOwners[ownerIndex], stripped: layoutTarget.objectEvidence?.strippedOwners[ownerIndex] },
        linkEvidence: { owner: layoutTarget.linkEvidence?.owners[ownerIndex], map: layoutTarget.linkEvidence?.mapContributions[ownerIndex] } };
      textContract.validateRecords(layoutOwner.textRepresentations?.find(record => record.textContract?.outputSection === (target.atomicText ? target.sectionName : textOwner.sectionName)), expectedRepresentation, 'layout owner');
      textContract.validateRecords(layoutOwner.slices?.find(record => record.sectionName === textOwner.sectionName), expectedRepresentation, 'layout slice');
      if (retainedForOwner.length > 0) {
        if (!Array.isArray(layoutOwner.slices) || layoutOwner.slices.length !== retainedForOwner.length + 1) {
          fail('Phase 8 external mixed layout slice census drift: ' + target.symbol);
        }
        const acceptedRow = textOwner.row
          || (Array.isArray(target.rows) ? target.rows.find((row) => row.index === textOwner.rowIndex) : null)
          || (target.row && target.row.index === textOwner.rowIndex ? target.row : null);
        const acceptedMatchingSlice = uniqueAcceptedRowSlice(acceptedRow, textOwner.sectionName);
        const matchingSlice = layoutOwner.slices.find((slice) => slice.sectionName === textOwner.sectionName);
        if (!sameAcceptedLayoutSliceStructure(matchingSlice, acceptedMatchingSlice, 'matching-c')
            || matchingSlice.source !== target.source
            || matchingSlice.originalAssemblyFallback !== textOwner.originalAssembly
            || matchingSlice.matchingCSymbol !== target.symbol
            || matchingSlice.matchingCLogicalOffset !== textOwner.logicalOffset
            || matchingSlice.linkedOwner !== compilationGroups.objectPath(target)) {
          fail('Phase 8 external mixed layout C-slice drift: ' + target.symbol + ' ' + textOwner.sectionName);
        }
        for (const retained of retainedForOwner) {
          const acceptedRetainedSlice = uniqueAcceptedRowSlice(retained.row, retained.sectionName);
          const retainedSlice = layoutOwner.slices.find((slice) => slice.sectionName === retained.sectionName);
          if (!sameAcceptedLayoutSliceStructure(retainedSlice, acceptedRetainedSlice, acceptedRetainedSlice && acceptedRetainedSlice.inputKind)
              || retainedSlice.originalAssembly !== retained.originalAssembly
              || retainedSlice.originalAssemblySha256 !== retained.originalAssemblySha256
              || retainedSlice.linkedOwner !== replacements.get(retained.chunkIndex).linkedChunkRelative) {
            fail('Phase 8 external mixed layout retained-slice drift: ' + target.symbol + ' ' + retained.sectionName);
          }
        }
      }
    }
    for (const auxiliary of target.auxiliarySections) {
      const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
      const replacement = replacements.get(auxiliary.ownerChunkIndex);
      const recordedPrefix = replacement && replacement.auxiliaryPrefixes.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const recordedTail = replacement && replacement.auxiliaryTails.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const layoutAuxiliary = layout.phase8AuxiliarySections.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!layoutAuxiliary || !recordedPrefix || !recordedTail
          || !isDeepStrictEqual(layoutAuxiliary.retainedInteriorBefore, interiorRecord(target, auxiliary))
          || layoutAuxiliary.compilerSection !== auxiliary.compilerSection
          || !sameJson(layoutAuxiliary.compilerOccurrences, auxiliary.compilerOccurrences)
          || !sameJson(layoutAuxiliary.sourceObjectPrefix,
            auxiliary.sourceObjectPrefix ? projectAuxiliarySourceObjectPrefix(auxiliary) : undefined)
          || layoutAuxiliary.ownerRowIndex !== auxiliary.ownerRowIndex
          || layoutAuxiliary.romStart !== auxiliary.romStartNumber
          || layoutAuxiliary.romEndExclusive !== auxiliary.romEndNumber
          || layoutAuxiliary.vramStart !== auxiliary.vramStartNumber
          || layoutAuxiliary.vramEndExclusive !== auxiliary.vramEndNumber
          || layoutAuxiliary.bytes !== auxiliary.bytes
          || layoutAuxiliary.entryBytes !== auxiliary.entryBytes
          || layoutAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || layoutAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || layoutAuxiliary.acceptedAssemblyPrefixBytes !== prefix.bytes
          || layoutAuxiliary.acceptedAssemblyPrefixObject !== recordedPrefix.objectRelative
          || layoutAuxiliary.acceptedAssemblyPrefixInputSection !== prefix.inputSection
          || layoutAuxiliary.acceptedAssemblyPrefixSha256 !== prefix.sha256
          || layoutAuxiliary.acceptedAssemblyPrefixRomStart !== prefix.romStart
          || layoutAuxiliary.acceptedAssemblyPrefixRomEndExclusive !== prefix.romEndExclusive
          || layoutAuxiliary.acceptedAssemblyPrefixVramStart !== prefix.vramStart
          || layoutAuxiliary.acceptedAssemblyPrefixVramEndExclusive !== prefix.vramEndExclusive
          || layoutAuxiliary.acceptedAssemblyTailBytes !== auxiliary.ownerTailBytes
          || layoutAuxiliary.acceptedAssemblyTailObject !== recordedTail.objectRelative
          || layoutAuxiliary.acceptedAssemblyTailInputSection !== auxiliary.ownerTailSection
          || layoutAuxiliary.acceptedAssemblyTailSha256 !== auxiliary.ownerTailSha256
          || layoutAuxiliary.acceptedAssemblyTailRomStart !== auxiliary.ownerTailRomStartNumber
          || layoutAuxiliary.acceptedAssemblyTailRomEndExclusive !== auxiliary.ownerTailRomEndNumber
          || layoutAuxiliary.acceptedAssemblyTailVramStart !== auxiliary.ownerTailVramStartNumber
          || layoutAuxiliary.acceptedAssemblyTailVramEndExclusive !== auxiliary.ownerTailVramEndNumber) {
        fail('Phase 8 external layout auxiliary drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
  }
  return layout;
}

function renderPhase8LinkerScript(phase8, objectManifest) {
  if (!phase8 || !Array.isArray(phase8.targets)
      || !objectManifest || !Array.isArray(objectManifest.linkedObjects)) {
    fail('Phase 8 linker input contract is malformed');
  }
  const auxiliaryGroups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  const aliases = new Map();
  for (const [symbol, value] of Object.entries(phase8.linkSymbols || {})) {
    if (!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(symbol)) fail('unsafe Phase 8 link alias: ' + symbol);
    const numericValue = parseNumber(value, 'link alias ' + symbol);
    if (aliases.has(symbol) && aliases.get(symbol) !== numericValue) fail('Phase 8 link alias value drift: ' + symbol);
    const providers = phase8.targets.filter(target => compilationGroups.functionOwners(target.compilationGroup)
      && target.compilerTextFunctions.some(fn => fn.symbol === symbol && fn.binding === 'GLOBAL'));
    if (providers.length) {
      if (providers.length !== 1) fail('duplicate native fixed alias provider');
      const target = providers[0]; compilationGroups.authenticateFunctions(target.compilationGroup);
      const binding = target.compilationGroup.fixedBindings.find(record => record.symbol === symbol);
      if (!binding || binding.kind !== 'native-global' || binding.address !== numericValue
          || binding.ownerRowIndex !== target.rowIndex) fail('native fixed alias does not bind its provider');
      continue;
    }
    aliases.set(symbol, numericValue);
  }
  for (const target of phase8.targets) {
    for (const owner of targetTextOwners(target).slice(1)) {
      if (!/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(owner.symbol)
          || owner.symbol.toLowerCase() === target.symbol.toLowerCase()
          || aliases.has(owner.symbol)) {
        fail('multi-owner preserved boundary symbol is ambiguous: ' + target.symbol + ' ' + owner.sectionName);
      }
    }
  }
  const aliasText = [...aliases.entries()].sort((left, right) => left[0].localeCompare(right[0])).map(([symbol, value]) => symbol + ' = ' + hex(value) + ';');
  let linkerText = renderLinkerScript(atomic.outputModel(phase8.model, phase8.targets));
  for (const target of phase8.targets.filter(t => t.atomicText)) {
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('atomic output selector census');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + target.sectionName + ')');
  }
  for (const target of phase8.targets.filter((entry) => entry.nativeTextTail)) {
    textContract.resolveTextContract(target);
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('native input selector is ambiguous');
    linkerText = linkerText.replace(selector, '    objects/c/' + target.symbol + '.o(.text)');
  }
  for (const target of phase8.targets.filter(entry => entry.compilationGroup)) {
    const selector = '    *(' + target.sectionName + ')';
    if (linkerText.split(selector).length !== 2) fail('group input selector is ambiguous');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + target.sectionName + ')');
  }
  if (phase8.targets.some(target => target.nativeTextTail || target.compilationGroup)) {
    // GNU 2.6 otherwise places the empty native BSS orphan after the final overlay BSS.
    // Native object validation requires this input to contain no bytes.
    const emptyBss = [...new Set(phase8.targets.filter(target => target.nativeTextTail || target.compilationGroup)
      .map(target => '    ' + compilationGroups.objectPath(target) + '(.bss)'))].join('\n');
    linkerText = linkerText.replace('  /DISCARD/ :', '  .bss 0 (NOLOAD) : {\n' + emptyBss + '\n  }\n  /DISCARD/ :');
  }
  const assignedAuxiliaryOwners = new Set();
  for (const target of phase8.targets) {
    for (const auxiliary of target.auxiliarySections) {
      if (assignedAuxiliaryOwners.has(auxiliary.ownerRowIndex)) continue;
      assignedAuxiliaryOwners.add(auxiliary.ownerRowIndex);
      const selector = `    *(${auxiliary.outputSection})`;
      const occurrences = linkerText.split(selector).length - 1;
      const symbolOffset = auxiliary.ownerSymbolVram - auxiliary.ownerVramStartNumber;
      if (occurrences !== 1
          || !/^[A-Za-z_.$][A-Za-z0-9_.$]*$/.test(auxiliary.ownerSymbol)
          || !Number.isInteger(symbolOffset) || symbolOffset < 0 || symbolOffset >= auxiliary.ownerSectionBytes) {
        fail('auxiliary accepted owner-symbol linker assignment drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      linkerText = linkerText.replace(
        selector,
        `    ${auxiliary.ownerSymbol} = . + ${hex(symbolOffset)};\n${selector}`,
      );
    }
  }
  for (const prefix of objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-prefix')) {
    const selector = `    *(${prefix.outputSection})`;
    const occurrences = linkerText.split(selector).length - 1;
    if (occurrences !== 1
        || prefix.inputSection !== prefix.outputSection + '.prefix'
        || ['.data', '.bss'].includes(prefix.inputSection)
        || prefix.sectionType !== 'SHT_PROGBITS'
        || !sameJson(prefix.sectionFlags, ['SHF_ALLOC'])) {
      fail('auxiliary preserved-prefix linker selector drift: ' + prefix.targetSymbol + ' ' + prefix.outputSection);
    }
    linkerText = linkerText.replace(selector, `    ${prefix.path}(${prefix.inputSection})\n${selector}`);
  }
  for (const tail of objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-tail')) {
    const selector = `    *(${tail.outputSection})`;
    const occurrences = linkerText.split(selector).length - 1;
    if (occurrences !== 1
        || tail.inputSection !== tail.outputSection + '.tail'
        || ['.data', '.bss'].includes(tail.inputSection)
        || tail.sectionType !== 'SHT_PROGBITS'
        || !sameJson(tail.sectionFlags, ['SHF_ALLOC'])) {
      fail('auxiliary preserved-tail linker selector drift: ' + tail.targetSymbol + ' ' + tail.outputSection);
    }
    linkerText = linkerText.replace(selector, `${selector}\n    ${tail.path}(${tail.inputSection})`);
  }
  for (const members of auxiliaryGroups.values()) {
    if (!orderedAuxiliaryGroup(members)) continue;
    const manifestMembers = compilationGroups.manifestMembers(objectManifest.linkedObjects, phase8);
    for (const { target } of members) {
      const owners = manifestMembers.filter(record => record.ownerKind === 'matching-c-target' && record.targetSymbol === target.symbol);
      if (owners.length !== 1 || owners[0].path !== compilationGroups.objectPath(target)) fail('shared auxiliary C linker ownership drift');
    }
    const selector = `    *(${members[0].auxiliary.outputSection})`;
    const inputs = [];
    for (const { target, auxiliary } of members) {
      const expected = interiorRecord(target, auxiliary);
      if (expected) {
        const owners = objectManifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-interior'
          && record.targetSymbol === target.symbol && record.retainedInterior?.outputSection === auxiliary.outputSection);
        if (owners.length !== 1 || owners[0].path !== expected.objectRelative
            || !Object.entries(expected).every(([key, value]) => isDeepStrictEqual(owners[0].retainedInterior[key], value))) {
          fail('retained interior linker ownership drift');
        }
        inputs.push(`    ${expected.objectRelative}(${expected.inputSection})`);
      }
      inputs.push(`    ${compilationGroups.objectPath(target)}(${auxiliaryInputSection(auxiliary)})`);
    }
    if (linkerText.split(selector).length !== 2) fail('retained interior linker selector drift');
    linkerText = linkerText.replace(selector, inputs.join('\n'));
  }
  for (const target of phase8.targets.filter(t=>edgePadding(t))) {
    for(const slice of target.row.slices){
      const selector='    *('+slice.sectionName+')';
      if(linkerText.split(selector).length!==2)fail('retained padding linker selector census');
      const owner=slice.retainedPaddingId?'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o':compilationGroups.objectPath(target);
      linkerText=linkerText.replace(selector,'    '+owner+'('+slice.sectionName+')');
    }
  }
  for (const target of phase8.targets.filter(t => edgePadding(t) && t.auxiliarySections.length)) {
    require('./active_targets').validateRetainedAuxiliaryComposition(target);
    const auxiliary = target.auxiliarySections[0];
    // Ordered rows were rendered above from their complete validated membership.
    if (orderedAuxiliaryGroup(auxiliaryGroups.get(auxiliary.ownerRowIndex))) continue;
    const section = auxiliary.outputSection;
    const selector = '    *(' + section + ')';
    if (linkerText.split(selector).length !== 2) fail('retained auxiliary linker selector census');
    linkerText = linkerText.replace(selector, '    ' + compilationGroups.objectPath(target) + '(' + section + ')');
  }
  verifySharedAuxiliaryScript(phase8, linkerText);
  return linkerText + (aliasText.length ? '\n' + aliasText.join('\n') + '\n' : '');
}

function linkPhase8(phase8, output, objectManifest, tools) {
  for (const target of phase8.targets.filter(t=>t.atomicText)) atomic.verifyInputReferences(target,
    objectManifest.linkedObjects.map(record=>resolveRelative(output,record.path,'atomic input object')),
    path.join(output,compilationGroups.objectPath(target)));
  const linkerRoot = path.join(output, 'linker');
  ensureDir(linkerRoot);
  const linkerScript = path.join(linkerRoot, 'phase8.ld');
  const responseFile = path.join(linkerRoot, 'objects.rsp');
  fs.writeFileSync(linkerScript, renderPhase8LinkerScript(phase8, objectManifest));
  fs.writeFileSync(responseFile, objectManifest.linkedObjects.map((record) => record.path).join('\n') + '\n');
  const elfFile = path.join(output, 'phase8.elf');
  const mapFile = path.join(output, 'phase8.map');
  const romFile = path.join(output, 'phase8.us_rev0.z64');
  run(tools['mips-kmc-elf-ld.exe'].path, [
    ...phase8.model.config.binutils.linkerFlags,
    '-Map=' + normalizePath(path.relative(output, mapFile)),
    '-T',
    normalizePath(path.relative(output, linkerScript)),
    '-o',
    normalizePath(path.relative(output, elfFile)),
    '@' + normalizePath(path.relative(output, responseFile)),
  ], { cwd: output, maxBuffer: 256 * 1024 * 1024 });
  run(tools['mips-kmc-elf-objcopy.exe'].path, [
    '-O',
    'binary',
    ...phase8.model.overlays
      .filter((overlay) => overlay.bss_end_exclusive > overlay.bss_start)
      .map((overlay) => '--remove-section=.ob64.overlay' + String(overlay.descriptor_id).padStart(2, '0') + '.bss'),
    '--remove-section=.text',
    '--remove-section=.data',
    '--remove-section=.bss',
    normalizePath(path.relative(output, elfFile)),
    normalizePath(path.relative(output, romFile)),
  ], { cwd: output });
  const elfReportFile = path.join(output, 'phase8.elf-report.json');
  writeJson(elfReportFile, elfStructuralReport(parseElfFile(elfFile)));
  return { elfFile, elfReportFile, linkerScript, mapFile, responseFile, romFile };
}

function parseJsonOutput(value, label) {
  try {
    return JSON.parse(value);
  } catch (error) {
    fail(label + ' did not emit JSON: ' + error.message);
  }
}

function summarizeTargetComparison(json, rawComparison, label) {
  if (!json || !Array.isArray(json.rows) || json.rows.length === 0
      || json.rows.some((row) => !row || typeof row !== 'object' || Array.isArray(row))
      || !Number.isInteger(json.max_score) || json.max_score <= 0
      || !Number.isInteger(json.current_score) || json.current_score < 0
      || json.current_score > json.max_score) {
    fail(label + ' is missing a valid nonempty asm-differ score');
  }
  if (!rawComparison
      || typeof rawComparison.rawBytesExact !== 'boolean'
      || typeof rawComparison.linkedTargetSha256 !== 'string' || !/^[0-9A-F]{64}$/.test(rawComparison.linkedTargetSha256)
      || typeof rawComparison.expectedTargetSha256 !== 'string' || !/^[0-9A-F]{64}$/.test(rawComparison.expectedTargetSha256)
      || !Number.isInteger(rawComparison.differingByteCount) || rawComparison.differingByteCount < 0
      || !Number.isInteger(rawComparison.differingInstructionWordCount) || rawComparison.differingInstructionWordCount < 0
      || !(rawComparison.firstDifferenceOffset === null || (Number.isInteger(rawComparison.firstDifferenceOffset) && rawComparison.firstDifferenceOffset >= 0))
      || (rawComparison.rawBytesExact && (rawComparison.differingByteCount !== 0
        || rawComparison.differingInstructionWordCount !== 0
        || rawComparison.firstDifferenceOffset !== null
        || rawComparison.linkedTargetSha256 !== rawComparison.expectedTargetSha256))
      || (!rawComparison.rawBytesExact && (rawComparison.differingByteCount === 0
        || rawComparison.differingInstructionWordCount === 0
        || rawComparison.firstDifferenceOffset === null
        || rawComparison.linkedTargetSha256 === rawComparison.expectedTargetSha256))) {
    fail(label + ' is missing a valid raw linked-target comparison');
  }
  const asmDifferScoreZero = json.current_score === 0;
  const firstBaseLine = json.rows[0] && json.rows[0].base && json.rows[0].base.line;
  const firstCurrentLine = json.rows[0] && json.rows[0].current && json.rows[0].current.line;
  const asmDifferPairwiseExact = Number.isInteger(firstBaseLine) && Number.isInteger(firstCurrentLine)
    && json.rows.every((row) => row.base && row.current
      && typeof row.base.mnemonic === 'string' && row.base.mnemonic.length > 0
      && row.base.mnemonic === row.current.mnemonic
      && Number.isInteger(row.base.line) && Number.isInteger(row.current.line)
      && row.base.line - firstBaseLine === row.current.line - firstCurrentLine);
  return {
    rows: json.rows.length,
    maxScore: json.max_score,
    currentScore: json.current_score,
    asmDifferScoreZero,
    asmDifferPairwiseExact,
    rawBytesExact: rawComparison.rawBytesExact,
    linkedTargetSha256: rawComparison.linkedTargetSha256,
    expectedTargetSha256: rawComparison.expectedTargetSha256,
    differingByteCount: rawComparison.differingByteCount,
    differingInstructionWordCount: rawComparison.differingInstructionWordCount,
    firstDifferenceOffset: rawComparison.firstDifferenceOffset,
    exact: asmDifferPairwiseExact && rawComparison.rawBytesExact,
  };
}

function targetAsmDifferMaxLines(target) {
  if (!target || !Number.isInteger(target.bytes) || target.bytes <= 0 || target.bytes % 4 !== 0) {
    fail('asm-differ target byte extent is malformed');
  }
  return target.bytes / 4;
}

function runTargetAsmDiffer(phase8, target, options) {
  const output = path.resolve(options.output);
  const proofRoot = path.join(output, 'asm-differ-proof');
  ensureDir(proofRoot);
  const shim = path.join(proofRoot, 'watchdog.py');
  fs.writeFileSync(shim, SHIM_TEXT);
  const canonicalBaserom = options.canonicalBaserom || loadCanonicalBaserom(phase8);
  const linkContext = options.linkContext || textContract.linkContext(output, canonicalBaserom);
  preparedLink.assertContext(linkContext, output);
  const linkedElf = linkContext.elf;
  const rawComparison = compareLinkedTargetBytes(target, linkedElf, canonicalBaserom);
  const ownerComparisons = targetTextOwners(target).map((owner, ownerIndex) => {
    const runRoot = path.join(proofRoot, 'target-elf-' + target.symbol + '-owner-' + ownerIndex);
    ensureDir(runRoot);
    fs.copyFileSync(shim, path.join(runRoot, 'watchdog.py'));
    fs.writeFileSync(path.join(runRoot, 'sitecustomize.py'), OBJDUMP_SHIM_TEXT);
    const chunkName = String(owner.chunkIndex).padStart(3, '0');
    // An atomic ELF has no separate continuation output section. Compare exact
    // owner intervals as binaries; these bytes were just extracted and checked
    // against the authenticated ROM, without relocation or instruction edits.
    if (target.atomicText) {
      fs.writeFileSync(path.join(runRoot,'retail-owner.bin'),rawComparison.owners[ownerIndex].expectedBytes);
      fs.writeFileSync(path.join(runRoot,'linked-owner.bin'),rawComparison.owners[ownerIndex].linkedBytes);
    }
    const settings = [
      'def apply(config, args):',
      '    config["objdump_executable"] = ' + JSON.stringify(options.objdump),
      '    config["arch"] = "mips"',
      '    config["map_format"] = "gnu"',
      '    config["show_line_numbers_default"] = False',
      '    config["baseimg"] = ' + JSON.stringify(target.atomicText ? 'retail-owner.bin' : '../../comparison/original/chunk_' + chunkName + '.o'),
      '    config["myimg"] = ' + JSON.stringify(target.atomicText ? 'linked-owner.bin' : '../../phase8.elf'),
      '    config["mapfile"] = "../../phase8.map"',
      '',
    ].join('\n');
    fs.writeFileSync(path.join(runRoot, 'diff_settings.py'), settings);
    const env = { ...process.env, PYTHONPATH: runRoot, PYTHONDONTWRITEBYTECODE: '1' };
    const result = run(options.python, [
      path.join(options.asmDifferRoot, 'diff.py'),
      ...(target.atomicText ? [hex(0),hex(owner.bytes)] : [hex(owner.row && owner.row.part ? owner.row.part.symbolByteOffset : 0),
      '-e', ownerIndex === 0 ? target.symbol : owner.symbol, '-j', owner.sectionName]),
      '--format',
      'json',
      '--algorithm',
      'difflib',
      '--no-line-numbers',
      '--max-lines',
      String(targetAsmDifferMaxLines(owner)),
    ], { cwd: runRoot, env });
    const json = parseJsonOutput(result.stdout, 'asm-differ target owner proof for ' + target.symbol + ' ' + owner.sectionName);
    const comparison = summarizeTargetComparison(
      json,
      rawComparison.owners[ownerIndex],
      'target owner comparison for ' + target.symbol + ' ' + owner.sectionName,
    );
    const jsonFile = path.join(proofRoot, target.symbol + '.owner-' + ownerIndex + '.json');
    writeJson(jsonFile, json);
    return {
      ownerIndex,
      rowIndex: owner.rowIndex,
      sectionName: owner.sectionName,
      chunkIndex: owner.chunkIndex,
      symbol: ownerIndex === 0 ? target.symbol : owner.symbol,
      logicalOffset: owner.logicalOffset,
      bytes: owner.bytes,
      ...comparison,
      outputSha256: sha256File(jsonFile),
    };
  });
  const comparison = {
    rows: ownerComparisons.reduce((sum, owner) => sum + owner.rows, 0),
    maxScore: ownerComparisons.reduce((sum, owner) => sum + owner.maxScore, 0),
    currentScore: ownerComparisons.reduce((sum, owner) => sum + owner.currentScore, 0),
    asmDifferScoreZero: ownerComparisons.every((owner) => owner.asmDifferScoreZero),
    asmDifferPairwiseExact: ownerComparisons.every((owner) => owner.asmDifferPairwiseExact),
    rawBytesExact: rawComparison.rawBytesExact,
    linkedTargetSha256: rawComparison.linkedTargetSha256,
    expectedTargetSha256: rawComparison.expectedTargetSha256,
    differingByteCount: rawComparison.differingByteCount,
    differingInstructionWordCount: rawComparison.differingInstructionWordCount,
    firstDifferenceOffset: rawComparison.firstDifferenceOffset,
    exact: ownerComparisons.every((owner) => owner.asmDifferPairwiseExact) && rawComparison.rawBytesExact,
  };
  if (options.requireExact !== false && !comparison.exact) {
    if (!comparison.asmDifferPairwiseExact) fail('asm-differ did not prove an exact decoded target match: ' + target.symbol);
    fail('asm-differ decoded rows match but raw linked-target bytes differ: ' + target.symbol);
  }
  const jsonFile = path.join(proofRoot, target.symbol + '.json');
  writeJson(jsonFile, { schemaVersion: 1, symbol: target.symbol, owners: ownerComparisons });
  if (!options.linkContext) textContract.finishLinkContext(linkContext);
  return {
    symbol: target.symbol,
    sectionName: target.sectionName,
    ...comparison,
    owners: ownerComparisons,
    outputSha256: sha256File(jsonFile),
    shimSha256: sha256File(shim),
    objdumpCompatibilityShimSha256: sha256Buffer(Buffer.from(OBJDUMP_SHIM_TEXT)),
    linkedElfSha256: linkContext.elfSha256,
  };
}

function escapeRegex(value) {
  return value.replace(/[.*+?^$\\{}()|[\]\\]/g, '\\$&');
}

function verifyEdgeMap(target, mapText) {
  if(!edgePadding(target))return;
  const view=typeof mapText==='string'?preparedLink.prepareMap(mapText):mapText;
  for(const slice of target.row.slices) {
    const block=preparedLink.mapBlock(view,slice.sectionName);
    if(!block||block.some(line=>/\*fill\*|\bfill\b/i.test(line)))fail('retained padding map fill/section');
    const records=block.map(line=>/^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+.*?\s(objects[\/][^\s(]+)/.exec(line)).filter(Boolean);
    const owner=slice.retainedPaddingId?'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o':compilationGroups.objectPath(target);
    if(records.length!==1||records[0][1]!==slice.sectionName||parseInt(records[0][2],16)!==slice.vramStart||parseInt(records[0][3],16)!==slice.bytes||records[0][4]!==owner)fail('retained padding map sole contribution');
  }
}
function verifyTargetMapOwner(target, mapText) {
  verifyEdgeMap(target,mapText);
  if (target.atomicText) return atomic.mapEvidence(target, mapText);
  const mapView = typeof mapText === 'string' ? preparedLink.prepareMap(mapText) : mapText;
  const expectedOwner = compilationGroups.objectPath(target);
  const owners = targetTextOwners(target).map((owner, ownerIndex) => {
    const block = preparedLink.mapBlock(mapView, owner.sectionName);
    if (!block) fail('target linker-map section is missing: ' + owner.sectionName);
    const contributionPattern = new RegExp('^\\s+' + escapeRegex(textContract.inputSection(target, owner.sectionName)) + '\\s+.*\\sobjects/');
    const symbolPattern = new RegExp('\\s' + escapeRegex(target.symbol) + '$');
    const contributions = block.filter((line) => contributionPattern.test(line));
    const forbiddenOwner = 'objects/assembly/chunk_' + String(owner.chunkIndex).padStart(3, '0') + '.o';
    if (contributions.length !== 1 || !contributions[0].includes(expectedOwner)
        || block.some((line) => line.includes(forbiddenOwner))) {
      fail('target linker-map owner is not the sole matching C object: ' + target.symbol + ' ' + owner.sectionName);
    }
    if (ownerIndex === 0
        && !block.some((line) => symbolPattern.test(line))) {
      fail('target linker-map symbol is missing: ' + target.symbol);
    }
    return {
      ownerIndex,
      rowIndex: owner.rowIndex,
      sectionName: owner.sectionName,
      contribution: contributions[0].trim(),
      linkedOwner: expectedOwner,
    };
  });
  const retainedAssemblySlices = targetRetainedAssemblySlices(target).map((retained) => {
    const escaped = escapeRegex(retained.sectionName);
    const block = preparedLink.mapBlock(mapView, retained.sectionName);
    if (!block) fail('retained assembly linker-map section is missing: ' + retained.sectionName);
    const contributionPattern = new RegExp('^\\s+' + escaped + '\\s+.*\\sobjects/');
    const contributions = block.filter((line) => contributionPattern.test(line));
    const expectedAssemblyOwner = 'objects/assembly/chunk_' + String(retained.chunkIndex).padStart(3, '0') + '.o';
    if (contributions.length !== 1 || !contributions[0].includes(expectedAssemblyOwner)
        || contributions[0].includes(expectedOwner)
        || block.some((line) => line.includes(expectedOwner))) {
      fail('retained assembly slice linker-map owner drift: ' + target.symbol + ' ' + retained.sectionName);
    }
    return {
      rowIndex: retained.rowIndex,
      sectionName: retained.sectionName,
      contribution: contributions[0].trim(),
      linkedOwner: expectedAssemblyOwner,
    };
  });
  return {
    contribution: owners[0].contribution,
    linkedOwner: expectedOwner,
    owners,
    retainedAssemblySlices,
  };
}

function verifyAuxiliaryMapOwner(target, auxiliary, tail, mapText, prefix = null) {
  const escaped = escapeRegex(auxiliary.outputSection);
  const lines = mapText.split(/\r?\n/);
  const heading = lines.findIndex((line) => new RegExp('^' + escaped + '\\s').test(line));
  if (heading < 0) fail('auxiliary linker-map section is missing: ' + auxiliary.outputSection);
  let end = lines.length;
  for (let index = heading + 1; index < lines.length; index += 1) {
    if (/^\.ob64\.r\d{4}(?:\.s\d+)?\s/.test(lines[index])) {
      end = index;
      break;
    }
  }
  const block = lines.slice(heading, end);
  const expectedOwner = compilationGroups.objectPath(target);
  const contributionPattern = /^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(.+)$/;
  const contributions = block.map((line) => {
    const match = contributionPattern.exec(line);
    return match ? {
      line: line.trim(),
      inputSection: match[1],
      address: Number.parseInt(match[2], 16),
      bytes: Number.parseInt(match[3], 16),
      owner: match[4],
    } : null;
  }).filter(Boolean).filter((record) => /objects[\\/]/.test(record.owner));
  const cContributions = contributions.filter((record) => (
    record.inputSection === auxiliaryInputSection(auxiliary) && record.owner.includes(expectedOwner)
  ));
  if (cContributions.length !== 1
      || cContributions[0].address !== auxiliary.vramStartNumber
      || cContributions[0].bytes !== auxiliary.bytes) {
    fail('auxiliary linker-map owner is not the accepted matching C object: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const tableStart = auxiliary.vramStartNumber;
  const tableEnd = auxiliary.vramEndNumber;
  const collisions = contributions.filter((record) => (
    record !== cContributions[0]
    && record.bytes > 0
    && record.address < tableEnd
    && record.address + record.bytes > tableStart
  ));
  if (collisions.length > 0) {
    fail('auxiliary linker-map ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  const prefixContract = auxiliaryRetainedContract(auxiliary, 'prefix');
  if (prefixContract.bytes > 0) {
    if (!prefix
        || prefix.inputSection !== prefixContract.inputSection
        || prefix.sectionType !== 'SHT_PROGBITS'
        || !sameJson(prefix.sectionFlags, ['SHF_ALLOC'])
        || prefix.alignment !== prefixContract.alignment
        || prefix.prefixBytes !== prefixContract.bytes
        || prefix.prefixSha256 !== prefixContract.sha256
        || prefix.romStart !== prefixContract.romStart
        || prefix.romEndExclusive !== prefixContract.romEndExclusive
        || prefix.vramStart !== prefixContract.vramStart
        || prefix.vramEndExclusive !== prefixContract.vramEndExclusive
        || prefix.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
        || prefix.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
      fail('auxiliary accepted assembly prefix contract drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const prefixContributions = contributions.filter((record) => (
      record.inputSection === prefix.inputSection
      && record.owner.includes(prefix.objectRelative)
    ));
    if (prefixContributions.length !== 1
        || prefixContributions[0].address !== prefixContract.vramStart
        || prefixContributions[0].bytes !== prefixContract.bytes) {
      fail('auxiliary accepted assembly prefix placement drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const prefixCollisions = contributions.filter((record) => (
      record !== prefixContributions[0]
      && record.bytes > 0
      && record.address < prefixContract.vramEndExclusive
      && record.address + record.bytes > prefixContract.vramStart
    ));
    if (prefixCollisions.length > 0) {
      fail('auxiliary preserved-prefix ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  } else if ((auxiliary.ownerFragmentIndex || 0) === 0
      && contributions.some((record) => record.inputSection === auxiliary.outputSection + '.prefix')) {
    fail('unexpected auxiliary prefix contribution: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  if (tail.tailBytes > 0) {
    if (tail.inputSection !== auxiliary.ownerTailSection
        || tail.sectionType !== 'SHT_PROGBITS'
        || !sameJson(tail.sectionFlags, ['SHF_ALLOC'])
        || tail.alignment !== auxiliary.ownerTailAlignment
        || tail.tailSha256 !== auxiliary.ownerTailSha256
        || tail.romStart !== auxiliary.ownerTailRomStartNumber
        || tail.romEndExclusive !== auxiliary.ownerTailRomEndNumber
        || tail.vramStart !== auxiliary.ownerTailVramStartNumber
        || tail.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
        || tail.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
        || tail.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
      fail('auxiliary accepted assembly tail contract drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const tailContributions = contributions.filter((record) => (
      record.inputSection === tail.inputSection
      && record.owner.includes(tail.objectRelative)
    ));
    if (tailContributions.length !== 1
        || tailContributions[0].address !== auxiliary.ownerTailVramStartNumber
        || tailContributions[0].bytes !== tail.tailBytes) {
      fail('auxiliary accepted assembly tail placement drift: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
    const tailCollisions = contributions.filter((record) => (
      record !== tailContributions[0]
      && record.bytes > 0
      && record.address < auxiliary.ownerTailVramEndNumber
      && record.address + record.bytes > auxiliary.ownerTailVramStartNumber
    ));
    if (tailCollisions.length > 0) {
      fail('auxiliary preserved-tail ownership collision: ' + target.symbol + ' ' + auxiliary.outputSection);
    }
  } else if (contributions.some((record) => record.inputSection === auxiliary.ownerTailSection)) {
    fail('unexpected auxiliary tail contribution: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  if (contributions.some((record) => ['.data', '.bss'].includes(record.inputSection))) {
    fail('forbidden conventional data section contributed to auxiliary output: ' + target.symbol + ' ' + auxiliary.outputSection);
  }
  return {
    linkedOwner: expectedOwner,
    contribution: cContributions[0].line,
    prefixOwner: prefixContract.bytes > 0 ? prefix.objectRelative : null,
    prefixContribution: prefixContract.bytes > 0
      ? contributions.find((record) => record.inputSection === prefix.inputSection && record.owner.includes(prefix.objectRelative)).line
      : null,
    tailOwner: tail.objectRelative,
    tailContribution: tail.tailBytes > 0
      ? contributions.find((record) => record.inputSection === tail.inputSection && record.owner.includes(tail.objectRelative)).line
      : null,
  };
}

function orderedAuxiliaryGroup(members) {
  return members.length > 1 || members.some(({ auxiliary }) => (
    auxiliary.preservedInteriorBefore || auxiliaryInputSection(auxiliary) !== auxiliary.outputSection
  ));
}

// Re-derived at rendering and verification; no persisted ownership certificate.
function sharedAuxiliaryContributions(members) {
  const auxiliary = members[0].auxiliary;
  const expected = [];
  const firstPrefix = auxiliaryRetainedContract(auxiliary, 'prefix');
  if (firstPrefix.bytes > 0) expected.push({ section: firstPrefix.inputSection, address: firstPrefix.vramStart,
    bytes: firstPrefix.bytes, owner: auxiliaryRetainedRelative(auxiliary.ownerChunkIndex, auxiliary.outputSection, 'prefix', 'o') });
  for (const member of members) {
    const interior = interiorRecord(member.target, member.auxiliary);
    if (interior) expected.push({ section: interior.inputSection, address: interior.vramStart,
      bytes: interior.bytes, owner: interior.objectRelative });
    expected.push({ section: auxiliaryInputSection(member.auxiliary), address: member.auxiliary.vramStartNumber,
      bytes: member.auxiliary.bytes, owner: compilationGroups.objectPath(member.target) });
  }
  const last = members[members.length - 1].auxiliary;
  const tail = auxiliaryRetainedContract(last, 'tail');
  if (tail.bytes > 0) expected.push({ section: tail.inputSection, address: tail.vramStart,
    bytes: tail.bytes, owner: auxiliaryTailRelative(last.ownerChunkIndex, last.outputSection, 'o') });
  return expected;
}

// Validate the finite language emitted by renderLinkerScript and this module.
// Arbitrary GNU ld input descriptions are not accepted: in particular a bare
// filename selects all of its sections without using a parenthesized selector.
function generatedLinkerSelectors(script) {
  const text = script.replace(/"(?:\\.|[^"\\])*"|\/\*[\s\S]*?\*\/|#[^\n]*/g,
    token => token.startsWith('"') ? token : token.replace(/[^\n]/g, ' '));
  const selectors = [];
  let depth = 0, pending = false, sections = false;
  const assignment = /^[A-Za-z_.$][A-Za-z0-9_.$]* = (?:0x[0-9A-F]{8}|\.(?: \+ 0x[0-9A-F]{8})?);$/;
  for (const raw of text.split(/\r?\n/)) {
    const line = raw.trim();
    if (!line) continue;
    if (pending) {
      if (line !== '{') fail('unsupported generated linker block');
      depth += 1; pending = false; continue;
    }
    if (line === '}') {
      if (depth === 0) fail('unbalanced generated linker block');
      depth -= 1; continue;
    }
    if (depth === 0) {
      if (!sections && line === 'SECTIONS') { sections = true; pending = true; continue; }
      if (!sections && (/^OUTPUT_FORMAT\("elf32-bigmips"\)$/.test(line)
          || /^OUTPUT_ARCH\(mips\)$/.test(line) || /^ENTRY\([A-Za-z_.$][A-Za-z0-9_.$]*\)$/.test(line))) continue;
      if (sections && assignment.test(line)) continue;
      fail('unsupported generated linker top-level statement');
    }
    if (depth === 1) {
      if (assignment.test(line)) continue;
      if (/^\.[A-Za-z_][A-Za-z0-9_.]* 0x[0-9A-F]{8}(?: \(NOLOAD\))? : AT\(0x[0-9A-F]{8}\)$/.test(line)
          || line === '/DISCARD/ :') { pending = true; continue; }
      if (line === '.bss 0 (NOLOAD) : {') { depth += 1; continue; }
      fail('unsupported generated linker output description');
    }
    if (assignment.test(line)) continue;
    const selector = /^(\*|objects\/[A-Za-z0-9_.$/\-]+)\s*\(\s*(\.[A-Za-z_][A-Za-z0-9_.]*)\s*\)$/.exec(line);
    if (!selector) fail('unsupported generated linker input description');
    selectors.push({ owner: selector[1], pattern: selector[2] });
  }
  if (!sections || depth !== 0 || pending) fail('incomplete generated linker script');
  return selectors;
}

function verifySharedAuxiliaryScript(phase8, script) {
  if (typeof script !== 'string') fail('shared auxiliary linker script is missing');
  const inputSelectors = generatedLinkerSelectors(script);
  const auxiliaryGroups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  for(const target of phase8.targets.filter(t=>edgePadding(t))){
    require('./active_targets').validateRetainedAuxiliaryComposition(target);
    for (const auxiliary of target.auxiliarySections) {
      // The full ordered block and selector census below prove these rows.
      if (orderedAuxiliaryGroup(auxiliaryGroups.get(auxiliary.ownerRowIndex))) continue;
      const owner = compilationGroups.objectPath(target), pattern = auxiliary.outputSection;
      if (!sameJson(inputSelectors.filter(s => s.pattern === pattern), [{owner, pattern}])) fail('retained auxiliary recorded selector drift');
    }
    for(const slice of target.row.slices){
      const owner=slice.retainedPaddingId?'objects/assembly/chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o':compilationGroups.objectPath(target);
      if(!sameJson(inputSelectors.filter(s=>s.pattern===slice.sectionName),[{owner,pattern:slice.sectionName}]))fail('retained padding recorded selector drift');
    }
  }
  for (const members of auxiliaryGroups.values()) {
    if (!orderedAuxiliaryGroup(members)) continue;
    const auxiliary = members[0].auxiliary;
    const name = auxiliary.outputSection;
    const stem = '__' + name.replace(/^\./, '').replace(/[^A-Za-z0-9_]/g, '_');
    const header = `  ${name} ${hex(auxiliary.ownerVramStartNumber)} : AT(${hex(auxiliary.ownerRomStartNumber)})`;
    const expected = [header, '  {', `    ${stem}_vram_start = .;`,
      `    ${auxiliary.ownerSymbol} = . + ${hex(auxiliary.ownerSymbolVram - auxiliary.ownerVramStartNumber)};`,
      ...sharedAuxiliaryContributions(members).map(record => `    ${record.owner}(${record.section})`),
      `    ${stem}_vram_end = .;`, '  }'].join('\n');
    const blocks = [...script.replace(/\r\n/g, '\n').matchAll(new RegExp(
      '^  ' + escapeRegex(name) + ' [^\\n]*\\n  \\{\\n[\\s\\S]*?^  \\}', 'gm'))];
    if (blocks.length !== 1 || blocks[0][0] !== expected) fail('shared auxiliary explicit linker selector drift: ' + name);
    const contributions = sharedAuxiliaryContributions(members);
    for (const section of new Set(contributions.map(record => record.section))) {
      if (section === '.rodata') continue;
      const selectors = inputSelectors.filter(selector => selector.pattern === section);
      const expectedSelectors = contributions.filter(record => record.section === section)
        .map(record => ({ owner: record.owner, pattern: section }));
      if (!sameJson(selectors, expectedSelectors)) {
        fail('shared auxiliary selector census drift: ' + name);
      }
    }
  }
  const allRodataExpected = [];
  for (const [, members] of [...auxiliaryGroups.entries()].sort(([a], [b]) => a - b)) {
    if (!orderedAuxiliaryGroup(members)) continue;
    for (const record of sharedAuxiliaryContributions(members)) {
      if (record.section === '.rodata') allRodataExpected.push({ owner: record.owner, pattern: '.rodata' });
    }
  }
  if (allRodataExpected.length > 0 || inputSelectors.some(selector => selector.pattern === '.rodata')) {
    const actualRodata = inputSelectors.filter(selector => selector.pattern === '.rodata');
    if (!sameJson(actualRodata, allRodataExpected)) {
      fail('shared auxiliary .rodata selector census drift');
    }
  }
}

function verifyRecordedEdgePadding(phase8, output, verification, context = null) {
  if(!phase8.targets.some(t=>edgePadding(t)))return;
  const linked=context?.elf || parseElfFile(path.join(output,'phase8.elf'));
  const rom=context?.baserom || loadCanonicalBaserom(phase8);
  const map=fs.readFileSync(path.join(output,'phase8.map'),'utf8');
  const script=fs.readFileSync(path.join(output,'linker','phase8.ld'),'utf8');
  verifySharedAuxiliaryScript(phase8,script);
  for(const target of phase8.targets.filter(t=>edgePadding(t))){
    if(physicalInterface(target)) textContract.deriveObjectEvidence(target,output);
    const name='chunk_'+String(target.chunkIndex).padStart(3,'0')+'.o';
    const fresh=verifyEdgePhysicalOwner(target,parseElfFile(path.join(output,'comparison/original',name)),parseElfFile(path.join(output,'objects/assembly',name)),
      parseElfFile(path.join(output,compilationGroups.objectPath(target))),linked,rom,edgeInterfaceSymbols(phase8));
    verifyEdgeMap(target,map);
    const recorded=verification?.targets?.filter(r=>r.symbol===target.symbol);
    if(recorded?.length!==1||!sameJson(recorded[0].physicalOwnerEvidence,fresh))fail('recorded retained padding physical proof drift');
  }
}
function verifyRecordedSharedAuxiliaryScript(phase8, output) {
  const groups = validateAuxiliaryOwnerGroups(phase8.targets, phase8.model);
  if ([...groups.values()].some(orderedAuxiliaryGroup) || phase8.targets.some(t=>edgePadding(t))) {
    verifySharedAuxiliaryScript(phase8, fs.readFileSync(path.join(output, 'linker', 'phase8.ld'), 'utf8'));
  }
}

function verifyInteriorGroupMapOwners(phase8, mapText) {
  for (const members of validateAuxiliaryOwnerGroups(phase8.targets, phase8.model).values()) {
    if (!orderedAuxiliaryGroup(members)) continue;
    const auxiliary = members[0].auxiliary;
    const expected = sharedAuxiliaryContributions(members);
    const lines = mapText.split(/\r?\n/);
    const headings = lines.map((line, index) => new RegExp(`^${escapeRegex(auxiliary.outputSection)}\\s`).test(line) ? index : -1)
      .filter((index) => index >= 0);
    if (headings.length !== 1) fail('retained interior row map heading census drift');
    const heading = new RegExp('^' + escapeRegex(auxiliary.outputSection)
      + '\\s+(?:0x)?([0-9A-Fa-f]+)\\s+(?:0x)?([0-9A-Fa-f]+)\\s').exec(lines[headings[0]]);
    if (!heading || parseInt(heading[1], 16) !== auxiliary.ownerVramStartNumber
        || parseInt(heading[2], 16) !== auxiliary.ownerSectionBytes) fail('shared auxiliary row map placement drift');
    let end = headings[0] + 1;
    while (end < lines.length && !/^(?:\.[A-Za-z0-9_.]+|\/DISCARD\/)\s/.test(lines[end])) end += 1;
    const actual = lines.slice(headings[0] + 1, end).map((line) => {
      const match = /^\s+(\.[A-Za-z0-9_.]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(?:0x)?([0-9A-Fa-f]+)\s+(.+)$/.exec(line);
      if (!match) return null;
      const owner = /^[0-9A-Fa-f]+\s+2\*\*\d+\s+elf32-bigmips\s+(\S+)\(overhead \d+ bytes\)$/.exec(match[4].trim());
      if (!owner) fail('retained interior map contribution grammar drift');
      return { section: match[1], address: parseInt(match[2], 16), bytes: parseInt(match[3], 16),
        owner: owner[1].replace(/\\/g, '/') };
    }).filter(Boolean);
    if (!isDeepStrictEqual(actual, expected)) fail('retained interior row map has missing, duplicate, reordered or contradictory owners');
  }
}

function verifyObjectManifest(output, phase8, sourceProofs = null) {
  const manifestFile = path.join(output, 'objects', 'manifest.json');
  if (!fs.existsSync(manifestFile)) fail('Phase 8 object manifest is missing');
  const manifest = readJson(manifestFile);
  const memberObjects = compilationGroups.manifestMembers(manifest.linkedObjects, phase8);
  const proofScope = verifiedSourceProofs.get(sourceProofs);
  if (sourceProofs && (!proofScope || proofScope.phase8 !== phase8 || proofScope.output !== path.resolve(output))) fail('manifest source proof scope is foreign');
  for (const target of proofScope ? [] : phase8.targets) {
    const record = memberObjects.find((entry) => entry.targetSymbol === target.symbol && entry.ownerKind === 'matching-c-target');
    textContract.validateRecords(record, textContract.recordsForTarget(target, output), 'manifest');
  }
  const expectedPruned = new Set([...targetsByChunk(phase8).keys()]);
  if (manifest.schemaVersion !== 5
      || !Array.isArray(manifest.linkedObjects)
      || !Array.isArray(manifest.comparisonObjects)
      || !Array.isArray(manifest.targets)
      || !sameJson(manifest.targets, phase8.targets.map((target) => target.symbol))) {
    fail('Phase 8 object manifest schema drift');
  }
  for (const record of [...manifest.linkedObjects, ...manifest.comparisonObjects]) {
    const file = resolveRelative(output, record.path, 'Phase 8 manifest object');
    if (!fs.existsSync(file) || fs.statSync(file).size !== record.bytes || sha256File(file) !== record.sha256) {
      fail('Phase 8 object identity drift: ' + record.path);
    }
  }
  const cOwners = memberObjects.filter((record) => record.ownerKind === 'matching-c-target');
  const prunedOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-chunk-with-targets-removed');
  const auxiliaryPrefixOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-prefix');
  const auxiliaryTailOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-tail');
  const auxiliaryInteriorOwners = manifest.linkedObjects.filter((record) => record.ownerKind === 'accepted-assembly-auxiliary-interior');
  const expectedInteriors = interiorRecords(phase8.targets);
  if (auxiliaryInteriorOwners.length !== expectedInteriors.length) fail('retained interior manifest census drift');
  for (const expected of expectedInteriors) {
    const matches = auxiliaryInteriorOwners.filter((record) => record.targetSymbol === expected.symbol
      && record.retainedInterior?.outputSection === expected.outputSection);
    if (matches.length !== 1 || matches[0].path !== expected.objectRelative
        || manifest.linkedObjects.filter((record) => record.path === expected.objectRelative).length !== 1
        || !Object.entries(expected).every(([key, value]) => isDeepStrictEqual(matches[0].retainedInterior[key], value))
        || matches[0].retainedInterior.objectSha256 !== matches[0].sha256
        || matches[0].retainedInterior.binarySha256 !== expected.sha256) fail('retained interior manifest identity drift');
  }
  const expectedAuxiliaryPrefixes = phase8.targets.flatMap((target) => (
    target.auxiliarySections.filter((auxiliary) => (auxiliary.ownerPrefixBytes || 0) > 0)
  ));
  const expectedAuxiliaryTails = phase8.targets.flatMap((target) => (
    target.auxiliarySections.filter((auxiliary) => auxiliary.ownerTailBytes > 0)
  ));
  if (cOwners.length !== phase8.targets.length
      || prunedOwners.length !== expectedPruned.size
      || auxiliaryPrefixOwners.length !== expectedAuxiliaryPrefixes.length
      || auxiliaryTailOwners.length !== expectedAuxiliaryTails.length
      || manifest.comparisonObjects.length !== expectedPruned.size) {
    fail('Phase 8 target ownership census drift');
  }
  for (const target of phase8.targets) {
    const cOwner = cOwners.find((record) => record.targetSymbol === target.symbol);
    const expectedSourceObjectPrefixes = target.auxiliarySections
      .filter((auxiliary) => auxiliary.sourceObjectPrefix)
      .map((auxiliary) => ({
        outputSection: auxiliary.outputSection,
        sourceObject: compilationGroups.objectPath(target, '.source-object.o'),
        sourceObjectSha256: sha256File(path.join(output, compilationGroups.objectPath(target, '.source-object.o'))),
        linkedObject: compilationGroups.objectPath(target),
        linkedObjectSha256: sha256File(path.join(output, compilationGroups.objectPath(target))),
        ...projectAuxiliarySourceObjectPrefix(auxiliary),
      }));
    if (!cOwner || cOwner.targetSection !== target.sectionName
        || !sameJson(cOwner.targetSections, targetTextOwners(target).map((owner) => owner.sectionName))
        || !sameJson(cOwner.ownerRows, targetTextOwners(target).map((owner) => owner.rowIndex))
        || !sameJson(cOwner.auxiliarySections, target.auxiliarySections.map((auxiliary) => auxiliary.outputSection))
        || (expectedSourceObjectPrefixes.length === 0
          ? Object.prototype.hasOwnProperty.call(cOwner, 'auxiliarySourceObjectPrefixes')
          : !sameJson(cOwner.auxiliarySourceObjectPrefixes, expectedSourceObjectPrefixes))) {
      fail('Phase 8 matching C object ownership manifest drift: ' + target.symbol);
    }
    for (const auxiliary of target.auxiliarySections.filter((record) => (record.ownerPrefixBytes || 0) > 0)) {
      const prefixOwner = auxiliaryPrefixOwners.find((record) => (
        record.targetSymbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!prefixOwner
          || prefixOwner.inputSection !== auxiliary.ownerPrefixSection
          || prefixOwner.sectionType !== 'SHT_PROGBITS'
          || !sameJson(prefixOwner.sectionFlags, ['SHF_ALLOC'])
          || prefixOwner.alignment !== auxiliary.ownerPrefixAlignment
          || prefixOwner.prefixBytes !== auxiliary.ownerPrefixBytes
          || prefixOwner.prefixSha256 !== auxiliary.ownerPrefixSha256
          || prefixOwner.romStart !== auxiliary.ownerPrefixRomStartNumber
          || prefixOwner.romEndExclusive !== auxiliary.ownerPrefixRomEndNumber
          || prefixOwner.vramStart !== auxiliary.ownerPrefixVramStartNumber
          || prefixOwner.vramEndExclusive !== auxiliary.ownerPrefixVramEndNumber
          || prefixOwner.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || prefixOwner.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
        fail('Phase 8 auxiliary prefix ownership manifest drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
    for (const auxiliary of target.auxiliarySections.filter((record) => record.ownerTailBytes > 0)) {
      const tailOwner = auxiliaryTailOwners.find((record) => (
        record.targetSymbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!tailOwner
          || tailOwner.inputSection !== auxiliary.ownerTailSection
          || tailOwner.sectionType !== 'SHT_PROGBITS'
          || !sameJson(tailOwner.sectionFlags, ['SHF_ALLOC'])
          || tailOwner.alignment !== auxiliary.ownerTailAlignment
          || tailOwner.tailBytes !== auxiliary.ownerTailBytes
          || tailOwner.tailSha256 !== auxiliary.ownerTailSha256
          || tailOwner.romStart !== auxiliary.ownerTailRomStartNumber
          || tailOwner.romEndExclusive !== auxiliary.ownerTailRomEndNumber
          || tailOwner.vramStart !== auxiliary.ownerTailVramStartNumber
          || tailOwner.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
          || tailOwner.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || tailOwner.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256) {
        fail('Phase 8 auxiliary tail ownership manifest drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
    }
  }
  return { manifest, bytes: fs.statSync(manifestFile).size, sha256: sha256File(manifestFile) };
}

function phase8VerificationModel(phase8) {
  const replacedRows = new Set(phase8.targets.flatMap((target) => (
    targetTextOwners(target).map((owner) => owner.rowIndex)
  )));
  const mixedRows = new Set(phase8.targets.flatMap((target) => (
    targetRetainedAssemblySlices(target).map((slice) => slice.rowIndex)
  )));
  return {
    ...phase8.model,
    rows: phase8.model.rows.map((row) => {
      if (!replacedRows.has(row.index)) return row;
      return {
        ...row,
        inputKind: mixedRows.has(row.index) ? 'mixed-matching-c-and-assembly' : 'matching-c',
      };
    }),
  };
}

function verifyPhase8Output(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => compilationGroups.withProducerEvidence(() => verifyPhase8OutputProfiled(phase8, options)));
}
async function verifyPhase8OutputAsync(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => compilationGroups.withProducerEvidence(async () => {
    const sourcePolicyPromise = options.sourcePolicy
      ? Promise.resolve(options.sourcePolicy)
      : measureAsync(options.profile, 'verify-classification', () => (
        classifyTargetSourcesAsync(phase8.targets, { profile: options.profile })
      ));
    sourcePolicyPromise.catch(() => {});
    let prelude;
    try {
      prelude = prepareVerifyPhase8Prelude(phase8, options);
    } catch (error) {
      await sourcePolicyPromise.catch(() => {});
      throw error;
    }
    const sourcePolicy = await sourcePolicyPromise;
    const sourceObjectEvidence = await measureAsync(options.profile, 'verify-source-object-proofs', () => verifySourceObjectProofsAsync(phase8, {
      output: prelude.output,
      linkedElf: prelude.elf,
      canonicalBaserom: prelude.canonicalBaserom,
      linkContext: prelude.textLinkContext,
      profile: options.profile,
      sourcePolicy,
      workerCount: options.workerCount,
      forceWorkers: options.forceWorkers,
      reverseShardOrder: options.reverseShardOrder,
    }));
    return require('./current_workflow').withCanonicalRoot(prelude.output, () => (
      finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence)
    ));
  }));
}
// Bind the actual linked file payload to the extracted image. Hashing an image
// alone cannot establish which ELF supplied it. Existing owner checks remain.
function verifyElfRomBinding(model, elf, rom) {
  if (!Buffer.isBuffer(rom) || rom.length !== model.config.rom.bytes) fail('ELF/ROM image size drift');
  let end = 0;
  const elfIdx = getElfIndex(elf);
  const slices = [...model.slices].sort((a, b) => a.romStart - b.romStart);
  if (elf.programHeaders.filter(header => header.type === 1 && header.fileSize > 0).length !== slices.length) fail('ELF/ROM unexpected load payload');
  for (const slice of slices) {
    if (slice.romStart !== end || !Number.isSafeInteger(slice.bytes) || slice.bytes <= 0) fail('ELF/ROM coverage gap or overlap');
    const sections = elfIdx.sectionsByName.get(slice.sectionName) || [];
    const loads = (elfIdx.loadHeadersByPaddr.get(slice.romStart) || []).filter(header => header.vaddr === slice.vramStart
      && header.fileSize === slice.bytes && header.memorySize === slice.bytes);
    if (sections.length !== 1 || loads.length !== 1) fail('ELF/ROM slice mapping is ambiguous');
    const section = sections[0], load = loads[0];
    if (section.type !== 1 || section.size !== slice.bytes || section.address !== slice.vramStart
        || !(section.flags & 2) || Boolean(section.flags & 4) !== Boolean(slice.executable) || load.flags !== (slice.executable ? 5 : 4)
        || section.offset !== load.offset || section.offset < 0 || section.offset + section.size > elf.buffer.length
        || !elf.buffer.subarray(section.offset, section.offset + section.size).equals(rom.subarray(end, end + slice.bytes))) {
      fail('ELF/ROM payload differs: ' + slice.sectionName);
    }
    end += slice.bytes;
  }
  if (end !== rom.length) fail('ELF/ROM coverage is incomplete');
  return { schemaVersion: 1, status: 'pass', bytes: end, slices: slices.length };
}
function createChunkElfCache() {
  const entries = new Map();
  return {
    entries,
    parse(filePath) {
      const fullPath = path.resolve(filePath);
      const cached = entries.get(fullPath);
      if (cached) return cached.elf;
      const buffer = fs.readFileSync(fullPath);
      const sha256 = sha256Buffer(buffer);
      const elf = parseElf32BigEndian(buffer);
      entries.set(fullPath, { fullPath, elf, bytes: buffer.length, sha256 });
      return elf;
    },
    verifyFresh() {
      for (const entry of entries.values()) {
        const current = fs.readFileSync(entry.fullPath);
        if (current.length !== entry.bytes || sha256Buffer(current) !== entry.sha256) {
          fail('cached chunk ELF changed during verification: ' + entry.fullPath);
        }
      }
      return entries.size;
    },
  };
}

function prepareVerifyPhase8Prelude(phase8, options) {
  const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
  const output = path.resolve(options.output);
  const files = {
    elf: path.join(output, 'phase8.elf'),
    map: path.join(output, 'phase8.map'),
    rom: path.join(output, 'phase8.us_rev0.z64'),
    layout: path.join(output, 'layout.json'),
    elfReport: path.join(output, 'phase8.elf-report.json'),
  };
  for (const file of Object.values(files)) if (!fs.existsSync(file)) fail('Phase 8 output is missing: ' + file);

  const canonicalBaserom = loadCanonicalBaserom(phase8);
  const textLinkContext = measure('verify-prepare-linked-view', () => textContract.linkContext(output, canonicalBaserom));
  const elf = textLinkContext.elf;
  const verificationModel = phase8VerificationModel(phase8);
  const outputModel = atomic.outputModel(verificationModel, phase8.targets);
  const elfResult = verifyElfAgainstModel(outputModel, elf);
  const mapText = textLinkContext.mapText;
  verifyRecordedSharedAuxiliaryScript(phase8, output);
  verifyInteriorGroupMapOwners(phase8, mapText);
  const mapResult = verifyMap(outputModel, mapText);
  const romBytes = fs.readFileSync(files.rom);
  if (!romBytes.equals(canonicalBaserom)) fail('complete ROM bytes differ from canonical baserom');
  const elfRomBinding = measure('verify-elf-rom-binding', () => verifyElfRomBinding(outputModel, elf, romBytes));
  const romResult = measure('verify-rom', () => verifyRom(phase8.model, romBytes));
  return { output, files, canonicalBaserom, textLinkContext, elf, outputModel, elfResult, mapText, mapResult, elfRomBinding, romResult };
}

function verifyPhase8OutputProfiled(phase8, options) {
  return require('./current_workflow').withCanonicalRoot(path.resolve(options.output), () => {
    const prelude = prepareVerifyPhase8Prelude(phase8, options);
    const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
    const sourceObjectEvidence = measure('verify-source-object-proofs', () => verifySourceObjectProofs(phase8, {
      output: prelude.output,
      linkedElf: prelude.elf,
      canonicalBaserom: prelude.canonicalBaserom,
      linkContext: prelude.textLinkContext,
      profile: options.profile,
      sourcePolicy: options.sourcePolicy,
    }));
    return finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence);
  });
}

function finishVerifyPhase8Output(phase8, options, prelude, sourceObjectEvidence) {
  const { output, files, canonicalBaserom, textLinkContext, elf, outputModel, elfResult, mapText, mapResult, elfRomBinding, romResult } = prelude;
  const chunkElfCache = createChunkElfCache();
  const measure = options.profile ? options.profile.measure : (_name, callback) => callback();
  const replacements = options.replacements || new Map([...targetsByChunk(phase8).entries()].map(([chunkIndex, chunkTargets]) => [chunkIndex, {
    linkedChunkRelative: 'objects/assembly/chunk_' + String(chunkIndex).padStart(3, '0') + '.o',
    fallbackRelative: 'comparison/original/chunk_' + String(chunkIndex).padStart(3, '0') + '.o',
    auxiliaryInteriors: interiorRecords(chunkTargets).filter((record) => {
      const target = chunkTargets.find((candidate) => candidate.symbol === record.symbol);
      return target.auxiliarySections.find((auxiliary) => auxiliary.outputSection === record.outputSection).ownerChunkIndex === chunkIndex;
    }),
    auxiliaryPrefixes: chunkTargets.flatMap((target) => target.auxiliarySections
      .filter((auxiliary) => auxiliary.ownerChunkIndex === chunkIndex)
      .map((auxiliary) => {
        const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
        return {
          symbol: target.symbol,
          outputSection: auxiliary.outputSection,
          inputSection: prefix.inputSection,
          sectionType: 'SHT_PROGBITS',
          sectionFlags: ['SHF_ALLOC'],
          alignment: prefix.alignment,
          prefixBytes: prefix.bytes,
          prefixSha256: prefix.sha256,
          romStart: prefix.romStart,
          romEndExclusive: prefix.romEndExclusive,
          vramStart: prefix.vramStart,
          vramEndExclusive: prefix.vramEndExclusive,
          ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
          ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
          binaryRelative: prefix.bytes > 0
            ? auxiliaryRetainedRelative(chunkIndex, auxiliary.outputSection, 'prefix', 'bin')
            : null,
          objectRelative: prefix.bytes > 0
            ? auxiliaryRetainedRelative(chunkIndex, auxiliary.outputSection, 'prefix', 'o')
            : null,
        };
      })),
    auxiliaryTails: chunkTargets.flatMap((target) => target.auxiliarySections
      .filter((auxiliary) => auxiliary.ownerChunkIndex === chunkIndex)
      .map((auxiliary) => ({
      symbol: target.symbol,
      outputSection: auxiliary.outputSection,
      inputSection: auxiliary.ownerTailSection,
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: auxiliary.ownerTailAlignment,
      tableBytes: auxiliary.bytes,
      entryBytes: auxiliary.entryBytes,
      trailingPaddingBytes: auxiliary.trailingPaddingBytes,
      trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
      tailBytes: auxiliary.ownerTailBytes,
      tailSha256: auxiliary.ownerTailSha256,
      romStart: auxiliary.ownerTailRomStartNumber,
      romEndExclusive: auxiliary.ownerTailRomEndNumber,
      vramStart: auxiliary.ownerTailVramStartNumber,
      vramEndExclusive: auxiliary.ownerTailVramEndNumber,
      ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
      ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
      binaryRelative: auxiliary.ownerTailBytes > 0
        ? auxiliaryTailRelative(chunkIndex, auxiliary.outputSection, 'bin')
        : null,
      objectRelative: auxiliary.ownerTailBytes > 0
        ? auxiliaryTailRelative(chunkIndex, auxiliary.outputSection, 'o')
        : null,
    }))),
  }]));
  const targetResults = [];
  const proofScope = verifiedSourceProofs.get(sourceObjectEvidence);
  if (!proofScope || proofScope.phase8 !== phase8 || proofScope.output !== output) fail('verified source proof scope missing');
  for (const target of phase8.targets) {
    const representation = proofScope.representations.get(target.symbol);
    const cObject = path.join(output, compilationGroups.objectPath(target));
    const ownerFiles = targetTextOwners(target).map((owner) => {
      const replacement = replacements.get(owner.chunkIndex);
      if (!replacement) fail('Phase 8 target replacement chunk is missing: ' + target.symbol + ' ' + owner.sectionName);
      return {
        owner,
        replacement,
        prunedObject: path.join(output, 'objects', 'assembly', 'chunk_' + String(owner.chunkIndex).padStart(3, '0') + '.o'),
        fallbackObject: path.join(output, replacement.fallbackRelative),
      };
    });
    for (const file of [cObject, ...ownerFiles.flatMap((record) => [record.prunedObject, record.fallbackObject])]) {
      if (!fs.existsSync(file)) fail('Phase 8 target output is missing: ' + file);
    }

    const mapOwner = verifyTargetMapOwner(target, textLinkContext.mapView);
    const rawComparison = compareLinkedTargetBytes(target, elf, canonicalBaserom);
    if (!rawComparison.rawBytesExact) fail('linked target bytes differ from the accepted ROM reference: ' + target.symbol);
    const linkedText = rawComparison.linkedBytes;
    const elfIdx = getElfIndex(elf);
    const linkedTextFunctions = verifyCompilerTextFunctions(
      elf,
      target,
      (elfIdx.sectionsByName.get(target.sectionName) || [])[0],
      true,
    );
    const linkedSymbols = (elfIdx.symbolsByName.get(target.symbol) || []).filter((symbol) => symbol.sectionIndex !== 0);
    if (linkedSymbols.length !== 1
        || linkedSymbols[0].value !== target.vramStartNumber
        || linkedSymbols[0].size !== primaryCompilerFunctionBytes(target)
        || linkedSymbols[0].binding !== 1 || linkedSymbols[0].symbolType !== 2
        || !elf.sections[linkedSymbols[0].sectionIndex]
        || elf.sections[linkedSymbols[0].sectionIndex].name !== target.sectionName) {
      fail('linked target symbol placement drift: ' + target.symbol);
    }
    for (const owner of (target.atomicText ? [] : targetTextOwners(target).slice(1))) {
      const boundarySymbols = elfIdx.symbolsByName.get(owner.symbol) || [];
      if (boundarySymbols.length !== 1
          || boundarySymbols[0].value !== owner.vramStartNumber
          || boundarySymbols[0].size !== 0
          || boundarySymbols[0].binding !== 1 || boundarySymbols[0].symbolType !== 2
          || !elf.sections[boundarySymbols[0].sectionIndex]
          || elf.sections[boundarySymbols[0].sectionIndex].name !== owner.sectionName) {
        fail('linked target preserved boundary symbol drift: ' + target.symbol + ' ' + owner.symbol);
      }
    }

    const cElf = parseElfFile(cObject);
    const sourceObjectElf = parseElfFile(path.join(output, compilationGroups.objectPath(target, '.source-object.o')));
    const cSection = cElf.sections.find((section) => section.name === textContract.inputSection(target, target.sectionName));
    if (!cSection) fail('recorded C object target section is missing: ' + target.symbol);
    verifyCompilerTextFunctions(cElf, target, cSection);
    const ownerResults = ownerFiles.map((record, ownerIndex) => {
      const { owner } = record;
      const cSections = cElf.sections.filter((section) => section.name === textContract.inputSection(target, target.atomicText ? target.sectionName : owner.sectionName));
      if (cSections.length !== 1 || cSections[0].size !== (target.atomicText ? target.bytes : owner.bytes)) {
        fail('recorded C object target section shape drift: ' + target.symbol + ' ' + owner.sectionName);
      }
      const fallbackElf = chunkElfCache.parse(record.fallbackObject);
      const fallbackSections = fallbackElf.sections.filter((section) => section.name === owner.sectionName);
      if (fallbackSections.length !== 1 || fallbackSections[0].size !== owner.bytes
          || !Buffer.from(elfSectionBytes(fallbackElf, fallbackSections[0])).equals(rawComparison.owners[ownerIndex].linkedBytes)) {
        fail('original assembly comparison bytes drift: ' + target.symbol + ' ' + owner.sectionName);
      }
      const prunedElf = chunkElfCache.parse(record.prunedObject);
      if (prunedElf.sections.some((section) => section.name === owner.sectionName)
          || ((!edgePadding(target) || target.symbol === owner.symbol || Boolean(physicalInterface(target))) && prunedElf.symbols.some((symbol) => symbol.name === owner.symbol))) {
        fail('original assembly fallback remains a linked target owner: ' + target.symbol + ' ' + owner.sectionName);
      }
      return {
        ownerIndex,
        rowIndex: owner.rowIndex,
        primaryId: owner.primaryId,
        chunkIndex: owner.chunkIndex,
        sectionName: owner.sectionName,
        logicalOffset: owner.logicalOffset,
        bytes: owner.bytes,
        romStart: owner.romStartNumber,
        romEndExclusive: owner.romEndNumber,
        vramStart: owner.vramStartNumber,
        vramEndExclusive: owner.vramEndNumber,
        originalAssemblyFallback: owner.originalAssembly,
        fallbackObject: record.replacement.fallbackRelative,
        linkedSha256: rawComparison.owners[ownerIndex].linkedSha256,
        expectedSha256: rawComparison.owners[ownerIndex].expectedSha256,
        rawBytesExact: rawComparison.owners[ownerIndex].rawBytesExact,
        mapContribution: mapOwner.owners[ownerIndex].contribution,
      };
    });
    const retainedAssemblyResults = targetRetainedAssemblySlices(target).map((retained) => {
      const replacement = replacements.get(retained.chunkIndex);
      if (!replacement) fail('retained assembly slice replacement is missing: ' + target.symbol + ' ' + retained.sectionName);
      const fallbackElf = chunkElfCache.parse(path.join(output, replacement.fallbackRelative));
      const prunedElf = chunkElfCache.parse(path.join(output, replacement.linkedChunkRelative));
      const fallbackSections = fallbackElf.sections.filter((section) => section.name === retained.sectionName);
      const prunedSections = prunedElf.sections.filter((section) => section.name === retained.sectionName);
      const linkedSections = elf.sections.filter((section) => section.name === retained.sectionName);
      const cSections = cElf.sections.filter((section) => section.name === retained.sectionName);
      if (fallbackSections.length !== 1 || prunedSections.length !== 1
          || linkedSections.length !== 1 || cSections.length !== 0
          || fallbackSections[0].type !== 1 || fallbackSections[0].flags !== (retained.executable ? 6 : 2)
          || prunedSections[0].type !== 1 || prunedSections[0].flags !== (retained.executable ? 6 : 2)
          || fallbackSections[0].size !== retained.bytes || prunedSections[0].size !== retained.bytes) {
        fail('retained assembly slice object ownership drift: ' + target.symbol + ' ' + retained.sectionName);
      }
      const fallbackBytes = Buffer.from(elfSectionBytes(fallbackElf, fallbackSections[0]));
      const prunedBytes = Buffer.from(elfSectionBytes(prunedElf, prunedSections[0]));
      const linkedBytes = Buffer.from(elfSectionBytes(elf, linkedSections[0]));
      const expectedBytes = Buffer.from(canonicalBaserom.subarray(retained.romStartNumber, retained.romEndNumber));
      const expectedSha256 = sha256Buffer(expectedBytes);
      const mapRecord = mapOwner.retainedAssemblySlices.find((record) => (
        record.rowIndex === retained.rowIndex && record.sectionName === retained.sectionName
      ));
      if (!fallbackBytes.equals(prunedBytes)
          || !prunedBytes.equals(expectedBytes)
          || !linkedBytes.equals(expectedBytes)
          || !mapRecord
          || mapRecord.linkedOwner !== replacement.linkedChunkRelative) {
        fail('retained assembly slice bytes or linked ownership drift: ' + target.symbol + ' ' + retained.sectionName);
      }
      return {
        rowIndex: retained.rowIndex,
        primaryId: retained.primaryId,
        chunkIndex: retained.chunkIndex,
        sectionName: retained.sectionName,
        romStart: retained.romStartNumber,
        romEndExclusive: retained.romEndNumber,
        vramStart: retained.vramStartNumber,
        vramEndExclusive: retained.vramEndNumber,
        bytes: retained.bytes,
        executable: retained.executable,
        ...(retained.retainedPaddingId ? { retainedPaddingId: retained.retainedPaddingId } : {}),
        originalAssembly: retained.originalAssembly,
        originalAssemblySha256: retained.originalAssemblySha256,
        linkedOwner: mapRecord.linkedOwner,
        mapContribution: mapRecord.contribution,
        fallbackObject: replacement.fallbackRelative,
        linkedSha256: sha256Buffer(linkedBytes),
        expectedSha256,
        rawBytesExact: true,
      };
    });
    const relocations = relocationRecords(cElf, target);
    if (!sameJson(relocations, target.expectedRelocations)) fail('recorded C object relocation drift: ' + target.symbol);
    const auxiliaryResults = [];
    for (const auxiliary of target.auxiliarySections) {
      const auxiliaryReplacement = replacements.get(auxiliary.ownerChunkIndex);
      if (!auxiliaryReplacement) fail('auxiliary replacement chunk is missing: ' + target.symbol + ' ' + auxiliary.outputSection);
      const fallbackElf = chunkElfCache.parse(path.join(output, auxiliaryReplacement.fallbackRelative));
      const prunedElf = chunkElfCache.parse(path.join(
        output,
        'objects',
        'assembly',
        'chunk_' + String(auxiliary.ownerChunkIndex).padStart(3, '0') + '.o',
      ));
      const tail = auxiliaryReplacement.auxiliaryTails.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      const prefix = auxiliaryReplacement.auxiliaryPrefixes.find((record) => (
        record.symbol === target.symbol && record.outputSection === auxiliary.outputSection
      ));
      if (!prefix || !tail) fail('auxiliary retained-fragment record is missing: ' + target.symbol + ' ' + auxiliary.outputSection);
      const linkedComparison = compareLinkedAuxiliaryBytes(target, auxiliary, elf, canonicalBaserom);
      if (!linkedComparison.rawBytesExact
          || linkedComparison.linkedSha256 !== auxiliary.expectedLinkedSha256
          || linkedComparison.expectedSha256 !== auxiliary.expectedLinkedSha256) {
        fail('linked auxiliary bytes differ from the accepted ROM reference: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const auxiliaryMapOwner = verifyAuxiliaryMapOwner(target, auxiliary, tail, mapText, prefix);
      const retainedInteriorBefore = verifyInteriorArtifacts(target, auxiliary, output, canonicalBaserom, elf);
      const recordedInteriors = auxiliaryReplacement.auxiliaryInteriors || [];
      const expectedInterior = interiorRecord(target, auxiliary);
      const matches = recordedInteriors.filter((record) => record.symbol === target.symbol && record.outputSection === auxiliary.outputSection);
      if (matches.length !== (expectedInterior ? 1 : 0) || (expectedInterior
          && !Object.entries(expectedInterior).every(([key, value]) => isDeepStrictEqual(matches[0][key], value)))) {
        fail('retained interior replacement record drift');
      }
      const sourceAuxiliaryEvidence = verifyAuxiliarySourceObjectSection(
        sourceObjectElf,
        target,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified source object',
      );
      const cAuxiliaryEvidence = verifyAuxiliaryLinkedObjectSection(
        cElf,
        target,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified C object',
      );
      const cAuxiliaryBytes = cAuxiliaryEvidence.bytes;
      const auxiliaryRelocations = cAuxiliaryEvidence.relocations;
      const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
        cAuxiliaryBytes,
        auxiliaryRelocations,
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified C object',
        linkedComparison.linkedBytes,
      );
      if (!cAuxiliaryBytes.equals(sourceAuxiliaryEvidence.selectedBytes)
          || !sameJson(auxiliaryRelocations, sourceAuxiliaryEvidence.relocations)) {
        fail('recorded C object auxiliary evidence drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const fallbackAuxiliarySections = fallbackElf.sections.filter((section) => section.name === auxiliary.outputSection);
      const fallbackOffset = auxiliary.romStartNumber - auxiliary.ownerRomStartNumber;
      if (fallbackAuxiliarySections.length !== 1
          || fallbackAuxiliarySections[0].size !== auxiliary.ownerSectionBytes
          || sha256Buffer(Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0])).subarray(
            fallbackOffset,
            fallbackOffset + auxiliary.bytes,
          )) !== auxiliary.expectedLinkedSha256) {
        fail('original assembly auxiliary comparison bytes drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      verifyAuxiliaryPaddingBytes(
        Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0])).subarray(
          fallbackOffset,
          fallbackOffset + auxiliary.bytes,
        ),
        auxiliary,
        target.symbol + ' ' + auxiliary.outputSection + ' verified fallback bytes',
      );
      if (prunedElf.sections.some((section) => section.name === auxiliary.outputSection)) {
        fail('original assembly auxiliary table remains a linked owner: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      const fallbackOwnerBytes = Buffer.from(elfSectionBytes(fallbackElf, fallbackAuxiliarySections[0]));
      const prefixContract = auxiliaryRetainedContract(auxiliary, 'prefix');
      const prefixOffset = prefixContract.romStart - auxiliary.ownerRomStartNumber;
      const expectedPrefixBytes = Buffer.from(fallbackOwnerBytes.subarray(
        prefixOffset,
        prefixOffset + prefixContract.bytes,
      ));
      if (prefix.prefixBytes !== expectedPrefixBytes.length
          || sha256Buffer(expectedPrefixBytes) !== prefixContract.sha256) {
        fail('accepted assembly auxiliary prefix size or bytes drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      let prefixBinarySha256 = null;
      let prefixObjectSha256 = null;
      if (prefix.prefixBytes > 0) {
        const prefixBinary = resolveRelative(output, prefix.binaryRelative, 'auxiliary preserved-prefix binary');
        const prefixObject = resolveRelative(output, prefix.objectRelative, 'auxiliary preserved-prefix object');
        if (!fs.existsSync(prefixBinary) || !fs.existsSync(prefixObject)) {
          fail('auxiliary preserved-prefix artifact is missing: ' + target.symbol);
        }
        const prefixBinaryBytes = fs.readFileSync(prefixBinary);
        prefixBinarySha256 = sha256Buffer(prefixBinaryBytes);
        prefixObjectSha256 = sha256File(prefixObject);
        if (!prefixBinaryBytes.equals(expectedPrefixBytes)
            || (prefix.binarySha256 && prefixBinarySha256 !== prefix.binarySha256)
            || (prefix.objectSha256 && prefixObjectSha256 !== prefix.objectSha256)) {
          fail('auxiliary preserved-prefix artifact identity drift: ' + target.symbol);
        }
        validateAuxiliaryPrefixObject(parseElfFile(prefixObject), auxiliary, expectedPrefixBytes);
      }
      const tailOffset = auxiliary.ownerTailRomStartNumber - auxiliary.ownerRomStartNumber;
      const expectedTailBytes = Buffer.from(fallbackOwnerBytes.subarray(
        tailOffset,
        tailOffset + auxiliary.ownerTailBytes,
      ));
      if (tail.tailBytes !== expectedTailBytes.length) {
        fail('accepted assembly auxiliary tail size drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      if (tail.tailBytes > 0) {
        const tailObject = resolveRelative(output, tail.objectRelative, 'auxiliary preserved-tail object');
        if (!fs.existsSync(tailObject)) fail('auxiliary preserved-tail object is missing: ' + target.symbol);
        const tailElf = parseElfFile(tailObject);
        validateAuxiliaryTailObject(tailElf, auxiliary, expectedTailBytes);
      }
      auxiliaryResults.push({
        retainedInteriorBefore,
        kind: auxiliary.kind,
        compilerSection: auxiliary.compilerSection,
        ...(compilerOccurrences === null ? {} : { compilerOccurrences }),
        outputSection: auxiliary.outputSection,
        romStart: auxiliary.romStartNumber,
        romEndExclusive: auxiliary.romEndNumber,
        vramStart: auxiliary.vramStartNumber,
        vramEndExclusive: auxiliary.vramEndNumber,
        bytes: auxiliary.bytes,
        entryBytes: auxiliary.entryBytes,
        trailingPaddingBytes: auxiliary.trailingPaddingBytes,
        trailingPaddingSha256: auxiliary.expectedTrailingPaddingSha256,
        alignment: auxiliary.alignment,
        objectSha256: auxiliary.expectedObjectSha256,
        ...(sourceAuxiliaryEvidence.sourceObjectPrefix === null ? {} : {
          sourceObjectPrefix: sourceAuxiliaryEvidence.sourceObjectPrefix,
        }),
        linkedSha256: linkedComparison.linkedSha256,
        expectedLinkedSha256: auxiliary.expectedLinkedSha256,
        rawBytesExact: linkedComparison.rawBytesExact,
        ownerRowIndex: auxiliary.ownerRowIndex,
        linkedOwner: auxiliaryMapOwner.linkedOwner,
        mapContribution: auxiliaryMapOwner.contribution,
        acceptedAssemblyPrefixBytes: prefix.prefixBytes,
        acceptedAssemblyPrefixInputSection: prefix.inputSection,
        acceptedAssemblyPrefixSha256: prefix.prefixSha256,
        acceptedAssemblyPrefixRomStart: prefix.romStart,
        acceptedAssemblyPrefixRomEndExclusive: prefix.romEndExclusive,
        acceptedAssemblyPrefixVramStart: prefix.vramStart,
        acceptedAssemblyPrefixVramEndExclusive: prefix.vramEndExclusive,
        acceptedAssemblyPrefixOwner: auxiliaryMapOwner.prefixOwner,
        acceptedAssemblyPrefixMapContribution: auxiliaryMapOwner.prefixContribution,
        ...(prefix.prefixBytes > 0 ? {
          acceptedAssemblyPrefixBinary: prefix.binaryRelative,
          acceptedAssemblyPrefixBinarySha256: prefixBinarySha256,
          acceptedAssemblyPrefixObject: prefix.objectRelative,
          acceptedAssemblyPrefixObjectSha256: prefixObjectSha256,
        } : {}),
        acceptedAssemblyTailBytes: tail.tailBytes,
        acceptedAssemblyTailInputSection: tail.inputSection,
        acceptedAssemblyTailSha256: tail.tailSha256,
        acceptedAssemblyTailRomStart: tail.romStart,
        acceptedAssemblyTailRomEndExclusive: tail.romEndExclusive,
        acceptedAssemblyTailVramStart: tail.vramStart,
        acceptedAssemblyTailVramEndExclusive: tail.vramEndExclusive,
        acceptedAssemblyTailOwner: auxiliaryMapOwner.tailOwner,
        acceptedAssemblyTailMapContribution: auxiliaryMapOwner.tailContribution,
        relocations: auxiliary.expectedRelocations,
      });
    }
    const sourceObjectTarget = sourceObjectEvidence.targets.find((record) => record.symbol === target.symbol);
    if (!sourceObjectTarget) fail('verified source-to-object target record is missing: ' + target.symbol);

    targetResults.push({
      representationSha256: representation.representationSha256,
      symbol: target.symbol,
      source: target.source,
      originalAssemblyFallback: target.originalAssembly,
      rowIndex: target.rowIndex,
      primaryId: target.primaryId,
      sectionName: target.sectionName,
      romStart: target.romStartNumber,
      romEndExclusive: target.romEndNumber,
      vramStart: target.vramStartNumber,
      bytes: target.bytes,
      textSha256: sha256Buffer(linkedText),
      rawBytesExact: rawComparison.rawBytesExact,
      linkedTargetSha256: rawComparison.linkedTargetSha256,
      expectedTargetSha256: rawComparison.expectedTargetSha256,
      differingByteCount: rawComparison.differingByteCount,
      differingInstructionWordCount: rawComparison.differingInstructionWordCount,
      firstDifferenceOffset: rawComparison.firstDifferenceOffset,
      linkedSymbolValue: linkedTextFunctions[0].value,
      compilerTextFunctions: linkedTextFunctions,
      linkedOwner: mapOwner.linkedOwner,
      mapContribution: mapOwner.contribution,
      owners: ownerResults,
      retainedAssemblySlices: retainedAssemblyResults,
      ...(edgePadding(target) ? { physicalOwnerEvidence: verifyEdgePhysicalOwner(target, chunkElfCache.parse(ownerFiles[0].fallbackObject), chunkElfCache.parse(ownerFiles[0].prunedObject), cElf, elf, canonicalBaserom, edgeInterfaceSymbols(phase8)) } : {}),
      relocations,
      auxiliarySections: auxiliaryResults,
      sourceObjectEvidence: sourceObjectTarget,
    });
  }

  const layout = readJson(files.layout);
  verifyPhase8Layout(phase8, layout, replacements);
  const objectManifest = verifyObjectManifest(output, phase8, sourceObjectEvidence);
  for (const target of phase8.targets.filter(t=>t.atomicText)) atomic.verifyInputReferences(target,
    readJson(path.join(output,'objects/manifest.json')).linkedObjects.map(record=>resolveRelative(output,record.path,'atomic verified input object')),
    path.join(output,compilationGroups.objectPath(target)));
  const asmDiffer = options.decodedDiagnostics === true ? phase8.targets.map((target) => measure(targetStage('verify-target', target.symbol), () => runTargetAsmDiffer(phase8, target, {
    output,
    asmDifferRoot: options.asmDifferRoot,
    python: options.splatPython,
    objdump: options.objdump,
    objcopy: options.objcopy,
    canonicalBaserom,
    linkContext: textLinkContext,
  }))) : null;
  const verification = {
    schemaVersion: 7,
    status: 'pass',
    counts: {
      primaryRows: phase8.model.rows.length,
      linkSlices: outputModel.slices.length,
      overlayReservations: phase8.model.overlays.length,
      representedBytes: elfResult.representedBytes,
      loadHeaders: elfResult.loadHeaderCount,
      symbols: elfResult.symbolCount,
      mapSections: mapResult.sectionMentions,
      matchingCOwners: phase8.targets.length,
      matchingCTextOwners: phase8.targets.reduce((sum, target) => sum + targetTextOwners(target).length, 0),
      auxiliarySectionOwners: sourceObjectEvidence.counts.auxiliarySections,
      originalAssemblyFallbacks: replacements.size,
      sourceObjectProofs: sourceObjectEvidence.counts.proofTargets,
      pureCTargets: sourceObjectEvidence.counts.pureTargets,
      hybridCTargets: sourceObjectEvidence.counts.hybridTargets,
      compilerAssemblyRewrites: sourceObjectEvidence.counts.compilerAssemblyRewrites,
      loadRelevantRelocations: sourceObjectEvidence.counts.loadRelevantRelocations,
      ancillaryRelocations: sourceObjectEvidence.counts.ancillaryRelocations,
      retiredPdrRelocations: sourceObjectEvidence.counts.retiredPdrRelocations,
    },
    outputs: {
      elf: { bytes: fs.statSync(files.elf).size, sha256: sha256File(files.elf) },
      map: { bytes: fs.statSync(files.map).size, sha256: sha256File(files.map) },
      rom: { bytes: romResult.bytes, sha256: romResult.romSha256 },
      codeRegionSha256: romResult.codeSha256,
      layout: { bytes: fs.statSync(files.layout).size, sha256: sha256File(files.layout) },
      elfReport: { bytes: fs.statSync(files.elfReport).size, sha256: sha256File(files.elfReport) },
      objectManifest: { bytes: objectManifest.bytes, sha256: objectManifest.sha256 },
    },
    sourceObjectEvidence,
    targets: targetResults,
    preservation: {
      fullRomExact: true,
      acceptedRowsPreserved: phase8.model.rows.length,
      acceptedSlicesPreserved: phase8.model.slices.length,
      overlayDescriptorsPreserved: phase8.model.overlays.length,
      originalAssemblyTargetsNotLinked: true,
      originalAssemblyAuxiliaryTablesNotLinked: true,
    },
    elfRomBinding,
    decodedDiagnostics: asmDiffer === null
      ? { status: 'not-run', reason: 'raw-exact-with-elf-rom-binding' }
      : { status: 'pass', targets: asmDiffer },
  };
  chunkElfCache.verifyFresh();
  measure('verify-linked-view-final-identity', () => textContract.finishLinkContext(textLinkContext));
  verifiedOutputs.set(verification, { output, proofScope });
  return verification;
}

function validateRecordedPhase8Build(phase8, options) {
  return textContract.withEvidenceProfile(options.profile, () => validateRecordedPhase8BuildProfiled(phase8, options));
}
function validateRecordedPhase8BuildProfiled(phase8, options) {
  const output = path.resolve(options.output);
  const buildReport = options.buildReport;
  if (!sameJson(buildReport?.acceptedInputs?.logicalFunctionConfig, phase8.logicalFunctionConfigIdentity)) fail('recorded logical function registry drift');
  if (!sameJson(buildReport?.acceptedInputs?.compilationGroupConfig, phase8.groupConfigIdentity)) fail('recorded compilation group registry drift');
  const verification = options.verification;
  const construction = buildReport?.schemaVersion === 8 && buildReport.status === 'constructed';
  if (!(construction || buildReport?.schemaVersion === 7 && buildReport.status === 'pass'
      && buildReport.verification?.schemaVersion === 6 && buildReport.verification.status === 'pass')
      || construction && (buildReport.verification !== undefined || buildReport.sourceObjectEvidence !== undefined)) {
    fail('recorded Phase 8 build report did not pass');
  }
  if (!verification || verification.schemaVersion !== 7 || verification.status !== 'pass') {
    fail('current Phase 8 verification result did not pass');
  }
  verifyRecordedSharedAuxiliaryScript(phase8, output);
  verifyRecordedEdgePadding(phase8, output, verification);
  if (typeof options.compilerSha256 !== 'string' || buildReport.compiler.sha256 !== options.compilerSha256) {
    fail('recorded KMC compiler identity drift');
  }
  if (options.compiler && !sameJson(buildReport.compiler, { ...options.compiler, usedToBuildTarget: true })) fail('recorded compiler invocation contract drift');
  if (options.runtime && !sameJson(buildReport.runtime, pathIndependentRuntime(options.runtime))) fail('recorded runtime identity drift');
  const recordedToolchain = buildReport.acceptedInputs && buildReport.acceptedInputs.gnuBinutils26;
  const recordedLinkage = buildReport.acceptedInputs && buildReport.acceptedInputs.linkageConfig;
  const recordedMultiOwner = buildReport.acceptedInputs && buildReport.acceptedInputs.multiOwnerConfig;
  const recordedPolicy = buildReport.acceptedInputs && buildReport.acceptedInputs.sourcePolicy;
  if (!recordedToolchain
      || recordedToolchain.manifestPath !== phase8.toolchain.identity.manifestPath
      || recordedToolchain.manifestSha256 !== phase8.toolchain.identity.manifestSha256
      || recordedToolchain.buildProvenancePath !== phase8.toolchain.identity.buildProvenancePath
      || recordedToolchain.buildProvenanceSha256 !== phase8.toolchain.identity.buildProvenanceSha256
      || !recordedLinkage
      || recordedLinkage.path !== phase8.linkageConfigIdentity.path
      || recordedLinkage.bytes !== phase8.linkageConfigIdentity.bytes
      || recordedLinkage.sha256 !== phase8.linkageConfigIdentity.sha256
      || !recordedMultiOwner
      || recordedMultiOwner.path !== phase8.multiOwnerConfigIdentity.path
      || recordedMultiOwner.bytes !== phase8.multiOwnerConfigIdentity.bytes
      || recordedMultiOwner.sha256 !== phase8.multiOwnerConfigIdentity.sha256
      || !recordedPolicy
      || recordedPolicy.path !== normalizePath(path.relative(ROOT, POLICY_CONFIG_PATH))
      || recordedPolicy.bytes !== fs.statSync(POLICY_CONFIG_PATH).size
      || recordedPolicy.sha256 !== sha256File(POLICY_CONFIG_PATH)
      || !construction && JSON.stringify(buildReport.sourceObjectEvidence) !== JSON.stringify(verification.sourceObjectEvidence)) {
    fail('recorded toolchain, linkage contract, or source-to-object evidence drift');
  }
  const recordedSources = buildReport.acceptedInputs && buildReport.acceptedInputs.cSources;
  const recordedDependencies = buildReport.acceptedInputs && buildReport.acceptedInputs.cDependencies;
  const recordedTargets = buildReport.targetReplacements;
  const independent = verifiedOutputs.get(verification);
  if (!independent || independent.proofScope.phase8 !== phase8 || independent.output !== output) fail('recorded build requires independent verification from this invocation');
  if (!Array.isArray(recordedSources) || recordedSources.length !== phase8.targets.length
      || !Array.isArray(recordedDependencies)
      || !Array.isArray(recordedTargets) || recordedTargets.length !== phase8.targets.length) {
    fail('recorded Phase 8 source/object census drift');
  }
  const expectedDependencies = new Map();
  for (const record of verification.sourceObjectEvidence.targets) {
    for (const dependency of record.dependencies) expectedDependencies.set(dependency.path, dependency);
  }
  if (!sameJson(recordedDependencies, [...expectedDependencies.values()].sort((left, right) => left.path.localeCompare(right.path)))) {
    fail('recorded Phase 8 preprocessing dependency census drift');
  }
  const targetCount = phase8.targets.length;
  const recordedSourcesByPath = new Map();
  for (const record of recordedSources) {
    if (record && !recordedSourcesByPath.has(record.path)) recordedSourcesByPath.set(record.path, record);
  }
  const reportVerification = construction ? verification : buildReport.verification;
  const buildIndexes = textContract.createBuildRecordIndexes(buildReport, targetCount, reportVerification);
  const verifiedIndex = textContract.createReportIndex(verification.targets, targetCount);
  require('./current_workflow').withCanonicalRoot(output, () => {
  for (const target of phase8.targets) {
    const source = recordedSourcesByPath.get(target.source);
    const { replacement, verified: embeddedVerified } = textContract.buildTargetRecords(buildReport, target, targetCount,
      reportVerification, buildIndexes);
    const representation = independent.proofScope.representations.get(target.symbol);
    if (embeddedVerified.representationSha256 !== representation.representationSha256) fail('recorded independent representation digest drift');
    const verifiedTarget = textContract.uniqueReportTarget(verification.targets, target.symbol, targetCount, verifiedIndex);
    if (verifiedTarget.representationSha256 !== representation.representationSha256) fail('current independent representation digest drift');
    textContract.withSourceObjectProof(output, target, verifiedTarget.sourceObjectEvidence, proof => {
      for (const [pathField, hashField, artifact] of [
        ['sourceObject', 'sourceObjectSha256', proof.artifacts.object],
        ['cObject', 'cObjectSha256', proof.artifacts.linkedObjectAfterAncillaryRemoval],
        ['compilerAssembly', 'compilerAssemblySha256', proof.artifacts.compilerAssembly],
        ['linkedAssembly', 'linkedAssemblySha256', proof.artifacts.sectionAdjustedAssembly],
      ]) if (replacement[pathField] !== artifact.path || replacement[hashField] !== artifact.sha256) fail('recorded producer artifact drift');
      if (replacement.objectTextSha256 !== proof.finalObject.textSha256
          || !sameJson(replacement.objectTextOwners, proof.finalObject.textOwners)
          || !sameJson(replacement.relocations, proof.finalObject.loadRelevantRelocationsNormalized)
          || replacement.linkedTextSha256 !== verifiedTarget.textSha256) fail('recorded producer text or relocation drift');
    });
    const expectedInteriors = interiorRecords([target]).map((record) => ({ ...record,
      binarySha256: sha256File(path.join(output, record.binaryRelative)),
      objectSha256: sha256File(path.join(output, record.objectRelative)) }));
    if (!replacement || !isDeepStrictEqual(replacement.auxiliaryInteriors, expectedInteriors)) {
      fail('recorded Phase 8 retained interior artifact census or identity drift: ' + target.symbol);
    }
    if (!source || source.bytes !== fs.statSync(path.join(ROOT, ...target.source.split('/'))).size
        || source.sha256 !== target.sourceSha256 || !replacement || !verifiedTarget
        || replacement.source !== target.source || replacement.sourceSha256 !== target.sourceSha256
        || replacement.sourceClass !== verifiedTarget.sourceObjectEvidence.sourceClass
        || replacement.sourcePolicyDigest !== verifiedTarget.sourceObjectEvidence.sourcePolicyDigest
        || !sameJson(replacement.compilationInput, {
          path: target.source,
          ...verifiedTarget.sourceObjectEvidence.compilationInput,
        })
        || replacement.compilerAssemblyRewritten !== false
        || !sameJson(replacement.compilerTextFunctions, expectedCompilerTextFunctionEvidence(target))
        || !sameJson(verifiedTarget.compilerTextFunctions, expectedCompilerTextFunctionEvidence(target, true))
        || !Array.isArray(replacement.owners)
        || replacement.owners.length !== targetTextOwners(target).length
        || !Array.isArray(replacement.objectTextOwners)
        || replacement.objectTextOwners.length !== atomic.objectOwners(target).length
        || !Array.isArray(verifiedTarget.owners)
        || verifiedTarget.owners.length !== targetTextOwners(target).length
        || !Array.isArray(replacement.auxiliarySections)
        || !Array.isArray(replacement.auxiliaryTails)
        || !Array.isArray(verifiedTarget.auxiliarySections)
        || replacement.auxiliarySections.length !== target.auxiliarySections.length
        || replacement.auxiliaryTails.length !== target.auxiliarySections.length
        || verifiedTarget.auxiliarySections.length !== target.auxiliarySections.length
        || !replacement.sourceObjectProof
        || replacement.sourceObjectProof.path !== verifiedTarget.sourceObjectEvidence.proof.path
        || replacement.sourceObjectProof.bytes !== verifiedTarget.sourceObjectEvidence.proof.bytes
        || replacement.sourceObjectProof.sha256 !== verifiedTarget.sourceObjectEvidence.proof.sha256) {
      fail('recorded Phase 8 source-to-object provenance drift: ' + target.symbol);
    }
    for (const owner of targetTextOwners(target)) {
      const recordedOwner = replacement.owners.find((record) => record.rowIndex === owner.rowIndex);
      const verifiedOwner = verifiedTarget.owners.find((record) => record.rowIndex === owner.rowIndex);
      if (!recordedOwner || recordedOwner.sectionName !== owner.sectionName
          || recordedOwner.chunkIndex !== owner.chunkIndex
          || recordedOwner.logicalOffset !== owner.logicalOffset
          || recordedOwner.bytes !== owner.bytes
          || recordedOwner.originalAssemblyFallback !== owner.originalAssembly
          || recordedOwner.originalAssemblySha256 !== owner.originalAssemblySha256
          || !verifiedOwner || verifiedOwner.sectionName !== owner.sectionName
          || verifiedOwner.logicalOffset !== owner.logicalOffset
          || verifiedOwner.rawBytesExact !== true) {
        fail('recorded Phase 8 multi-owner provenance drift: ' + target.symbol + ' ' + owner.sectionName);
      }
    }
    for (const auxiliary of target.auxiliarySections) {
      const prefix = auxiliaryRetainedContract(auxiliary, 'prefix');
      const expectedCompiledOccurrences = auxiliary.compilerOccurrences && auxiliary.compilerOccurrences.map((occurrence) => ({
        label: occurrence.label,
        offset: occurrence.offset,
        bytes: occurrence.bytes,
        entries: occurrence.entries,
        alignment: occurrence.alignment,
        alignmentDirectives: occurrence.alignmentDirectives,
        ...(occurrence.paddingBefore ? { paddingBefore: { ...occurrence.paddingBefore } } : {}),
        objectSha256: occurrence.expectedObjectSha256,
        acceptedObjectSha256: occurrence.expectedObjectSha256,
        expectedLinkedSha256: occurrence.expectedLinkedSha256,
        loadRelevantRelocationsNormalized: occurrence.expectedRelocations,
      }));
      const expectedVerifiedOccurrences = expectedCompiledOccurrences && expectedCompiledOccurrences.map((occurrence) => ({
        ...occurrence,
        linkedSha256: occurrence.expectedLinkedSha256,
        rawLinkedBytesExact: true,
      }));
      const expectedCompiledPrefix = auxiliary.preservedPrefix ? {
        inputSection: prefix.inputSection,
        alignment: prefix.alignment,
        bytes: prefix.bytes,
        sha256: prefix.sha256,
        romStart: prefix.romStart,
        romEndExclusive: prefix.romEndExclusive,
        vramStart: prefix.vramStart,
        vramEndExclusive: prefix.vramEndExclusive,
        ownerOriginalAssembly: auxiliary.ownerOriginalAssembly,
        ownerOriginalAssemblySha256: auxiliary.ownerOriginalAssemblySha256,
      } : undefined;
      const expectedSourceObjectPrefix = expectedAuxiliarySourceObjectPrefixEvidence(auxiliary);
      const compiledAuxiliary = replacement.auxiliarySections.find((record) => record.outputSection === auxiliary.outputSection);
      const recordedTail = replacement.auxiliaryTails.find((record) => record.outputSection === auxiliary.outputSection);
      const verifiedAuxiliary = verifiedTarget.auxiliarySections.find((record) => record.outputSection === auxiliary.outputSection);
      if (!compiledAuxiliary
          || !isDeepStrictEqual(compiledAuxiliary.retainedInteriorBefore, projectInterior(auxiliary))
          || compiledAuxiliary.compilerSection !== auxiliary.compilerSection
          || compiledAuxiliary.bytes !== auxiliary.bytes
          || compiledAuxiliary.sha256 !== auxiliary.expectedObjectSha256
          || compiledAuxiliary.entryBytes !== auxiliary.entryBytes
          || compiledAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || compiledAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || compiledAuxiliary.alignment !== auxiliary.alignment
          || compiledAuxiliary.flags !== 2
          || !sameJson(compiledAuxiliary.relocations, auxiliary.expectedRelocations)
          || !sameCompilerOccurrenceEvidence(compiledAuxiliary.compilerOccurrences, expectedCompiledOccurrences)
          || !sameJson(compiledAuxiliary.preservedPrefix, expectedCompiledPrefix)
          || !sameJson(compiledAuxiliary.sourceObjectPrefix, expectedSourceObjectPrefix)
          || !recordedTail
          || recordedTail.symbol !== target.symbol
          || recordedTail.inputSection !== auxiliary.ownerTailSection
          || recordedTail.sectionType !== 'SHT_PROGBITS'
          || !sameJson(recordedTail.sectionFlags, ['SHF_ALLOC'])
          || recordedTail.alignment !== auxiliary.ownerTailAlignment
          || recordedTail.tableBytes !== auxiliary.bytes
          || recordedTail.entryBytes !== auxiliary.entryBytes
          || recordedTail.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || recordedTail.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || recordedTail.tailBytes !== auxiliary.ownerTailBytes
          || recordedTail.tailSha256 !== auxiliary.ownerTailSha256
          || recordedTail.romStart !== auxiliary.ownerTailRomStartNumber
          || recordedTail.romEndExclusive !== auxiliary.ownerTailRomEndNumber
          || recordedTail.vramStart !== auxiliary.ownerTailVramStartNumber
          || recordedTail.vramEndExclusive !== auxiliary.ownerTailVramEndNumber
          || recordedTail.ownerOriginalAssembly !== auxiliary.ownerOriginalAssembly
          || recordedTail.ownerOriginalAssemblySha256 !== auxiliary.ownerOriginalAssemblySha256
          || !verifiedAuxiliary
          || verifiedAuxiliary.entryBytes !== auxiliary.entryBytes
          || verifiedAuxiliary.trailingPaddingBytes !== auxiliary.trailingPaddingBytes
          || verifiedAuxiliary.trailingPaddingSha256 !== auxiliary.expectedTrailingPaddingSha256
          || verifiedAuxiliary.objectSha256 !== auxiliary.expectedObjectSha256
          || !sameCompilerOccurrenceEvidence(verifiedAuxiliary.compilerOccurrences, expectedVerifiedOccurrences)
          || !sameJson(verifiedAuxiliary.sourceObjectPrefix, expectedSourceObjectPrefix)
          || verifiedAuxiliary.acceptedAssemblyPrefixBytes !== prefix.bytes
          || verifiedAuxiliary.acceptedAssemblyPrefixInputSection !== prefix.inputSection
          || verifiedAuxiliary.acceptedAssemblyPrefixSha256 !== prefix.sha256
          || verifiedAuxiliary.acceptedAssemblyPrefixRomStart !== prefix.romStart
          || verifiedAuxiliary.acceptedAssemblyPrefixRomEndExclusive !== prefix.romEndExclusive
          || verifiedAuxiliary.acceptedAssemblyPrefixVramStart !== prefix.vramStart
          || verifiedAuxiliary.acceptedAssemblyPrefixVramEndExclusive !== prefix.vramEndExclusive
          || (prefix.bytes > 0 && (
            verifiedAuxiliary.acceptedAssemblyPrefixBinary !== auxiliaryRetainedRelative(
              auxiliary.ownerChunkIndex,
              auxiliary.outputSection,
              'prefix',
              'bin',
            )
            || verifiedAuxiliary.acceptedAssemblyPrefixObject !== auxiliaryRetainedRelative(
              auxiliary.ownerChunkIndex,
              auxiliary.outputSection,
              'prefix',
              'o',
            )
            || typeof verifiedAuxiliary.acceptedAssemblyPrefixBinarySha256 !== 'string'
            || typeof verifiedAuxiliary.acceptedAssemblyPrefixObjectSha256 !== 'string'
          ))
          || verifiedAuxiliary.linkedSha256 !== auxiliary.expectedLinkedSha256
          || verifiedAuxiliary.rawBytesExact !== true
          || verifiedAuxiliary.linkedOwner !== replacement.cObject) {
        fail('recorded Phase 8 auxiliary provenance drift: ' + target.symbol + ' ' + auxiliary.outputSection);
      }
      for (const [relative, expectedSha256, label] of [
        [recordedTail.binaryRelative, recordedTail.binarySha256, 'auxiliary tail binary'],
        [recordedTail.objectRelative, recordedTail.objectSha256, 'auxiliary tail object'],
      ]) {
        if (!relative && auxiliary.ownerTailBytes === 0) continue;
        const file = resolveRelative(output, relative, `recorded ${label}`);
        if (!fs.existsSync(file) || sha256File(file) !== expectedSha256) {
          fail(`recorded Phase 8 ${label} identity drift: ${target.symbol}`);
        }
      }
    }
    for (const [relative, expectedSha256, label] of [
      [replacement.cObject, replacement.cObjectSha256, 'object'],
      ...(replacement.assemblerObject ? [[replacement.assemblerObject, replacement.assemblerObjectSha256, 'unsplit assembler object']] : []),
      [replacement.compilerAssembly, replacement.compilerAssemblySha256, 'compiler assembly'],
      [replacement.linkedAssembly, replacement.linkedAssemblySha256, 'section-adjusted assembly'],
      [replacement.compilationInput.path, replacement.compilationInput.sha256, 'KMC compilation input'],
      [replacement.sourceObjectProof.path, replacement.sourceObjectProof.sha256, 'source-to-object proof'],
    ]) {
      const file = resolveRelative(output, relative, `recorded ${label}`);
      if (!fs.existsSync(file) || sha256File(file) !== expectedSha256) {
        fail(`recorded Phase 8 ${label} identity drift: ${target.symbol}`);
      }
    }
  }
  textContract.verifyBuildRecordIndexes(buildIndexes);
  textContract.verifyReportIndex(verifiedIndex);
  });
  for (const name of ['elf', 'map', 'rom', 'layout', 'elfReport', 'objectManifest']) {
    const outputs = construction ? buildReport.outputs : buildReport.verification.outputs;
    if (!outputs[name] || outputs[name].sha256 !== verification.outputs[name].sha256
        || outputs[name].bytes !== verification.outputs[name].bytes) {
      fail(`recorded Phase 8 ${name} identity drift`);
    }
  }
  if (!construction && buildReport.verification.outputs.codeRegionSha256 !== verification.outputs.codeRegionSha256) {
    fail('recorded Phase 8 code-region identity drift');
  }
  if (!construction && JSON.stringify(buildReport.verification.targets) !== JSON.stringify(verification.targets)) {
    fail('recorded Phase 8 target proof drift');
  }
  return { schemaVersion: 7, status: 'pass' };
}

function pathIndependentRuntime(runtime) {
  return {
    tools: Object.fromEntries(Object.entries(runtime.tools).map(([name, record]) => [name, { bytes: record.bytes, sha256: record.sha256 }])),
    host: runtime.host,
    splat: runtime.splat,
    asmDiffer: runtime.asmDiffer,
  };
}

module.exports = {
  verifyElfRomBinding,
  deriveSourceObjectProof,
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  MULTI_OWNER_CONFIG_PATH,
  ROOT,
  adjustSectionAssembly,
  assertBuildLocations,
  assertBuildOutputLocation,
  assertBuildPathSeparation,
  auxiliaryRelocationRecords,
  compareLinkedTargetBytes,
  compareLinkedAuxiliaryBytes,
  compileTarget,
  compileTargetAsync,
  compileTargetsParallel,
  copyPhase7Objects,
  copyPhase7ObjectsAsync,
  createChunkElfCache,
  deriveSourceObjectProof,
  fail,
  isProofWorkerEligible,
  resolveRelative,
  verifyDeferredCompileRecords,
  linkPhase8,
  legalizeCop1BinaryAssembly,
  loadCanonicalBaserom,
  loadPhase8Model,
  pathIndependentRuntime,
  phase8VerificationModel,
  readJson,
  relocationRecords,
  rawRelocationRecords,
  renderPhase8LinkerScript,
  sameCompilerOccurrenceEvidence,
  runTargetAsmDiffer,
  selectAuxiliarySourceObjectPrefixes,
  sha256File,
  summarizeTargetComparison,
  targetAsmDifferMaxLines,
  physicalInterface, projectPhysicalInterface, verifyPhysicalInterface, verifyEdgeFallback, verifyEdgePhysicalOwner, verifyEdgeMap, verifyRecordedEdgePadding,
  targetRetainedAssemblySlices,
  targetTextOwners,
  validateRecordedPhase8Build,
  validateAuxiliaryPrefixObject,
  validateAuxiliaryRetainedObject,
  validateAuxiliaryTailObject,
  verifyAuxiliaryCompilerOccurrences,
  verifyAuxiliaryLinkedObjectSection,
  verifyAuxiliaryPaddingBytes,
  verifyAuxiliarySourceObjectSection,
  verifyRetainedAuxiliaryCompilerAssembly,
  validateSourceObjectProofBytes,
  validateTargetClassifications,
  validateTargetClassification,
  verifyCompilerTextFunctions,
  primaryCompilerFunctionBytes,
  verifyCompiler,
  verifySourceObjectProofs,
  verifySourceObjectProofsAsync,
  verifyObjectManifest,
  verifyPhase7Input,
  verifyPhase8Output,
  verifyPhase8OutputAsync,
  verifyPhase8Layout,
  verifyRuntimeTools,
  verifyTargetMapOwner,
  verifyAuxiliaryMapOwner,
  verifyInteriorGroupMapOwners,
  verifySharedAuxiliaryScript,
  verifyRecordedSharedAuxiliaryScript,
  writeJson,
  writeSourceObjectProofs,
  writeSourceObjectProofsAsync,
  writeLayout,
  writeObjectManifest,
};


module.exports.multiOwnerPhysicalInterface = multiOwnerPhysicalInterface;
module.exports.projectMultiOwnerPhysicalInterface = projectMultiOwnerPhysicalInterface;
module.exports.verifyMultiOwnerPhysicalInterface = verifyMultiOwnerPhysicalInterface;
