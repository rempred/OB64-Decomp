'use strict';

const fs = require('fs');
const path = require('path');
const inputSet = require('./matching/input_set');
const {
  ROOT,
  elfSectionBytes,
  ensureDir,
  fail: baseFail,
  hex,
  normalizePath,
  parseElf32BigEndian,
  parseElfFile,
  run,
  sha256Buffer,
  sha256File,
} = require('./phase7_conventional');
const { runAsync } = require('./parallel');
const { splitTranslationUnitTextSection, splitTuDataSection, projectTuBss } = require('./elf_text_split');
const { exactKeys, same, hash } = require('./text_contract');
const compilerProfiles = require('./compiler_profiles');

const CONFIG_PATH = path.join(ROOT, 'config', 'translation-units.json');
const SAFE_ID = /^[a-z][a-z0-9_]{0,63}$/;
const SAFE_SYMBOL = /^[A-Za-z_.$][A-Za-z0-9_.$]*$/;
const SHA256 = /^[0-9A-F]{64}$/;
const IDO_FORBIDDEN_DATA_SECTIONS = Object.freeze(['.data', '.bss', '.sdata', '.sbss', '.lit4', '.lit8']);
const IDO_FORBIDDEN_FINAL_SECTIONS = Object.freeze(['.mdebug', '.options', '.reginfo', '.pdr', '.comment', '.note']);

function fail(message) {
  baseFail(`translation unit: ${message}`);
}

function tuTextSectionName(tuId) {
  return `.ob64.tu.${tuId}`;
}

function tuAuxiliarySectionName(tuId, auxIndex) {
  return `.ob64.tu.${tuId}.ro${auxIndex}`;
}

function tuRodataSectionName(tuId) {
  return `.ob64.tu.${tuId}.rodata`;
}

function tuDataSectionName(tuId) {
  return `.ob64.tu.${tuId}.data`;
}

function stem(target) {
  return target && target.translationUnit ? `tu/${target.translationUnit.id}` : null;
}

function objectPath(target, suffix = '.o') {
  if (!target || !target.translationUnit) fail('objectPath requires a translation-unit target');
  return `objects/c/tu/${target.translationUnit.id}${suffix}`;
}

function assemblyPath(target, suffix = '.compiler.s') {
  if (!target || !target.translationUnit) fail('assemblyPath requires a translation-unit target');
  return `generated/c/tu/${target.translationUnit.id}${suffix}`;
}

function members(phase8, target) {
  if (!target || !target.translationUnit) return [target];
  return target.translationUnit.members.map((member) => {
    const found = phase8.targets.find((candidate) => candidate.symbol === member.symbol);
    if (!found) fail(`missing translation-unit member target: ${member.symbol}`);
    return found;
  });
}

function tuIdentity(tu) {
  return {
    id: tu.id,
    source: tu.source,
    compilerProfileId: tu.compilerProfileId,
    tuTextSection: tu.tuTextSection,
    bytes: tu.bytes,
    trailingZeroBytes: tu.trailingZeroBytes,
    ...(tu.trailingNativeTextTail ? {
      trailingNativeTextTail: {
        functionBytes: tu.trailingNativeTextTail.functionBytes,
        tail: tu.trailingNativeTextTail.tail,
      },
    } : {}),
    members: tu.members.map((member) => ({
      symbol: member.symbol,
      local: member.local,
      tuOffset: member.tuOffset,
      bytes: member.bytes,
      rowIndex: member.rowIndex,
    })),
    owners: tu.owners.map((owner) => ({
      memberIndex: owner.memberIndex,
      memberSymbol: owner.memberSymbol,
      ownerIndex: owner.ownerIndex,
      rowIndex: owner.rowIndex,
      sectionName: owner.sectionName,
      tuOffset: owner.tuOffset,
      bytes: owner.bytes,
      alignment: owner.alignment,
      ...(owner.continuationSymbol ? { continuationSymbol: owner.continuationSymbol } : {}),
    })),
    functions: tu.functions.map((fn) => ({
      symbol: fn.symbol,
      memberIndex: fn.memberIndex,
      offset: fn.offset,
      offsetNumber: fn.offsetNumber,
      bytes: fn.bytes,
      binding: fn.binding,
      entryEvidence: fn.entryEvidence,
    })),
    auxiliaries: tu.auxiliaries.map((entry) => ({
      memberIndex: entry.memberIndex,
      memberSymbol: entry.memberSymbol,
      kind: entry.auxiliary.kind,
      outputSection: entry.auxiliary.outputSection,
      inputSection: entry.inputSection,
      bytes: entry.auxiliary.bytes,
    })),
    ...((tu.rodataOwners || []).length > 0 ? {
      rodataOwners: tu.rodataOwners.map((owner) => ({
        rowIndex: owner.rowIndex,
        sectionName: owner.sectionName,
        tuOffset: owner.tuOffset,
        bytes: owner.bytes,
      })),
      rodataSymbols: tu.rodataSymbols,
      expectedRodataRelocations: tu.expectedRodataRelocations,
    } : {}),
    ...((tu.dataOwners || []).length > 0 ? {
      dataOwners: tu.dataOwners.map((owner) => ({
        rowIndex: owner.rowIndex,
        sectionName: owner.sectionName,
        tuOffset: owner.tuOffset,
        bytes: owner.bytes,
      })),
      dataSymbols: tu.dataSymbols,
      expectedDataRelocations: tu.expectedDataRelocations,
    } : {}),
    ...(tu.bssContract ? { bssContract: tu.bssContract } : {}),
  };
}

let tuEvidenceScope = null;

function finishTuProducer(producer) {
  if (!producer) return;
  const tc = require('./text_contract');
  for (const [file, expected] of producer.files) {
    const actual = tc.artifact(path.dirname(file), path.basename(file));
    if (actual.bytes !== expected.bytes || actual.sha256 !== expected.sha256) {
      fail(`translation-unit artifact changed during evidence scope: ${expected.path}`);
    }
  }
}

function withTuEvidence(callback) {
  if (tuEvidenceScope) return callback();
  const scope = { producers: new Map(), rawElfs: new Map() };
  tuEvidenceScope = scope;
  function closeScope() {
    tuEvidenceScope = null;
    for (const producer of scope.producers.values()) finishTuProducer(producer);
  }
  try {
    const result = callback();
    if (result && typeof result.then === 'function') {
      return result.then(
        (value) => { closeScope(); return value; },
        (error) => { tuEvidenceScope = null; throw error; },
      );
    }
    closeScope();
    return result;
  } catch (error) {
    tuEvidenceScope = null;
    throw error;
  }
}

function cachedRawElf(root, objectEvidence) {
  const rel = objectEvidence?.artifacts?.rawObject?.path;
  const expectedSha = objectEvidence?.artifacts?.rawObject?.sha256;
  if (!rel || !expectedSha) fail('translation-unit rawObject artifact identity missing');
  const fullPath = path.join(root, ...rel.split('/'));
  const cacheKey = `${path.resolve(fullPath)}\0${expectedSha}`;
  if (tuEvidenceScope && tuEvidenceScope.rawElfs.has(cacheKey)) {
    return tuEvidenceScope.rawElfs.get(cacheKey);
  }
  const elf = parseElfFile(fullPath);
  if (sha256Buffer(elf.buffer) !== expectedSha) {
    fail(`translation-unit rawObject changed during link evidence: ${rel}`);
  }
  if (tuEvidenceScope) tuEvidenceScope.rawElfs.set(cacheKey, elf);
  return elf;
}

function normalizeDataSymbolSpecs(specs, unitId, kind, globalDataSymbols) {
  if (!Array.isArray(specs)) fail(`unit ${unitId} ${kind}Symbols must be an array`);
  const names = new Set();
  return specs.map((spec, idx) => {
    const hasLocal = Boolean(spec && Object.prototype.hasOwnProperty.call(spec, 'local'));
    if (!exactKeys(spec, ['symbol', 'offset', 'bytes', ...(hasLocal ? ['local'] : [])])
        || typeof spec.symbol !== 'string' || !SAFE_SYMBOL.test(spec.symbol)
        || names.has(spec.symbol.toLowerCase())
        || !Number.isInteger(spec.offset) || spec.offset < 0
        || !Number.isInteger(spec.bytes) || spec.bytes <= 0
        || (hasLocal && spec.local !== true)) {
      fail(`unit ${unitId} ${kind}Symbols[${idx}] is malformed or duplicated`);
    }
    names.add(spec.symbol.toLowerCase());
    if (!hasLocal) {
      if (globalDataSymbols.has(spec.symbol.toLowerCase())) {
        fail(`unit ${unitId} ${kind}Symbols[${idx}] duplicates GLOBAL symbol: ${spec.symbol}`);
      }
      globalDataSymbols.add(spec.symbol.toLowerCase());
    }
    return {
      symbol: spec.symbol,
      offset: spec.offset,
      bytes: spec.bytes,
      ...(hasLocal ? { local: true } : {}),
    };
  });
}

function normalizeDataOwnerRows(entries, unitId, kind) {
  if (!Array.isArray(entries) || entries.length === 0) {
    fail(`unit ${unitId} ${kind}Owners must be a non-empty array of row indices`);
  }
  const seenSlices = new Set();
  const wholeRows = new Set();
  const slicedRows = new Set();
  const out = [];
  for (const entry of entries) {
    if (Number.isInteger(entry)) {
      if (entry < 0 || wholeRows.has(entry) || slicedRows.has(entry)) {
        fail(`unit ${unitId} ${kind}Owners contains invalid or duplicate row index`);
      }
      wholeRows.add(entry);
      out.push({ rowIndex: entry, sliceIndex: null });
    } else if (entry && typeof entry === 'object' && !Array.isArray(entry)
        && exactKeys(entry, ['rowIndex', 'sliceIndex'])
        && Number.isInteger(entry.rowIndex) && entry.rowIndex >= 0
        && Number.isInteger(entry.sliceIndex) && entry.sliceIndex >= 0) {
      const key = `${entry.rowIndex}:${entry.sliceIndex}`;
      if (wholeRows.has(entry.rowIndex) || seenSlices.has(key)) {
        fail(`unit ${unitId} ${kind}Owners contains invalid or duplicate row slice`);
      }
      seenSlices.add(key);
      slicedRows.add(entry.rowIndex);
      out.push({ rowIndex: entry.rowIndex, sliceIndex: entry.sliceIndex });
    } else {
      fail(`unit ${unitId} ${kind}Owners contains invalid or duplicate row index`);
    }
  }
  return out;
}

function normalizeBssContract(raw, unitId, globalDataSymbols) {
  if (!raw || typeof raw !== 'object' || Array.isArray(raw)) {
    fail(`unit ${unitId} bssContract is malformed`);
  }
  const hasStaticBase = Object.prototype.hasOwnProperty.call(raw, 'staticBase');
  const hasStaticBytes = Object.prototype.hasOwnProperty.call(raw, 'staticBytes');
  const hasStaticSymbols = Object.prototype.hasOwnProperty.call(raw, 'staticSymbols');
  const hasCommonSymbols = Object.prototype.hasOwnProperty.call(raw, 'commonSymbols');
  if ((hasStaticBase || hasStaticBytes || hasStaticSymbols) && !(hasStaticBase && hasStaticBytes && hasStaticSymbols)) {
    fail(`unit ${unitId} bssContract staticBase, staticBytes, and staticSymbols must be declared together`);
  }
  if (!hasStaticBase && !hasCommonSymbols) {
    fail(`unit ${unitId} bssContract must declare static or common BSS entries`);
  }
  const allowedKeys = [
    ...(hasStaticBase ? ['staticBase', 'staticBytes', 'staticSymbols'] : []),
    ...(hasCommonSymbols ? ['commonSymbols'] : []),
  ];
  if (!exactKeys(raw, allowedKeys)) {
    fail(`unit ${unitId} bssContract keys are malformed`);
  }
  let staticBase = null;
  let staticBaseNumber = null;
  let staticBytes = 0;
  let staticSymbols = [];
  if (hasStaticBase) {
    if (typeof raw.staticBase !== 'string' || !/^0x[0-9A-F]{8}$/.test(raw.staticBase)
        || !Number.isInteger(raw.staticBytes) || raw.staticBytes <= 0 || raw.staticBytes % 16 !== 0
        || !Array.isArray(raw.staticSymbols) || raw.staticSymbols.length === 0) {
      fail(`unit ${unitId} bssContract static header is malformed`);
    }
    staticBase = raw.staticBase;
    staticBaseNumber = Number.parseInt(raw.staticBase.slice(2), 16);
    if (staticBaseNumber % 16 !== 0) {
      fail(`unit ${unitId} bssContract staticBase must be 16-byte aligned`);
    }
    staticBytes = raw.staticBytes;
    const seenStatic = new Set();
    staticSymbols = raw.staticSymbols.map((spec, idx) => {
      if (!exactKeys(spec, ['symbol', 'offset', 'bytes'])
          || typeof spec.symbol !== 'string' || !SAFE_SYMBOL.test(spec.symbol)
          || seenStatic.has(spec.symbol.toLowerCase())
          || !Number.isInteger(spec.offset) || spec.offset < 0
          || !Number.isInteger(spec.bytes) || spec.bytes <= 0
          || spec.offset + spec.bytes > staticBytes) {
        fail(`unit ${unitId} bssContract staticSymbols[${idx}] is malformed or out of bounds`);
      }
      seenStatic.add(spec.symbol.toLowerCase());
      return { symbol: spec.symbol, offset: spec.offset, bytes: spec.bytes };
    });
  }
  let commonSymbols = [];
  if (hasCommonSymbols) {
    if (!Array.isArray(raw.commonSymbols) || raw.commonSymbols.length === 0) {
      fail(`unit ${unitId} bssContract commonSymbols must be a non-empty array`);
    }
    const seenCommon = new Set();
    commonSymbols = raw.commonSymbols.map((spec, idx) => {
      if (!exactKeys(spec, ['symbol', 'vram', 'align', 'bytes'])
          || typeof spec.symbol !== 'string' || !SAFE_SYMBOL.test(spec.symbol)
          || seenCommon.has(spec.symbol.toLowerCase())
          || typeof spec.vram !== 'string' || !/^0x[0-9A-F]{8}$/.test(spec.vram)
          || !Number.isInteger(spec.align) || spec.align < 1 || (spec.align & (spec.align - 1)) !== 0
          || !Number.isInteger(spec.bytes) || spec.bytes <= 0) {
        fail(`unit ${unitId} bssContract commonSymbols[${idx}] is malformed`);
      }
      const vramNumber = Number.parseInt(spec.vram.slice(2), 16);
      if (vramNumber % spec.align !== 0) {
        fail(`unit ${unitId} bssContract commonSymbols[${idx}] vram violates align: ${spec.symbol}`);
      }
      seenCommon.add(spec.symbol.toLowerCase());
      if (globalDataSymbols.has(spec.symbol.toLowerCase())) {
        fail(`unit ${unitId} bssContract commonSymbols[${idx}] duplicates GLOBAL symbol: ${spec.symbol}`);
      }
      globalDataSymbols.add(spec.symbol.toLowerCase());
      return {
        symbol: spec.symbol,
        vram: spec.vram,
        vramNumber,
        align: spec.align,
        bytes: spec.bytes,
      };
    });
  }
  return {
    staticBase,
    staticBaseNumber,
    staticBytes,
    staticSymbols,
    commonSymbols,
  };
}

