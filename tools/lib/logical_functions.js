'use strict';

// Research bodies are distinct from physical linker owners. This registry never
// grants an export or permission to prune a partial assembly owner.
const fs = require('fs');
const path = require('path');
const inputSet = require('./matching/input_set');
const { ROOT, sha256Buffer, sha256File } = require('./phase7_conventional');
const CONFIG_PATH = path.join(ROOT, 'config', 'logical-functions.json');
const fail = message => { throw new Error(`logical function registry: ${message}`); };
// Only a ROM-authenticated registry may bind newly reviewed compiler entries.
const authenticatedRegistries = new WeakMap();
const EVIDENCE_STATUSES = new Set(['known-entry-or-ownership', 'independent-entry-supported',
  'supported-logical-continuation', 'accepted-primary-before-reviewed-secondary', 'supplemental-reviewed-body']);

function intersections(model, start, end, padding = false) {
  let cursor = start;
  const result = [];
  for (const row of model.rows.filter(row => row.romStart < end && row.romEndExclusive > start)) {
    const a = Math.max(start, row.romStart), b = Math.min(end, row.romEndExclusive);
    const slice = row.slices.find(slice => slice.romStart <= a && slice.romEndExclusive >= b);
    const sliceCut = slice?.retainedPaddingId
      ? (row.retainedPaddingCuts || (row.retainedPadding ? [row.retainedPadding] : [])).find(c => c.id === slice.retainedPaddingId)
      : null;
    const allowRetainedTail = !padding && sliceCut?.retainedKind === 'original-asm-tail';
    if (a !== cursor || !row.part || !slice?.executable || (!padding && slice.retainedPaddingId && !allowRetainedTail) || slice.placementKind === 'rom-only') fail('unqualified or noncontiguous body placement');
    const fragment = { rowIndex: row.index, romStart: a, romEndExclusive: b,
      ownerOffset: a - row.romStart, bytes: b - a, vramStart: slice.vramStart + a - slice.romStart,
      sectionName: slice.sectionName, placementKind: slice.placementKind,
      overlayDescriptorId: slice.overlayDescriptorId, loadSlabId: slice.loadSlabId,
      file: row.part.file, sha256: row.part.sha256 };
    const previous = result[result.length - 1];
    if (previous && (previous.vramStart + previous.bytes !== fragment.vramStart
      || previous.placementKind !== fragment.placementKind
      || previous.overlayDescriptorId !== fragment.overlayDescriptorId
      || previous.loadSlabId !== fragment.loadSlabId)) fail('body crosses placement contexts');
    result.push(fragment); cursor = b;
  }
  if (cursor !== end || !result.length) fail('body coverage is incomplete');
  return result;
}

