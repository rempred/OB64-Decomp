'use strict';
const auxiliaryProjection = require('./auxiliary_projection');
const literals = require('./retained_literal_references');
const preparedLink = require('./prepared_link_view');

const fs = require('fs');
const inputSet = require('./matching/input_set');
function assertProductionTarget(target) { inputSet.assertProduction(inputSet.context(target)); inputSet.assertProduction(inputSet.context(target?.model)); }
const path = require('path');
const { parseElfFile, parseElf32BigEndian, elfSectionBytes, sha256Buffer, sha256File } = require('./phase7_conventional');
const {
  DEFAULT_PROFILE_ID,
  isDirectObjectProfile,
  targetCompilerProfileId,
  verifyFinalIdoAncillarySectionsRemoved,
  verifyIdoTrailingZeroBytes,
  verifyRawToRenamedIdoObject,
} = require('./compiler_profiles');

const NATIVE_SYMBOL = 'func_00204A70';
const TAIL_SHA256 = 'DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119';
const NATIVE_SHAPE = Object.freeze({ type: 1, flags: 6, alignment: 16, bytes: 1136 });
let objectMemo = null;
let evidenceProfile = null;
function withEvidenceProfile(profile, callback) {
  const previous = evidenceProfile;
  evidenceProfile = profile || previous;
  try {
    const result = callback();
    if (result && typeof result.then === 'function') {
      return result.finally(() => { evidenceProfile = previous; });
    }
    evidenceProfile = previous;
    return result;
  } catch (error) {
    evidenceProfile = previous;
    throw error;
  }
}
function measureEvidence(name, callback) {
  return evidenceProfile ? evidenceProfile.measure(name, callback) : callback();
}
const derivedInputs = new WeakMap();
const physicalInterface = target => require('./logical_functions').physicalInterface(target);
const multiOwnerPhysicalInterface = target => require('./logical_functions').multiOwnerPhysicalInterface(target);
const artifactSnapshots = new WeakMap();
function freezeEvidence(value) {
  if (!value || typeof value !== 'object' || Buffer.isBuffer(value)) return value;
  for (const child of Object.values(value)) freezeEvidence(child);
  return Object.freeze(value);
}
// Enabled only around one synchronous focused diff. Every lookup still reads
// and authenticates the actual artifacts; no report or disk cache can seed it.
function withObjectEvidenceMemo(callback) {
  const previous = objectMemo;
  objectMemo = new Map();
  try {
    const result = callback();
    if (result && typeof result.then === 'function') {
      return result.finally(() => { objectMemo = previous; });
    }
    objectMemo = previous;
    return result;
  } catch (error) {
    objectMemo = previous;
    throw error;
  }
}
function objectInputs(evidence) {
  const inputs = derivedInputs.get(evidence);
  if (!inputs) fail('object input provenance is unavailable');
  // Keep parsed metadata immutable and backing buffers private. Consumers get
  // their own buffers, so mutation cannot poison a later memo lookup.
  return Object.fromEntries(['raw', 'stripped'].map(role => [role,
    Object.freeze({ ...inputs[role], buffer: Buffer.from(inputs[role].buffer) })]));
}
function snapshotBinding(target) {
  const excluded = new Set(['model', 'row', 'rows', 'descriptor', 'multiOwnerContract', 'compilerProfile']);
  const value = Object.fromEntries(Object.entries(target).filter(([key]) => !excluded.has(key)));
  if (value.textOwners) value.textOwners = value.textOwners.map(({ row, ...owner }) => owner);
  return hash(value);
}
function withObjectArtifactSnapshot(target, root, artifactFiles, callback) {
  if (target.compilationGroup) fail('group artifact snapshot is unsupported');
  const symbol = target.symbol;
  const directObject = isDirectObjectProfile(target.compilerProfile);
  const paths = directObject ? {
    compilationInput: target.source,
    compilerAssembly: null,
    assemblerInput: null,
    rawCompilerObject: 'objects/c/' + symbol + '.raw-compiler-object.o',
    rawObject: 'objects/c/' + symbol + '.source-object.o',
    strippedObject: 'objects/c/' + symbol + '.o',
    unsplitAssemblerObject: null,
  } : {
    compilationInput: target.source,
    compilerAssembly: 'generated/c/' + symbol + '.compiler.s',
    assemblerInput: 'generated/c/' + symbol + '.s',
    rawObject: 'objects/c/' + symbol + '.source-object.o',
    strippedObject: 'objects/c/' + symbol + '.o',
    unsplitAssemblerObject: physicalInterface(target) || target.auxiliaryProjection || target.retainedLiteralReferences || textOwners(target).length > 1
      ? 'objects/c/' + symbol + '.assembler-object.o' : null,
  };
  if(!directObject && target.retainedLiteralReferences){paths.literalProjectedObject='objects/c/'+symbol+'.literal-projected.o';paths.stripIntermediateObject='objects/c/'+symbol+'.strip-intermediate.o';}
  const artifacts = {}, buffers = {};
  const { confinedArtifactContents } = require('./current_workflow');
  for (const [role, relative] of Object.entries(paths)) {
    if (relative === null) { artifacts[role] = null; continue; }
    const value = artifactFiles
      ? confinedArtifactContents(path.dirname(artifactFiles[role]), path.basename(artifactFiles[role]), 'text evidence artifact')
      : confinedArtifactContents(root, relative, 'text evidence artifact');
    artifacts[role] = { path: relative, bytes: value.bytes, sha256: value.sha256 };
    buffers[role] = value.contents;
  }
  const snapshot = Object.freeze({});
  artifactSnapshots.set(snapshot, { target, binding: snapshotBinding(target), artifacts, buffers,
    files: Object.fromEntries(Object.entries(paths).map(([role,relative])=>[role,relative===null?null:artifactFiles?artifactFiles[role]:path.join(root,relative)])) });
  try { return callback(snapshot); } finally { artifactSnapshots.delete(snapshot); }
}
function capturedArtifacts(snapshot, target = null) {
  const state = artifactSnapshots.get(snapshot);
  if (!state || (target && (state.target !== target || state.binding !== snapshotBinding(target)))) fail('inactive or foreign artifact snapshot');
  return state;
}
function objectArtifactBytes(snapshot) {
  return Object.fromEntries(Object.entries(capturedArtifacts(snapshot).buffers).map(([role, bytes]) => [role, Buffer.from(bytes)]));
}
function fail(message) { throw new Error('text contract: ' + message); }
function exactKeys(value, keys) {
  return value && typeof value === 'object' && !Array.isArray(value)
    && Object.keys(value).sort().join('\0') === [...keys].sort().join('\0');
}
function canonical(value) {
  if (Array.isArray(value)) return value.map(canonical);
  if (value && typeof value === 'object') return Object.fromEntries(Object.keys(value).sort().map((key) => [key, canonical(value[key])]));
  return value;
}
function same(left, right) { return JSON.stringify(canonical(left)) === JSON.stringify(canonical(right)); }
function hash(value) { return sha256Buffer(Buffer.from(JSON.stringify(canonical(value)))); }
function nativeDescriptor() {
  return {
    schemaVersion: 1, ownerRowIndex: 3806, inputSection: '.text', outputSection: '.ob64.r3806',
    inputShape: { ...NATIVE_SHAPE }, outputShape: { ...NATIVE_SHAPE }, functionBytes: 1132,
    tail: { ownerRowIndex: 3806, offset: 1132, bytes: 4, fillByte: 0, sha256: TAIL_SHA256, origin: 'native-assembler-section-alignment' },
  };
}
function normalizeNativeTextTail(value, symbol) {
  if (value === undefined) return null;
  const expected = nativeDescriptor();
  if (value?.schemaVersion === 2) {
    const bytes=value.inputShape?.bytes,body=value.functionBytes,tail=value.tail;
    if(!exactKeys(value,Object.keys(expected))||!exactKeys(value.inputShape,Object.keys(NATIVE_SHAPE))
      ||!exactKeys(value.outputShape,Object.keys(NATIVE_SHAPE))||!exactKeys(tail,Object.keys(expected.tail))
      ||!Number.isSafeInteger(value.ownerRowIndex)||value.ownerRowIndex<0||value.inputSection!=='.text'
      ||value.outputSection!=='.ob64.r'+String(value.ownerRowIndex).padStart(4,'0')
      ||!Number.isSafeInteger(body)||body<=0||body%4||!Number.isSafeInteger(bytes)||bytes!==Math.ceil(body/16)*16
      ||![4,8,12].includes(bytes-body)||!same(value.inputShape,{type:1,flags:6,alignment:16,bytes})
      ||!same(value.outputShape,value.inputShape)
      ||!same(tail,{ownerRowIndex:value.ownerRowIndex,offset:body,bytes:bytes-body,fillByte:0,
        sha256:sha256Buffer(Buffer.alloc(bytes-body)),origin:'native-assembler-section-alignment'}))fail('malformed native schema2 descriptor');
    return structuredClone(value);
  }
  if (symbol !== NATIVE_SYMBOL || !exactKeys(value, Object.keys(expected))
      || !exactKeys(value.inputShape, Object.keys(NATIVE_SHAPE))
      || !exactKeys(value.outputShape, Object.keys(NATIVE_SHAPE))
      || !exactKeys(value.tail, Object.keys(expected.tail)) || !same(value, expected)) {
    fail('malformed or unapproved native descriptor: ' + symbol);
  }
  return expected;
}
function textOwners(target) {
  return target.textOwners && target.textOwners.length ? target.textOwners : [{
    rowIndex: target.rowIndex, primaryId: target.primaryId, logicalOffset: 0, sectionName: target.sectionName,
    bytes: target.bytes, romStartNumber: target.romStartNumber, romEndNumber: target.romEndNumber,
    vramStartNumber: target.vramStartNumber, vramEndNumber: target.vramStartNumber + target.bytes,
    expectedTextSha256: target.expectedTextSha256, originalAssemblySha256: target.originalAssemblySha256,
  }];
}
function resolveTextContract(target, bypassAtomic = false) {
  assertProductionTarget(target);
  return textContractShape(target, bypassAtomic);
}
// Research construction may validate the same native metadata rules, but gets
// no ordinary contract object or compile/proof authority from this operation.
function validateResearchNativeTextMetadata(target) {
  if (!inputSet.isResearch(inputSet.context(target?.model)) || !target.nativeTextTail || target.atomicText || target.compilationGroup) fail('research native metadata scope');
  textContractShape(target);
}
function textContractShape(target, bypassAtomic = false) {
  if (target.atomicText && !bypassAtomic) return require('./atomic_owner_union').contract(target);
  if (target.compilationGroup) return require('./compilation_groups').contract(target);
  if (target.translationUnit) return require('./translation_units').contract(target);
  const native = target.nativeTextTail ? normalizeNativeTextTail(target.nativeTextTail, target.symbol) : null;
  const owners = textOwners(target);
  if (native?.schemaVersion === 1 && (owners.length !== 1 || target.rowIndex !== 3806 || target.sectionName !== native.outputSection
      || target.bytes !== 1136 || target.romStartNumber !== 0x204A70 || target.romEndNumber !== 0x204EE0
      || target.vramStartNumber !== 0x801C15E0 || (target.auxiliarySections || []).length !== 0
      || owners[0].rowIndex !== 3806 || owners[0].bytes !== 1136 || owners[0].logicalOffset !== 0
      || owners[0].sectionName !== native.outputSection || owners[0].romStartNumber !== target.romStartNumber
      || owners[0].romEndNumber !== target.romEndNumber || owners[0].vramStartNumber !== target.vramStartNumber
      || owners[0].vramEndNumber !== 0x801C1A50 || target.primaryId !== 'primary:da514fae97a92a6fa267'
      || target.expectedTextSha256 !== '0720D5C20E46D217D6F4E8003699170F64C505364375AF6FC6B6E9F05C77D4F4')) {
    fail('native descriptor does not bind the accepted owner');
  }
  if(native?.schemaVersion===2){
    const row=target.model?.rows.find(r=>r.index===native.ownerRowIndex),owner=owners[0],slice=row?.slices?.[0];
    if(!row||target.row!==row||row.retainedPadding||row.slices.length!==1||!slice.executable
      ||owners.length!==1||target.compilationGroup||target.atomicText||target.auxiliaryProjection||physicalInterface(target)
      ||target.multiOwnerContract||(target.auxiliarySections||[]).length||target.rowIndex!==row.index
      ||owner.rowIndex!==row.index||owner.logicalOffset!==0||target.primaryId!==row.primaryId
      ||target.sectionName!==slice.sectionName||native.outputSection!==slice.sectionName
      ||target.bytes!==row.bytes||owner.bytes!==row.bytes||native.inputShape.bytes!==row.bytes
      ||target.romStartNumber!==row.romStart||target.romEndNumber!==row.romEndExclusive
      ||target.vramStartNumber!==slice.vramStart||owner.vramStartNumber!==slice.vramStart
      ||owner.romStartNumber!==row.romStart||owner.romEndNumber!==row.romEndExclusive
      ||owner.sectionName!==slice.sectionName||target.originalAssemblySha256!==row.part?.sha256
      ||owner.originalAssemblySha256!==row.part?.sha256)fail('native schema2 accepted owner binding');
  }
  const directObject = isDirectObjectProfile(target.compilerProfile);
  const profileId = targetCompilerProfileId(target);
  return {
    ...(profileId !== DEFAULT_PROFILE_ID ? { compilerProfile: profileId } : {}),
    ...(target.compilerTextTrailingZeroBytes ? { compilerTextTrailingZeroBytes: target.compilerTextTrailingZeroBytes } : {}),
    ...(native?.schemaVersion===2 ? {nativeTextTailSchemaVersion:2} : {}),
    ...(target.retainedLiteralReferences ? {retainedLiteralReferences:target.retainedLiteralReferences,retainedLiteralBinding:target.retainedLiteralBinding,literalImplementationSha256:sha256File(require.resolve('./retained_literal_references'))} : {}),
    schemaVersion: multiOwnerPhysicalInterface(target) ? 4 : target.retainedLiteralReferences ? 3 : physicalInterface(target) ? 2 : 1, mode: directObject ? 'direct-compiler-object' : multiOwnerPhysicalInterface(target) ? 'native-split-then-append-multi-owner-interface' : physicalInterface(target) ? 'native-with-derived-physical-interface' : native ? 'native-text-tail' : 'section-assigned',
    ...(physicalInterface(target)?{physicalInterface:{...physicalInterface(target),implementationSha256:sha256File(require.resolve('./elf_text_split'))}}:{}),
    ...(multiOwnerPhysicalInterface(target) ? { multiOwnerPhysicalInterface: multiOwnerPhysicalInterface(target) } : {}),
    owners: owners.map((owner) => ({
      rowIndex: owner.rowIndex, primaryId: owner.primaryId, logicalOffset: owner.logicalOffset,
      inputSection: native ? native.inputSection : owner.sectionName, outputSection: owner.sectionName,
      bytes: owner.bytes, romStart: owner.romStartNumber, romEndExclusive: owner.romEndNumber,
      vramStart: owner.vramStartNumber, vramEndExclusive: owner.vramEndNumber,
      expectedLinkedSha256: owner.expectedTextSha256 || target.expectedTextSha256,
      originalAssemblySha256: owner.originalAssemblySha256 || target.originalAssemblySha256,
      expectedInputShape: { type: 1, flags: 6, alignment: (native || directObject) ? 16 : null, bytes: owner.bytes },
      expectedOutputShape: { type: 1, flags: 6, alignment: (native || directObject) ? 16 : null, bytes: owner.bytes },
    })),
    compilerTextFunctions: native ? [{ symbol: target.symbol, offset: 0, bytes: native.functionBytes, binding: 1, symbolType: 2, visibility: 0 }]
      : (target.compilerTextFunctions || []).map((record) => ({
        symbol: record.symbol, offset: record.offsetNumber, bytes: record.bytes,
        binding: record.binding === 'LOCAL' ? 0 : 1, symbolType: 2, visibility: 0,
      })),
    tail: native ? native.tail : null,
  };
}
// Pure lookup over the caller's authenticated active model; no model loading here.
// Only group members gain physical-owner/function aliases. Exact standalone and
// multi-owner lookup keeps its existing meaning.
function resolveWorkbenchActiveTarget(entries, target) {
  const key = String(target?.symbol || '').toLowerCase();
  const identity = entry => {
    const { model, row, rows, ...record } = entry;
    return { ...record, textOwners: entry.textOwners?.map(({row, ...owner}) => owner),
      modelAuthority: model ? { config: model.config, inputFiles: model.inputFiles } : null };
  };
  const unique = (values, label) => {
    if (!values.length) return null;
    const first = identity(values[0]);
    if (values.slice(1).some(value => !same(identity(value), first))) fail(label + ' is ambiguous');
    return values[0];
  };
  const exact = entries.filter(entry => (typeof entry.symbol === 'string' && entry.symbol.toLowerCase() === key)
    || (typeof entry.ownerSymbol === 'string' && entry.ownerSymbol.toLowerCase() === key));
  const exactEntry = unique(exact, 'workbench active entry');
  if (exactEntry && !exactEntry.compilationGroup) return exactEntry;
  const candidates = [];
  for (const entry of exact.length ? exact : entries) {
    if (!entry.compilationGroup || entry.textOwners?.length !== 1) continue;
    const group = entry.compilationGroup, index = entry.groupMemberIndex;
    const owner = entry.textOwners[0], admitted = group.owners?.[index];
    const member = group.members?.[index];
    const fields = ['rowIndex','sectionName','romStartNumber','romEndNumber','vramStartNumber','vramEndNumber','bytes','originalAssembly','originalAssemblySha256'];
    const fns = entry.compilerTextFunctions || [];
    const fn = fns.find(value => value.symbol.toLowerCase() === key);
    const physical = owner.symbol.toLowerCase() === key || entry.symbol.toLowerCase() === key;
    if (!physical && !fn) continue;
    if (!member || member.symbol !== entry.symbol || member.ownerRowIndex !== owner.rowIndex || !admitted
        || fields.some(field => admitted[field] !== owner[field])
        || entry.rowIndex !== owner.rowIndex || entry.romStartNumber !== owner.romStartNumber
        || entry.romEndNumber !== owner.romEndNumber || entry.vramStartNumber !== owner.vramStartNumber
        || entry.vramEndNumber !== owner.vramEndNumber) fail('workbench group owner identity drift');
    if (fn) {
      const native = group.functions.filter(value => value.symbol === fn.symbol);
      if (native.length !== 1 || native[0].offset !== admitted.groupOffset + fn.offsetNumber
          || native[0].bytes !== fn.bytes || fn.offsetNumber < 0 || fn.offsetNumber + fn.bytes > owner.bytes
          || member.functionSymbols && !member.functionSymbols.includes(fn.symbol)) fail('workbench group function identity drift');
    }
    const delta = physical ? 0 : fn.offsetNumber, bytes = physical ? owner.bytes : fn.bytes;
    const identity = { rowIndex: owner.rowIndex, primaryId: owner.primaryId, sectionName: owner.sectionName,
      romStart: owner.romStartNumber + delta, romEndExclusive: owner.romStartNumber + delta + bytes,
      vramStart: owner.vramStartNumber + delta, vramEndExclusive: owner.vramStartNumber + delta + bytes,
      bytes, originalAssembly: owner.originalAssembly, originalAssemblySha256: owner.originalAssemblySha256 };
    const canonicalFields = { romStartNumber:'romStart',romEndNumber:'romEndExclusive',vramStartNumber:'vramStart',vramEndNumber:'vramEndExclusive' };
    for (const [field, expected] of Object.entries(identity)) if (Object.hasOwn(target,field) && target[field] !== expected) fail('workbench supplied group identity drift: ' + field);
    for (const [field, normal] of Object.entries(canonicalFields)) if (Object.hasOwn(target,field) && target[field] !== identity[normal]) fail('workbench supplied group identity drift: ' + field);
    candidates.push(entry);
  }
  return unique(candidates, 'workbench group alias') || exactEntry || null;
}
function bindWorkbenchTarget(session, target) {
  assertProductionTarget(target);
  const view = require('./matching/diagnostic_context').producerModel(session?.context);
  const active = resolveWorkbenchActiveTarget(view?.targets || [], target);
  if (target.compilationGroup || active?.compilationGroup) {
    fail('group workbench requires a complete group candidate; use canonical diff with the group source');
  }
  if (target.translationUnit || active?.translationUnit) {
    fail('translation-unit workbench requires canonical diff with the TU source');
  }
  const matches = (view?.targets || []).filter((entry) => (entry.symbol === target.symbol || entry.ownerSymbol === target.symbol) && entry.nativeTextTail);
  if (matches.length === 0) {
    if (target.nativeTextTail) fail('workbench native descriptor is not active');
    return target;
  }
  if (matches.length !== 1) fail('workbench native owner is ambiguous');
  const accepted = matches[0];
  if (accepted.sectionName !== target.sectionName || accepted.bytes !== target.bytes
      || accepted.romStartNumber !== target.romStart || accepted.vramStartNumber !== target.vramStart) fail('workbench native placement drift');
  resolveTextContract(accepted);
  return { ...accepted, ...target, symbol: accepted.symbol, nativeTextTail: accepted.nativeTextTail, textOwners: accepted.textOwners,
    compilerTextFunctions: accepted.compilerTextFunctions, auxiliarySections: accepted.auxiliarySections };
}
function inputTarget(target) {
  if (!target.nativeTextTail || target.translationUnit) return target;
  resolveTextContract(target);
  return { ...target, sectionName: '.text', textOwners: textOwners(target).map((owner) => ({ ...owner, sectionName: '.text' })) };
}
function inputSection(target, outputSection) { return target.nativeTextTail && !target.translationUnit ? '.text' : outputSection; }
function assemblerInput(compilerBytes, target, adjust, options = {}) {
  assertProductionTarget(target);
  if (target.auxiliaryProjection) {
    if (options.allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions) fail("projection cannot use scratch allowances");
    return auxiliaryProjection.assembly(compilerBytes, target, adjust);
  }
  if (target.compilationGroup) {
    if (require("./compilation_groups").readonlyProducer(target.compilationGroup)) {
      if (options.allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions) fail('composed group scratch allowance');
      auxiliaryProjection.groupGrammar(compilerBytes, target.compilationGroup, adjust);
      return Buffer.from(compilerBytes);
    }
    if (options.allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions || options.auxiliarySections?.length) fail('group assembly allowances');
    adjust(compilerBytes, target.sectionName, {});
    return Buffer.from(compilerBytes);
  }
  if (!target.nativeTextTail || target.translationUnit) return adjust(compilerBytes, target.sectionName, options);
  resolveTextContract(target);
  if (options.allowAuxiliaryReadOnlySections || options.legalizeCop1BinaryInstructions || (options.auxiliarySections || []).length) {
    fail('native mode cannot use scratch or auxiliary assembly allowances');
  }
  // The ordinary grammar check rejects extra sections and malformed directives.
  adjust(compilerBytes, target.sectionName, {});
  return Buffer.from(compilerBytes);
}
function artifact(root, relative) {
  const { confinedArtifactIdentity } = require('./current_workflow');
  const value = confinedArtifactIdentity(root, relative, 'text evidence artifact');
  return { path: relative, bytes: value.bytes, sha256: value.sha256 };
}
function shape(section) { return { type: section.type, flags: section.flags, alignment: section.alignment, bytes: section.size }; }
const elfLookupCache = new WeakMap();
function getElfLookup(elf) {
  let index = elfLookupCache.get(elf);
  if (index) return index;
  const sectionsByName = new Map();
  for (const section of elf.sections || []) {
    let list = sectionsByName.get(section.name);
    if (!list) { list = []; sectionsByName.set(section.name, list); }
    list.push(section);
  }
  const funcSymbolsBySection = new Map();
  for (const symbol of elf.symbols || []) {
    if (symbol.symbolType !== 2) continue;
    let list = funcSymbolsBySection.get(symbol.sectionIndex);
    if (!list) { list = []; funcSymbolsBySection.set(symbol.sectionIndex, list); }
    list.push(symbol);
  }
  const loadHeadersByVaddr = new Map();
  for (const phdr of elf.programHeaders || []) {
    if (phdr.type !== 1) continue;
    let list = loadHeadersByVaddr.get(phdr.vaddr);
    if (!list) { list = []; loadHeadersByVaddr.set(phdr.vaddr, list); }
    list.push(phdr);
  }
  index = { sectionsByName, funcSymbolsBySection, loadHeadersByVaddr };
  elfLookupCache.set(elf, index);
  return index;
}
function functionCensus(elf, sections, linked = false) {
  const { funcSymbolsBySection } = getElfLookup(elf);
  const result = [];
  for (const section of sections) {
    const syms = funcSymbolsBySection.get(section.index);
    if (!syms) continue;
    for (const symbol of syms) {
      result.push({ symbol: symbol.name, offset: symbol.value - (linked ? section.address : 0), bytes: symbol.size,
        binding: symbol.binding, symbolType: symbol.symbolType, visibility: symbol.visibility });
    }
  }
  return result.sort((a, b) => a.offset - b.offset || a.symbol.localeCompare(b.symbol));
}
function ownerEvidence(elf, contract, linked = false) {
  const { sectionsByName } = getElfLookup(elf);
  return contract.owners.map((owner) => {
    const name = linked ? owner.outputSection : owner.inputSection;
    const matches = sectionsByName.get(name) || [];
    const expected = linked ? owner.expectedOutputShape : owner.expectedInputShape;
    if (matches.length !== 1) fail('section census: ' + name);
    const section = matches[0];
    if (section.type !== expected.type || section.flags !== expected.flags || section.size !== expected.bytes
        || section.alignment < 4 || (expected.alignment !== null && section.alignment !== expected.alignment)
        || (!linked && section.address !== 0) || (linked && section.address !== owner.vramStart)) fail('section shape: ' + name);
    const bytes = Buffer.from(elfSectionBytes(elf, section));
    return { section, bytes, record: { sectionName: name, ...shape(section), sha256: sha256Buffer(bytes) } };
  });
}
function tailEvidence(contract, records, relocations) {
  if (!contract.tail) return null;
  const tail = contract.tail, bytes = records[0].bytes.subarray(tail.offset, tail.offset + tail.bytes);
  if (bytes.length !== tail.bytes || !bytes.equals(Buffer.alloc(tail.bytes)) || sha256Buffer(bytes) !== tail.sha256
      || relocations.some((r) => { const off = typeof r.offset === 'string' ? Number(r.offset) : r.offset; return off < tail.offset + tail.bytes && off + 4 > tail.offset; })) {
    fail('tail bytes or relocation drift');
  }
  return { ...tail };
}
function nativeObjectAllocationEvidence(elf, allowReginfo = true) {
  // COMMON has no allocated section until ld assigns storage. Include the MIPS variants.
  const commonSymbols = elf.symbols.filter(symbol => [0xFFF2, 0xFF00, 0xFF03].includes(symbol.sectionIndex))
    .map(symbol => ({ symbol: symbol.name, bytes: symbol.size, alignment: symbol.value, sectionIndex: symbol.sectionIndex }));
  if (commonSymbols.some(symbol => symbol.bytes !== 0)) fail('native nonzero COMMON storage');
  const extras = elf.sections.filter(section => section.size > 0 && (section.flags & 2) !== 0
    && section.name !== '.text' && !(allowReginfo && section.name === '.reginfo'
      && section.type === 0x70000006 && section.flags === 2));
  if (extras.length) fail('native uncontracted allocated section');
  const writableSections = elf.sections.filter(section => (section.flags & 1) !== 0);
  if (writableSections.some(section => section.size !== 0)) fail('native nonempty writable section');
  return { commonSymbols, writableSections: writableSections.map(section => ({ sectionName: section.name, ...shape(section) })) };
}