function registry(config, profile, profileRegistry = null) {
  if (!exactKeys(config, ['schemaVersion', 'profile', 'units'])
      || (config.schemaVersion !== 1 && config.schemaVersion !== 2)
      || config.profile !== profile
      || !Array.isArray(config.units)) {
    fail('registry schema or profile drift');
  }
  const allowTier2 = config.schemaVersion === 2;
  const ids = new Set();
  const sources = new Set();
  const symbols = new Set();
  const globalDataSymbols = new Set();
  return config.units.map((unit, unitIndex) => {
    const hasProfile = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'compilerProfile'));
    const hasRodataOwners = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'rodataOwners'));
    const hasRodataSymbols = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'rodataSymbols'));
    const hasDataOwners = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'dataOwners'));
    const hasDataSymbols = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'dataSymbols'));
    const hasBssContract = Boolean(unit && Object.prototype.hasOwnProperty.call(unit, 'bssContract'));
    if (!allowTier2 && (hasRodataOwners || hasRodataSymbols || hasDataOwners || hasDataSymbols || hasBssContract)) {
      fail(`unit ${unitIndex} Tier 2 data fields require schemaVersion 2`);
    }
    if (hasRodataOwners !== hasRodataSymbols || hasDataOwners !== hasDataSymbols) {
      fail(`unit ${unitIndex} Tier 2 owners and symbols must be declared together`);
    }
    const allowedKeys = [
      'id', 'source', 'members',
      ...(hasProfile ? ['compilerProfile'] : []),
      ...(hasRodataOwners ? ['rodataOwners', 'rodataSymbols'] : []),
      ...(hasDataOwners ? ['dataOwners', 'dataSymbols'] : []),
      ...(hasBssContract ? ['bssContract'] : []),
    ];
    if (!exactKeys(unit, allowedKeys)
        || typeof unit.id !== 'string' || !SAFE_ID.test(unit.id) || ids.has(unit.id)
        || typeof unit.source !== 'string' || !unit.source.endsWith('.c') || sources.has(unit.source.toLowerCase())
        || path.isAbsolute(unit.source) || unit.source.includes('\\')
        || unit.source.split('/').some((part) => !part || part === '.' || part === '..')
        || !Array.isArray(unit.members) || unit.members.length < 2) {
      fail(`unit ${unitIndex} identity or member count is malformed`);
    }
    let compilerProfileId = compilerProfiles.DEFAULT_PROFILE_ID;
    if (hasProfile) {
      if (typeof unit.compilerProfile !== 'string' || !unit.compilerProfile
          || unit.compilerProfile === compilerProfiles.DEFAULT_PROFILE_ID) {
        fail(`unit ${unit.id} compilerProfile is invalid or redundant`);
      }
      if (profileRegistry && !profileRegistry.profilesById.has(unit.compilerProfile)) {
        fail(`unit ${unit.id} compilerProfile is unknown: ${unit.compilerProfile}`);
      }
      compilerProfileId = unit.compilerProfile;
    }
    ids.add(unit.id);
    sources.add(unit.source.toLowerCase());
    const normalizedMembers = unit.members.map((member, memberIndex) => {
      if (typeof member === 'string') {
        if (!SAFE_SYMBOL.test(member) || symbols.has(member.toLowerCase())) {
          fail(`unit ${unit.id} member ${memberIndex} is invalid or duplicated`);
        }
        symbols.add(member.toLowerCase());
        return { symbol: member, local: false };
      }
      const hasLocal = Boolean(member && Object.prototype.hasOwnProperty.call(member, 'local'));
      if (!exactKeys(member, ['symbol', ...(hasLocal ? ['local'] : [])])
          || typeof member.symbol !== 'string' || !SAFE_SYMBOL.test(member.symbol)
          || symbols.has(member.symbol.toLowerCase())
          || (hasLocal && member.local !== true)) {
        fail(`unit ${unit.id} member ${memberIndex} object is invalid or duplicated`);
      }
      symbols.add(member.symbol.toLowerCase());
      return { symbol: member.symbol, local: hasLocal };
    });
    const rodataOwnerRows = hasRodataOwners ? normalizeDataOwnerRows(unit.rodataOwners, unit.id, 'rodata') : [];
    const rodataSymbols = hasRodataSymbols ? normalizeDataSymbolSpecs(unit.rodataSymbols, unit.id, 'rodata', globalDataSymbols) : [];
    const dataOwnerRows = hasDataOwners ? normalizeDataOwnerRows(unit.dataOwners, unit.id, 'data') : [];
    const dataSymbols = hasDataSymbols ? normalizeDataSymbolSpecs(unit.dataSymbols, unit.id, 'data', globalDataSymbols) : [];
    const bssContract = hasBssContract ? normalizeBssContract(unit.bssContract, unit.id, globalDataSymbols) : null;
    return {
      id: unit.id,
      source: unit.source,
      compilerProfileId,
      tuTextSection: tuTextSectionName(unit.id),
      members: normalizedMembers,
      rodataOwnerRows,
      rodataSymbols,
      dataOwnerRows,
      dataSymbols,
      bssContract,
    };
  });
}

function ownerAlignmentForTu(tuOffset, allowReducedAlignment) {
  if (!allowReducedAlignment) return 4;
  let alignment = 16;
  while (alignment > 4 && tuOffset % alignment !== 0) alignment /= 2;
  return alignment;
}