function loadRegistry(model, baserom, config, assemblySource = null) {
  const inputs = inputSet.context(model), configPath = inputSet.resolve(inputs, CONFIG_PATH);
  const configBytes = inputSet.read(inputs, CONFIG_PATH);
  if (config === undefined) config = JSON.parse(configBytes.toString('utf8'));
  if (config.schemaVersion !== 1 || config.profile !== model.config.profile || !Array.isArray(config.bodies)
    || !Array.isArray(config.padding) || !Array.isArray(config.preservedProductionEnvelopes)
    || !Array.isArray(config.unavailableBodies)) fail('schema or profile drift');
  const aliases = new Map();
  let previousEnd = 0;
  const bodies = config.bodies.map(body => {
    if (!Number.isInteger(body.romStart) || !Number.isInteger(body.romEndExclusive)
      || body.romStart < 0 || body.romEndExclusive > model.config.rom.bytes
      || body.romStart % 4 || body.romEndExclusive % 4 || body.romEndExclusive <= body.romStart
      || body.romStart < previousEnd || !/^[A-Za-z_][A-Za-z0-9_]*$/.test(body.symbol)
      || !Array.isArray(body.aliases) || !EVIDENCE_STATUSES.has(body.evidence?.status)
      || !body.evidence.rationale || !/^[A-F0-9]{64}$/.test(body.expectedBytesSha256)) fail('malformed, reordered, or overlapping body');
    previousEnd = body.romEndExclusive;
    const fragments = intersections(model, body.romStart, body.romEndExclusive);
    if (JSON.stringify(fragments) !== JSON.stringify(body.fragments)) fail(`fragment or fallback drift: ${body.symbol}`);
    for (const fragment of fragments) {
      if (assemblySource) assemblySource(fragment.file, fragment.sha256);
      else if (sha256File(path.join(ROOT, fragment.file), inputs) !== fragment.sha256) fail('fallback source drift');
    }
    if (baserom && sha256Buffer(baserom.subarray(body.romStart, body.romEndExclusive)) !== body.expectedBytesSha256) fail('canonical body hash drift');
    if (baserom && !baserom.subarray(body.romStart, body.romEndExclusive).some(byte => byte !== 0)) fail('padding cannot be a function');
    if (baserom && body.evidence.status === 'accepted-primary-before-reviewed-secondary'
      && baserom.readUInt32BE(body.romEndExclusive - 8) !== 0x03E00008) fail('primary body lacks its return and delay slot');
    const resolved = { ...body, fragments };
    for (const alias of [body.symbol, ...body.aliases]) {
      const key = String(alias).toLowerCase();
      if (!/^[a-z_][a-z0-9_]*$/.test(key) || aliases.has(key)) fail(`alias collision: ${alias}`);
      aliases.set(key, resolved);
    }
    return resolved;
  });
  const padding = config.padding;
  let paddingEnd = 0;
  for (const piece of padding) {
    if (!Number.isInteger(piece.romStart) || !Number.isInteger(piece.romEndExclusive) || piece.romStart < paddingEnd
      || piece.romStart < 0 || piece.romEndExclusive > model.config.rom.bytes
      || piece.romStart % 4 || piece.romEndExclusive % 4 || piece.romStart >= piece.romEndExclusive
      || bodies.some(body => body.romStart < piece.romEndExclusive && body.romEndExclusive > piece.romStart)
      || !piece.evidence || !/^[A-F0-9]{64}$/.test(piece.expectedBytesSha256)) fail('invalid padding coverage');
    if (baserom && (baserom.subarray(piece.romStart, piece.romEndExclusive).some(byte => byte !== 0)
      || sha256Buffer(baserom.subarray(piece.romStart, piece.romEndExclusive)) !== piece.expectedBytesSha256)) fail('padding hash drift');
    paddingEnd = piece.romEndExclusive;
    intersections(model, piece.romStart, piece.romEndExclusive, true);
  }
  const preservedSymbols = new Set();
  for (const entry of config.preservedProductionEnvelopes) {
    if (!entry || !/^[A-Za-z_][A-Za-z0-9_]*$/.test(entry.symbol) || preservedSymbols.has(entry.symbol.toLowerCase())
      || !entry.evidence || !Array.isArray(entry.fragments) || !entry.fragments.length
      || !Array.isArray(entry.compilerTextFunctions) || !entry.compilerTextFunctions.length) fail('malformed preserved producer');
    preservedSymbols.add(entry.symbol.toLowerCase());
    let start = null, end = null, bytes = 0;
    for (const fragment of entry.fragments) {
      const row = model.rows.find(row => row.index === fragment.rowIndex);
      const expected = row?.part && { rowIndex: row.index, romStart: row.romStart,
        romEndExclusive: row.romEndExclusive, file: row.part.file, sha256: row.part.sha256 };
      if (!expected || JSON.stringify(fragment) !== JSON.stringify(expected)
        || end !== null && fragment.romStart !== end) fail('preserved producer fragment drift');
      start ??= fragment.romStart; end = fragment.romEndExclusive; bytes += row.bytes;
    }
    intersections(model, start, end);
    let cursor = 0;
    const names = new Set();
    for (const [index, fn] of entry.compilerTextFunctions.entries()) {
      if (!fn || !/^[A-Za-z_][A-Za-z0-9_]*$/.test(fn.symbol) || names.has(fn.symbol.toLowerCase())
        || fn.offsetNumber !== cursor || Number(fn.offset) !== cursor || !Number.isInteger(fn.bytes)
        || fn.bytes <= 0 || fn.bytes % 4
        || (index === 0 ? fn.binding !== 'GLOBAL' : (fn.binding !== 'LOCAL' && !(fn.binding === 'GLOBAL' && fn.entryEvidence === 'fixed-address-call')))
        || index === 0 && fn.symbol !== entry.symbol || !fn.entryEvidence) fail('preserved compiler census drift');
      names.add(fn.symbol.toLowerCase()); cursor += fn.bytes;
    }
    if (cursor !== bytes || !bodies.some(body => body.romStart < end && body.romEndExclusive > end)
      || bodies.some(body => body.romStart < start && body.romEndExclusive > start)) fail('preserved producer coverage drift');
  }
  let unavailableEnd = 0;
  for (const entry of config.unavailableBodies) {
    if (!Number.isInteger(entry.romStart) || !Number.isInteger(entry.romEndExclusive)
      || entry.romStart < unavailableEnd || entry.romEndExclusive > model.config.rom.bytes
      || entry.romStart % 4 || entry.romEndExclusive % 4 || entry.romEndExclusive <= entry.romStart
      || entry.reason !== 'runtime-placement-unqualified' || !EVIDENCE_STATUSES.has(entry.evidence?.status)
      || bodies.some(body => body.romStart < entry.romEndExclusive && body.romEndExclusive > entry.romStart)) fail('invalid unavailable body');
    let unqualified = false;
    try { intersections(model, entry.romStart, entry.romEndExclusive); } catch (_) { unqualified = true; }
    if (!unqualified) fail('unavailable body has qualified placement');
    unavailableEnd = entry.romEndExclusive;
  }
  const registry = { bodies, aliases, padding, unavailableBodies: config.unavailableBodies, preservedProductionEnvelopes: config.preservedProductionEnvelopes, identity: { path: 'config/logical-functions.json',
    bytes: configBytes.length, sha256: sha256Buffer(configBytes) } };
  inputSet.bind(registry, inputs);
  if (Buffer.isBuffer(baserom) && baserom.length === model.config.rom.bytes
      && sha256Buffer(baserom) === model.config.rom.sha256) {
    authenticatedRegistries.set(registry, { bodies: JSON.stringify(bodies), padding: JSON.stringify(padding), unavailableBodies: JSON.stringify(registry.unavailableBodies),
      rows: new Map(model.rows.map(row => [row.index, JSON.stringify(row)])) });
  }
  for (const row of model.rows.filter(row => row.retainedPadding)) {
    const edge = require('./phase7_conventional').retainedPaddingSlices(row);
    const cuts = (model.config.retainedPaddingCuts || []).filter(c => c.rowIndex === row.index);
    if (cuts.length !== edge.records.length || JSON.stringify(cuts) !== JSON.stringify(edge.records)) {
      fail('retained padding model/config binding drift');
    }
    const matches = padding.filter(p => p.romStart < row.romEndExclusive && p.romEndExclusive > row.romStart);
    const overlapping = bodies.filter(b => b.romStart < edge.body.romEndExclusive && b.romEndExclusive > edge.body.romStart);
    if (edge.record.compilerFunctions.length !== overlapping.length
        || overlapping.some((body, i) => body.symbol !== edge.record.compilerFunctions[i].symbol)) {
      fail('retained padding registered compiler binding census');
    }
    let cursor = edge.body.romStart;
    for (const [i, body] of overlapping.entries()) {
      const startsInPredecessorTail = i === 0 && Boolean(edge.tailRecord) && edge.zeroRecords.length === 0
        && body.romStart < edge.body.romStart
        && body.fragments.filter(f => f.rowIndex !== row.index).every(f => {
          const prevRow = model.rows.find(r => r.index === f.rowIndex);
          const prevSlice = prevRow?.slices?.find(s => s.sectionName === f.sectionName);
          const prevCuts = prevRow?.retainedPaddingCuts || (prevRow?.retainedPadding ? [prevRow.retainedPadding] : []);
          const prevCut = prevSlice?.retainedPaddingId ? prevCuts.find(c => c.id === prevSlice.retainedPaddingId) : null;
          return f.rowIndex < row.index && prevCut?.retainedKind === 'original-asm-tail';
        });
      if ((!startsInPredecessorTail && body.romStart !== cursor) || body.romEndExclusive > edge.body.romEndExclusive) {
        fail('retained padding complete body census');
      }
      cursor = body.romEndExclusive;
    }
    if (!overlapping.length || cursor !== edge.body.romEndExclusive
        || registry.unavailableBodies.some(b => b.romStart < row.romEndExclusive && b.romEndExclusive > row.romStart)) {
      fail('retained padding registered coverage drift');
    }
    if (edge.zeroRecords.length === 1) {
      const zeroCut = edge.zeroRecords[0];
      const zeroSlice = edge.retainedSlices.find(s => s.retainedPaddingId === zeroCut.id);
      if (!zeroSlice || matches.length !== 1 || matches[0].romStart !== zeroSlice.romStart
          || matches[0].romEndExclusive !== zeroSlice.romEndExclusive
          || matches[0].expectedBytesSha256 !== zeroCut.expectedSha256) {
        fail('retained padding registered coverage drift');
      }
    } else if (matches.length !== 0 && !edge.tailRecord) {
      fail('retained padding registered coverage drift');
    }
    if (edge.tailRecord) {
      const tailCut = edge.tailRecord;
      const tailSlice = edge.retainedSlices.find(s => s.retainedPaddingId === tailCut.id);
      const crossesCut = bodies.some(b => b.romStart < edge.body.romEndExclusive && b.romEndExclusive > edge.body.romEndExclusive);
      const fullPadding = tailSlice && matches.some(p => p.romStart <= tailSlice.romStart && p.romEndExclusive >= tailSlice.romEndExclusive);
      if (!tailSlice || tailCut.edge !== 'terminal' || crossesCut || fullPadding) {
        fail('retained padding registered coverage drift');
      }
      if (Buffer.isBuffer(baserom)) {
        const tailBytes = baserom.subarray(tailSlice.romStart, tailSlice.romEndExclusive);
        if (!tailBytes.some(byte => byte !== 0) || sha256Buffer(tailBytes) !== tailCut.expectedSha256) {
          fail('retained original-asm tail hash drift');
        }
      }
    }
  }
  return registry;
}