// Schema2 admits a complete native function plus only its assembler alignment.
// Run against every object stage; the literal raw stage has its own allocation
// contract, but never receives an exception to this text/function census.
function nativeSingleOwnerCensus(elf,target){
  if(target.nativeTextTail?.schemaVersion!==2)return null;
  const d=target.nativeTextTail,text=elf.sections.filter(s=>s.name==='.text');
  if(text.length!==1)fail('native schema2 text census');const section=text[0];
  if(!same(shape(section),d.inputShape)||section.address)fail('native schema2 text shape');
  const functions=functionCensus(elf,[section]);
  if(elf.symbols.filter(s=>s.symbolType===2).length!==1||!same(functions,[{symbol:target.symbol,offset:0,bytes:d.functionBytes,binding:1,symbolType:2,visibility:0}]))fail('native schema2 function census');
  let markers=0;
  for(const s of elf.symbols.filter(s=>s.sectionIndex===section.index)){
    if(s.symbolType===2)continue;
    const marker=s.name==='gcc2_compiled.'&&s.symbolType===1&&s.binding===0&&s.value===0&&s.size===0&&s.visibility===0;
    if(marker){markers++;continue;}
    if(s.symbolType!==3||s.name!==''||s.binding||s.value||s.size||s.visibility)fail('native schema2 unexpected text symbol');
  }
  if(markers!==1||elf.symbols.filter(s=>s.name==='gcc2_compiled.').length!==1)fail('native schema2 compiler marker');
  const bytes=Buffer.from(elfSectionBytes(elf,section)),pending=new Map(),relocations=[];
  for(const r of elf.sections.filter(s=>s.type===9||s.type===4)){
    if(r.type!==9||r.entrySize!==8||r.size%8)fail('native schema2 REL shape');
    for(let i=0;i<r.size;i+=8){const off=elf.buffer.readUInt32BE(r.offset+i),info=elf.buffer.readUInt32BE(r.offset+i+4),type=info&255;
      const sym=elf.symbols.find(s=>s.symbolTableIndex===r.link&&s.symbolIndex===(info>>>8)),owner=elf.sections[r.info];
      if(!sym||!owner||off%4||off+4>owner.size)fail('native schema2 REL bounds');
      if(owner.index===section.index&&off+4>d.functionBytes)fail('native schema2 tail relocation');
      if(sym.sectionIndex!==section.index)continue;
      const word=elf.buffer.readUInt32BE(owner.offset+off),key=r.index+':'+(info>>>8);
      const check=addend=>{const dest=(sym.value+addend)>>>0;if(dest%4||dest+4>d.functionBytes)fail('native schema2 reference outside function');};
      if(type===4)check((word&0x03ffffff)*4);
      else if(type===2)check(word);
      else if(type===5){if(!pending.has(key))pending.set(key,[]);pending.get(key).push(word);}
      else if(type===6){if(!pending.has(key))fail('native schema2 unpaired text LO');for(const hi of pending.get(key))check((((hi&65535)<<16)+(word<<16>>16))>>>0);pending.delete(key);}
      else fail('native schema2 unsupported text reference');
      relocations.push({section:r.name,offset:off,type});
    }
  }
  if(pending.size)fail('native schema2 unpaired text HI');
  for(let off=0;off<d.functionBytes;off+=4){const word=bytes.readUInt32BE(off),op=word>>>26;
    if([1,4,5,6,7,20,21,22,23].includes(op)||([16,17,18].includes(op)&&((word>>>21)&31)===8)){const dest=off+4+(word<<16>>16)*4;if(dest<0||dest+4>d.functionBytes)fail('native schema2 branch outside function');}
  }
  if(!bytes.subarray(d.functionBytes).equals(Buffer.alloc(d.tail.bytes)))fail('native schema2 nonzero tail');
  return {schemaVersion:2,functions,textSha256:sha256Buffer(bytes),tail:{...d.tail},textReferences:relocations};
}