function bind(units, targets, context = {}) {
  const active = require('./active_targets');
  const logical = require('./logical_functions');
  const compilationGroups = context.compilationGroups || [];
  const groupIds = new Set(compilationGroups.map((g) => g.id));
  const groupSources = new Set(compilationGroups.map((g) => g.source.toLowerCase()));
  const allTargetSymbols = new Set(targets.map((t) => t.symbol.toLowerCase()));
  const assigned = new Set();
  const tuSources = new Set();
  const boundUnits = [];
  const rowByIndex = new Map((context.model?.rows || []).map((row) => [row.index, row]));
  const claimedNonDataSections = new Set();
  for (const target of targets) {
    for (const owner of target.textOwners || []) claimedNonDataSections.add(owner.sectionName);
    const auxContracts = context.rawAuxiliaryContracts?.has(target)
      ? context.rawAuxiliaryContracts.get(target)
      : (target.auxiliarySections || []);
    for (const aux of auxContracts || []) {
      if (typeof aux.outputSection === 'string') claimedNonDataSections.add(aux.outputSection);
      else if (Number.isInteger(aux.ownerRowIndex)) {
        const matchRow = rowByIndex.get(aux.ownerRowIndex);
        for (const s of matchRow?.slices || []) claimedNonDataSections.add(s.sectionName);
      }
    }
    if (target.retainedLiteralReferences) {
      const litStart = target.retainedLiteralReferences.romStart;
      const litEnd = litStart + target.retainedLiteralReferences.bytes;
      for (const row of context.model?.rows || []) {
        if (row.romStart < litEnd && row.romEndExclusive > litStart) {
          for (const s of row.slices || []) claimedNonDataSections.add(s.sectionName);
        }
      }
    }
  }
  const claimedDataSections = new Set();
  const unitLinkage = context.unitLinkage instanceof Map ? context.unitLinkage : new Map();
  const overlaysById = new Map((context.model?.overlays || []).map((o) => [o.descriptor_id, o]));
  const slicesByScope = new Map();
  for (const slice of context.model?.slices || []) {
    if (slice.vramStart < 0x80000000) continue;
    const scope = slice.overlayDescriptorId !== null
      ? `overlay:${slice.overlayDescriptorId}`
      : `slab:${slice.loadSlabId || slice.placementKind}`;
    if (!slicesByScope.has(scope)) slicesByScope.set(scope, []);
    slicesByScope.get(scope).push(slice);
  }
  const bssIntervalsByScope = new Map();
  const residentBootScope = 'slab:early-boot-linear';

  for (const unit of units) {
    if (groupIds.has(unit.id) || allTargetSymbols.has(unit.id.toLowerCase())) {
      fail(`unit id collides with group or target symbol: ${unit.id}`);
    }
    if (groupSources.has(unit.source.toLowerCase())) {
      fail(`unit source collides with compilationGroup source: ${unit.source}`);
    }
    tuSources.add(unit.source.toLowerCase());

    const selected = unit.members.map((memberSpec, memberIndex) => {
      const matches = targets.filter((target) => target.symbol === memberSpec.symbol && target.translationUnitId === unit.id);
      if (matches.length !== 1) fail(`indivisible member activation failed: ${unit.id}/${memberSpec.symbol}`);
      const target = matches[0];
      const memberAuxContracts = context.rawAuxiliaryContracts?.has(target)
        ? context.rawAuxiliaryContracts.get(target)
        : (target.auxiliarySections || []);
      const nativeTailAllowed = Boolean(target.nativeTextTail)
        && memberIndex === unit.members.length - 1
        && unit.compilerProfileId === compilerProfiles.DEFAULT_PROFILE_ID
        && target.nativeTextTail.schemaVersion === 2
        && !target.multiOwner && target.textOwners.length === 1
        && !target.row?.retainedPadding
        && memberAuxContracts.length === 0;
      if (target.source !== unit.source
          || compilerProfiles.targetCompilerProfileId(target) !== unit.compilerProfileId
          || target.compilationGroup || target.compilationGroupId
          || target.atomicText || target.auxiliaryProjection
          || (target.nativeTextTail && !nativeTailAllowed)
          || target.retainedLiteralReferences || target.reviewedPhysicalEntryOffset
          || logical.physicalInterface(target)
          || (target.multiOwner && !target.atomicText && target.textOwners?.[0]?.ownerSymbolInSlice !== false
            && target.textOwners?.[0]?.symbol !== target.symbol)
          || target.row?.ambiguous !== false
          || target.row?.primaryClass !== 'code') {
        fail(`incompatible producer mode for TU member: ${unit.id}/${target.symbol}`);
      }
      const padEdge = target.row?.retainedPadding?.edge || null;
      if (padEdge === 'both'
          || (padEdge === 'leading' && memberIndex !== 0)
          || (padEdge === 'terminal' && memberIndex !== unit.members.length - 1)) {
        fail(`retainedPadding cut is forbidden inside TU boundary: ${unit.id}/${target.symbol}`);
      }
      if (memberAuxContracts.length > 1) {
        fail(`TU member cannot own multiple auxiliary sections: ${unit.id}/${target.symbol}`);
      }
      return { memberSpec, memberIndex, target };
    });

    const firstTarget = selected[0].target;
    const finalTarget = selected[selected.length - 1].target;
    const directObject = compilerProfiles.isDirectObjectProfile(firstTarget.compilerProfile);
    const trailingNativeTextTail = finalTarget.nativeTextTail || null;
    if (trailingNativeTextTail) {
      if (directObject) fail(`direct-object TU does not support nativeTextTail: ${unit.id}`);
      if (firstTarget.romStartNumber % 16 !== 0 || firstTarget.vramStartNumber % 16 !== 0) {
        fail(`nativeTextTail TU base must be 16-byte aligned: ${unit.id}`);
      }
    }
    const allowReducedAlignment = directObject || Boolean(trailingNativeTextTail);
    const firstSlice = firstTarget.row.slices.find((s) => s.sectionName === firstTarget.sectionName);
    const placementOf = (ownerRow, ownerSectionName) => {
      const slice = ownerRow.slices.find((s) => s.sectionName === ownerSectionName);
      if (!slice) fail(`missing accepted slice ${ownerSectionName}`);
      return [slice.placementKind, slice.overlayDescriptorId, slice.loadSlabId, slice.overlaySection];
    };
    const firstPlacement = placementOf(firstTarget.row, firstTarget.sectionName);

    let tuCursor = 0;
    const owners = [];
    const functions = [];
    const boundMembers = [];
    const auxiliaries = [];
    const seenFnSymbols = new Set();
    const seenContinuationSymbols = new Set();

    for (const { memberSpec, memberIndex, target } of selected) {
      if (directObject) {
        if (memberSpec.local) fail(`IDO direct-object TU does not support local (static) members: ${unit.id}/${target.symbol}`);
        if (target.multiOwner || target.textOwners.length !== 1) {
          fail(`IDO direct-object TU does not support multiOwner members: ${unit.id}/${target.symbol}`);
        }
        if (target.compilerTextTrailingZeroBytes && memberIndex !== selected.length - 1) {
          fail(`compilerTextTrailingZeroBytes is only allowed on the final TU member: ${unit.id}/${target.symbol}`);
        }
      } else if (target.compilerTextTrailingZeroBytes) {
        fail(`KMC TU member cannot declare compilerTextTrailingZeroBytes: ${unit.id}/${target.symbol}`);
      }

      const memberTuOffset = tuCursor;
      for (const [ownerIndex, owner] of target.textOwners.entries()) {
        if (owner.romStartNumber !== firstTarget.romStartNumber + tuCursor
            || owner.vramStartNumber !== firstTarget.vramStartNumber + tuCursor
            || !same(placementOf(owner.row, owner.sectionName), firstPlacement)
            || target.overlayDescriptorId !== firstTarget.overlayDescriptorId
            || target.descriptorRawSha256 !== firstTarget.descriptorRawSha256) {
          fail(`TU member placement is not contiguous: ${unit.id}/${target.symbol} ${owner.sectionName}`);
        }
        const continuationSymbol = ownerIndex > 0 ? owner.symbol : null;
        if (continuationSymbol) {
          if (seenContinuationSymbols.has(continuationSymbol)) {
            fail(`duplicate TU continuation symbol: ${unit.id}/${continuationSymbol}`);
          }
          seenContinuationSymbols.add(continuationSymbol);
        }
        owners.push({
          memberIndex,
          memberSymbol: target.symbol,
          ownerIndex,
          rowIndex: owner.rowIndex,
          primaryId: owner.primaryId,
          chunkIndex: owner.chunkIndex,
          sectionName: owner.sectionName,
          symbol: owner.symbol,
          originalAssembly: owner.originalAssembly,
          originalAssemblySha256: owner.originalAssemblySha256,
          romStartNumber: owner.romStartNumber,
          romEndNumber: owner.romEndNumber,
          vramStartNumber: owner.vramStartNumber,
          vramEndNumber: owner.vramEndNumber,
          bytes: owner.bytes,
          expectedTextSha256: owner.expectedTextSha256,
          tuOffset: tuCursor,
          tuEnd: tuCursor + owner.bytes,
          alignment: ownerAlignmentForTu(tuCursor, allowReducedAlignment),
          ...(continuationSymbol ? { continuationSymbol } : {}),
        });
        tuCursor += owner.bytes;
      }

      if (memberSpec.local) {
        target.isLocalFunction = true;
        if (!Array.isArray(target.compilerTextFunctions) || target.compilerTextFunctions.length === 0
            || target.compilerTextFunctions[0].symbol !== target.symbol) {
          fail(`TU local member compilerTextFunctions drift: ${unit.id}/${target.symbol}`);
        }
        target.compilerTextFunctions[0].binding = 'LOCAL';
      }

      for (const fn of target.compilerTextFunctions) {
        if (seenFnSymbols.has(fn.symbol)) {
          fail(`duplicate function symbol inside TU ${unit.id}: ${fn.symbol}`);
        }
        seenFnSymbols.add(fn.symbol);
        const absOffset = memberTuOffset + fn.offsetNumber;
        functions.push({
          symbol: fn.symbol,
          memberIndex,
          offset: hex(absOffset),
          offsetNumber: absOffset,
          bytes: fn.bytes,
          binding: fn.binding,
          entryEvidence: fn.entryEvidence,
        });
      }

      boundMembers.push({
        symbol: target.symbol,
        local: memberSpec.local,
        tuOffset: memberTuOffset,
        bytes: target.bytes,
        rowIndex: target.rowIndex,
        sectionName: target.sectionName,
      });
      assigned.add(target.symbol);
    }

    const finalMember = boundMembers[boundMembers.length - 1];
    const trailingZeroBytes = trailingNativeTextTail
      ? trailingNativeTextTail.tail.bytes
      : (finalTarget.compilerTextTrailingZeroBytes || 0);
    if (directObject && tuCursor % 16 !== 0) {
      fail(`IDO direct-object TU total text size must be 16-byte aligned: ${unit.id} (${tuCursor} B)`);
    }
    if (trailingNativeTextTail) {
      if (![4, 8, 12].includes(trailingZeroBytes)
          || finalMember.tuOffset % 16 !== 0
          || tuCursor % 16 !== 0
          || finalTarget.bytes !== trailingNativeTextTail.functionBytes + trailingZeroBytes
          || trailingNativeTextTail.tail.offset !== trailingNativeTextTail.functionBytes
          || trailingNativeTextTail.ownerRowIndex !== finalTarget.rowIndex
          || trailingNativeTextTail.outputSection !== finalTarget.sectionName) {
        fail(`nativeTextTail TU alignment or extent contract drift: ${unit.id}/${finalTarget.symbol}`);
      }
      if (context.baserom) {
        const retailTail = context.baserom.subarray(
          finalTarget.romStartNumber + trailingNativeTextTail.functionBytes,
          finalTarget.romEndNumber,
        );
        if (retailTail.length !== trailingZeroBytes
            || !retailTail.equals(Buffer.alloc(trailingZeroBytes))
            || sha256Buffer(retailTail) !== trailingNativeTextTail.tail.sha256) {
          fail(`nativeTextTail TU retail zero-tail mismatch: ${unit.id}/${finalTarget.symbol}`);
        }
      }
    }
    for (const sym of seenContinuationSymbols) {
      if (seenFnSymbols.has(sym)) fail(`TU function collides with continuation boundary symbol: ${unit.id}/${sym}`);
    }
    const fnSum = functions.reduce((sum, fn) => sum + fn.bytes, 0);
    if (fnSum + trailingZeroBytes !== tuCursor) {
      fail(`TU function byte sum (${fnSum} + ${trailingZeroBytes}) does not equal TU extent (${tuCursor}): ${unit.id}`);
    }

    // Validate per-member intra-TU .text R_MIPS_26 addends.
    for (const { target } of selected) {
      for (const rel of target.expectedRelocations || []) {
        if (rel.type === 'R_MIPS_26' && rel.symbol === '.text') {
          if (typeof rel.addend !== 'string' || !/^0x[0-9A-F]{8}$/.test(rel.addend)) {
            fail(`TU member R_MIPS_26 .text relocation requires explicit TU-relative addend: ${unit.id}/${target.symbol} @ ${rel.offset}`);
          }
          const addend = Number.parseInt(rel.addend.slice(2), 16);
          if (addend < 0 || addend % 4 !== 0 || addend >= tuCursor - trailingZeroBytes) {
            fail(`TU member R_MIPS_26 .text addend out of bounds: ${unit.id}/${target.symbol} ${rel.addend}`);
          }
        } else if (rel.addend !== undefined) {
          fail(`unexpected addend on non-R_MIPS_26-.text relocation: ${unit.id}/${target.symbol} @ ${rel.offset}`);
        }
      }
    }

    const bindDataOwners = (kind, ownerSpecs, symbolSpecs) => {
      if (!Array.isArray(ownerSpecs) || ownerSpecs.length === 0) {
        return { owners: [], bytes: 0, vramStart: null, symbols: [] };
      }
      if (directObject) {
        fail(`direct-object TU does not support Tier 2 ${kind} ownership: ${unit.id}`);
      }
      let dataCursor = 0;
      let firstDataPlacement = null;
      let firstDataRom = null;
      let firstDataVram = null;
      const boundOwners = [];
      for (const [ownerIndex, spec] of ownerSpecs.entries()) {
        const rowIndex = typeof spec === 'number' ? spec : spec.rowIndex;
        const sliceIndex = typeof spec === 'number' ? null : spec.sliceIndex;
        const row = rowByIndex.get(rowIndex);
        if (!row || row.inputKind !== 'tracked-assembly' || row.primaryClass !== 'data'
            || row.ambiguous !== false || row.retainedPadding
            || !Array.isArray(row.slices) || row.slices.length === 0
            || !row.part || typeof row.part.name !== 'string' || !SAFE_SYMBOL.test(row.part.name)) {
          fail(`TU ${kind} row ${rowIndex} is not a clean assembly data owner: ${unit.id}`);
        }
        let slice;
        if (sliceIndex === null) {
          if (row.slices.length !== 1 || row.dataRowCut || row.slices[0].executable !== false) {
            fail(`TU ${kind} row ${rowIndex} is not a clean single-slice assembly data owner: ${unit.id}`);
          }
          slice = row.slices[0];
        } else {
          if (row.slices.length <= 1 || !row.dataRowCut
              || sliceIndex < 0 || sliceIndex >= row.slices.length
              || row.slices[sliceIndex].executable !== false) {
            fail(`TU ${kind} row ${rowIndex} slice ${sliceIndex} is not a clean data-cut slice owner: ${unit.id}`);
          }
          slice = row.slices[sliceIndex];
        }
        if (claimedNonDataSections.has(slice.sectionName) || claimedDataSections.has(slice.sectionName)) {
          fail(`TU ${kind} section ${slice.sectionName} collides with another active owner: ${unit.id}`);
        }
        const placement = [slice.placementKind, slice.overlayDescriptorId, slice.loadSlabId, slice.overlaySection];
        if (ownerIndex === 0) {
          firstDataPlacement = placement;
          firstDataRom = slice.romStart;
          firstDataVram = slice.vramStart;
          if (slice.overlayDescriptorId !== firstTarget.overlayDescriptorId) {
            fail(`TU ${kind} row ${rowIndex} overlay descriptor differs from TU text: ${unit.id}`);
          }
        } else if (slice.romStart !== firstDataRom + dataCursor
            || slice.vramStart !== firstDataVram + dataCursor
            || !same(placement, firstDataPlacement)) {
          fail(`TU ${kind} rows are not contiguous in ROM/VRAM/placement: ${unit.id} row ${rowIndex}`);
        }
        claimedDataSections.add(slice.sectionName);
        const originalSymbol = slice.sliceIndex === 0
          ? row.part.name
          : `__ob64_row_${String(row.index).padStart(4, '0')}_slice_${slice.sliceIndex}`;
        boundOwners.push({
          ownerIndex,
          rowIndex: row.index,
          sliceIndex: slice.sliceIndex,
          primaryId: row.primaryId,
          chunkIndex: row.part.chunkIndex,
          sectionName: slice.sectionName,
          originalSymbol,
          originalAssembly: row.part.file,
          originalAssemblySha256: row.part.sha256,
          romStartNumber: slice.romStart,
          romEndNumber: slice.romEndExclusive,
          vramStartNumber: slice.vramStart,
          vramEndNumber: slice.vramEndExclusive,
          bytes: slice.bytes,
          expectedBytesSha256: context.baserom ? sha256Buffer(context.baserom.subarray(slice.romStart, slice.romEndExclusive)) : null,
          tuOffset: dataCursor,
          tuEnd: dataCursor + slice.bytes,
        });
        dataCursor += slice.bytes;
      }
      for (const spec of symbolSpecs || []) {
        if (spec.offset + spec.bytes > dataCursor) {
          fail(`TU ${kind} symbol exceeds owned section span: ${unit.id}/${spec.symbol}`);
        }
        if (!spec.local && (seenFnSymbols.has(spec.symbol) || seenContinuationSymbols.has(spec.symbol)
            || allTargetSymbols.has(spec.symbol.toLowerCase()))) {
          fail(`TU ${kind} GLOBAL symbol collides with function symbol: ${unit.id}/${spec.symbol}`);
        }
      }
      return {
        owners: boundOwners,
        bytes: dataCursor,
        vramStart: firstDataVram,
        symbols: (symbolSpecs || []).map((s) => ({ ...s })),
      };
    };

    const boundRodata = bindDataOwners('rodata', unit.rodataOwnerRows, unit.rodataSymbols);
    const boundData = bindDataOwners('data', unit.dataOwnerRows, unit.dataSymbols);
    let boundBssContract = null;
    if (unit.bssContract) {
      if (directObject) {
        fail(`direct-object TU does not support Tier 2 bssContract: ${unit.id}`);
      }
      const bss = unit.bssContract;
      const scope = firstTarget.overlayDescriptorId !== null
        ? `overlay:${firstTarget.overlayDescriptorId}`
        : `slab:${firstSlice.loadSlabId || firstSlice.placementKind}`;
      const overlay = firstTarget.overlayDescriptorId !== null ? overlaysById.get(firstTarget.overlayDescriptorId) : null;
      const unitIntervals = [];
      if (bss.staticBaseNumber !== null) {
        unitIntervals.push({
          label: `${unit.id}:static`,
          start: bss.staticBaseNumber,
          end: bss.staticBaseNumber + bss.staticBytes,
        });
      }
      for (const spec of bss.commonSymbols) {
        if (seenFnSymbols.has(spec.symbol) || seenContinuationSymbols.has(spec.symbol)
            || allTargetSymbols.has(spec.symbol.toLowerCase())) {
          fail(`TU BSS common symbol collides with function symbol: ${unit.id}/${spec.symbol}`);
        }
        unitIntervals.push({
          label: `${unit.id}:${spec.symbol}`,
          start: spec.vramNumber,
          end: spec.vramNumber + spec.bytes,
        });
      }
      const scopeSlices = slicesByScope.get(scope) || [];
      const residentSlices = scope === residentBootScope ? [] : (slicesByScope.get(residentBootScope) || []);
      for (const iv of unitIntervals) {
        if (iv.start < 0x80000000 || iv.end > 0x80800000 || iv.end <= iv.start) {
          fail(`TU BSS interval outside KSEG0 RDRAM bounds: ${iv.label}`);
        }
        if (firstTarget.overlayDescriptorId !== null) {
          if (!overlay || overlay.bss_end_exclusive <= overlay.bss_start
              || iv.start < overlay.bss_start || iv.end > overlay.bss_end_exclusive) {
            fail(`TU overlay BSS interval outside overlay BSS bounds: ${iv.label}`);
          }
        }
        for (const s of [...scopeSlices, ...residentSlices]) {
          if (iv.start < s.vramEndExclusive && iv.end > s.vramStart) {
            fail(`TU BSS interval collides with accepted slice ${s.sectionName}: ${iv.label}`);
          }
        }
      }
      if (!bssIntervalsByScope.has(scope)) bssIntervalsByScope.set(scope, []);
      const scopeList = bssIntervalsByScope.get(scope);
      const residentList = scope === residentBootScope ? [] : (bssIntervalsByScope.get(residentBootScope) || []);
      const otherScopeLists = scope === residentBootScope
        ? [...bssIntervalsByScope.entries()].filter(([k]) => k !== residentBootScope).flatMap(([, v]) => v)
        : residentList;
      for (const iv of unitIntervals) {
        for (const existing of [...scopeList, ...otherScopeLists]) {
          if (iv.start < existing.end && iv.end > existing.start) {
            fail(`overlapping TU BSS VRAM intervals: ${iv.label} vs ${existing.label}`);
          }
        }
        scopeList.push(iv);
      }
      boundBssContract = {
        staticBase: bss.staticBase,
        staticBaseNumber: bss.staticBaseNumber,
        staticBytes: bss.staticBytes,
        staticSymbols: bss.staticSymbols.map((s) => ({ ...s })),
        commonSymbols: bss.commonSymbols.map((s) => ({ ...s })),
      };
    }
    const unitRelContract = unitLinkage.get(unit.id) || {};
    const expectedRodataRelocations = unitRelContract.rodataRelocations || [];
    const expectedDataRelocations = unitRelContract.dataRelocations || [];
    const validateDataRelBounds = (kind, rels, totalBytes) => {
      if (rels.length > 0 && totalBytes === 0) {
        fail(`TU ${kind} relocations require ${kind}Owners: ${unit.id}`);
      }
      for (const rel of rels) {
        const off = Number.parseInt(rel.offset.slice(2), 16);
        if (off < 0 || off % 4 !== 0 || off + 4 > totalBytes) {
          fail(`TU ${kind} relocation offset out of bounds: ${unit.id} @ ${rel.offset}`);
        }
        if (rel.addend !== undefined) {
          const add = Number.parseInt(rel.addend.slice(2), 16);
          if (rel.symbol === '.text' && (add < 0 || add >= tuCursor - trailingZeroBytes)) {
            fail(`TU ${kind} .text relocation addend out of bounds: ${unit.id} ${rel.addend}`);
          } else if (rel.symbol === '.rodata' && (boundRodata.bytes === 0 || add < 0 || add >= boundRodata.bytes)) {
            fail(`TU ${kind} .rodata relocation addend out of bounds: ${unit.id} ${rel.addend}`);
          } else if (rel.symbol === '.data' && (boundData.bytes === 0 || add < 0 || add >= boundData.bytes)) {
            fail(`TU ${kind} .data relocation addend out of bounds: ${unit.id} ${rel.addend}`);
          } else if (rel.symbol === '.bss' && (!boundBssContract || boundBssContract.staticBaseNumber === null || add < 0 || add >= boundBssContract.staticBytes)) {
            fail(`TU ${kind} .bss relocation addend out of bounds: ${unit.id} ${rel.addend}`);
          }
        }
      }
    };
    validateDataRelBounds('rodata', expectedRodataRelocations, boundRodata.bytes);
    validateDataRelBounds('data', expectedDataRelocations, boundData.bytes);

    const normalizedTu = {
      id: unit.id,
      source: unit.source,
      compilerProfileId: unit.compilerProfileId,
      tuTextSection: trailingNativeTextTail ? '.text' : unit.tuTextSection,
      romStart: firstTarget.romStartNumber,
      romEndExclusive: firstTarget.romStartNumber + tuCursor,
      vramStart: firstTarget.vramStartNumber,
      vramEndExclusive: firstTarget.vramStartNumber + tuCursor,
      bytes: tuCursor,
      trailingZeroBytes,
      trailingNativeTextTail: trailingNativeTextTail ? { ...trailingNativeTextTail } : null,
      directObject,
      members: boundMembers,
      owners,
      functions,
      auxiliaries: [],
      rodataOwners: boundRodata.owners,
      rodataBytes: boundRodata.bytes,
      rodataVramStart: boundRodata.vramStart,
      rodataSymbols: boundRodata.symbols,
      expectedRodataRelocations,
      dataOwners: boundData.owners,
      dataBytes: boundData.bytes,
      dataVramStart: boundData.vramStart,
      dataSymbols: boundData.symbols,
      expectedDataRelocations,
      bssContract: boundBssContract,
    };
    inputSet.bind(normalizedTu, inputSet.context(context.model));
    boundUnits.push(normalizedTu);

    for (const { memberIndex, target } of selected) {
      target.translationUnit = normalizedTu;
      target.tuMemberIndex = memberIndex;
      target.tuOffset = boundMembers[memberIndex].tuOffset;
    }

    // Resolve deferred auxiliary contracts now that target.translationUnit and target.tuOffset are bound.
    for (const { memberIndex, target } of selected) {
      if (context.rawAuxiliaryContracts?.has(target)) {
        target.auxiliarySections = active.resolveAuxiliarySectionContracts(
          context.model,
          context.baserom,
          target,
          context.rawAuxiliaryContracts.get(target),
        );
      }
      for (const aux of target.auxiliarySections || []) {
        auxiliaries.push({
          memberIndex,
          memberSymbol: target.symbol,
          target,
          auxiliary: aux,
          isEdgePadding: Boolean(logical.isEdgePaddingTarget(target)),
          inputSection: null,
        });
      }
    }

    // Assign and validate auxiliary input section names inside the TU object.
    if (directObject) {
      if (auxiliaries.length > 1 || (auxiliaries.length === 1 && !active.isRodataLiteralsAuxiliary(auxiliaries[0].auxiliary))) {
        fail(`IDO direct-object TU supports at most one rodata-literals auxiliary section: ${unit.id}`);
      }
      if (auxiliaries.length === 1) {
        auxiliaries[0].inputSection = '.rodata';
      }
    } else {
      const hasRodataLiterals = auxiliaries.some((entry) => active.isRodataLiteralsAuxiliary(entry.auxiliary));
      if (hasRodataLiterals) fail(`KMC TU does not support rodata-literals auxiliary sections: ${unit.id}`);
      const hasMixed = auxiliaries.some((entry) => active.isMixedAuxiliary(entry.auxiliary));
      if (hasMixed) {
        if (boundRodata.owners.length > 0) {
          fail(`KMC TU with switch-table-with-literals cannot combine with rodataOwners: ${unit.id}`);
        }
        if (auxiliaries.length !== 1) {
          fail(`KMC TU with switch-table-with-literals cannot combine multiple auxiliary sections: ${unit.id}`);
        }
        auxiliaries[0].inputSection = '.rodata';
      } else {
        for (const [auxIndex, entry] of auxiliaries.entries()) {
          if (entry.auxiliary.kind !== 'switch-table') {
            fail(`unsupported auxiliary kind in KMC TU ${unit.id}: ${entry.auxiliary.kind}`);
          }
          const secName = tuAuxiliarySectionName(unit.id, auxIndex);
          entry.inputSection = secName;
          entry.auxiliary.tuInputSection = secName;
        }
      }
    }
    normalizedTu.auxiliaries = auxiliaries.map(({ memberIndex, memberSymbol, auxiliary, isEdgePadding, inputSection }) => ({
      memberIndex,
      memberSymbol,
      auxiliary,
      isEdgePadding,
      inputSection,
    }));
    // Re-validate retained-padding producer & retained-auxiliary composition now that target.translationUnit is bound.
    const { retainedPaddingSlices } = require('./phase7_conventional');
    for (const { target } of selected) {
      if (context.logicalRegistry && target.row?.retainedPadding && target.textOwners.length === 1
          && target.sectionName === retainedPaddingSlices(target.row)?.body?.sectionName) {
        logical.assertRetainedPaddingProducer(
          context.logicalRegistry,
          target.row,
          target.ownerSymbol || target.symbol,
          target.compilerTextFunctions,
          target.compilerTextTrailingZeroBytes || 0,
          { allowPrimaryLocal: Boolean(target.isLocalFunction), tuAlignedSpan: normalizedTu.bytes },
        );
      }
      active.validateRetainedAuxiliaryComposition(target);
    }
  }

  for (const target of targets) {
    if (target.translationUnitId && !assigned.has(target.symbol)) {
      fail(`unknown translationUnit reference on target: ${target.symbol} (${target.translationUnitId})`);
    }
    if (!target.translationUnit) {
      if (tuSources.has(target.source.toLowerCase())) {
        fail(`non-TU target shares source file with a translation unit: ${target.symbol} (${target.source})`);
      }
      for (const rel of target.expectedRelocations || []) {
        if (rel.addend !== undefined) {
          fail(`non-TU target cannot specify addend on .rel.text relocation: ${target.symbol} @ ${rel.offset}`);
        }
      }
    }
  }
  return boundUnits;
}