const interfaceRows = new WeakMap();
// Ordinary complete multi-owner producers have a separate authority and proof
// from retained-padding interfaces. Serialized descriptors never grant access.
const multiOwnerInterfaces = new WeakMap();
const ownerIdentity = owner => { const { row, ...fields } = owner; return fields; };
const multiOwnerIdentity = target => JSON.stringify({
  symbol: target.symbol, source: target.source, sourceSha256: target.sourceSha256,
  rowIndex: target.rowIndex, primaryId: target.primaryId, sectionName: target.sectionName,
  originalAssembly: target.originalAssembly, originalAssemblySha256: target.originalAssemblySha256,
  bytes: target.bytes, romStartNumber: target.romStartNumber, romEndNumber: target.romEndNumber,
  vramStartNumber: target.vramStartNumber, vramEndNumber: target.vramEndNumber,
  textOwners: target.textOwners.map(ownerIdentity), compilerTextFunctions: target.compilerTextFunctions,
  compilerTextFunctionsExplicit: target.compilerTextFunctionsExplicit, multiOwner: target.multiOwner,
  excluded: [target.compilationGroup, target.compilationGroupId, target.atomicText, target.nativeTextTail,
    target.auxiliaryProjection, target.retainedLiteralReferences, target.physicalInterface],
});
function bindMultiOwnerPhysicalInterfaces(phase8) {
  require('./active_targets').consumeMultiOwnerInterfaceBindingOrigin(phase8);
  const names = new Set([...Object.keys(phase8.linkSymbols), ...phase8.targets.flatMap(target =>
    [target.symbol, ...target.compilerTextFunctions.map(fn => fn.symbol)])]);
  for (const [index, target] of phase8.targets.entries()) {
    if (!target.multiOwner || target.atomicText || target.textOwners[0]?.ownerSymbolInSlice === false
        || target.textOwners[0]?.symbol === target.symbol) continue;
    const contract = phase8.multiOwnerContracts.get(target.symbol.toLowerCase());
    const fn = target.compilerTextFunctions[0];
    const fnBytesSum = target.compilerTextFunctions.reduce((sum, item) => sum + item.bytes, 0);
    if (!contract || target.model !== phase8.model || target.multiOwnerContract !== contract
        || contract.symbol !== target.symbol || target.rows !== contract.rows || target.rows.length < 2
        || target.row !== target.rows[0] || target.textOwners.length !== contract.owners.length
        || (target.compilerTextFunctions.length === 1
          ? (target.compilerTextFunctionsExplicit !== false || fn.bytes !== target.bytes)
          : (target.compilerTextFunctionsExplicit !== true || fnBytesSum !== target.bytes))
        || fn.symbol !== target.symbol || fn.offsetNumber !== 0 || Number(fn.offset) !== 0
        || target.bytes !== contract.bytes || fn.binding !== 'GLOBAL' || fn.entryEvidence !== 'owner'
        || target.compilationGroup || target.compilationGroupId || target.atomicText || target.nativeTextTail
        || target.auxiliaryProjection || target.retainedLiteralReferences || target.physicalInterface
        || target.rows.some(row => row.retainedPadding)
        || target.textOwners.some((owner, i) => owner.row !== contract.rows[i]
          || JSON.stringify(ownerIdentity(owner)) !== JSON.stringify(ownerIdentity(contract.owners[i])))
        || target.textOwners.some(owner => names.has(owner.symbol))) fail('multi-owner physical interface binding drift/collision');
    const head = target.textOwners[0];
    const descriptor = { schemaVersion: 1, kind: 'canonical-multi-owner-physical-interface',
      symbol: head.symbol, primary: target.symbol, rowIndex: head.rowIndex, sectionName: head.sectionName,
      originalAssembly: head.originalAssembly, originalAssemblySha256: head.originalAssemblySha256,
      logicalBytes: target.bytes, owners: target.textOwners.map(owner => ({ rowIndex: owner.rowIndex,
        sectionName: owner.sectionName, symbol: owner.symbol, bytes: owner.bytes })) };
    const descriptorJson = JSON.stringify(descriptor);
    const rows = target.rows.map(row => ({ row, index: phase8.model.rows.indexOf(row), identity: JSON.stringify(row) }));
    if (rows.some(record => record.index < 0)) fail('multi-owner physical interface accepted row missing');
    multiOwnerInterfaces.set(target, Object.freeze({ phase8, index, targets: phase8.targets, model: phase8.model,
      contracts: phase8.multiOwnerContracts, contract, contractIdentity: JSON.stringify(contract), rows,
      targetRows: target.rows, targetIdentity: multiOwnerIdentity(target), descriptorJson,
      configIdentity: phase8.multiOwnerConfigIdentity, configJson: JSON.stringify(phase8.multiOwnerConfigIdentity),
      linkSymbols: phase8.linkSymbols, linkJson: JSON.stringify(phase8.linkSymbols) }));
    target.multiOwnerPhysicalInterface = JSON.parse(descriptorJson);
  }
}
function multiOwnerPhysicalInterface(target) {
  const state = multiOwnerInterfaces.get(target);
  if (!state) {
    if (target.multiOwnerPhysicalInterface || (target.compilerTextFunctions && !target.atomicText
        && target.textOwners?.[0]?.ownerSymbolInSlice !== false
        && (target.multiOwner || target.multiOwnerContract || target.textOwners?.length > 1)
        && (target.row?.part?.name !== target.symbol || target.textOwners?.[0]?.symbol !== target.symbol))) {
      fail('multi-owner physical interface authority missing');
    }
    return null;
  }
  const { phase8 } = state;
  if (phase8.targets !== state.targets || phase8.targets[state.index] !== target || target.model !== state.model
      || phase8.model !== state.model || phase8.multiOwnerContracts !== state.contracts
      || state.contracts.get(target.symbol.toLowerCase()) !== state.contract || target.multiOwnerContract !== state.contract
      || target.rows !== state.targetRows || state.contract.rows !== state.targetRows || target.row !== state.rows[0].row
      || state.rows.some((record, i) => state.model.rows[record.index] !== record.row
        || target.rows[i] !== record.row || target.textOwners[i]?.row !== record.row
        || state.contract.owners[i]?.row !== record.row || JSON.stringify(record.row) !== record.identity)
      || JSON.stringify(state.contract) !== state.contractIdentity || multiOwnerIdentity(target) !== state.targetIdentity
      || phase8.multiOwnerConfigIdentity !== state.configIdentity || JSON.stringify(state.configIdentity) !== state.configJson
      || phase8.linkSymbols !== state.linkSymbols || JSON.stringify(state.linkSymbols) !== state.linkJson
      || JSON.stringify(target.multiOwnerPhysicalInterface) !== state.descriptorJson) fail('multi-owner physical interface authority drift');
  return JSON.parse(state.descriptorJson);
}
function isEdgePaddingTarget(target) {
  if (!target || target.multiOwner || (Array.isArray(target.textOwners) && target.textOwners.length !== 1)) return false;
  if (!target.row?.retainedPadding) return false;
  const edge = require('./phase7_conventional').retainedPaddingSlices(target.row);
  return Boolean(edge && (!target.sectionName || target.sectionName === edge.body.sectionName));
}
function bindPhysicalInterfaces(targets, registry, linkSymbols) {
  for (const target of targets.filter(isEdgePaddingTarget)) {
    const bound = assertRetainedPaddingProducer(registry, target.row, target.symbol, target.compilerTextFunctions, target.compilerTextTrailingZeroBytes || 0);
    const physicalOffset = target.row.romStart + target.row.part.symbolByteOffset;
    const hasLeadingCut = bound.zeroRecords.some(c => c.edge === 'leading');
    if (!hasLeadingCut && bound.record.edge === 'terminal' && physicalOffset !== bound.body.romStart) fail('physical interface is not the producer entry');
    if (physicalOffset !== bound.body.romStart || target.row.part.name === target.symbol) continue;
    if (target.compilerProfileId && target.compilerProfileId !== require('./compiler_profiles').DEFAULT_PROFILE_ID) {
      fail('non-default compilerProfile cannot combine with physicalInterface');
    }
    if (target.compilerTextFunctions.some(f => f.symbol === target.row.part.name)
        || Object.hasOwn(linkSymbols, target.row.part.name) || targets.some(t => t !== target && t.compilerTextFunctions.some(f => f.symbol === target.row.part.name))) fail('physical interface collision');
    const descriptor = {schemaVersion:1,kind:'registered-primary-physical-interface',rowIndex:target.row.index,
      symbol:target.row.part.name,primary:target.symbol,sectionName:bound.body.sectionName,offset:0,bytes:0,
      binding:1,symbolType:2,visibility:0,originalAssembly:target.row.part.file,originalAssemblySha256:target.row.part.sha256};
    interfaceRows.set(target.row,{registry,row:JSON.stringify(target.row),descriptor});
    target.physicalInterface = {...descriptor};
  }
}
function physicalInterface(target) {
  if (!target.physicalInterface) {
    // Workbench selections have no compilerTextFunctions and remain native-only.
    // A complete producer's structural shape still requires admission when its
    // row was copied and therefore no longer carries WeakMap authority.
    if (target.compilerTextFunctions && isEdgePaddingTarget(target)) {
      const edge = require('./phase7_conventional').retainedPaddingSlices(target.row);
      if (interfaceRows.has(target.row) || (edge && target.row.part.name !== target.symbol
          && target.row.romStart + target.row.part.symbolByteOffset === edge.body.romStart)) fail('physical interface descriptor missing');
    }
    return null;
  }
  const state=interfaceRows.get(target.row);
  if (!state || state.row!==JSON.stringify(target.row) || JSON.stringify(state.descriptor)!==JSON.stringify(target.physicalInterface)) fail('physical interface authority drift');
  assertRetainedPaddingProducer(state.registry,target.row,target.symbol,target.compilerTextFunctions,target.compilerTextTrailingZeroBytes || 0,{allowPrimaryLocal:Boolean(target.translationUnit && target.isLocalFunction),tuAlignedSpan:target.translationUnit?.bytes || null});
  if(target.sectionName!==state.descriptor.sectionName || target.symbol!==state.descriptor.primary) fail('physical interface producer drift');
  return {...state.descriptor};
}