function nativeLinkedAllocationEvidence(target, elf, mapText, activeTargets = null) {
  const model = require('./atomic_owner_union').outputModel(target.model);
  if (!model || !Array.isArray(model.slices) || !Array.isArray(model.overlays)) fail('native linked allocation model missing');
  const allTargets = activeTargets || require('./active_targets').activeTargetsForModel(target?.model) || [];
  const writableDataSections = new Set();
  for (const activeTarget of allTargets) {
    if (!activeTarget.translationUnit || activeTarget.tuMemberIndex !== 0) continue;
    for (const owner of activeTarget.translationUnit.dataOwners || []) {
      writableDataSections.add(owner.sectionName);
    }
  }
  const expected = new Map(model.slices.map(slice => {
    const writable = !slice.executable && (Boolean(slice.writable) || writableDataSections.has(slice.sectionName));
    return [slice.sectionName, {
      type: 1, flags: slice.executable ? 6 : (writable ? 3 : 2), address: slice.vramStart, bytes: slice.bytes,
      load: { vaddr: slice.vramStart, paddr: slice.romStart, fileSize: slice.bytes, memorySize: slice.bytes, flags: slice.executable ? 5 : (writable ? 6 : 4) },
    }];
  }));
  for (const overlay of model.overlays.filter(value => value.bss_end_exclusive > value.bss_start)) {
    const bytes = overlay.bss_end_exclusive - overlay.bss_start;
    expected.set(`.ob64.overlay${String(overlay.descriptor_id).padStart(2, '0')}.bss`, {
      type: 8, flags: 3, address: overlay.bss_start, bytes,
      load: { vaddr: overlay.bss_start, paddr: overlay.bss_start, fileSize: 0, memorySize: bytes, flags: 6 },
    });
  }
  const empty = new Map([['.bss', { type: 8, flags: 3 }], ['.data', { type: 1, flags: 3 }], ['.text', { type: 1, flags: 6 }]]);
  const seen = new Set(), emptySections = [];
  for (const section of elf.sections.filter(value => (value.flags & 2) !== 0 || (value.flags & 1) !== 0)) {
    if (seen.has(section.name)) fail('native linked allocation duplicate section');
    seen.add(section.name);
    const accepted = expected.get(section.name);
    if (accepted) {
      if (section.type !== accepted.type || section.flags !== accepted.flags
          || section.address !== accepted.address || section.size !== accepted.bytes) fail('native linked allocation shape: ' + section.name);
    } else {
      const allowed = empty.get(section.name);
      if (!allowed || section.type !== allowed.type || section.flags !== allowed.flags || section.address !== 0
          || section.size !== 0 || section.alignment !== 16) fail('native unexpected writable or allocated output: ' + section.name);
      emptySections.push({ sectionName: section.name, address: section.address, ...shape(section) });
    }
  }
  for (const name of expected.keys()) if (!seen.has(name)) fail('native linked allocation missing section: ' + name);
  if (!seen.has('.bss')) fail('native empty BSS placement missing');
  if (elf.symbols.some(symbol => [0xFFF2, 0xFF00, 0xFF03].includes(symbol.sectionIndex) && symbol.size !== 0)) fail('native linked COMMON storage');
  const loadRecord = load => ({ vaddr: load.vaddr, paddr: load.paddr, fileSize: load.fileSize, memorySize: load.memorySize, flags: load.flags });
  const sortLoads = loads => loads.map(load => JSON.stringify(loadRecord(load))).sort();
  const loads = elf.programHeaders.filter(load => load.type === 1);
  if (!same(sortLoads(loads), sortLoads([...expected.values()].map(value => value.load)))) fail('native linked load census drift');
  const objectPath = require('./compilation_groups').objectPath(target);
  const mapBlock = preparedLink.mapBlock(mapText, '.bss', 'any', false, true);
  if (!mapBlock || !/^\.bss\s+0+\s+0+\s+0+\s+2\*\*4\s+alloc\s*$/.test(mapBlock[0])) fail('native empty BSS map shape');
  const block = mapBlock.slice(1).filter(line => line.trim());
  const emptySelectors = (target.nativeEmptyBssObjects || [objectPath]).map(value => 'from ' + value + '(.bss)');
  if (!same(block.map(line => line.trim().replace(/\\/g, '/')), emptySelectors)) fail('native empty BSS object selector');
  return { schemaVersion: 1, emptyWritablePlacement: { objectPath, inputSection: '.bss', outputSection: '.bss', address: 0, bytes: 0 },
    emptySections, allocatedSectionCount: seen.size, loadCount: loads.length, loadCensusSha256: hash(sortLoads(loads)),
    unexpectedAllocationCount: 0, unexpectedLoadCount: 0 };
}
function deriveObjectEvidence(target, root, artifactFiles = null) {
  assertProductionTarget(target);
  if (target.compilationGroup) return require('./compilation_groups').evidence(target, root, artifactFiles);
  if (target.translationUnit) return require('./translation_units').evidence(target, root, artifactFiles);
  return withObjectArtifactSnapshot(target, root, artifactFiles, snapshot =>
    measureEvidence('evidence.object-derivation', () => deriveObjectEvidenceFromSnapshot(target, snapshot)));
}
function deriveObjectEvidenceFromSnapshot(target, snapshot) {
  assertProductionTarget(target);
  const { artifacts, buffers, files } = capturedArtifacts(snapshot, target);
  const contract = resolveTextContract(target), native = Boolean(target.nativeTextTail);
  // Projection also authenticates retained model bindings; leave that uncommon
  // path fresh rather than memoizing a partial projection/model contract.
  const memoKey = objectMemo && !multiOwnerPhysicalInterface(target) && !physicalInterface(target) && !target.auxiliaryProjection && !target.atomicText && !target.retainedLiteralReferences
    ? hash({ target: require('./diff_object_cache').projectTargetContract(target), contract, artifacts }) : null;
  if (memoKey && objectMemo.has(memoKey)) return objectMemo.get(memoKey);
  const { adjustSectionAssembly, relocationRecords, rawRelocationRecords } = require('./phase8_matching_c');
  const directObject = isDirectObjectProfile(target.compilerProfile);
  let directObjectEvidence = null;
  if (directObject) {
    if (!buffers.rawCompilerObject || !artifacts.rawCompilerObject) fail('direct compiler object artifact missing');
    if (sha256Buffer(buffers.rawCompilerObject) !== artifacts.rawCompilerObject.sha256) fail('direct compiler object changed during derivation');
    const converted = verifyRawToRenamedIdoObject(buffers.rawCompilerObject, buffers.rawObject, target);
    directObjectEvidence = {
      schemaVersion: 1,
      compilerProfile: targetCompilerProfileId(target),
      rawFlags: converted.rawFlags,
      rawTextSha256: converted.rawTextSha256,
      renamedTextSha256: converted.renamedTextSha256,
    };
  } else {
    const compiler = buffers.compilerAssembly;
    const input = buffers.assemblerInput;
    if (!assemblerInput(compiler, target, adjustSectionAssembly, { auxiliarySections: target.auxiliarySections || [] }).equals(input)) fail('assembler input provenance');
    if (sha256Buffer(compiler) !== artifacts.compilerAssembly.sha256
        || sha256Buffer(input) !== artifacts.assemblerInput.sha256) fail('object inputs changed during derivation');
  }
  const raw = parseElf32BigEndian(buffers.rawObject), stripped = parseElf32BigEndian(buffers.strippedObject);
  if (sha256Buffer(raw.buffer) !== artifacts.rawObject.sha256
      || sha256Buffer(stripped.buffer) !== artifacts.strippedObject.sha256) fail('object inputs changed during derivation');
  if (directObject) verifyFinalIdoAncillarySectionsRemoved(stripped, target);
  let physicalEvidence = null;
  if(physicalInterface(target)) {
    if(!buffers.unsplitAssemblerObject || !artifacts.unsplitAssemblerObject)fail('native physical-interface artifact missing');
    const nativeElf=parseElf32BigEndian(buffers.unsplitAssemblerObject);
    const result=require('./phase8_matching_c').projectPhysicalInterface(buffers.unsplitAssemblerObject,target);
    if(!result.buffer.equals(buffers.rawObject))fail('physical interface deterministic reconstruction');
    require('./phase8_matching_c').verifyPhysicalInterface(stripped,target);
    physicalEvidence={schemaVersion:1,kind:'append-only-physical-interface',descriptor:contract.physicalInterface,
      nativeObjectSha256:artifacts.unsplitAssemblerObject.sha256,derivedObjectSha256:artifacts.rawObject.sha256,
      nativeFunctions:functionCensus(nativeElf,nativeElf.sections.filter(s=>s.name===target.sectionName)),
      nativeRelocations:rawRelocationRecords(nativeElf),nativeSymbolCount:result.nativeSymbolCount,interfaceSymbolIndex:result.interfaceSymbolIndex};
  }
  let multiOwnerPhysicalEvidence = null;
  if (multiOwnerPhysicalInterface(target)) {
    if (!buffers.unsplitAssemblerObject || !artifacts.unsplitAssemblerObject) fail('multi-owner physical interface native artifact missing');
    const result = require('./phase8_matching_c').projectMultiOwnerPhysicalInterface(buffers.unsplitAssemblerObject, target);
    if (!result.buffer.equals(buffers.rawObject)) fail('multi-owner physical interface deterministic reconstruction');
    require('./phase8_matching_c').verifyMultiOwnerPhysicalInterface(stripped, target);
    multiOwnerPhysicalEvidence = { schemaVersion: 1, kind: 'split-then-append-multi-owner-physical-interface',
      descriptor: contract.multiOwnerPhysicalInterface, nativeObjectSha256: artifacts.unsplitAssemblerObject.sha256,
      splitIntermediateSha256: result.splitIntermediateSha256, derivedObjectSha256: artifacts.rawObject.sha256,
      appendInputSymbolCount: result.nativeSymbolCount, interfaceSymbolIndex: result.interfaceSymbolIndex,
      nativeFunctions: result.nativeFunctions, splitFunctions: result.splitFunctions,
      normalizedRelocations: result.normalizedRelocations };
  }
  let literalEvidence=null;
  if(target.retainedLiteralReferences){
    literalEvidence=literals.derive(target,null,{native:files.unsplitAssemblerObject,reference:files.literalProjectedObject,source:files.rawObject,intermediate:files.stripIntermediateObject,final:files.strippedObject});
    for(const [role,bytes] of Object.entries(buffers))if(!fs.readFileSync(files[role]).equals(bytes))fail('literal snapshot input changed');
  }
  let projectionEvidence = null;
  if (target.auxiliaryProjection || target.atomicText) {
    const result = target.atomicText ? require('./atomic_owner_union').project(buffers.unsplitAssemblerObject, target)
      : auxiliaryProjection.project(buffers.unsplitAssemblerObject, target);
    if (!result.buffer.equals(buffers.rawObject)) fail("auxiliary raw-to-projected reconstruction");
    projectionEvidence = result.evidence;
  }
  const allocation = native ? { raw: nativeObjectAllocationEvidence(raw), stripped: nativeObjectAllocationEvidence(stripped, false) } : null;
  const nativeSingleOwner = native && target.nativeTextTail.schemaVersion===2 ? {raw:nativeSingleOwnerCensus(raw,target),stripped:nativeSingleOwnerCensus(stripped,target)} : null;
  const rawOwners = ownerEvidence(raw, contract), strippedOwners = ownerEvidence(stripped, contract);
  if (!same(rawOwners.map((r) => r.record), strippedOwners.map((r) => r.record))) fail('ancillary removal changed owners');
  const rawFunctions = functionCensus(raw, rawOwners.map((r) => r.section)), strippedFunctions = functionCensus(stripped, strippedOwners.map((r) => r.section));
  if (!same(rawFunctions, strippedFunctions)) fail('ancillary removal changed functions');
  if (native && (!same(rawFunctions, contract.compilerTextFunctions) || raw.symbols.filter((s) => s.symbolType === 2).length !== 1
      || stripped.symbols.filter((s) => s.symbolType === 2).length !== 1)) fail('native complete function census');
  const normalizedRelocations = relocationRecords(raw, inputTarget(target));
  if (!same(normalizedRelocations, relocationRecords(stripped, inputTarget(target)))) fail('ancillary removal changed relocations');
  const rawRelocations = rawRelocationRecords(raw);
  const { auxiliaryInputSection } = require('./active_targets');
  const loadSections = new Set([...contract.owners.map((owner) => '.rel' + owner.inputSection), ...(target.auxiliarySections || []).map((section) => '.rel' + auxiliaryInputSection(section))]);
  const tail = tailEvidence(contract, rawOwners, normalizedRelocations);
  tailEvidence(contract, strippedOwners, normalizedRelocations);
  let directTrailingZero = null;
  if (directObject) {
    directTrailingZero = verifyIdoTrailingZeroBytes(raw, target, rawOwners[0].section, normalizedRelocations);
    const strippedTrailingZero = verifyIdoTrailingZeroBytes(stripped, target, strippedOwners[0].section, normalizedRelocations);
    if (!same(directTrailingZero, strippedTrailingZero)) fail('ancillary removal changed direct-object trailing zero alignment');
    if (directTrailingZero) directObjectEvidence.trailingZeroAlignment = directTrailingZero;
  }
  const evidence = { schemaVersion: directObject ? 26 : multiOwnerPhysicalEvidence ? 24 : literalEvidence ? 18 : physicalEvidence ? 16 : target.atomicText ? 11 : projectionEvidence ? (projectionEvidence.schemaVersion === 7 ? 25 : projectionEvidence.schemaVersion === 6 ? 17 : projectionEvidence.schemaVersion === 3 ? 8 : projectionEvidence.schemaVersion === 2 ? 6 : 4) : native ? 2 : 1, ...(native ? { allocation } : {}),
    ...(directObjectEvidence ? { directObject: directObjectEvidence } : {}),
    ...(target.atomicText ? {atomicUnion:require('./atomic_owner_union').evidence(target,buffers,artifacts,files)} : {}),
    ...(nativeSingleOwner ? {nativeSingleOwner} : {}),
    ...(literalEvidence ? {retainedLiteralReferences:literalEvidence} : {}),
    ...(physicalEvidence ? {physicalInterface:physicalEvidence,rawObjectRole:'derived-physical-interface',nativeArtifactRole:'unsplitAssemblerObject'} : {}),
    ...(multiOwnerPhysicalEvidence ? { multiOwnerPhysicalInterface: multiOwnerPhysicalEvidence, rawObjectRole: 'split-then-appended-physical-interface', nativeArtifactRole: 'unsplitAssemblerObject' } : {}),
    ...(projectionEvidence ? { auxiliaryProjection: projectionEvidence } : {}), textContractSha256: hash(contract), artifacts,
    rawOwners: rawOwners.map((r) => r.record), strippedOwners: strippedOwners.map((r) => r.record), rawFunctions, strippedFunctions,
    rawRelocations: rawRelocations.filter((r) => loadSections.has(r.section)), normalizedRelocations,
    discardedAncillaryRelocations: rawRelocations.filter((r) => !loadSections.has(r.section)), tail,
    assemblyMode: directObject ? 'direct-compiler-object' : native ? 'untouched-native-text' : 'section-assigned', compilerAssemblyRewritten: false };
  freezeEvidence(evidence);
  derivedInputs.set(evidence, { raw: freezeEvidence(raw), stripped: freezeEvidence(stripped) });
  if (memoKey) objectMemo.set(memoKey, evidence);
  return evidence;
}