function splitTuTextObject(inputBuffer, tu) {
  return splitTranslationUnitTextSection(
    inputBuffer,
    tu.tuTextSection,
    tu.owners.map((owner) => ({
      sectionName: owner.sectionName,
      bytes: owner.bytes,
      ...(owner.continuationSymbol ? { continuationSymbol: owner.continuationSymbol } : {}),
    })),
    tu.functions,
    {
      trailingZeroBytes: tu.trailingZeroBytes,
      allowReducedOwnerAlignment: Boolean(tu.directObject || tu.trailingNativeTextTail),
      allowNativeTextSection: Boolean(tu.trailingNativeTextTail),
    },
  );
}

function splitTuObject(inputBuffer, tu) {
  const textSplit = splitTuTextObject(inputBuffer, tu);
  let buffer = textSplit.buffer;
  let rodataSplit = null;
  let dataSplit = null;
  if ((tu.rodataOwners || []).length > 0) {
    rodataSplit = splitTuDataSection(
      buffer,
      tuRodataSectionName(tu.id),
      tu.rodataOwners.map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        vramStart: owner.vramStartNumber,
      })),
      tu.rodataSymbols,
    );
    buffer = rodataSplit.buffer;
  }
  if ((tu.dataOwners || []).length > 0) {
    dataSplit = splitTuDataSection(
      buffer,
      tuDataSectionName(tu.id),
      tu.dataOwners.map((owner) => ({
        sectionName: owner.sectionName,
        bytes: owner.bytes,
        vramStart: owner.vramStartNumber,
      })),
      tu.dataSymbols,
    );
    buffer = dataSplit.buffer;
  }
  return {
    ...textSplit,
    buffer,
    ...(rodataSplit ? { rodataSplit } : {}),
    ...(dataSplit ? { dataSplit } : {}),
  };
}

function verifyRawToRenamedIdoTuObject(rawBytes, renamedBytes, tu, profile) {
  const label = `IDO TU object conversion ${tu.id}`;
  const rawElf = parseElf32BigEndian(rawBytes);
  const renamedElf = parseElf32BigEndian(renamedBytes);
  if (rawElf.header.type !== 1 || rawElf.header.machine !== 8 || rawElf.header.phnum !== 0 || rawElf.header.phoff !== 0) {
    fail(`${label} (raw) is not a relocatable big-endian MIPS ELF object`);
  }
  if (profile && Array.isArray(profile.compileFlags) && profile.compileFlags.includes('-mips2')) {
    if (((rawElf.header.flags >>> 28) & 0xf) !== 1 || (rawElf.header.flags & 0x6) !== 0) {
      fail(`${label} (raw) ELF e_flags drift: ${hex(rawElf.header.flags)}`);
    }
  }
  for (const forbidden of IDO_FORBIDDEN_DATA_SECTIONS) {
    const sec = rawElf.sections.find((candidate) => candidate.name === forbidden && candidate.size > 0);
    if (sec) fail(`${label} (raw) unexpectedly owns ${forbidden} bytes`);
  }
  if (rawElf.sections.some((sec) => sec.name.startsWith('.gptab.') && sec.size > 0)) {
    fail(`${label} (raw) unexpectedly owns GP-table bytes`);
  }
  if (rawElf.symbols.some((sym) => [0xfff2, 0xff00, 0xff03].includes(sym.sectionIndex) && sym.size !== 0)) {
    fail(`${label} (raw) unexpectedly owns COMMON storage`);
  }
  const rawTexts = rawElf.sections.filter((sec) => sec.name === '.text');
  if (rawTexts.length !== 1 || rawTexts[0].type !== 1 || rawTexts[0].flags !== 6
      || rawTexts[0].alignment !== 16 || rawTexts[0].size !== tu.bytes) {
    fail(`${label} (raw) .text shape drift`);
  }
  const rawRodatas = rawElf.sections.filter((sec) => sec.name === '.rodata' && sec.size > 0);
  if (tu.auxiliaries.length === 0) {
    if (rawRodatas.length !== 0) fail(`${label} (raw) unexpectedly emits .rodata`);
  } else {
    const aux = tu.auxiliaries[0].auxiliary;
    if (rawRodatas.length !== 1 || rawRodatas[0].type !== 1 || rawRodatas[0].flags !== 2
        || rawRodatas[0].alignment !== 16 || rawRodatas[0].size !== aux.bytes) {
      fail(`${label} (raw) .rodata shape drift`);
    }
  }
  const allowedAlloc = new Set(['.text', '.reginfo', ...(tu.auxiliaries.length ? ['.rodata'] : [])]);
  const unexpectedAlloc = rawElf.sections.filter((sec) => sec.size > 0 && (sec.flags & 2) !== 0 && !allowedAlloc.has(sec.name));
  if (unexpectedAlloc.length > 0) fail(`${label} (raw) owns uncontracted allocated section: ${unexpectedAlloc[0].name}`);
  if (rawElf.sections.some((sec) => sec.size > 0 && (sec.flags & 1) !== 0)) {
    fail(`${label} (raw) unexpectedly owns writable bytes`);
  }
  if (renamedElf.header.type !== 1 || renamedElf.header.machine !== 8
      || renamedElf.header.phnum !== 0 || renamedElf.header.phoff !== 0
      || renamedElf.header.flags !== rawElf.header.flags) {
    fail(`${label} changed ELF header identity`);
  }
  if (renamedElf.sections.some((sec) => sec.name === '.mdebug')) fail(`${label} failed to strip .mdebug`);
  if (renamedElf.sections.some((sec) => sec.name === '.text' && sec.size > 0)) fail(`${label} retained nonempty .text`);
  const renamedTexts = renamedElf.sections.filter((sec) => sec.name === tu.tuTextSection);
  if (renamedTexts.length !== 1 || renamedTexts[0].type !== 1 || renamedTexts[0].flags !== 6
      || renamedTexts[0].alignment !== 16 || renamedTexts[0].size !== tu.bytes) {
    fail(`${label} renamed TU text section shape drift`);
  }
  const rawTextBytes = Buffer.from(elfSectionBytes(rawElf, rawTexts[0]));
  const renamedTextBytes = Buffer.from(elfSectionBytes(renamedElf, renamedTexts[0]));
  if (!rawTextBytes.equals(renamedTextBytes)) fail(`${label} altered text bytes`);
  if (rawRodatas.length === 1) {
    const renRo = renamedElf.sections.filter((sec) => sec.name === '.rodata');
    if (renRo.length !== 1 || renRo[0].type !== 1 || renRo[0].flags !== 2
        || renRo[0].alignment !== 16 || renRo[0].size !== rawRodatas[0].size
        || !Buffer.from(elfSectionBytes(rawElf, rawRodatas[0])).equals(Buffer.from(elfSectionBytes(renamedElf, renRo[0])))) {
      fail(`${label} altered .rodata section`);
    }
  } else if (renamedElf.sections.some((sec) => sec.name === '.rodata' && sec.size > 0)) {
    fail(`${label} introduced unexpected .rodata bytes`);
  }
  const fnSig = (elf, sec) => elf.symbols
    .filter((sym) => sym.sectionIndex === sec.index && sym.symbolType === 2)
    .map((sym) => ({ name: sym.name, value: sym.value, size: sym.size, binding: sym.binding, visibility: sym.visibility }))
    .sort((a, b) => a.value - b.value || a.name.localeCompare(b.name));
  if (!same(fnSig(rawElf, rawTexts[0]), fnSig(renamedElf, renamedTexts[0]))) {
    fail(`${label} altered defined text function symbols`);
  }
  return {
    rawFlags: rawElf.header.flags,
    rawTextSha256: sha256Buffer(rawTextBytes),
    renamedTextSha256: sha256Buffer(renamedTextBytes),
  };
}