function assertRetainedPaddingProducer(registry, row, symbol = null, functions = null, trailingZeroBytes = 0, options = {}) {
  const edge = require('./phase7_conventional').retainedPaddingSlices(row);
  if (!edge) return null;
  const authenticated = authenticatedRegistries.get(registry);
  if (!authenticated || authenticated.rows.get(row.index) !== JSON.stringify(row)
      || authenticated.bodies !== JSON.stringify(registry.bodies) || authenticated.padding !== JSON.stringify(registry.padding)
      || authenticated.unavailableBodies !== JSON.stringify(registry.unavailableBodies)) fail('retained padding needs unchanged ROM-authenticated registry');
  const bodies = registry.bodies.filter(b => b.romStart >= edge.body.romStart && b.romEndExclusive <= edge.body.romEndExclusive);
  if (symbol !== null && symbol !== bodies[0]?.symbol) fail('retained padding producer entry is not the complete registered entry');
  if (functions !== null) {
    if (!Array.isArray(functions) || functions.length !== bodies.length) fail('retained padding compiler body census');
    const alignedSpan = options && Number.isInteger(options.tuAlignedSpan) ? options.tuAlignedSpan : edge.body.bytes;
    const checkAligned = !(options && options.deferTuAlignmentCheck === true);
    if (trailingZeroBytes !== 0 && (bodies.length !== 1 || ![4, 8, 12].includes(trailingZeroBytes) || (checkAligned && alignedSpan % 16 !== 0))) {
      fail('retained padding compiler trailing zero alignment drift');
    }
    const allowPrimaryLocal = Boolean(options && options.allowPrimaryLocal);
    functions.forEach((fn,i)=>{
      const body=bodies[i];
      const expected = edge.record.compilerFunctions[i];
      const expectedBytes = (body.romEndExclusive - body.romStart) - (i === 0 ? trailingZeroBytes : 0);
      const bindingOk = i === 0
        ? (expected.binding === 'GLOBAL' && (fn.binding === 'GLOBAL' || (allowPrimaryLocal && fn.binding === 'LOCAL')))
        : ((fn.binding === 'LOCAL' || (fn.binding === 'GLOBAL' && fn.entryEvidence === 'fixed-address-call')) && fn.binding === expected.binding);
      if(fn.symbol!==expected.symbol || !bindingOk || fn.entryEvidence!==expected.entryEvidence || fn.symbol!==body.symbol || fn.offsetNumber!==body.romStart-edge.body.romStart || fn.bytes!==expectedBytes
          || (i===0?fn.entryEvidence!=='owner':!['internal-call-only','fixed-address-call','reviewed-local-body'].includes(fn.entryEvidence))
          || fn.entryEvidence==='reviewed-local-body'&&!['supplemental-reviewed-body','independent-entry-supported'].includes(body.evidence.status)) fail('retained padding compiler function identity');
    });
  }
  return { ...edge, bodies, registryIdentity: {...registry.identity} };
}