function linkContext(root, canonicalBaserom, elf = null) {
  return preparedLink.linkContext(root, canonicalBaserom, elf);
}
function deriveLinkEvidence(target, root, canonicalBaserom) {
  assertProductionTarget(target);
  return deriveLinkEvidenceFromObject(target, root, canonicalBaserom, deriveObjectEvidence(target, root));
}
// Private: evidence always comes from a fresh derivation in this invocation,
// never a report or a caller-supplied cached verdict.
function deriveLinkEvidenceFromObject(target, root, canonicalBaserom, objectEvidence, activeTargets = null) {
  assertProductionTarget(target);
  const owned = Buffer.isBuffer(canonicalBaserom);
  const context = owned ? linkContext(root, canonicalBaserom) : canonicalBaserom;
  if (context.mapView) preparedLink.assertContext(context, root);
  canonicalBaserom = context.canonicalBaserom;
  const contract = resolveTextContract(target), elf = context.elf;
  const records = ownerEvidence(elf, contract, true);
  const mapText = context.mapView || context.mapText;
  const allTargets = activeTargets || require('./active_targets').activeTargetsForModel(target?.model);
  const allocation = (target.nativeTextTail && !target.translationUnit) || target.compilationGroup ? nativeLinkedAllocationEvidence(target, elf, mapText, allTargets) : null;
  require('./phase8_matching_c').verifyTargetMapOwner(target, mapText, allTargets);
  const objectPath = require('./compilation_groups').objectPath(target);
  const mapContributions = contract.owners.map((owner) => {
    const block = preparedLink.mapBlock(mapText, owner.outputSection, 'loose', true);
    if (!block) fail('map owner missing');
    const contributions = block.map((line) => {
      const match = /^\s+(\.[\w.]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+2\*\*(\d+)\s+(.+)$/i.exec(line);
      return match ? { inputSection: match[1], vramStart: parseInt(match[2], 16), bytes: parseInt(match[3], 16),
        alignment: 2 ** Number(match[5]), objectPath: match[6].trim().replace(/^elf32-bigmips\s+/, '').replace(/\(overhead \d+ bytes\)$/, '').replace(/\\/g, '/') } : null;
    }).filter(Boolean).filter((record) => record.bytes > 0);
    // Existing ordinary map checks remain authoritative for its established format.
    if ((contributions.length !== 1 || contributions[0].objectPath !== objectPath
        || contributions[0].inputSection !== owner.inputSection || contributions[0].bytes !== owner.bytes
        || contributions[0].vramStart !== owner.vramStart || contributions[0].alignment !== records.find((r) => r.section.name === owner.outputSection).section.alignment
        || block.some((line) => /\*fill\*|objects\/assembly\//.test(line)))) fail('map contribution drift');
    return { objectPath, inputSection: owner.inputSection, outputSection: owner.outputSection,
      vramStart: owner.vramStart, bytes: owner.bytes, alignment: records.find((r) => r.section.name === owner.outputSection).section.alignment,
      contributionCount: contributions.length, fillBytes: 0, fallbackContributionCount: 0 };
  });
  const { loadHeadersByVaddr } = getElfLookup(elf);
  const owners = records.map((record, index) => {
    const owner = contract.owners[index];
    const loads = (loadHeadersByVaddr.get(owner.vramStart) || []).filter((load) => load.type === 1 && load.vaddr === owner.vramStart
      && load.paddr === owner.romStart && load.fileSize === owner.bytes && load.memorySize === owner.bytes && load.flags === 5);
    if (loads.length !== 1) fail('owner load mapping');
    const retail = canonicalBaserom.subarray(owner.romStart, owner.romEndExclusive);
    return { ...record.record, vramStart: owner.vramStart, romStart: owner.romStart, bytes: owner.bytes,
      loadIndex: loads[0].index, expectedSha256: sha256Buffer(retail), rawBytesExact: record.bytes.equals(retail) };
  });
  auxiliaryProjection.validateOccurrenceObject(elf,target,true);
  const functions = functionCensus(elf, records.map((record) => record.section), true);
  if(physicalInterface(target) || multiOwnerPhysicalInterface(target)) require('./phase8_matching_c').verifyCompilerTextFunctions(elf,target,records[0].section,true);
  if (((target.nativeTextTail && !target.translationUnit) || target.compilationGroup) && !same(functions, contract.compilerTextFunctions)) fail('linked native function census');
  if (target.translationUnit && (!same(functions, objectEvidence.strippedFunctions)
      || (target.textOwners.length === 1 && !same(functions, contract.compilerTextFunctions)))) fail('linked translation-unit function census');
  const tail = tailEvidence(contract, records, objectEvidence.normalizedRelocations);
  if (tail && !records[0].bytes.subarray(tail.offset).equals(canonicalBaserom.subarray(target.romStartNumber + tail.offset, target.romEndNumber))) fail('linked retail tail mismatch');
  if (target.compilerTextTrailingZeroBytes) {
    const pad = target.compilerTextTrailingZeroBytes;
    const linkedPad = records[0].bytes.subarray(target.bytes - pad);
    if (linkedPad.length !== pad || !linkedPad.equals(Buffer.alloc(pad))) fail('linked direct-object trailing zero mismatch');
  }
  const rawElf = target.compilationGroup
    ? parseElfFile(path.join(root, objectEvidence.artifacts.rawObject.path))
    : target.translationUnit
      ? require('./translation_units').cachedRawElf(root, objectEvidence)
      : objectInputs(objectEvidence).raw;
  const rawBytes = Buffer.concat(ownerEvidence(rawElf, contract).map(record => record.bytes));
  const linkedBytes = Buffer.concat(records.map(record => record.bytes));
  const retailBytes = Buffer.concat(contract.owners.map(owner => canonicalBaserom.subarray(owner.romStart, owner.romEndExclusive)));
  const offsets = new Set(objectEvidence.normalizedRelocations.map(record => Number(record.offset)));
  let unchangedWords = 0;
  for (let offset = 0; offset < rawBytes.length; offset += 4) {
    if (!offsets.has(offset)) {
      if (rawBytes.readUInt32BE(offset) !== linkedBytes.readUInt32BE(offset)) fail('nonrelocation instruction changed during link');
      unchangedWords++;
    }
  }
  const relocations = objectEvidence.normalizedRelocations.map(record => {
    const offset = Number(record.offset);
    if (!Number.isInteger(offset) || offset % 4 || offset < 0 || offset + 4 > linkedBytes.length) fail('linked relocation offset drift');
    return { ...record, rawWord: rawBytes.readUInt32BE(offset), linkedWord: linkedBytes.readUInt32BE(offset),
      expectedWord: retailBytes.readUInt32BE(offset), linkedWordExact: linkedBytes.readUInt32BE(offset) === retailBytes.readUInt32BE(offset) };
  });
  const result = { schemaVersion: (target.nativeTextTail && !target.translationUnit) ? 2 : 1,
    ...(auxiliaryProjection.mixedMode(target.compilationGroup)?{mixedReadonly:literals.mixedLinkedEvidence(target,root,context,objectEvidence)}:{}),
    ...(target.retainedLiteralReferences || target.compilationGroup?.retainedLiteralReferences ? {retainedLiteralReferences:literals.linkedEvidence(target.compilationGroup?literals.groupTarget(target.compilationGroup):target,root,context,objectEvidence)} : {}),
    ...(target.atomicText ? { atomicPhysicalOwners: require('./atomic_owner_union').physicalEvidence(target,elf,true),
      atomicLinkedCensus: auxiliaryProjection.completeObjectCensus(elf) } : {}),
    ...(require('./compilation_groups').literalRun(target.compilationGroup)?{retainedNativeAlignment:require('./compilation_groups').literalRunLinkedEvidence(target,root,context)}:{}),
    ...(require('./compilation_groups').hasFixedBindingEvidence(target.compilationGroup)
      ? { fixedBindings: require('./compilation_groups').verifyFixedBindingEvidence(target, elf) } : {}), ...(allocation ? { allocation } : {}),
    ...(target.auxiliaryProjection || auxiliaryProjection.composed(target.compilationGroup) ? { auxiliaryProjectionRetained: auxiliaryProjection.linkedEvidence(target, root, context) } : {}), textContractSha256: hash(contract), owners, mapContributions, functions,
    relocations, nonRelocationWordsUnchanged: unchangedWords, tail, fullOwnerExact: owners.every((owner) => owner.rawBytesExact) };
  for (const record of Object.values(objectEvidence.artifacts).filter(Boolean)) {
    if (!same(artifact(root, record.path), record)) fail('object artifact changed during linked evidence');
  }
  if (target.atomicText) require('./atomic_owner_union').registerLinked(target,root,canonicalBaserom,objectEvidence.artifacts);
  if (owned) preparedLink.finishLinkContext(context);
  return result;
}

function recordsForTarget(target, root, baserom, activeTargets = null) {
  const objectEvidence = measureEvidence('evidence.object-with-authentication', () => deriveObjectEvidence(target, root));
  return { textContract: resolveTextContract(target), objectEvidence,
    ...(baserom ? { linkEvidence: measureEvidence('evidence.link-derivation', () => deriveLinkEvidenceFromObject(target, root, baserom, objectEvidence, activeTargets)) } : {}) };
}
function validateRecords(record, expected, label) {
  for (const key of Object.keys(expected)) {
    if (!record || !same(record[key], expected[key])) fail(label + ' ' + key + ' drift');
  }
}


// Final reports contain descriptors, never hydrated representation payloads.
const representationKeys = ['textContract', 'objectEvidence', 'linkEvidence'];
function representationDigest(record, linked = true) {
  const keys = representationKeys.slice(0, linked ? 3 : 2);
  if (!record || keys.some(key => !record[key])) fail('representation subset is incomplete');
  return hash(Object.fromEntries(keys.map(key => [key, record[key]])));
}
function assertCompactRecord(record) {
  if (!record || representationKeys.some(key => Object.prototype.hasOwnProperty.call(record, key))) {
    fail('compact report contains inline or missing representation');
  }
}
const reportIndexState = new WeakMap();
function createReportIndex(records, count) {
  if (!Array.isArray(records) || records.length !== count) fail('compact target census drift');
  const bySymbol = new Map();
  for (let pos = 0; pos < records.length; pos += 1) {
    const record = records[pos];
    if (!record || bySymbol.has(record.symbol)) fail('compact target census drift');
    bySymbol.set(record.symbol, { pos, record });
  }
  const token = Object.freeze({});
  reportIndexState.set(token, { records, count, bySymbol });
  return token;
}
function verifyReportIndex(index) {
  const state = reportIndexState.get(index);
  if (!state || !Array.isArray(state.records) || state.records.length !== state.count) {
    fail('compact target census drift');
  }
  for (const [symbol, entry] of state.bySymbol.entries()) {
    if (state.records[entry.pos] !== entry.record || entry.record?.symbol !== symbol) {
      fail('compact target census drift');
    }
  }
  return state.count;
}
function verifyBuildRecordIndexes(indexes) {
  if (!indexes) fail('compact target census drift');
  verifyReportIndex(indexes.replacements);
  verifyReportIndex(indexes.verified);
  verifyReportIndex(indexes.evidence);
  if (indexes.embedded) verifyReportIndex(indexes.embedded);
}
function uniqueReportTarget(records, symbol, count, index = null) {
  if (index) {
    const state = reportIndexState.get(index);
    if (!state || state.records !== records || state.count !== count || !Array.isArray(records) || records.length !== count) {
      fail('compact target census drift');
    }
    const entry = state.bySymbol.get(symbol);
    if (!entry) fail('compact target identity drift');
    if (records[entry.pos] !== entry.record || entry.record?.symbol !== symbol) fail('compact target census drift');
    assertCompactRecord(entry.record);
    return entry.record;
  }
  if (!Array.isArray(records) || records.length !== count
      || new Set(records.map(record => record.symbol)).size !== count) fail('compact target census drift');
  const matches = records.filter(record => record.symbol === symbol);
  if (matches.length !== 1) fail('compact target identity drift');
  assertCompactRecord(matches[0]);
  return matches[0];
}
function createBuildRecordIndexes(build, count, verification = build?.verification) {
  const construction = build?.schemaVersion === 8 && build.status === 'constructed';
  if (!(construction || build?.schemaVersion === 7 && build.status === 'pass')
      || verification?.schemaVersion !== (construction ? 7 : 6) || verification.status !== 'pass') fail('compact build schema drift');
  const evidenceRecords = (construction ? verification.sourceObjectEvidence : build.sourceObjectEvidence)?.targets;
  const embeddedRecords = verification.sourceObjectEvidence?.targets;
  return {
    replacements: createReportIndex(build.targetReplacements, count),
    verified: createReportIndex(verification.targets, count),
    evidence: createReportIndex(evidenceRecords, count),
    embedded: embeddedRecords === evidenceRecords
      ? null
      : createReportIndex(embeddedRecords, count),
  };
}
function buildTargetRecords(build, target, count, verification = build?.verification, indexes = null) {
  const construction = build?.schemaVersion === 8 && build.status === 'constructed';
  if (!(construction || build?.schemaVersion === 7 && build.status === 'pass')
      || verification?.schemaVersion !== (construction ? 7 : 6) || verification.status !== 'pass') fail('compact build schema drift');
  const evidenceRecords = (construction ? verification.sourceObjectEvidence : build.sourceObjectEvidence)?.targets;
  const embeddedRecords = verification.sourceObjectEvidence?.targets;
  const replacement = uniqueReportTarget(build.targetReplacements, target.symbol, count, indexes?.replacements);
  const verified = uniqueReportTarget(verification.targets, target.symbol, count, indexes?.verified);
  const evidence = uniqueReportTarget(evidenceRecords, target.symbol, count, indexes?.evidence);
  const embedded = uniqueReportTarget(embeddedRecords, target.symbol, count, indexes ? (indexes.embedded || indexes.evidence) : null);
  assertCompactRecord(verified.sourceObjectEvidence);
  if (!same(evidence, embedded) || !same(evidence, verified.sourceObjectEvidence)
      || !same(proofDescriptor(replacement), proofDescriptor(evidence))
      || verified.source !== target.source || verified.sectionName !== target.sectionName
      || replacement.sourceClass !== evidence.sourceClass || replacement.sourcePolicyDigest !== evidence.sourcePolicyDigest
      || !same(replacement.compilationInput, { path: target.source, ...evidence.compilationInput })
      || typeof verified.representationSha256 !== 'string' || !/^[A-F0-9]{64}$/.test(verified.representationSha256)) fail('compact build target binding drift');
  return { replacement, verified, evidence };
}
function proofDescriptor(record) {
  assertCompactRecord(record);
  const descriptors = [record.sourceObjectProof, record.proof, record.sourceObjectEvidence?.proof].filter(value => value !== undefined);
  if (descriptors.length !== 1) fail('compact proof descriptor census drift');
  return descriptors[0];
}
function withSourceObjectProof(root, target, record, callback) {
  return measureEvidence('evidence.proof-read-validate', () => readSourceObjectProof(root, target, record, callback));
}
function readSourceObjectProof(root, target, record, callback) {
  assertCompactRecord(record);
  const descriptor = proofDescriptor(record);
  const expectedPath = 'generated/c/' + target.symbol + '.source-object-proof.json';
  if (!descriptor || !same(Object.keys(descriptor).sort(), ['bytes', 'path', 'sha256'])
      || descriptor.path !== expectedPath || !Number.isSafeInteger(descriptor.bytes) || descriptor.bytes <= 0
      || typeof descriptor.sha256 !== 'string' || !/^[A-F0-9]{64}$/.test(descriptor.sha256)) fail('compact proof descriptor drift');
  for (const relative of ['generated', 'generated/c']) {
    const directory = fs.lstatSync(path.join(root, relative));
    if (!directory.isDirectory() || directory.isSymbolicLink()) fail('source-object proof directory alias');
  }
  // Deliberately one confined read: hashing and parsing see the identical buffer.
  const value = require('./current_workflow').confinedArtifactContents(root, expectedPath, 'source-object proof');
  if (value.bytes !== descriptor.bytes || value.sha256 !== descriptor.sha256) fail('source-object proof identity drift');
  let proof;
  try { proof = JSON.parse(value.contents); } catch (_) { fail('source-object proof JSON drift: ' + target.symbol); }
  const binding = record.sourceObjectEvidence || record;
  const identity = proof.target;
  const input = binding.compilationInput;
  const expectedInput = input && { bytes: input.bytes, sha256: input.sha256 };
  if (proof.schemaVersion !== 4 || proof.kind !== 'ob64-source-to-object-load-evidence'
      || !proof.textContract || !proof.objectEvidence || !proof.linkEvidence
      || !identity || record.symbol !== target.symbol || identity.symbol !== target.symbol
      || identity.source !== target.source || identity.sourceSha256 !== target.sourceSha256
      || identity.sectionName !== target.sectionName
      || !same(identity.ownerSections, textOwners(target).map(owner => owner.sectionName))
      || !same(identity.compilationInput, expectedInput)
      || identity.sourceClass !== binding.sourceClass || identity.sourcePolicyDigest !== binding.sourcePolicyDigest
      || (record.source !== undefined && record.source !== target.source)
      || (record.sourceSha256 !== undefined && record.sourceSha256 !== target.sourceSha256)
      || (input?.path !== undefined && input.path !== target.source)
      || !['PURE_C', 'HYBRID_C'].includes(identity.sourceClass)
      || typeof identity.sourcePolicyDigest !== 'string' || !/^[A-F0-9]{64}$/.test(identity.sourcePolicyDigest)
      || !same(proof.textContract, resolveTextContract(target))) fail('source-object proof model/source binding drift: ' + target.symbol);
  if (record.representationSha256 !== undefined
      && record.representationSha256 !== representationDigest(proof, true)) fail('verification representation digest drift');
  if (record.freshRepresentationSha256 !== undefined
      && record.freshRepresentationSha256 !== representationDigest(proof, false)) fail('fresh representation digest drift');
  // Internal synchronous callbacks must not return or retain proof/buffer payloads.
  // A callback failure is summarized, never returned with its potentially large cause.
  try {
    if (callback(proof, value.contents) !== undefined) fail('source-object proof callback returned a value');
  } catch (_) { fail('source-object proof validation failed: ' + target.symbol); }
}
function readCompactReport(root, relative = 'build-report.json') {
  const value = require('./current_workflow').confinedArtifactContents(root, relative, 'compact report');
  return { report: JSON.parse(value.contents), identity: { bytes: value.bytes, sha256: value.sha256 } };
}
// Read adapter for comparison tools. This does not rewrite construction or
// change its status; new reports require both genuinely bound companions.
function readVerifiedBuildView(root, phase8) {
  const { report } = readCompactReport(root);
  if (report.schemaVersion !== 8) return report;
  const verified = readCompactReport(root, 'verification.json').report;
  const fresh = readCompactReport(root, 'fresh-compilation.json').report;
  require('./current_workflow').validateVerifiedCompanions(report, fresh, verified, root, phase8);
  return { ...report, verification: verified.verification, sourceObjectEvidence: verified.verification.sourceObjectEvidence };
}
function publishCompactReport(file, value) {
  let bytes;
  try { bytes = Buffer.from(JSON.stringify(value, null, 2) + '\n'); }
  catch (error) {
    if (error instanceof RangeError) throw new Error('compact report exceeds serialization capacity; no report published');
    throw error;
  }
  fs.mkdirSync(path.dirname(file), { recursive: true });
  const temporary = file + '.tmp-' + process.pid + '-' + require('crypto').randomBytes(12).toString('hex');
  let fd, owned = false;
  try {
    fd = fs.openSync(temporary, 'wx');
    owned = true;
    fs.writeFileSync(fd, bytes);
    fs.fsyncSync(fd);
    fs.closeSync(fd); fd = undefined;
    fs.renameSync(temporary, file);
  } finally {
    if (fd !== undefined) fs.closeSync(fd);
    if (owned && fs.existsSync(temporary)) fs.unlinkSync(temporary);
  }
}

module.exports = { nativeSingleOwnerCensus, NATIVE_SYMBOL, NATIVE_SHAPE, TAIL_SHA256, exactKeys, same, hash, nativeDescriptor,
  readVerifiedBuildView,
  createReportIndex, verifyReportIndex, createBuildRecordIndexes, verifyBuildRecordIndexes, buildTargetRecords, representationDigest, assertCompactRecord, uniqueReportTarget, proofDescriptor, withSourceObjectProof, readCompactReport, publishCompactReport,
  withObjectEvidenceMemo, withEvidenceProfile, measureEvidence, objectInputs,
  withObjectArtifactSnapshot, objectArtifactBytes, deriveObjectEvidenceFromSnapshot,
  validateResearchNativeTextMetadata, normalizeNativeTextTail, resolveTextContract, resolveWorkbenchActiveTarget, bindWorkbenchTarget, inputTarget, inputSection, assemblerInput, artifact, shape,
  linkContext, finishLinkContext: preparedLink.finishLinkContext, ownerEvidence, functionCensus, tailEvidence, nativeObjectAllocationEvidence, nativeLinkedAllocationEvidence,
  deriveObjectEvidence, deriveLinkEvidence, recordsForTarget, validateRecords };