function validateTuAllocatedSections(elf, tu, allowReginfo, label, options = {}) {
  const active = require('./active_targets');
  const allowUnprojectedBss = Boolean(options.allowUnprojectedBss && tu.bssContract);
  const allowStaticBss = Boolean(allowUnprojectedBss && tu.bssContract.staticBaseNumber !== null);
  const acceptedAlloc = new Set([
    ...tu.owners.map((owner) => owner.sectionName),
    ...tu.auxiliaries.map((entry) => entry.inputSection),
    ...(tu.rodataOwners || []).map((owner) => owner.sectionName),
    ...(tu.dataOwners || []).map((owner) => owner.sectionName),
    ...(allowStaticBss ? ['.bss'] : []),
    ...(allowReginfo ? ['.reginfo'] : []),
  ]);
  const unexpectedAlloc = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 2) !== 0 && !acceptedAlloc.has(section.name)
  ));
  if (unexpectedAlloc.length > 0) {
    fail(`${label} owns uncontracted allocated section: ${tu.id} ${unexpectedAlloc[0].name}`);
  }
  const acceptedWritable = new Set([
    ...(tu.dataOwners || []).map((owner) => owner.sectionName),
    ...(allowStaticBss ? ['.bss'] : []),
    ...(allowReginfo
      ? tu.auxiliaries
        .filter((entry) => active.isMixedAuxiliary(entry.auxiliary) && entry.auxiliary.sourceObjectPrefix
          && same(entry.auxiliary.sourceObjectPrefix.sectionFlags, ['SHF_WRITE']))
        .map((entry) => entry.inputSection)
      : []),
  ]);
  const unexpectedWritable = elf.sections.filter((section) => (
    section.size > 0 && (section.flags & 1) !== 0 && !acceptedWritable.has(section.name)
  ));
  if (unexpectedWritable.length > 0) {
    fail(`${label} unexpectedly owns writable bytes: ${tu.id} ${unexpectedWritable[0].name}`);
  }
  const dataSec = elf.sections.find((candidate) => candidate.name === '.data');
  if (dataSec && dataSec.size !== 0) fail(`${label} unexpectedly owns .data bytes: ${tu.id}`);
  const bssSec = elf.sections.find((candidate) => candidate.name === '.bss');
  if (!allowStaticBss && bssSec && bssSec.size !== 0) fail(`${label} unexpectedly owns .bss bytes: ${tu.id}`);
  if (!allowUnprojectedBss && elf.symbols.some((symbol) => [0xfff2, 0xff00, 0xff03].includes(symbol.sectionIndex) && symbol.size !== 0)) {
    fail(`${label} unexpectedly owns COMMON storage: ${tu.id}`);
  }
  if (allowUnprojectedBss && elf.symbols.some((symbol) => [0xff00, 0xff03].includes(symbol.sectionIndex) && symbol.size !== 0)) {
    fail(`${label} unexpectedly owns processor-specific COMMON storage: ${tu.id}`);
  }
}

function validateTuUnprojectedBss(elf, tu, label) {
  const bss = tu.bssContract;
  if (!bss) return;
  const bssSecs = elf.sections.filter((sec) => sec.name === '.bss');
  if (bss.staticBaseNumber !== null) {
    if (bssSecs.length !== 1 || bssSecs[0].type !== 8 || bssSecs[0].flags !== 3
        || bssSecs[0].alignment !== 16 || bssSecs[0].size !== bss.staticBytes || bssSecs[0].address !== 0) {
      fail(`${label} TU .bss section shape drift: ${tu.id}`);
    }
    const inBss = elf.symbols.filter((sym) => sym.sectionIndex === bssSecs[0].index);
    let secAnchors = 0;
    const objects = [];
    for (const sym of inBss) {
      if (sym.symbolType === 3) {
        if (sym.name !== '' || sym.binding !== 0 || sym.value !== 0 || sym.size !== 0 || sym.visibility !== 0) {
          fail(`${label} TU .bss STT_SECTION drift: ${tu.id}`);
        }
        secAnchors += 1;
        continue;
      }
      if (sym.symbolType !== 1 || sym.binding !== 0 || sym.visibility !== 0) {
        fail(`${label} TU .bss unexpected symbol: ${tu.id} ${sym.name}`);
      }
      objects.push(sym);
    }
    if (secAnchors !== 1 || objects.length !== bss.staticSymbols.length) {
      fail(`${label} TU .bss symbol census drift: ${tu.id}`);
    }
    for (const spec of bss.staticSymbols) {
      const matches = objects.filter((sym) => sym.name === spec.symbol);
      if (matches.length !== 1 || matches[0].value !== spec.offset || matches[0].size !== spec.bytes) {
        fail(`${label} TU .bss static symbol drift: ${tu.id} ${spec.symbol}`);
      }
    }
  } else if (bssSecs.some((sec) => sec.size !== 0)) {
    fail(`${label} TU unexpectedly owns .bss bytes: ${tu.id}`);
  }
  const actualCommons = elf.symbols.filter((sym) => sym.sectionIndex === 0xfff2);
  if (actualCommons.length !== bss.commonSymbols.length) {
    fail(`${label} TU SHN_COMMON census drift: ${tu.id}`);
  }
  for (const spec of bss.commonSymbols) {
    const matches = actualCommons.filter((sym) => sym.name === spec.symbol);
    const allByName = elf.symbols.filter((sym) => sym.name === spec.symbol);
    if (matches.length !== 1 || allByName.length !== 1
        || matches[0].binding !== 1 || matches[0].symbolType !== 1
        || matches[0].value !== spec.align || matches[0].size !== spec.bytes || matches[0].visibility !== 0) {
      fail(`${label} TU SHN_COMMON symbol drift: ${tu.id} ${spec.symbol}`);
    }
  }
}

function validateTuDataSections(elf, tu, label) {
  const { tuDataRelocationRecords } = require('./phase8/relocations');
  for (const [kind, owners, expectedSymbols, expectedFlags, expectedRels] of [
    ['rodata', tu.rodataOwners || [], tu.rodataSymbols || [], 2, tu.expectedRodataRelocations || []],
    ['data', tu.dataOwners || [], tu.dataSymbols || [], 3, tu.expectedDataRelocations || []],
  ]) {
    if (owners.length === 0) continue;
    const sectionsByName = new Map();
    for (const owner of owners) {
      const matches = elf.sections.filter((sec) => sec.name === owner.sectionName);
      if (matches.length !== 1 || matches[0].type !== 1 || matches[0].flags !== expectedFlags
          || matches[0].size !== owner.bytes) {
        fail(`${label} TU ${kind} owner section shape drift: ${tu.id} ${owner.sectionName}`);
      }
      sectionsByName.set(owner.sectionName, { owner, section: matches[0] });
    }
    const sectionIndexSet = new Set([...sectionsByName.values()].map((rec) => rec.section.index));
    const inSec = elf.symbols.filter((sym) => sectionIndexSet.has(sym.sectionIndex));
    const objects = [];
    for (const sym of inSec) {
      if (sym.symbolType === 3) {
        if (sym.name !== '' || sym.binding !== 0 || sym.value !== 0 || sym.size !== 0 || sym.visibility !== 0) {
          fail(`${label} TU ${kind} STT_SECTION symbol drift: ${tu.id}`);
        }
        continue;
      }
      if (sym.symbolType !== 1) {
        fail(`${label} TU ${kind} unexpected non-object symbol: ${tu.id} ${sym.name}`);
      }
      objects.push(sym);
    }
    if (objects.length !== expectedSymbols.length) {
      fail(`${label} TU ${kind} symbol census drift: ${tu.id} (expected ${expectedSymbols.length}, got ${objects.length})`);
    }
    for (const spec of expectedSymbols) {
      const owner = owners.find((o) => spec.offset >= o.tuOffset && spec.offset < o.tuEnd);
      if (!owner) fail(`${label} TU ${kind} symbol owner drift: ${tu.id} ${spec.symbol}`);
      const rec = sectionsByName.get(owner.sectionName);
      const expectedBinding = spec.local ? 0 : 1;
      const expectedValue = spec.offset - owner.tuOffset;
      const matches = objects.filter((sym) => sym.name === spec.symbol && sym.sectionIndex === rec.section.index);
      const globalMatches = spec.local ? matches : elf.symbols.filter((sym) => sym.name === spec.symbol);
      if (matches.length !== 1 || globalMatches.length !== 1
          || matches[0].value !== expectedValue
          || matches[0].size !== spec.bytes
          || matches[0].binding !== expectedBinding
          || matches[0].visibility !== 0) {
        fail(`${label} TU ${kind} symbol drift: ${tu.id} ${spec.symbol}`);
      }
    }
    const actualRels = tuDataRelocationRecords(elf, tu, kind);
    if (!same(actualRels, expectedRels)) {
      fail(`${label} TU ${kind} relocation contract drift: ${tu.id}`);
    }
  }
}

function validateTuCompleteFunctions(elf, tu, label) {
  const sectionsByName = new Map();
  for (const owner of tu.owners) {
    const matches = elf.sections.filter((sec) => sec.name === owner.sectionName);
    if (matches.length !== 1 || matches[0].type !== 1 || (matches[0].flags & 6) !== 6
        || matches[0].size !== owner.bytes || matches[0].alignment !== owner.alignment) {
      fail(`${label} owner section shape drift: ${tu.id} ${owner.sectionName}`);
    }
    sectionsByName.set(owner.sectionName, { owner, section: matches[0] });
  }
  const sectionIndexSet = new Set([...sectionsByName.values()].map((record) => record.section.index));
  const continuationMarkers = new Set(tu.owners.filter((o) => o.continuationSymbol).map((o) => o.continuationSymbol));
  for (const owner of tu.owners) {
    if (!owner.continuationSymbol) continue;
    const rec = sectionsByName.get(owner.sectionName);
    const matches = elf.symbols.filter((sym) => sym.name === owner.continuationSymbol);
    if (matches.length !== 1 || matches[0].sectionIndex !== rec.section.index
        || matches[0].value !== 0 || matches[0].size !== 0
        || matches[0].binding !== 1 || matches[0].symbolType !== 2 || matches[0].visibility !== 0) {
      fail(`${label} continuation boundary symbol drift: ${tu.id} ${owner.continuationSymbol}`);
    }
  }
  const actual = elf.symbols.filter((sym) => sym.symbolType === 2 && sectionIndexSet.has(sym.sectionIndex)
    && !continuationMarkers.has(sym.name));
  if (actual.length !== tu.functions.length) {
    fail(`${label} TU function census drift: ${tu.id} (expected ${tu.functions.length}, got ${actual.length})`);
  }
  for (const fn of tu.functions) {
    const owner = tu.owners.find((o) => fn.offsetNumber >= o.tuOffset && fn.offsetNumber < o.tuEnd);
    if (!owner) fail(`${label} TU function owner resolution drift: ${tu.id} ${fn.symbol}`);
    const rec = sectionsByName.get(owner.sectionName);
    const expectedBinding = fn.binding === 'GLOBAL' ? 1 : 0;
    const expectedValue = fn.offsetNumber - owner.tuOffset;
    const matches = actual.filter((sym) => sym.name === fn.symbol && sym.sectionIndex === rec.section.index);
    const globalMatches = fn.binding === 'GLOBAL' ? elf.symbols.filter((sym) => sym.name === fn.symbol) : matches;
    if (matches.length !== 1 || globalMatches.length !== 1
        || matches[0].value !== expectedValue
        || matches[0].size !== fn.bytes
        || matches[0].binding !== expectedBinding
        || matches[0].visibility !== 0) {
      fail(`${label} TU function symbol drift: ${tu.id} ${fn.symbol}`);
    }
  }
}

function artifactRecords(target, root, files = null) {
  const tc = require('./text_contract');
  const directObject = Boolean(target.translationUnit.directObject);
  const record = (role, relative) => (
    files
      ? { ...tc.artifact(path.dirname(files[role]), path.basename(files[role])), path: relative }
      : tc.artifact(root, relative)
  );
  if (directObject) {
    return {
      compilationInput: record('compilationInput', target.source),
      compilerAssembly: null,
      assemblerInput: null,
      rawCompilerObject: record('rawCompilerObject', objectPath(target, '.raw-compiler-object.o')),
      unsplitAssemblerObject: record('unsplitAssemblerObject', objectPath(target, '.assembler-object.o')),
      rawObject: record('rawObject', objectPath(target, '.source-object.o')),
      strippedObject: record('strippedObject', objectPath(target)),
    };
  }
  return {
    compilationInput: record('compilationInput', target.source),
    compilerAssembly: record('compilerAssembly', assemblyPath(target)),
    assemblerInput: record('assemblerInput', assemblyPath(target, '.s')),
    unsplitAssemblerObject: record('unsplitAssemblerObject', objectPath(target, '.assembler-object.o')),
    rawObject: record('rawObject', objectPath(target, '.source-object.o')),
    ...(target.translationUnit.bssContract
      ? { stripIntermediateObject: record('stripIntermediateObject', objectPath(target, '.strip-intermediate.o')) }
      : {}),
    strippedObject: record('strippedObject', objectPath(target)),
  };
}