function coverage(registry, start, end, baserom) {
  const pieces = [];
  let cursor = start;
  for (const body of [...registry.bodies, ...registry.padding.map(piece => ({ ...piece, padding: true }))]
    .filter(body => body.romStart < end && body.romEndExclusive > start).sort((a, b) => a.romStart - b.romStart)) {
    if (body.romStart > cursor) pieces.push({ kind: 'unknown', romStart: cursor, romEndExclusive: body.romStart });
    pieces.push({ kind: body.padding ? 'padding' : body.romStart >= start && body.romEndExclusive <= end ? 'function' : 'continuation',
      symbol: body.symbol, romStart: Math.max(start, body.romStart), romEndExclusive: Math.min(end, body.romEndExclusive) });
    cursor = Math.min(end, body.romEndExclusive);
  }
  if (cursor < end) pieces.push({ kind: 'unknown', romStart: cursor, romEndExclusive: end });
  return pieces.map(piece => ({ ...piece, bytes: piece.romEndExclusive - piece.romStart,
    expectedBytesSha256: baserom ? sha256Buffer(baserom.subarray(piece.romStart, piece.romEndExclusive)) : null }));
}

// This evidence describes reviewed code, not proven callers or original linkage.
// Composed physical owners remain unsupported for this new category until their
// full function/zero-size continuation-symbol path has independent coverage.
const composedReviewedPartitions = new WeakMap();
function isAuthenticatedComposedReviewedPartition(functions) {
  const state = functions && composedReviewedPartitions.get(functions);
  return Boolean(state && state.snapshot === JSON.stringify(functions));
}
function assertReviewedLocalBodies(registry, symbol, rows, functions, entrySymbol = symbol, owners = null, requireLogicalPartition = false) {
  if (!Array.isArray(functions) || (!requireLogicalPartition && !functions.some(fn => fn?.entryEvidence === 'reviewed-local-body'))) return;
  const authenticated = authenticatedRegistries.get(registry);
  if (!authenticated || authenticated.bodies !== JSON.stringify(registry.bodies)) fail('reviewed local body requires unchanged ROM-authenticated registry');
  if (!Array.isArray(rows) || rows.length === 0) fail('reviewed local body selected owner missing');
  if (rows.length > 1 && (!Array.isArray(owners) || owners.length !== rows.length)) {
    fail('reviewed local body composition across physical owners is unsupported');
  }
  for (const row of rows) {
    if (authenticated.rows.get(row.index) !== JSON.stringify(row)) fail('reviewed local body selected owner drift');
  }
  const start = owners ? owners[0].romStartNumber : rows[0].romStart;
  const end = owners ? owners[owners.length - 1].romEndNumber : rows[rows.length - 1].romEndExclusive;
  const bodies = registry.bodies.filter(body => body.romStart < end && body.romEndExclusive > start);
  if (functions.length !== bodies.length || functions.length < 2) fail('reviewed local body census differs from registry');
  let cursor = start;
  for (const [index, fn] of functions.entries()) {
    const body = bodies[index];
    if (!fn || !Number.isInteger(fn.bytes) || fn.bytes <= 0 || fn.bytes % 4
        || fn.offsetNumber !== cursor - start
        || fn.offset !== '0x' + fn.offsetNumber.toString(16).toUpperCase().padStart(8, '0')
        || body.romStart !== cursor || body.romEndExclusive !== cursor + fn.bytes
        || (index === 0 ? fn.symbol !== entrySymbol || fn.binding !== 'GLOBAL' || fn.entryEvidence !== 'owner'
          : fn.symbol !== body.symbol
            || (fn.binding !== 'LOCAL' && !(fn.binding === 'GLOBAL' && fn.entryEvidence === 'fixed-address-call'))
            || !['reviewed-local-body', 'internal-call-only', 'fixed-address-call'].includes(fn.entryEvidence))
        || fn.entryEvidence === 'reviewed-local-body' && !['supplemental-reviewed-body', 'independent-entry-supported'].includes(body.evidence.status)) {
      fail('reviewed local body entry does not exactly match registry');
    }
    const fragments = intersections({ rows }, body.romStart, body.romEndExclusive);
    if (JSON.stringify(fragments) !== JSON.stringify(body.fragments)
        || fragments.some(fragment => {
          const row = rows.find(r => r.index === fragment.rowIndex);
          const slice = row?.slices?.find(s => s.sectionName === fragment.sectionName);
          return !slice || fragment.vramStart !== slice.vramStart + fragment.romStart - slice.romStart;
        })) {
      fail('reviewed local body fragment or runtime placement drift');
    }
    cursor = body.romEndExclusive;
  }
  if (cursor !== end) fail('reviewed local body census omits owner coverage');
  if (rows.length > 1) {
    composedReviewedPartitions.set(functions, {
      registryIdentity: { ...registry.identity },
      rows: rows.map(r => r.index),
      snapshot: JSON.stringify(functions),
    });
  }
}

function assertActivationCompatible(registry, symbol, rows, compilerTextFunctions = null, assemblySource = null, entrySymbol = symbol, reviewedPhysicalEntryOffset = false, owners = null, trailingZeroBytes = 0, options = {}) {
  if (rows.length === 1 && rows[0].retainedPadding
      && (!owners || owners[0].sectionName === require('./phase7_conventional').retainedPaddingSlices(rows[0]).body.sectionName)) {
    assertRetainedPaddingProducer(registry, rows[0], symbol, compilerTextFunctions, trailingZeroBytes, options);
    return;
  }
  assertReviewedLocalBodies(registry, symbol, rows, compilerTextFunctions, entrySymbol, owners, Boolean(options?.requireLogicalPartition));
  const start = owners ? owners[0].romStartNumber : rows[0].romStart;
  const end = owners ? owners[owners.length - 1].romEndNumber : rows[rows.length - 1].romEndExclusive;
  if (registry.bodies.some(body => body.romStart < start && body.romEndExclusive > start)) fail(`producer starts inside a logical body: ${symbol}`);
  if (registry.bodies.some(body => body.romStart < end && body.romEndExclusive > end)) {
    const preserved = registry.preservedProductionEnvelopes.find(entry => entry.symbol === symbol);
    const fragments = rows.map(row => ({ rowIndex: row.index, romStart: row.romStart,
      romEndExclusive: row.romEndExclusive, file: row.part.file, sha256: row.part.sha256 }));
    if (!preserved || JSON.stringify(preserved.fragments) !== JSON.stringify(fragments)
      || JSON.stringify(preserved.compilerTextFunctions) !== JSON.stringify(compilerTextFunctions)) fail(`producer ends inside a logical body without a preserved contract: ${symbol}`);
  }
  const body = registry.aliases.get(symbol.toLowerCase());
  // An interior/continuation alias cannot silently become its enclosing owner.
  // Existing whole-owner names continue to denote their complete producers.
  if (body && (body.romStart !== start || body.romEndExclusive > end)) fail(`partial logical-body activation: ${symbol}`);
  // The old fallback accepts arbitrary assembly labels. If a label actually
  // occurs after emitted bytes it is an interior selection, not an owner alias.
  const source = assemblySource ? assemblySource(rows[0].part.file, rows[0].part.sha256)
    : inputSet.read(inputSet.context(registry), path.join(ROOT, rows[0].part.file)).toString('utf8');
  let emitted = 0;
  let entryDefinition = false;
  const withoutComments = source.replace(/\/\*[\s\S]*?\*\/|#[^\r\n]*/g, match =>
    match.startsWith('/*') ? match.replace(/[^\r\n]/g, ' ') : '');
  const expectedEmitted = reviewedPhysicalEntryOffset ? rows[0].part.symbolByteOffset : (start - rows[0].romStart);
  for (const line of withoutComments.split(/\r?\n/)) {
    const definition = /^\s*([A-Za-z_.$][A-Za-z0-9_.$]*):/.exec(line);
    if (definition && definition[1].toLowerCase() === symbol.toLowerCase()) {
      if (emitted !== expectedEmitted) fail(`interior assembly-label activation: ${symbol}`);
      entryDefinition = true;
    }
    const words = /\.word\s+([^\n]+)/.exec(line);
    if (words) emitted += words[1].split(',').length * 4;
  }
  const structuralNames = [rows[0].part.name.toLowerCase(), `func_${start.toString(16).padStart(8,'0')}`];
  if (!entryDefinition && !structuralNames.includes(symbol.toLowerCase())) fail(`assembly alias has no owner-entry definition: ${symbol}`);
}