function verifyTuNativeTextTail(unsplitElf, rawElf, strippedElf, tu) {
  const ntt = tu.trailingNativeTextTail;
  if (!ntt) return;
  const tailBytes = ntt.tail.bytes;
  const codeEnd = tu.bytes - tailBytes;
  const texts = unsplitElf.sections.filter((sec) => sec.name === '.text');
  if (texts.length !== 1) fail(`TU nativeTextTail .text census drift: ${tu.id}`);
  const textSec = texts[0];
  if (textSec.type !== 1 || textSec.flags !== 6 || textSec.alignment !== 16
      || textSec.size !== tu.bytes || textSec.address !== 0) {
    fail(`TU nativeTextTail .text shape drift: ${tu.id}`);
  }
  let markers = 0;
  for (const sym of unsplitElf.symbols.filter((s) => s.sectionIndex === textSec.index)) {
    if (sym.symbolType === 2) continue;
    const isMarker = sym.name === 'gcc2_compiled.' && sym.symbolType === 1
      && sym.binding === 0 && sym.value === 0 && sym.size === 0 && sym.visibility === 0;
    if (isMarker) { markers += 1; continue; }
    if (sym.symbolType !== 3 || sym.name !== '' || sym.binding !== 0
        || sym.value !== 0 || sym.size !== 0 || sym.visibility !== 0) {
      fail(`TU nativeTextTail unexpected .text symbol: ${tu.id} ${sym.name}`);
    }
  }
  if (markers !== 1 || unsplitElf.symbols.filter((s) => s.name === 'gcc2_compiled.').length !== 1) {
    fail(`TU nativeTextTail compiler marker drift: ${tu.id}`);
  }
  const textBytes = Buffer.from(elfSectionBytes(unsplitElf, textSec));
  const zeroBuf = Buffer.alloc(tailBytes);
  const unsplitTail = textBytes.subarray(codeEnd);
  if (unsplitTail.length !== tailBytes || !unsplitTail.equals(zeroBuf)
      || sha256Buffer(unsplitTail) !== ntt.tail.sha256) {
    fail(`TU nativeTextTail unsplit tail bytes drift: ${tu.id}`);
  }
  const lastOwner = tu.owners[tu.owners.length - 1];
  for (const [label, elf] of [['source object', rawElf], ['final object', strippedElf]]) {
    const sec = elf.sections.find((s) => s.name === lastOwner.sectionName);
    if (!sec) fail(`TU nativeTextTail missing final owner section in ${label}: ${tu.id}`);
    const sliceTail = Buffer.from(elfSectionBytes(elf, sec)).subarray(lastOwner.bytes - tailBytes);
    if (sliceTail.length !== tailBytes || !sliceTail.equals(zeroBuf)
        || sha256Buffer(sliceTail) !== ntt.tail.sha256) {
      fail(`TU nativeTextTail split tail bytes drift in ${label}: ${tu.id}`);
    }
    const relSec = elf.sections.find((s) => s.name === `.rel${lastOwner.sectionName}`);
    if (relSec) {
      for (let i = 0; i < relSec.size; i += 8) {
        const off = elf.buffer.readUInt32BE(relSec.offset + i);
        if (off + 4 > lastOwner.bytes - tailBytes) {
          fail(`TU nativeTextTail split relocation enters tail in ${label}: ${tu.id}`);
        }
      }
    }
  }
  const pending = new Map();
  for (const r of unsplitElf.sections.filter((s) => s.type === 9 || s.type === 4)) {
    if (r.type !== 9 || r.entrySize !== 8 || r.size % 8 !== 0) {
      fail(`TU nativeTextTail REL section shape drift: ${tu.id} ${r.name}`);
    }
    for (let i = 0; i < r.size; i += 8) {
      const off = unsplitElf.buffer.readUInt32BE(r.offset + i);
      const info = unsplitElf.buffer.readUInt32BE(r.offset + i + 4);
      const type = info & 255;
      const symIdx = info >>> 8;
      const sym = unsplitElf.symbols.find((s) => s.symbolTableIndex === r.link && s.symbolIndex === symIdx);
      const owner = unsplitElf.sections[r.info];
      if (!sym || !owner || off % 4 !== 0 || off + 4 > owner.size) {
        fail(`TU nativeTextTail REL bounds drift: ${tu.id} ${r.name}`);
      }
      if (owner.index === textSec.index && off + 4 > codeEnd) {
        fail(`TU nativeTextTail relocation inside tail: ${tu.id}`);
      }
      if (sym.sectionIndex !== textSec.index) continue;
      const word = unsplitElf.buffer.readUInt32BE(owner.offset + off);
      const key = `${r.index}:${symIdx}`;
      const checkDest = (addend) => {
        const dest = (sym.value + addend) >>> 0;
        if (dest % 4 !== 0 || dest + 4 > codeEnd) {
          fail(`TU nativeTextTail text reference enters tail or exits code: ${tu.id}`);
        }
      };
      if (type === 4) checkDest((word & 0x03ffffff) * 4);
      else if (type === 2) checkDest(word);
      else if (type === 5) {
        if (!pending.has(key)) pending.set(key, []);
        pending.get(key).push(word);
      } else if (type === 6) {
        if (!pending.has(key)) fail(`TU nativeTextTail unpaired text LO16: ${tu.id}`);
        for (const hi of pending.get(key)) {
          checkDest((((hi & 65535) << 16) + ((word << 16) >> 16)) >>> 0);
        }
        pending.delete(key);
      } else {
        fail(`TU nativeTextTail unsupported text relocation type ${type}: ${tu.id}`);
      }
    }
  }
  if (pending.size !== 0) fail(`TU nativeTextTail unpaired text HI16: ${tu.id}`);
  for (let off = lastOwner.tuOffset; off < codeEnd; off += 4) {
    const word = textBytes.readUInt32BE(off);
    const op = word >>> 26;
    if ([1, 4, 5, 6, 7, 20, 21, 22, 23].includes(op)
        || ([16, 17, 18].includes(op) && ((word >>> 21) & 31) === 8)) {
      const dest = off + 4 + ((word << 16) >> 16) * 4;
      if (dest < lastOwner.tuOffset || dest + 4 > codeEnd) {
        fail(`TU nativeTextTail final function branch escapes code into tail: ${tu.id}`);
      }
    }
  }
}