// New group mode only: GLOBAL compiler entries are independent reviewed bodies,
// not the LOCAL-only reconstructed-body contract. No caller/visibility inference.
function assertNativeGroupBodies(registry, rows, group) {
  const accepted = authenticatedRegistries.get(registry);
  if (!accepted || accepted.bodies !== JSON.stringify(registry.bodies)
      || accepted.padding !== JSON.stringify(registry.padding)
      || accepted.unavailableBodies !== JSON.stringify(registry.unavailableBodies)) fail('native group needs unchanged authenticated logical registry');
  const result = [];
  for (const [index, row] of rows.entries()) {
    if (accepted.rows.get(row.index) !== JSON.stringify(row)) fail('native group owner identity drift');
    const member = group.members[index], functions = member.functionSymbols.map(name => group.functions.find(fn => fn.symbol === name));
    const start = row.romStart, ownerOffset = start - rows[0].romStart;
    const tailBytes = index === rows.length - 1 ? group.tail.bytes : 0;
    let cursor = start;
    const bodies = registry.bodies.filter(body => body.romStart < row.romEndExclusive && body.romEndExclusive > start);
    // Any registered cut takes precedence over the physical-owner fallback, even
    // when a candidate claims only one function for that owner.
    const reviewed = bodies.length > 0 || functions.length > 1;
    if (reviewed && bodies.length !== functions.length) fail('native group complete logical body census');
    for (const [i, fn] of functions.entries()) {
      if (!fn || fn.offset !== cursor - rows[0].romStart || fn.binding !== 1 || fn.symbolType !== 2 || fn.visibility
          || fn.bytes <= 0 || cursor + fn.bytes > row.romEndExclusive - tailBytes) fail('native group function placement');
      if (reviewed) {
        const body = bodies[i];
        if (!body || body.romStart !== cursor || body.romEndExclusive !== cursor + fn.bytes
            || fn.symbol !== body.symbol || i > 0 && body.evidence.status !== 'independent-entry-supported'
            || JSON.stringify(intersections({ rows: [row] }, cursor, cursor + fn.bytes)) !== JSON.stringify(body.fragments)) fail('native GLOBAL body differs from reviewed registry');
      } else if (fn.symbol !== member.symbol || fn.offset !== ownerOffset
          || fn.bytes + tailBytes !== row.bytes) fail('native group ordinary owner body drift');
      cursor += fn.bytes;
    }
    if (cursor !== row.romEndExclusive - tailBytes) fail('native group unclassified function gap');
    const padding = registry.padding.filter(p => p.romStart < row.romEndExclusive && p.romEndExclusive > start);
    if (padding.length !== (tailBytes ? 1 : 0) || tailBytes && (padding[0].romStart !== cursor
        || padding[0].romEndExclusive !== row.romEndExclusive || padding[0].expectedBytesSha256 !== group.tail.sha256)) fail('native group logical terminal padding coverage');
    if (registry.unavailableBodies.some(body => body.romStart < row.romEndExclusive && body.romEndExclusive > start)) fail('native group unresolved body');
    result.push({ rowIndex: row.index, romStart: start, romEndExclusive: row.romEndExclusive,
      source: row.part.file, sourceSha256: row.part.sha256, functions: functions.map(fn => ({ ...fn })),
      bodies, padding });
  }
  return { registryIdentity: { ...registry.identity }, members: result };
}

// Atomic storage is permitted only for one independently registered original
// body. Compiler output and preserved physical-envelope records cannot grant it.
function assertAtomicOwnerBody(registry, symbol, rows) {
  const accepted = authenticatedRegistries.get(registry);
  if (!accepted || accepted.bodies !== JSON.stringify(registry.bodies)
      || accepted.padding !== JSON.stringify(registry.padding)
      || accepted.unavailableBodies !== JSON.stringify(registry.unavailableBodies)
      || !Array.isArray(rows) || rows.length < 2) fail('atomic owner needs unchanged ROM-authenticated registry');
  for (const row of rows) if (accepted.rows.get(row.index) !== JSON.stringify(row)) fail('atomic original owner identity drift');
  const start = rows[0].romStart, end = rows.at(-1).romEndExclusive;
  const bodies = registry.bodies.filter(body => body.romStart < end && body.romEndExclusive > start);
  const body = bodies[0];
  if (bodies.length !== 1 || body.symbol !== symbol || body.romStart !== start || body.romEndExclusive !== end
      || !['known-entry-or-ownership', 'independent-entry-supported', 'supported-logical-continuation'].includes(body.evidence.status)
      || registry.padding.some(piece => piece.romStart < end && piece.romEndExclusive > start)
      || registry.unavailableBodies.some(piece => piece.romStart < end && piece.romEndExclusive > start)
      || JSON.stringify(body.fragments) !== JSON.stringify(intersections({ rows }, start, end))
      || body.fragments.length !== rows.length || body.fragments.some((fragment, index) => fragment.ownerOffset !== 0 || fragment.bytes !== rows[index].bytes))
    fail('atomic union is not one complete accepted original body');
  return { registryIdentity: { ...registry.identity }, body: JSON.parse(JSON.stringify(body)) };
}

module.exports = { bindPhysicalInterfaces, physicalInterface, assertRetainedPaddingProducer, assertAtomicOwnerBody, assertNativeGroupBodies, CONFIG_PATH, intersections, loadRegistry, coverage, assertReviewedLocalBodies, assertActivationCompatible };

// A fixed external interface is separate from the original LOCAL label that
// happens to mark the same entry. Only the loaded canonical model can bind it.
const fixedEntryAuthorities=new WeakMap(), fixedEntryNames=new Set(), fixedEntryOwnerIdentities=new Set();
const fixedEntryIdentity=target=>JSON.stringify({symbol:target.symbol,source:target.source,sourceSha256:target.sourceSha256,
  rowIndex:target.rowIndex,sectionName:target.sectionName,bytes:target.bytes,romStartNumber:target.romStartNumber,
  romEndNumber:target.romEndNumber,vramStartNumber:target.vramStartNumber,compilerTextFunctions:target.compilerTextFunctions});
function bindFixedEntryInterfaces(phase8,registry,readSource){
  require('./active_targets').consumeFixedEntryBindingOrigin(phase8,registry);
  const linkage=JSON.stringify(phase8.linkSymbols),linkageIdentity=Object.freeze({...phase8.linkageConfigIdentity});
  for(const target of phase8.targets.filter(isEdgePaddingTarget)){
    const row=target.row,edge=assertRetainedPaddingProducer(registry,row,target.symbol,target.compilerTextFunctions,target.compilerTextTrailingZeroBytes || 0,{allowPrimaryLocal:Boolean(target.translationUnit && target.isLocalFunction),tuAlignedSpan:target.translationUnit?.bytes || null});
    if(edge.record.edge!=='terminal'||row.part.symbolByteOffset!==0||row.romStart!==edge.body.romStart
      ||target.romStartNumber!==edge.body.romStart||target.vramStartNumber!==edge.body.vramStart
      ||target.compilerTextFunctions[0].offsetNumber!==0||target.compilerTextFunctions[0].binding!=='GLOBAL')continue;
    const source=readSource(row.part.file,row.part.sha256),original=require('./word_asm').assembleWordAsmText(source).bytes;
    if(sha256Buffer(Buffer.from(source))!==row.part.sha256||original.length!==row.bytes)fail('fixed entry original source identity');
    const forbidden=new Set([target.symbol,row.part.name,...target.compilerTextFunctions.map(f=>f.symbol),...row.slices.map(s=>'__ob64_row_'+String(row.index).padStart(4,'0')+'_slice_'+s.sliceIndex)]);
    const records=[];
    for(const [name,value] of Object.entries(phase8.linkSymbols)){
      const address=Number(value);if(address!==edge.body.vramStart||forbidden.has(name))continue;
      const labels=[...source.matchAll(/^([A-Za-z_.$][A-Za-z0-9_.$]*):\s*$/gm)].filter(m=>m[1]===name);
      if(!labels.length)continue;
      if(labels.length!==1||require('./word_asm').assembleWordAsmText(source.slice(0,labels[0].index)).bytes.length!==0)fail('fixed entry source label is not unique primary entry');
      if(phase8.targets.some(t=>t.compilerTextFunctions.some(f=>f.symbol===name))
        ||phase8.compilationGroups.some(g=>g.fixedBindings?.some(b=>b.symbol===name&&b.kind==='native-global')))fail('fixed entry competing compiler provider');
      fixedEntryNames.add(name);
      records.push(Object.freeze({name,address,rowIndex:row.index,bodySection:edge.body.sectionName,
        primary:target.symbol,physical:row.part.name,originalAssembly:row.part.file,originalAssemblySha256:row.part.sha256,
        linkageIdentity,linkedMetadata:Object.freeze({binding:1,symbolType:1,visibility:0,size:0,sectionIndex:0xfff1})}));
    }
    if(records.length){fixedEntryOwnerIdentities.add(row.index+':'+row.part.sha256);fixedEntryAuthorities.set(target,Object.freeze({phase8,model:phase8.model,targets:phase8.targets,linkSymbols:phase8.linkSymbols,linkageConfigIdentity:phase8.linkageConfigIdentity,modelConfigIdentity:JSON.stringify(phase8.model.config),groups:phase8.compilationGroups,groupIdentity:JSON.stringify(phase8.compilationGroups),row,registry,
      rowIdentity:JSON.stringify(row),targetIdentity:fixedEntryIdentity(target),linkage,linkageIdentity,records:Object.freeze(records)}));}
  }
}
function fixedEntryInterface(target,name){
  const state=fixedEntryAuthorities.get(target);
  if(!state){if(fixedEntryNames.has(name))fail('fixed entry live target authority missing');return null;}
  const record=state.records.find(r=>r.name===name);if(!record)return null;
  if(state.phase8.model!==state.model||target.model!==state.model||state.phase8.targets!==state.targets||!state.phase8.targets.includes(target)
    ||state.phase8.linkSymbols!==state.linkSymbols||state.phase8.linkageConfigIdentity!==state.linkageConfigIdentity||JSON.stringify(state.model.config)!==state.modelConfigIdentity
    ||state.model.rows.find(r=>r.index===target.rowIndex)!==state.row||target.row!==state.row
    ||state.phase8.compilationGroups!==state.groups||JSON.stringify(state.phase8.compilationGroups)!==state.groupIdentity
    ||JSON.stringify(target.row)!==state.rowIdentity||fixedEntryIdentity(target)!==state.targetIdentity
    ||JSON.stringify(state.phase8.linkSymbols)!==state.linkage
    ||JSON.stringify(state.phase8.linkageConfigIdentity)!==JSON.stringify(state.linkageIdentity)
    ||sha256File(path.join(ROOT,state.linkageIdentity.path),inputSet.context(state.model))!==state.linkageIdentity.sha256
    ||sha256File(path.join(ROOT,record.originalAssembly))!==record.originalAssemblySha256)fail('fixed entry stale binding authority');
  assertRetainedPaddingProducer(state.registry,target.row,target.symbol,target.compilerTextFunctions,target.compilerTextTrailingZeroBytes || 0,{allowPrimaryLocal:Boolean(target.translationUnit && target.isLocalFunction),tuAlignedSpan:target.translationUnit?.bytes || null});
  if(state.phase8.targets.some(t=>t.compilerTextFunctions.some(f=>f.symbol===name)))fail('fixed entry competing compiler definition');
  return record;
}
function fixedEntryInterfaces(target){
  const state=fixedEntryAuthorities.get(target);
  if(!state){if(isEdgePaddingTarget(target)&&fixedEntryOwnerIdentities.has(target.row.index+':'+target.row.part.sha256))fail('fixed entry copied/missing target authority');return [];}
  return state.records.map(record=>fixedEntryInterface(target,record.name));
}
Object.assign(module.exports,{isEdgePaddingTarget,isAuthenticatedComposedReviewedPartition,bindFixedEntryInterfaces,fixedEntryInterface,fixedEntryInterfaces});

module.exports.bindMultiOwnerPhysicalInterfaces = bindMultiOwnerPhysicalInterfaces;
module.exports.multiOwnerPhysicalInterface = multiOwnerPhysicalInterface;