function loadSharedTuEvidence(target, root, files = null) {
  const tu = target.translationUnit;
  const directObject = Boolean(tu.directObject);
  const artifacts = artifactRecords(target, root, files);
  const tuKey = hash({ tu: tuIdentity(tu), artifacts, root: root ? path.resolve(root) : null, files });
  let shared = tuEvidenceScope && tuEvidenceScope.producers.get(tuKey);
  if (!shared) {
    const read = (role) => fs.readFileSync(files ? files[role] : path.join(root, ...artifacts[role].path.split('/')));
    let directObjectEvidence = null;
    if (directObject) {
      const rawCompilerBytes = read('rawCompilerObject');
      const unsplitBytes = read('unsplitAssemblerObject');
      const converted = verifyRawToRenamedIdoTuObject(rawCompilerBytes, unsplitBytes, tu, target.compilerProfile);
      directObjectEvidence = {
        schemaVersion: 1,
        compilerProfile: tu.compilerProfileId,
        rawFlags: converted.rawFlags,
        rawTextSha256: converted.rawTextSha256,
        renamedTextSha256: converted.renamedTextSha256,
      };
    } else {
      const compilerBytes = read('compilerAssembly');
      const adjustedBytes = read('assemblerInput');
      const { adjustTuAssembly } = require('./phase8/assembly');
      const expectedAdjusted = adjustTuAssembly(compilerBytes, tu);
      if (!expectedAdjusted.equals(adjustedBytes)) {
        fail(`TU section-adjusted assembly provenance drift: ${tu.id}`);
      }
    }
    const unsplitBytes = read('unsplitAssemblerObject');
    const rawBytes = read('rawObject');
    const strippedBytes = read('strippedObject');
    const splitResult = splitTuObject(unsplitBytes, tu);
    if (!splitResult.buffer.equals(rawBytes)) {
      fail(`TU text split is not independently reproducible: ${tu.id}`);
    }
    const rawElf = parseElf32BigEndian(rawBytes);
    const strippedElf = parseElf32BigEndian(strippedBytes);
    if (tu.trailingNativeTextTail) {
      verifyTuNativeTextTail(parseElf32BigEndian(unsplitBytes), rawElf, strippedElf, tu);
    }
    validateTuAllocatedSections(rawElf, tu, true, 'TU source object', { allowUnprojectedBss: true });
    validateTuCompleteFunctions(rawElf, tu, 'TU source object');
    validateTuDataSections(rawElf, tu, 'TU source object');
    validateTuUnprojectedBss(rawElf, tu, 'TU source object');
    if (tu.bssContract) {
      const stripIntermediateBytes = read('stripIntermediateObject');
      const stripIntermediateElf = parseElf32BigEndian(stripIntermediateBytes);
      validateTuAllocatedSections(stripIntermediateElf, tu, false, 'TU strip intermediate', { allowUnprojectedBss: true });
      validateTuUnprojectedBss(stripIntermediateElf, tu, 'TU strip intermediate');
      const projectedBss = projectTuBss(stripIntermediateBytes, tu.bssContract);
      if (!projectedBss.buffer.equals(strippedBytes)) {
        fail(`TU BSS projection is not independently reproducible: ${tu.id}`);
      }
    }
    if (directObject) {
      const forbidden = IDO_FORBIDDEN_FINAL_SECTIONS.filter((name) => strippedElf.sections.some((sec) => sec.name === name));
      if (forbidden.length > 0) fail(`linked IDO TU retained forbidden ancillary section: ${tu.id} ${forbidden[0]}`);
    } else {
      const forbidden = ['.reginfo', '.pdr', '.comment', '.note'].filter((name) => strippedElf.sections.some((sec) => sec.name === name));
      if (forbidden.length > 0) fail(`linked KMC TU retained forbidden ancillary section: ${tu.id} ${forbidden[0]}`);
    }
    validateTuAllocatedSections(strippedElf, tu, false, 'TU final object');
    validateTuCompleteFunctions(strippedElf, tu, 'TU final object');
    validateTuDataSections(strippedElf, tu, 'TU final object');
    for (const owner of [...tu.owners, ...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
      const rawSec = rawElf.sections.find((s) => s.name === owner.sectionName);
      const strSec = strippedElf.sections.find((s) => s.name === owner.sectionName);
      if (!rawSec || !strSec || !Buffer.from(elfSectionBytes(rawElf, rawSec)).equals(Buffer.from(elfSectionBytes(strippedElf, strSec)))) {
        fail(`ancillary removal changed TU owner bytes: ${tu.id} ${owner.sectionName}`);
      }
    }
    const trackedFiles = Object.entries(artifacts)
      .filter(([, rec]) => rec !== null)
      .map(([role, rec]) => [files ? files[role] : path.join(root, ...rec.path.split('/')), rec]);
    shared = {
      key: tuKey,
      files: trackedFiles,
      value: {
        artifacts,
        directObjectEvidence,
        splitResult,
        rawElf,
        strippedElf,
        allRawRelocations: require('./phase8/relocations').rawRelocationRecords(rawElf),
      },
    };
    if (tuEvidenceScope && root && !files) {
      tuEvidenceScope.producers.set(tuKey, shared);
      const rawPath = path.join(root, ...artifacts.rawObject.path.split('/'));
      tuEvidenceScope.rawElfs.set(`${path.resolve(rawPath)}\0${artifacts.rawObject.sha256}`, rawElf);
    }
  }
  return shared.value;
}

function contract(target) {
  const tu = target.translationUnit;
  if (!tu) fail('contract requires a translation-unit target');
  const tc = require('./text_contract');
  const memberOwners = target.textOwners || [];
  const profileId = compilerProfiles.targetCompilerProfileId(target);
  return {
    ...(profileId !== compilerProfiles.DEFAULT_PROFILE_ID ? { compilerProfile: profileId } : {}),
    ...(target.compilerTextTrailingZeroBytes ? { compilerTextTrailingZeroBytes: target.compilerTextTrailingZeroBytes } : {}),
    schemaVersion: 16,
    mode: 'translation-unit',
    translationUnit: {
      id: tu.id,
      source: tu.source,
      compilerProfile: tu.compilerProfileId,
      tuTextSection: tu.tuTextSection,
      bytes: tu.bytes,
      trailingZeroBytes: tu.trailingZeroBytes,
      ...(tu.trailingNativeTextTail ? { trailingNativeTextTail: true } : {}),
      memberCount: tu.members.length,
      memberIndex: target.tuMemberIndex,
      tuOffset: target.tuOffset,
      isLocalFunction: Boolean(target.isLocalFunction),
      owners: tu.owners.map((owner) => ({
        sectionName: owner.sectionName,
        tuOffset: owner.tuOffset,
        bytes: owner.bytes,
        alignment: owner.alignment,
      })),
      ...((tu.rodataOwners || []).length > 0 ? {
        rodataOwners: tu.rodataOwners.map((owner) => ({
          rowIndex: owner.rowIndex,
          sectionName: owner.sectionName,
          tuOffset: owner.tuOffset,
          bytes: owner.bytes,
        })),
        rodataSymbols: tu.rodataSymbols,
        expectedRodataRelocations: tu.expectedRodataRelocations,
      } : {}),
      ...((tu.dataOwners || []).length > 0 ? {
        dataOwners: tu.dataOwners.map((owner) => ({
          rowIndex: owner.rowIndex,
          sectionName: owner.sectionName,
          tuOffset: owner.tuOffset,
          bytes: owner.bytes,
        })),
        dataSymbols: tu.dataSymbols,
        expectedDataRelocations: tu.expectedDataRelocations,
      } : {}),
      ...(tu.bssContract ? { bssContract: tu.bssContract } : {}),
    },
    owners: memberOwners.map((owner) => {
      const tuOwner = tu.owners.find((candidate) => candidate.sectionName === owner.sectionName);
      const alignment = tuOwner ? tuOwner.alignment : 4;
      return {
        rowIndex: owner.rowIndex,
        primaryId: owner.primaryId,
        logicalOffset: owner.logicalOffset,
        inputSection: owner.sectionName,
        outputSection: owner.sectionName,
        bytes: owner.bytes,
        romStart: owner.romStartNumber,
        romEndExclusive: owner.romEndNumber,
        vramStart: owner.vramStartNumber,
        vramEndExclusive: owner.vramEndNumber,
        expectedLinkedSha256: owner.expectedTextSha256 || target.expectedTextSha256,
        originalAssemblySha256: owner.originalAssemblySha256 || target.originalAssemblySha256,
        expectedInputShape: { type: 1, flags: 6, alignment, bytes: owner.bytes },
        expectedOutputShape: { type: 1, flags: 6, alignment, bytes: owner.bytes },
      };
    }),
    compilerTextFunctions: (target.compilerTextFunctions || []).map((record) => ({
      symbol: record.symbol,
      offset: record.offsetNumber,
      bytes: record.bytes,
      binding: record.binding === 'LOCAL' ? 0 : 1,
      symbolType: 2,
      visibility: 0,
    })),
    tail: target.nativeTextTail ? { ...target.nativeTextTail.tail } : null,
  };
}

function evidence(target, root, files = null) {
  const tu = target.translationUnit;
  if (!tu) fail('evidence requires a translation-unit target');
  const tc = require('./text_contract');
  const { relocationRecords } = require('./phase8/relocations');
  const { auxiliaryInputSection } = require('./active_targets');
  const shared = loadSharedTuEvidence(target, root, files);
  const { artifacts, directObjectEvidence, rawElf, strippedElf, allRawRelocations } = shared;
  const memberContract = contract(target);
  const rawOwners = tc.ownerEvidence(rawElf, memberContract);
  const strippedOwners = tc.ownerEvidence(strippedElf, memberContract);
  if (!same(rawOwners.map((r) => r.record), strippedOwners.map((r) => r.record))) {
    fail(`ancillary removal changed TU member owners: ${target.symbol}`);
  }
  const rawFunctions = tc.functionCensus(rawElf, rawOwners.map((r) => r.section));
  const strippedFunctions = tc.functionCensus(strippedElf, strippedOwners.map((r) => r.section));
  if (!same(rawFunctions, strippedFunctions)) {
    fail(`ancillary removal changed TU member functions: ${target.symbol}`);
  }
  const normalizedRelocations = relocationRecords(rawElf, target);
  if (!same(normalizedRelocations, relocationRecords(strippedElf, target))) {
    fail(`ancillary removal changed TU member relocations: ${target.symbol}`);
  }
  let directTrailingZero = null;
  if (tu.directObject && target.compilerTextTrailingZeroBytes) {
    directTrailingZero = compilerProfiles.verifyIdoTrailingZeroBytes(rawElf, target, rawOwners[0].section, normalizedRelocations);
    const strippedTrailingZero = compilerProfiles.verifyIdoTrailingZeroBytes(strippedElf, target, strippedOwners[0].section, normalizedRelocations);
    if (!same(directTrailingZero, strippedTrailingZero)) {
      fail(`ancillary removal changed IDO TU trailing zero alignment: ${target.symbol}`);
    }
  }
  const rawTail = tc.tailEvidence(memberContract, rawOwners, normalizedRelocations);
  const strippedTail = tc.tailEvidence(memberContract, strippedOwners, normalizedRelocations);
  if (!same(rawTail, strippedTail)) {
    fail(`ancillary removal changed TU member tail evidence: ${target.symbol}`);
  }
  const memberLoadSections = new Set([
    ...memberContract.owners.map((owner) => `.rel${owner.inputSection}`),
    ...(target.auxiliarySections || []).map((aux) => `.rel${auxiliaryInputSection(aux)}`),
  ]);
  const tuAllLoadSections = new Set([
    ...tu.owners.map((owner) => `.rel${owner.sectionName}`),
    ...tu.auxiliaries.map((entry) => `.rel${entry.inputSection}`),
    ...(tu.rodataOwners || []).map((owner) => `.rel${owner.sectionName}`),
    ...(tu.dataOwners || []).map((owner) => `.rel${owner.sectionName}`),
  ]);
  return {
    schemaVersion: 27,
    ...(directObjectEvidence ? {
      directObject: {
        ...directObjectEvidence,
        ...(directTrailingZero ? { trailingZeroAlignment: directTrailingZero } : {}),
      },
    } : {}),
    translationUnit: {
      id: tu.id,
      tuTextSection: tu.tuTextSection,
      tuBytes: tu.bytes,
      tuFunctionCount: tu.functions.length,
      unsplitObjectSha256: artifacts.unsplitAssemblerObject.sha256,
      splitObjectSha256: artifacts.rawObject.sha256,
      strippedObjectSha256: artifacts.strippedObject.sha256,
    },
    textContractSha256: hash(memberContract),
    artifacts,
    rawOwners: rawOwners.map((r) => r.record),
    strippedOwners: strippedOwners.map((r) => r.record),
    rawFunctions,
    strippedFunctions,
    rawRelocations: allRawRelocations.filter((r) => memberLoadSections.has(r.section)),
    normalizedRelocations,
    discardedAncillaryRelocations: allRawRelocations.filter((r) => !tuAllLoadSections.has(r.section)),
    tail: rawTail,
    assemblyMode: tu.directObject ? 'translation-unit-direct-object-split' : 'translation-unit-split',
    compilerAssemblyRewritten: false,
  };
}

function validateProof(proof) {
  const tc = proof?.textContract;
  const oe = proof?.objectEvidence;
  const isTu = tc?.mode === 'translation-unit' || tc?.schemaVersion === 16 || oe?.schemaVersion === 27
    || oe?.assemblyMode === 'translation-unit-split' || oe?.assemblyMode === 'translation-unit-direct-object-split';
  if (!isTu) return;
  const direct = oe?.assemblyMode === 'translation-unit-direct-object-split';
  if (tc?.schemaVersion !== 16 || tc?.mode !== 'translation-unit'
      || !tc.translationUnit || typeof tc.translationUnit.id !== 'string' || !SAFE_ID.test(tc.translationUnit.id)
      || oe?.schemaVersion !== 27
      || !['translation-unit-split', 'translation-unit-direct-object-split'].includes(oe.assemblyMode)
      || !oe.translationUnit || oe.translationUnit.id !== tc.translationUnit.id
      || oe.translationUnit.tuTextSection !== tc.translationUnit.tuTextSection
      || oe.translationUnit.tuBytes !== tc.translationUnit.bytes
      || oe.compilerAssemblyRewritten !== false
      || !proof.artifacts?.assemblerObject
      || !same(proof.artifacts.assemblerObject, oe.artifacts?.unsplitAssemblerObject)
      || !same(proof.artifacts.object, oe.artifacts?.rawObject)
      || !same(proof.artifacts.linkedObjectAfterAncillaryRemoval, oe.artifacts?.strippedObject)
      || oe.translationUnit.unsplitObjectSha256 !== oe.artifacts?.unsplitAssemblerObject?.sha256
      || oe.translationUnit.splitObjectSha256 !== oe.artifacts?.rawObject?.sha256
      || oe.translationUnit.strippedObjectSha256 !== oe.artifacts?.strippedObject?.sha256
      || proof.assemblyContract?.relocatableContainerSplit !== true) {
    fail('source-to-object translation-unit proof schema drift');
  }
  if (direct) {
    if (proof.toolchain?.compiler?.pipeline !== 'ido-direct-object'
        || proof.artifacts.compilerAssembly !== null
        || proof.artifacts.sectionAdjustedAssembly !== null
        || !proof.artifacts.rawCompilerObject
        || !same(proof.artifacts.rawCompilerObject, oe.artifacts?.rawCompilerObject)) {
      fail('source-to-object IDO translation-unit proof schema drift');
    }
  } else if (!proof.artifacts.compilerAssembly || !proof.artifacts.sectionAdjustedAssembly) {
    fail('source-to-object KMC translation-unit proof assembly artifacts missing');
  }
}

function compileIdoTuSync({ phase8, target, tu, compilationInput, rawCompilerObjectFile, assemblerObjectFile, proofObjectFile, objectFile, gnuObjcopyPath }) {
  const profile = compilerProfiles.targetCompilerProfile(target, phase8);
  const idoManifest = phase8.compilerProfiles?.manifestByProfileId?.get(profile.id);
  if (!idoManifest) fail(`IDO manifest missing for TU profile ${profile.id}`);
  const ccPath = path.join(ROOT, ...idoManifest.driver.path.split('/'));
  const idoObjcopyPath = path.join(ROOT, ...idoManifest.objcopy.path.split('/'));
  const gnuBinDir = gnuObjcopyPath
    ? path.dirname(path.resolve(gnuObjcopyPath))
    : path.join(ROOT, '.toolchains', 'gnu-binutils-2.6-mips-kmc-elf-msys2', 'bin');
  const lfBytes = compilerProfiles.normalizeLfInput(compilationInput, `IDO TU input ${tu.id}`);
  const os = require('os');
  const base = process.env.OB64_IDO_TMPDIR ? path.resolve(process.env.OB64_IDO_TMPDIR) : os.tmpdir();
  const tempDir = fs.mkdtempSync(path.join(base, 'ob64-ido-tu-'));
  if (/\s/.test(tempDir)) {
    fs.rmSync(tempDir, { recursive: true, force: true });
    fail(`IDO TU compilation requires a space-free temporary directory; got: ${tempDir}`);
  }
  try {
    const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
    const pathKey = Object.keys(env).find((key) => key.toUpperCase() === 'PATH') || 'PATH';
    env[pathKey] = env[pathKey] ? `${gnuBinDir}${path.delimiter}${env[pathKey]}` : gnuBinDir;
    fs.writeFileSync(path.join(tempDir, 'in.c'), lfBytes, { flag: 'wx' });
    run(ccPath, [...profile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'raw.o'), rawCompilerObjectFile, fs.constants.COPYFILE_EXCL);
    run(idoObjcopyPath, [
      '--remove-section=.mdebug',
      '--rename-section',
      `.text=${tu.tuTextSection}`,
      'raw.o',
      'renamed.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'renamed.o'), assemblerObjectFile, fs.constants.COPYFILE_EXCL);
    verifyRawToRenamedIdoTuObject(fs.readFileSync(rawCompilerObjectFile), fs.readFileSync(assemblerObjectFile), tu, profile);
    const split = splitTuTextObject(fs.readFileSync(assemblerObjectFile), tu);
    fs.writeFileSync(proofObjectFile, split.buffer, { flag: 'wx' });
    fs.writeFileSync(path.join(tempDir, 'split.o'), split.buffer, { flag: 'wx' });
    run(idoObjcopyPath, [
      '--remove-section=.reginfo',
      '--remove-section=.options',
      'split.o',
      'final.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'final.o'), objectFile, fs.constants.COPYFILE_EXCL);
    return split;
  } finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}

async function compileIdoTuAsync({ phase8, target, tu, compilationInput, rawCompilerObjectFile, assemblerObjectFile, proofObjectFile, objectFile, gnuObjcopyPath }) {
  const profile = compilerProfiles.targetCompilerProfile(target, phase8);
  const idoManifest = phase8.compilerProfiles?.manifestByProfileId?.get(profile.id);
  if (!idoManifest) fail(`IDO manifest missing for TU profile ${profile.id}`);
  const ccPath = path.join(ROOT, ...idoManifest.driver.path.split('/'));
  const idoObjcopyPath = path.join(ROOT, ...idoManifest.objcopy.path.split('/'));
  const gnuBinDir = gnuObjcopyPath
    ? path.dirname(path.resolve(gnuObjcopyPath))
    : path.join(ROOT, '.toolchains', 'gnu-binutils-2.6-mips-kmc-elf-msys2', 'bin');
  const lfBytes = compilerProfiles.normalizeLfInput(compilationInput, `IDO TU input ${tu.id}`);
  const os = require('os');
  const base = process.env.OB64_IDO_TMPDIR ? path.resolve(process.env.OB64_IDO_TMPDIR) : os.tmpdir();
  const tempDir = fs.mkdtempSync(path.join(base, 'ob64-ido-tu-'));
  if (/\s/.test(tempDir)) {
    fs.rmSync(tempDir, { recursive: true, force: true });
    fail(`IDO TU compilation requires a space-free temporary directory; got: ${tempDir}`);
  }
  try {
    const env = { ...process.env, TMP: '.', TEMP: '.', TMPDIR: '.' };
    const pathKey = Object.keys(env).find((key) => key.toUpperCase() === 'PATH') || 'PATH';
    env[pathKey] = env[pathKey] ? `${gnuBinDir}${path.delimiter}${env[pathKey]}` : gnuBinDir;
    fs.writeFileSync(path.join(tempDir, 'in.c'), lfBytes, { flag: 'wx' });
    await runAsync(ccPath, [...profile.compileFlags, '-o', 'raw.o', 'in.c'], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'raw.o'), rawCompilerObjectFile, fs.constants.COPYFILE_EXCL);
    await runAsync(idoObjcopyPath, [
      '--remove-section=.mdebug',
      '--rename-section',
      `.text=${tu.tuTextSection}`,
      'raw.o',
      'renamed.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'renamed.o'), assemblerObjectFile, fs.constants.COPYFILE_EXCL);
    verifyRawToRenamedIdoTuObject(fs.readFileSync(rawCompilerObjectFile), fs.readFileSync(assemblerObjectFile), tu, profile);
    const split = splitTuTextObject(fs.readFileSync(assemblerObjectFile), tu);
    fs.writeFileSync(proofObjectFile, split.buffer, { flag: 'wx' });
    fs.writeFileSync(path.join(tempDir, 'split.o'), split.buffer, { flag: 'wx' });
    await runAsync(idoObjcopyPath, [
      '--remove-section=.reginfo',
      '--remove-section=.options',
      'split.o',
      'final.o',
    ], { cwd: tempDir, env });
    fs.copyFileSync(path.join(tempDir, 'final.o'), objectFile, fs.constants.COPYFILE_EXCL);
    return split;
  } finally {
    fs.rmSync(tempDir, { recursive: true, force: true });
  }
}

function applyTuAuxiliaryPrefixSelections(phase8, tu, objectFile) {
  const { selectAuxiliarySourceObjectPrefixes } = require('./phase8/auxiliary');
  let buffer = fs.readFileSync(objectFile);
  let changed = false;
  for (const entry of tu.auxiliaries) {
    if (!entry.auxiliary.sourceObjectPrefix) continue;
    const memberTarget = phase8.targets.find((candidate) => candidate.symbol === entry.memberSymbol);
    if (!memberTarget) fail(`missing TU member for auxiliary prefix selection: ${entry.memberSymbol}`);
    const selection = selectAuxiliarySourceObjectPrefixes(buffer, memberTarget);
    if (selection.selections.length !== 1) {
      fail(`TU auxiliary source-object prefix selection census drift: ${tu.id}/${entry.memberSymbol}`);
    }
    buffer = selection.buffer;
    changed = true;
  }
  if (changed) fs.writeFileSync(objectFile, buffer);
}

const compiledTUs = new Map();

function compile(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  const tu = target.translationUnit;
  if (!tu) fail('compile requires a translation-unit target');
  const policy = require('./source_policy');
  const { validateTargetClassification } = require('./phase8/compile');
  const { adjustTuAssembly } = require('./phase8/assembly');
  const profile = compilerProfiles.targetCompilerProfile(target, phase8);
  const directObject = Boolean(tu.directObject);
  const classification = validateTargetClassification(target, options.classification, options);
  const key = `${path.resolve(output)}\0${tu.id}`;
  const identity = hash({
    tu: tuIdentity(tu),
    classification: classification.digest,
    input: classification.compilationInput,
    compiler,
    assembler,
    objcopy,
    profile: profile.id,
  });
  if (compiledTUs.has(key)) {
    if (compiledTUs.get(key) !== identity) fail(`translation unit reused with changed inputs: ${tu.id}`);
  } else {
    const sourceFile = path.join(output, ...tu.source.split('/'));
    const compilerFile = directObject ? null : path.join(output, ...assemblyPath(target).split('/'));
    const adjustedFile = directObject ? null : path.join(output, ...assemblyPath(target, '.s').split('/'));
    const rawCompilerFile = directObject ? path.join(output, ...objectPath(target, '.raw-compiler-object.o').split('/')) : null;
    const assemblerFile = path.join(output, ...objectPath(target, '.assembler-object.o').split('/'));
    const proofFile = path.join(output, ...objectPath(target, '.source-object.o').split('/'));
    const stripIntermediateFile = tu.bssContract ? path.join(output, ...objectPath(target, '.strip-intermediate.o').split('/')) : null;
    const finalFile = path.join(output, ...objectPath(target).split('/'));
    for (const file of [sourceFile, compilerFile, adjustedFile, rawCompilerFile, assemblerFile, proofFile, stripIntermediateFile, finalFile].filter(Boolean)) {
      if (fs.existsSync(file)) fail(`translation-unit output already exists: ${tu.id}`);
      ensureDir(path.dirname(file));
    }
    const inputBytes = policy.compilationInputBytes(classification);
    fs.writeFileSync(sourceFile, inputBytes, { flag: 'wx' });
    if (fs.statSync(sourceFile).size !== classification.compilationInput.bytes
        || sha256File(sourceFile) !== classification.compilationInput.sha256) {
      fail(`translation-unit compilation input identity drift: ${tu.id}`);
    }
    if (directObject) {
      compileIdoTuSync({
        phase8,
        target,
        tu,
        compilationInput: inputBytes,
        rawCompilerObjectFile: rawCompilerFile,
        assemblerObjectFile: assemblerFile,
        proofObjectFile: proofFile,
        objectFile: finalFile,
        gnuObjcopyPath: objcopy,
      });
      if (!options.verifiedPass) policy.verifyClassificationInputs(classification);
    } else {
      run(compiler, [...profile.compileFlags, '-o', compilerFile, tu.source], { cwd: output });
      if (!options.verifiedPass) policy.verifyClassificationInputs(classification);
      const compilerBytes = fs.readFileSync(compilerFile);
      const linkedBytes = adjustTuAssembly(compilerBytes, tu);
      fs.writeFileSync(adjustedFile, linkedBytes, { flag: 'wx' });
      run(assembler, [
        ...phase8.model.config.binutils.compilerAssemblerFlags,
        '-o',
        normalizePath(path.relative(output, assemblerFile)),
        normalizePath(path.relative(output, adjustedFile)),
      ], { cwd: output });
      const split = splitTuObject(fs.readFileSync(assemblerFile), tu);
      fs.writeFileSync(proofFile, split.buffer, { flag: 'wx' });
      const stripDest = stripIntermediateFile || finalFile;
      run(objcopy, [
        '--remove-section=.reginfo',
        '--remove-section=.pdr',
        '--remove-section=.comment',
        '--remove-section=.note',
        normalizePath(path.relative(output, proofFile)),
        normalizePath(path.relative(output, stripDest)),
      ], { cwd: output });
      applyTuAuxiliaryPrefixSelections(phase8, tu, stripDest);
      if (tu.bssContract) {
        const projected = projectTuBss(fs.readFileSync(stripIntermediateFile), tu.bssContract);
        fs.writeFileSync(finalFile, projected.buffer, { flag: 'wx' });
      }
    }
    loadSharedTuEvidence(target, output);
    compiledTUs.set(key, identity);
  }
  return compiledMember(target, output, classification, null, options);
}

async function compileAsync(phase8, target, output, compiler, assembler, objcopy, options = {}) {
  const tu = target.translationUnit;
  if (!tu) fail('compileAsync requires a translation-unit target');
  const policy = require('./source_policy');
  const { validateTargetClassification } = require('./phase8/compile');
  const { adjustTuAssembly } = require('./phase8/assembly');
  const profile = compilerProfiles.targetCompilerProfile(target, phase8);
  const directObject = Boolean(tu.directObject);
  const classification = validateTargetClassification(target, options.classification, options);
  const key = `${path.resolve(output)}\0${tu.id}`;
  const identity = hash({
    tu: tuIdentity(tu),
    classification: classification.digest,
    input: classification.compilationInput,
    compiler,
    assembler,
    objcopy,
    profile: profile.id,
  });
  if (compiledTUs.has(key)) {
    if (compiledTUs.get(key) !== identity) fail(`translation unit reused with changed inputs: ${tu.id}`);
  } else {
    const sourceFile = path.join(output, ...tu.source.split('/'));
    const compilerFile = directObject ? null : path.join(output, ...assemblyPath(target).split('/'));
    const adjustedFile = directObject ? null : path.join(output, ...assemblyPath(target, '.s').split('/'));
    const rawCompilerFile = directObject ? path.join(output, ...objectPath(target, '.raw-compiler-object.o').split('/')) : null;
    const assemblerFile = path.join(output, ...objectPath(target, '.assembler-object.o').split('/'));
    const proofFile = path.join(output, ...objectPath(target, '.source-object.o').split('/'));
    const stripIntermediateFile = tu.bssContract ? path.join(output, ...objectPath(target, '.strip-intermediate.o').split('/')) : null;
    const finalFile = path.join(output, ...objectPath(target).split('/'));
    for (const file of [sourceFile, compilerFile, adjustedFile, rawCompilerFile, assemblerFile, proofFile, stripIntermediateFile, finalFile].filter(Boolean)) {
      if (fs.existsSync(file)) fail(`translation-unit output already exists: ${tu.id}`);
      ensureDir(path.dirname(file));
    }
    const inputBytes = policy.compilationInputBytes(classification);
    fs.writeFileSync(sourceFile, inputBytes, { flag: 'wx' });
    if (fs.statSync(sourceFile).size !== classification.compilationInput.bytes
        || sha256File(sourceFile) !== classification.compilationInput.sha256) {
      fail(`translation-unit compilation input identity drift: ${tu.id}`);
    }
    if (directObject) {
      await compileIdoTuAsync({
        phase8,
        target,
        tu,
        compilationInput: inputBytes,
        rawCompilerObjectFile: rawCompilerFile,
        assemblerObjectFile: assemblerFile,
        proofObjectFile: proofFile,
        objectFile: finalFile,
        gnuObjcopyPath: objcopy,
      });
      if (!options.verifiedPass) policy.verifyClassificationInputs(classification);
    } else {
      await runAsync(compiler, [...profile.compileFlags, '-o', compilerFile, tu.source], { cwd: output });
      if (!options.verifiedPass) policy.verifyClassificationInputs(classification);
      const compilerBytes = fs.readFileSync(compilerFile);
      const linkedBytes = adjustTuAssembly(compilerBytes, tu);
      fs.writeFileSync(adjustedFile, linkedBytes, { flag: 'wx' });
      await runAsync(assembler, [
        ...phase8.model.config.binutils.compilerAssemblerFlags,
        '-o',
        normalizePath(path.relative(output, assemblerFile)),
        normalizePath(path.relative(output, adjustedFile)),
      ], { cwd: output });
      const split = splitTuObject(fs.readFileSync(assemblerFile), tu);
      fs.writeFileSync(proofFile, split.buffer, { flag: 'wx' });
      const stripDest = stripIntermediateFile || finalFile;
      await runAsync(objcopy, [
        '--remove-section=.reginfo',
        '--remove-section=.pdr',
        '--remove-section=.comment',
        '--remove-section=.note',
        normalizePath(path.relative(output, proofFile)),
        normalizePath(path.relative(output, stripDest)),
      ], { cwd: output });
      applyTuAuxiliaryPrefixSelections(phase8, tu, stripDest);
      if (tu.bssContract) {
        const projected = projectTuBss(fs.readFileSync(stripIntermediateFile), tu.bssContract);
        fs.writeFileSync(finalFile, projected.buffer, { flag: 'wx' });
      }
    }
    loadSharedTuEvidence(target, output);
    compiledTUs.set(key, identity);
  }
  return compiledMember(target, output, classification, null, options);
}

function compiledMember(target, output, classification, files = null, options = {}) {
  const tu = target.translationUnit;
  if (!tu) fail('compiledMember requires a translation-unit target');
  const enforceAcceptedContract = options.enforceAcceptedContract !== false;
  const { targetTextOwners } = require('./phase8/common');
  const { relocationRecords } = require('./phase8/relocations');
  const { verifyCompilerTextFunctions } = require('./phase8/physical_interface');
  const {
    verifyAuxiliarySourceObjectSection,
    verifyAuxiliaryLinkedObjectSection,
    verifyAuxiliaryCompilerOccurrences,
  } = require('./phase8/auxiliary');
  const { projectInterior } = require('./auxiliary_interior');
  const shared = loadSharedTuEvidence(target, output, files);
  const objectEvidence = evidence(target, output, files);
  const { rawElf, strippedElf, splitResult } = shared;
  const directObject = Boolean(tu.directObject);
  const owners = targetTextOwners(target);
  const ownerSectionRecords = owners.map((owner) => {
    const sections = strippedElf.sections.filter((sec) => sec.name === owner.sectionName);
    if (sections.length !== 1 || sections[0].type !== 1 || (sections[0].flags & 6) !== 6
        || sections[0].size !== owner.bytes) {
      fail(`TU member object section shape drift: ${target.symbol} ${owner.sectionName}`);
    }
    return { owner, section: sections[0], bytes: Buffer.from(elfSectionBytes(strippedElf, sections[0])) };
  });
  const textBytes = Buffer.concat(ownerSectionRecords.map((record) => record.bytes));
  if (enforceAcceptedContract && textBytes.length !== target.bytes) {
    fail(`TU member logical text extent drift: ${target.symbol}`);
  }
  const compilerTextFunctions = verifyCompilerTextFunctions(strippedElf, target, ownerSectionRecords[0].section);
  const relocations = relocationRecords(strippedElf, target);
  if (enforceAcceptedContract && !same(relocations, target.expectedRelocations)) {
    fail(`TU member relocation contract drift: ${target.symbol}`);
  }
  const auxiliaryRecords = (target.auxiliarySections || []).map((auxiliary) => {
    const sourceEvidence = verifyAuxiliarySourceObjectSection(
      rawElf,
      target,
      auxiliary,
      `${target.symbol} ${auxiliary.outputSection} TU source object`,
    );
    const linkedEvidence = verifyAuxiliaryLinkedObjectSection(
      strippedElf,
      target,
      auxiliary,
      `${target.symbol} ${auxiliary.outputSection} TU final link object`,
    );
    const expectedLinkedFlags = auxiliary.sourceObjectPrefix ? 2 : sourceEvidence.section.flags;
    const expectedLinkedAlignment = auxiliary.sourceObjectPrefix ? auxiliary.alignment : sourceEvidence.section.alignment;
    if (linkedEvidence.section.type !== sourceEvidence.section.type
        || linkedEvidence.section.flags !== expectedLinkedFlags
        || linkedEvidence.section.alignment !== expectedLinkedAlignment
        || !linkedEvidence.bytes.equals(sourceEvidence.selectedBytes)
        || !same(linkedEvidence.relocations, sourceEvidence.relocations)) {
      fail(`TU ancillary-section removal changed auxiliary evidence: ${target.symbol} ${auxiliary.outputSection}`);
    }
    const bytes = sourceEvidence.selectedBytes;
    const compilerOccurrences = verifyAuxiliaryCompilerOccurrences(
      bytes,
      sourceEvidence.relocations,
      auxiliary,
      `${target.symbol} ${auxiliary.outputSection} TU source object`,
    );
    return {
      compilerSection: auxiliary.compilerSection,
      outputSection: auxiliary.outputSection,
      bytes: bytes.length,
      sha256: sha256Buffer(bytes),
      alignment: auxiliary.alignment,
      flags: 2,
      relocations: sourceEvidence.relocations,
      ...sourceEvidence.padding,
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
    };
  });
  const artifactHash = (role) => objectEvidence.artifacts[role].sha256;
  return {
    textContract: contract(target),
    objectEvidence,
    symbol: target.symbol,
    ...(target.compilerProfileId ? { compilerProfile: target.compilerProfileId } : {}),
    objectRelative: objectPath(target),
    objectSha256: artifactHash('strippedObject'),
    proofObjectRelative: objectPath(target, '.source-object.o'),
    proofObjectSha256: artifactHash('rawObject'),
    ...(directObject ? {
      rawCompilerObjectRelative: objectPath(target, '.raw-compiler-object.o'),
      rawCompilerObjectSha256: artifactHash('rawCompilerObject'),
    } : {}),
    assemblerObjectRelative: objectPath(target, '.assembler-object.o'),
    assemblerObjectSha256: artifactHash('unsplitAssemblerObject'),
    compilerAssemblyRelative: directObject ? null : assemblyPath(target),
    compilerAssemblySha256: directObject ? null : artifactHash('compilerAssembly'),
    linkedAssemblyRelative: directObject ? null : assemblyPath(target, '.s'),
    linkedAssemblySha256: directObject ? null : artifactHash('assemblerInput'),
    compilationInput: {
      path: target.source,
      bytes: classification.compilationInput.bytes,
      sha256: classification.compilationInput.sha256,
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
    splitContract: {
      sourceSection: splitResult.sourceSection,
      sourceBytes: splitResult.sourceBytes,
      owners: splitResult.owners,
      relocationSections: splitResult.relocationSections,
    },
    relocations,
    auxiliarySections: auxiliaryRecords,
  };
}

function producerKeyForTarget(target) {
  if (target.compilationGroup) return `group:${target.compilationGroup.id}`;
  if (target.translationUnit) return `tu:${target.translationUnit.id}`;
  return `target:${target.symbol}`;
}

module.exports = {
  CONFIG_PATH,
  SAFE_ID,
  tuTextSectionName,
  tuAuxiliarySectionName,
  tuRodataSectionName,
  tuDataSectionName,
  stem,
  objectPath,
  assemblyPath,
  members,
  tuIdentity,
  withTuEvidence,
  cachedRawElf,
  registry,
  bind,
  splitTuTextObject,
  splitTuObject,
  verifyRawToRenamedIdoTuObject,
  loadSharedTuEvidence,
  contract,
  evidence,
  validateProof,
  compile,
  compileAsync,
  compiledMember,
  producerKeyForTarget,
};
