#!/usr/bin/env node
'use strict';

const fs = require('fs');
const assert = require('assert');
const textContract = require('../tools/lib/text_contract');
const path = require('path');
const {
  CONFIG_PATH,
  LINKAGE_CONFIG_PATH,
  LEGACY_CONFIG_PATH,
  MULTI_OWNER_CONFIG_PATH,
  loadActiveTargetModel,
  normalizeAuxiliaryRelocationRecords,
  normalizeAuxiliarySectionContracts,
  normalizeRelocationRecords,
  resolveAcceptedRow,
  resolveAcceptedRows,
  resolveAuxiliarySectionContracts,
  resolveCompilerTextFunctions,
  selectRelocationContract,
  validateActiveTargetEntry,
  validateOwnerSymbolProducerMode,
  validateAuxiliaryOwnerGroups,
  validateLinkageConfig,
  validateLegacyLinkSymbols,
  validateMultiOwnerConfig,
  validateNoActiveLinkSymbolShadows,
  validateToolchainPin,
  verifyRowSymbolSourceCache,
} = require('../tools/lib/active_targets');
const { ROOT, sha256Buffer, sha256File } = require('../tools/lib/phase7_conventional');
const { writeJson } = require('../tools/lib/current_workflow');

function expectRejection(name, callback) {
  try {
    callback();
  } catch (_) {
    return name;
  }
  throw new Error(`mutation was accepted: ${name}`);
}

function sameJson(left, right) {
  return JSON.stringify(left) === JSON.stringify(right);
}

function main() {
  const active = loadActiveTargetModel();
  require('./boot_initialized_data').runTests(active.model);
  require('./boot_initialized_data').runAuxiliaryTests(active.model);
  require('./auxiliary_terminal_alignment').runTests(active.model);
  const resolverScratchRoot = path.join(ROOT, 'build', 'tests');
  fs.mkdirSync(resolverScratchRoot, { recursive: true });
  const resolverScratch = fs.mkdtempSync(path.join(resolverScratchRoot, 'active-target-row-resolver-'));
  let rowSymbolSourceReuse;
  try {
    const leftFile = path.join(resolverScratch, 'left.s');
    const rightFile = path.join(resolverScratch, 'right.s');
    fs.writeFileSync(leftFile, '.globl cached_alpha\ncached_alpha:\n.globl cached_bravo\ncached_bravo:\n');
    fs.writeFileSync(rightFile, '.globl unrelated_symbol\nunrelated_symbol:\n');
    const fixtureRow = (index, file) => ({
      index,
      romStart: 0x01000000 + (index * 4),
      part: {
        file: path.relative(ROOT, file).replace(/\\/g, '/'),
        name: `fixture_owner_${index}`,
        textBytes: fs.statSync(file).size,
        sha256: sha256File(file),
      },
    });
    const model = { rows: [fixtureRow(0, leftFile), fixtureRow(1, rightFile)] };
    const sourceCache = new Map();
    const originalReadFileSync = fs.readFileSync;
    let fixtureReads = 0;
    fs.readFileSync = function observedResolverRead(...args) {
      if (typeof args[0] === 'string'
          && path.dirname(path.resolve(args[0])).toLowerCase() === path.resolve(resolverScratch).toLowerCase()) {
        fixtureReads += 1;
      }
      return originalReadFileSync.apply(this, args);
    };
    let alpha;
    let bravo;
    try {
      alpha = resolveAcceptedRow(model, 'cached_alpha', sourceCache);
      const readsAfterFirstCensus = fixtureReads;
      bravo = resolveAcceptedRow(model, 'cached_bravo', sourceCache);
      if (readsAfterFirstCensus !== 2 || fixtureReads !== readsAfterFirstCensus) {
        throw new Error('row symbol resolver reread assembly text within one cache scope');
      }
    } finally {
      fs.readFileSync = originalReadFileSync;
    }
    if (alpha.index !== 0 || bravo.index !== 0 || sourceCache.size !== 2
        || !verifyRowSymbolSourceCache(sourceCache)) {
      throw new Error('row symbol resolver reuse changed exact symbol resolution or cache census');
    }

    fs.writeFileSync(leftFile, fs.readFileSync(leftFile, 'utf8').replaceAll('cached_alpha', 'cached_gamma'));
    const cacheMutationRejected = expectRejection(
      'row symbol source changed during cached resolution',
      () => verifyRowSymbolSourceCache(sourceCache),
    );
    model.rows[0] = fixtureRow(0, leftFile);
    const freshCache = new Map();
    const gamma = resolveAcceptedRow(model, 'cached_gamma', freshCache);
    if (gamma.index !== 0 || !verifyRowSymbolSourceCache(freshCache)) {
      throw new Error('fresh row symbol resolver cache hid a changed input from a later call');
    }

    fs.writeFileSync(rightFile, fs.readFileSync(rightFile, 'utf8')
      .concat('.globl cached_gamma\ncached_gamma:\n'));
    model.rows[1] = fixtureRow(1, rightFile);
    const ambiguityRejected = expectRejection(
      'cached row symbol ambiguity census',
      () => resolveAcceptedRow(model, 'cached_gamma', new Map()),
    );
    const missingRejected = expectRejection(
      'cached row symbol missing census',
      () => resolveAcceptedRow(model, 'missing_cached_symbol', new Map()),
    );
    rowSymbolSourceReuse = {
      firstCensusReads: fixtureReads,
      cachedFiles: sourceCache.size,
      cacheMutationRejected,
      freshCallObservedChangedInput: true,
      ambiguityRejected,
      missingRejected,
    };
  } finally {
    if (path.dirname(path.resolve(resolverScratch)) !== path.resolve(resolverScratchRoot)) {
      throw new Error('active-target resolver scratch escaped its test root');
    }
    fs.rmSync(resolverScratch, { recursive: true, force: true });
  }
  const baserom = fs.readFileSync(path.join(ROOT, 'build', 'baserom.us_rev0.z64'));
  const multiOwnerConfig = JSON.parse(fs.readFileSync(MULTI_OWNER_CONFIG_PATH, 'utf8'));
  const validatedMultiOwners = validateMultiOwnerConfig(
    multiOwnerConfig,
    active.minimalConfig.profile,
    active.model,
    baserom,
  );
  const cutsceneOwners = validatedMultiOwners.get('func_002a0ef0');
  if (!cutsceneOwners || cutsceneOwners.bytes !== 1132
      || cutsceneOwners.romStartNumber !== 0x002A0EF0
      || cutsceneOwners.romEndNumber !== 0x002A135C
      || cutsceneOwners.vramStartNumber !== 0x802316C0
      || cutsceneOwners.vramEndNumber !== 0x80231B2C
      || !sameJson(cutsceneOwners.rows.map((row) => row.index), [5366, 5367])
      || !sameJson(cutsceneOwners.owners.map((owner) => owner.sectionName), ['.ob64.r5366', '.ob64.r5367'])
      || !sameJson(cutsceneOwners.owners.map((owner) => owner.chunkIndex), [41, 42])
      || !sameJson(cutsceneOwners.owners.map((owner) => owner.bytes), [272, 860])) {
    throw new Error('func_002A0EF0 accepted multi-owner contract drift');
  }
  const resolvedCutsceneOwners = resolveAcceptedRows(active.model, 'func_002A0EF0', validatedMultiOwners);
  if (!resolvedCutsceneOwners.contract || resolvedCutsceneOwners.rows.length !== 2) {
    throw new Error('func_002A0EF0 did not resolve as one logical multi-owner target');
  }
  const actionTailOwners = validatedMultiOwners.get('func_0021d374');
  if (!actionTailOwners || actionTailOwners.bytes !== 220
      || actionTailOwners.romStartNumber !== 0x0021D374
      || actionTailOwners.romEndNumber !== 0x0021D450
      || actionTailOwners.vramStartNumber !== 0x801DA0A4
      || actionTailOwners.vramEndNumber !== 0x801DA180
      || !sameJson(actionTailOwners.rows.map((row) => row.index), [4047, 4048])
      || !sameJson(actionTailOwners.owners.map((owner) => owner.sectionName), ['.ob64.r4047', '.ob64.r4048'])
      || !sameJson(actionTailOwners.owners.map((owner) => owner.chunkIndex), [33, 33])
      || !sameJson(actionTailOwners.owners.map((owner) => owner.bytes), [72, 148])
      || actionTailOwners.owners.some((owner) => owner.row.slices[0].loadSlabId !== 'resource-loader-00213b10')) {
    throw new Error('func_0021D374 accepted multi-entry owner contract drift');
  }
  const resolvedActionTailOwners = resolveAcceptedRows(active.model, 'func_0021D374', validatedMultiOwners);
  if (!resolvedActionTailOwners.contract || resolvedActionTailOwners.rows.length !== 2) {
    throw new Error('func_0021D374 did not resolve as one logical multi-entry target');
  }
  const splitRowContracts = [
    {
      symbol: 'func_0020FC7C', rowIndex: 3934, rowBytes: 324,
      textSection: '.ob64.r3934.s0', textRomStart: 0x0020FC7C, textRomEnd: 0x0020FDBC,
      textVramStart: 0x801CC7EC, textVramEnd: 0x801CC92C, textBytes: 320,
      paddingSection: '.ob64.r3934.s1', paddingRomEnd: 0x0020FDC0,
      paddingVramEnd: 0x801CC930, paddingBytes: 4, paddingRangeId: 'func-0020fc7c-retained-tail',
    },
    {
      symbol: 'func_002013D0',
      rowIndex: 3758,
      rowBytes: 96,
      textSection: '.ob64.r3758.s0',
      textRomStart: 0x002013D0,
      textRomEnd: 0x00201424,
      textVramStart: 0x801BDF40,
      textVramEnd: 0x801BDF94,
      textBytes: 84,
      paddingSection: '.ob64.r3758.s1',
      paddingRomEnd: 0x00201430,
      paddingVramEnd: 0x801BDFA0,
      paddingBytes: 12,
      paddingRangeId: 'func-002013d0-alignment-padding',
    },
    {
      symbol: 'func_0021C8DC',
      rowIndex: 4033,
      rowBytes: 148,
      textSection: '.ob64.r4033.s0',
      textRomStart: 0x0021C8DC,
      textRomEnd: 0x0021C968,
      textVramStart: 0x801D960C,
      textVramEnd: 0x801D9698,
      textBytes: 140,
      paddingSection: '.ob64.r4033.s1',
      paddingRomEnd: 0x0021C970,
      paddingVramEnd: 0x801D96A0,
      paddingBytes: 8,
      paddingRangeId: 'func-0021c8dc-alignment-padding',
    },
  ];
  const rejectedFunctionPaddingMutations = [];
  for (const expected of splitRowContracts) {
    const resolved = resolveAcceptedRows(active.model, expected.symbol, validatedMultiOwners);
    const row = resolved.rows[0];
    const owner = resolved.owners[0];
    const padding = row && row.slices[1];
    if (resolved.contract !== null || resolved.rows.length !== 1 || resolved.owners.length !== 1
        || row.index !== expected.rowIndex || row.bytes !== expected.rowBytes || row.slices.length !== 2
        || owner.sectionName !== expected.textSection
        || owner.romStartNumber !== expected.textRomStart || owner.romEndNumber !== expected.textRomEnd
        || owner.vramStartNumber !== expected.textVramStart || owner.vramEndNumber !== expected.textVramEnd
        || owner.logicalOffset !== 0 || owner.logicalEnd !== expected.textBytes || owner.bytes !== expected.textBytes
        || !padding || padding.sectionName !== expected.paddingSection || padding.executable !== false
        || padding.romStart !== expected.textRomEnd || padding.romEndExclusive !== expected.paddingRomEnd
        || padding.vramStart !== expected.textVramEnd || padding.vramEndExclusive !== expected.paddingVramEnd
        || padding.bytes !== expected.paddingBytes || padding.nonExecutableRangeId !== expected.paddingRangeId
        || owner.bytes + padding.bytes !== row.bytes) {
      throw new Error(`${expected.symbol} executable/padding split-row contract drift`);
    }
    const executablePaddingModel = JSON.parse(JSON.stringify(active.model));
    executablePaddingModel.rows[expected.rowIndex].slices[1].executable = true;
    rejectedFunctionPaddingMutations.push(expectRejection(
      `${expected.symbol} padding became executable`,
      () => resolveAcceptedRows(executablePaddingModel, expected.symbol, validatedMultiOwners),
    ));
  }
  const mutateMultiOwner = (mutate, model = active.model) => validateMultiOwnerConfig(
    mutate(JSON.parse(JSON.stringify(multiOwnerConfig))),
    active.minimalConfig.profile,
    model,
    baserom,
  );
  const mutateContract = (config, mutate) => ({
    ...config,
    targets: config.targets.map((contract) => contract.symbol === 'func_002A0EF0'
      ? mutate({ ...contract, ownerRows: [...contract.ownerRows] })
      : contract),
  });
  const mutatedModel = (mutate) => {
    const model = JSON.parse(JSON.stringify(active.model));
    mutate(model.rows.find((row) => row.index === 5367));
    return model;
  };
  const rejectedMultiOwnerMutations = [
    expectRejection('multi-owner missing owner', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, ownerRows: [5366] })))),
    expectRejection('multi-owner reordered owners', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, ownerRows: [5367, 5366] })))),
    expectRejection('multi-owner noncontiguous owner', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, ownerRows: [5366, 5368] })))),
    expectRejection('multi-owner extra owner', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, ownerRows: [5366, 5367, 5368] })))),
    expectRejection('multi-owner duplicate owner', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, ownerRows: [5366, 5366] })))),
    expectRejection('multi-owner unexpected field', () => mutateMultiOwner((config) => mutateContract(config, (contract) => ({ ...contract, permissive: true })))),
    expectRejection('multi-owner overlapping placement', () => validateMultiOwnerConfig(
      multiOwnerConfig,
      active.minimalConfig.profile,
      mutatedModel((row) => {
        row.romStart -= 4;
        row.slices[0].romStart -= 4;
        row.part.romStartNumber -= 4;
      }),
      baserom,
    )),
    expectRejection('multi-owner VMA gap', () => validateMultiOwnerConfig(
      multiOwnerConfig,
      active.minimalConfig.profile,
      mutatedModel((row) => {
        row.slices[0].vramStart += 4;
      }),
      baserom,
    )),
    expectRejection('multi-owner ambiguous row', () => validateMultiOwnerConfig(
      multiOwnerConfig,
      active.minimalConfig.profile,
      mutatedModel((row) => { row.ambiguous = true; }),
      baserom,
    )),
    expectRejection('multi-owner placement-kind mismatch', () => validateMultiOwnerConfig(
      multiOwnerConfig,
      active.minimalConfig.profile,
      mutatedModel((row) => { row.slices[0].loadSlabId = 'other-slab'; }),
      baserom,
    )),
    expectRejection('multi-owner partial continuation activation', () => resolveAcceptedRows(
      active.model,
      'func_002A0EF0_chunk42tail',
      validatedMultiOwners,
    )),
    expectRejection('multi-entry shared-tail activation', () => resolveAcceptedRows(
      active.model,
      'func_0021D3BC',
      validatedMultiOwners,
    )),
  ];
  const pin = active.minimalConfig.toolchain;
  validateToolchainPin(pin);
  const rejectedToolchainMutations = [
    ['manifest path', { ...pin, manifest: 'config/other.json' }],
    ['manifest hash', { ...pin, manifestSha256: '0'.repeat(64) }],
    ['provenance path', { ...pin, buildProvenance: 'config/other.json' }],
    ['provenance hash', { ...pin, buildProvenanceSha256: '0'.repeat(64) }],
    ['unexpected field', { ...pin, selector: 'latest' }],
  ].map(([name, mutation]) => expectRejection(name, () => validateToolchainPin(mutation)));
  const linkage = active.linkageConfig;
  const nativeEntry = { symbol: 'func_00204A70', expectedRelocations: [], nativeTextTail: textContract.nativeDescriptor() };
  const nativeBase = linkage.targets.filter(target => target.symbol !== nativeEntry.symbol);
  const nativeConfig = { ...linkage, targets: [...nativeBase, nativeEntry] };
  validateLinkageConfig(nativeConfig, active.minimalConfig.profile);
  for (const mutate of [
    value => { value.extra = true; }, value => { delete value.nativeTextTail.tail; },
    value => { value.nativeTextTail.tail.extra = true; }, value => { value.nativeTextTail.inputShape.alignment = 4; },
    value => { value.nativeTextTail.outputShape.flags = 7; }, value => { value.nativeTextTail.functionBytes = 1136; },
    value => { value.nativeTextTail.tail.sha256 = '0'.repeat(64); }, value => { value.nativeTextTail.tail.origin = 'linker-fill'; },
    value => { value.nativeTextTail.inputShape.extra = true; }, value => { value.nativeTextTail.outputShape.extra = true; },
    value => { value.nativeTextTail = null; }, value => { value.symbol = 'func_00204A74'; },
    value => { value.auxiliarySections = []; }, value => { value.compilerTextFunctions = []; },
  ]) {
    const malformed = JSON.parse(JSON.stringify(nativeEntry)); mutate(malformed);
    expectRejection('native descriptor mutation', () => validateLinkageConfig({ ...linkage, targets: [...nativeBase, malformed] }, active.minimalConfig.profile));
  }
  expectRejection('duplicate native owner', () => validateLinkageConfig(
    { ...linkage, targets: [...nativeBase, nativeEntry, nativeEntry] }, active.minimalConfig.profile));
  // The isolated mutation model does not modify an accepted production activation.
  assert.notStrictEqual(nativeConfig.targets, linkage.targets);
  validateLinkageConfig(linkage, active.minimalConfig.profile);
  const canaryEntry = linkage.targets.find((entry) => entry.symbol === 'func_00283E14');
  const canaryTarget = active.targets.find((target) => target.symbol === 'func_00283E14');
  if (!canaryEntry || !canaryTarget || !Array.isArray(canaryEntry.auxiliarySections)
      || canaryEntry.auxiliarySections.length !== 1 || canaryTarget.auxiliarySections.length !== 1) {
    throw new Error('canonical auxiliary switch-table canary contract is missing');
  }
  const unpaddedCanary = canaryTarget.auxiliarySections[0];
  if (Object.prototype.hasOwnProperty.call(canaryEntry.auxiliarySections[0], 'trailingPaddingBytes')
      || Object.prototype.hasOwnProperty.call(canaryEntry.auxiliarySections[0], 'expectedTrailingPaddingSha256')
      || unpaddedCanary.entryBytes !== unpaddedCanary.bytes
      || unpaddedCanary.trailingPaddingBytes !== 0
      || unpaddedCanary.expectedTrailingPaddingSha256 !== 'E3B0C44298FC1C149AFBF4C8996FB92427AE41E4649B934CA495991B7852B855') {
    throw new Error('canonical unpadded auxiliary switch-table behavior drift');
  }
  const canonicalTailFixture = {
    inputSection: '.ob64.r5131.tail',
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: 1,
    romStart: '0x00286BB0',
    romEndExclusive: '0x00286BD0',
    vramStart: '0x8022ABE0',
    vramEndExclusive: '0x8022AC00',
    bytes: 32,
    expectedSha256: '3941B3E27A8BADD8F62F4C9B1240B837A018B71541D9841BD160AE0BC6005AF5',
    ownerOriginalAssembly: 'asm/original/rev0/lib/table_00286B90.s',
    ownerOriginalAssemblySha256: '458B0517364A95A1700DEEBE79DB27EC82505DA987F2BD24B3BE5DA05853E539',
  };
  const canaryAuxiliaryRaw = canaryEntry.auxiliarySections[0];
  const canaryObjectBytes = Buffer.alloc(canaryAuxiliaryRaw.bytes);
  for (const relocation of canaryAuxiliaryRaw.expectedRelocations) {
    canaryObjectBytes.writeUInt32BE(
      Number.parseInt(relocation.addend.slice(2), 16),
      Number.parseInt(relocation.offset.slice(2), 16),
    );
  }
  const canaryLinkedBytes = Buffer.from(baserom.subarray(0x00286B90, 0x00286BB0));
  const repeatedOccurrenceFixture = {
    ...canaryAuxiliaryRaw,
    compilerOccurrences: [0, 1].map((index) => ({
      label: index === 0 ? '.L10' : '.L20',
      offset: index === 0 ? '0x00000000' : '0x00000010',
      bytes: 16,
      entries: 4,
      alignment: 8,
      alignmentDirectives: [3, 2],
      expectedObjectSha256: sha256Buffer(canaryObjectBytes.subarray(index * 16, (index + 1) * 16)),
      expectedLinkedSha256: sha256Buffer(canaryLinkedBytes.subarray(index * 16, (index + 1) * 16)),
    })),
  };
  const normalizedRepeatedOccurrence = normalizeAuxiliarySectionContracts(
    [repeatedOccurrenceFixture],
    canaryTarget.symbol,
    'canonical repeated-rodata fixture',
  )[0];
  if (normalizedRepeatedOccurrence.compilerOccurrences.length !== 2
      || normalizedRepeatedOccurrence.compilerOccurrences[0].offsetNumber !== 0
      || normalizedRepeatedOccurrence.compilerOccurrences[1].offsetNumber !== 16
      || normalizedRepeatedOccurrence.compilerOccurrences.some((record) => record.expectedRelocations.length !== 4)) {
    throw new Error('repeated compiler occurrence normalization drift');
  }
  const resolveRepeatedOccurrenceMutation = (record) => resolveAuxiliarySectionContracts(
    active.model,
    baserom,
    canaryTarget,
    normalizeAuxiliarySectionContracts(
      [record],
      canaryTarget.symbol,
      'mutated repeated-rodata fixture',
    ),
  );
  const mutateRepeatedOccurrence = (mutate) => {
    const changed = JSON.parse(JSON.stringify(repeatedOccurrenceFixture));
    mutate(changed);
    return changed;
  };
  const rejectedRepeatedOccurrenceMutations = [
    ['single occurrence', (record) => record.compilerOccurrences.pop(), normalizeAuxiliarySectionContracts],
    ['duplicate label', (record) => { record.compilerOccurrences[1].label = record.compilerOccurrences[0].label; }, normalizeAuxiliarySectionContracts],
    ['reordered', (record) => record.compilerOccurrences.reverse(), normalizeAuxiliarySectionContracts],
    ['gap', (record) => { record.compilerOccurrences[1].offset = '0x00000014'; }, normalizeAuxiliarySectionContracts],
    ['overlap', (record) => { record.compilerOccurrences[1].offset = '0x0000000C'; }, normalizeAuxiliarySectionContracts],
    ['alignment directives', (record) => { record.compilerOccurrences[1].alignmentDirectives = [2]; }, normalizeAuxiliarySectionContracts],
    ['object hash', (record) => { record.compilerOccurrences[0].expectedObjectSha256 = '0'.repeat(64); }, resolveAuxiliarySectionContracts],
    ['linked hash', (record) => { record.compilerOccurrences[1].expectedLinkedSha256 = '0'.repeat(64); }, resolveAuxiliarySectionContracts],
  ].map(([name, mutate, validator]) => expectRejection(`repeated auxiliary ${name}`, () => {
    const changed = mutateRepeatedOccurrence(mutate);
    if (validator === resolveAuxiliarySectionContracts) resolveRepeatedOccurrenceMutation(changed);
    else normalizeAuxiliarySectionContracts([changed], canaryTarget.symbol, 'mutated repeated-rodata fixture');
  }));
  const compilerTextFixture = [
    {
      symbol: canaryTarget.symbol,
      offset: '0x00000000',
      bytes: 4,
      binding: 'GLOBAL',
      entryEvidence: 'owner',
    },
    {
      symbol: `${canaryTarget.symbol}_local_0004`,
      offset: '0x00000004',
      bytes: canaryTarget.bytes - 4,
      binding: 'LOCAL',
      entryEvidence: 'internal-call-only',
    },
  ];
  const compilerTextFixtureConfig = {
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      compilerTextFunctions: compilerTextFixture,
    } : entry),
  };
  const normalizedCompilerTextFixture = validateLinkageConfig(
    compilerTextFixtureConfig,
    active.minimalConfig.profile,
  ).targets.get(canaryEntry.symbol.toLowerCase()).compilerTextFunctions;
  const resolvedCompilerTextFixture = resolveCompilerTextFunctions(canaryTarget, normalizedCompilerTextFixture);
  if (resolvedCompilerTextFixture.length !== 2
      || resolvedCompilerTextFixture[0].bytes !== 4
      || resolvedCompilerTextFixture[1].offsetNumber !== 4
      || resolvedCompilerTextFixture[1].binding !== 'LOCAL') {
    throw new Error('compiler text-function partition normalization drift');
  }
  const fixedCallGlobalFixture = [
    compilerTextFixture[0],
    {
      ...compilerTextFixture[1],
      binding: 'GLOBAL',
      entryEvidence: 'fixed-address-call',
    },
  ];
  const resolvedFixedCallGlobal = resolveCompilerTextFunctions(
    canaryTarget,
    validateLinkageConfig({
      ...linkage,
      targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
        ...entry,
        compilerTextFunctions: fixedCallGlobalFixture,
      } : entry),
    }, active.minimalConfig.profile).targets.get(canaryEntry.symbol.toLowerCase()).compilerTextFunctions,
  );
  if (resolvedFixedCallGlobal.length !== 2
      || resolvedFixedCallGlobal[1].binding !== 'GLOBAL'
      || resolvedFixedCallGlobal[1].entryEvidence !== 'fixed-address-call') {
    throw new Error('fixed-address-call GLOBAL compiler text-function normalization drift');
  }
  const mutateCompilerTextFixture = (mutate) => ({
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      compilerTextFunctions: mutate(compilerTextFixture.map((record) => ({ ...record }))),
    } : entry),
  });
  const rejectedCompilerTextMutations = [
    ['single function escape hatch', (records) => records.slice(0, 1), validateLinkageConfig],
    ['primary symbol', (records) => [{ ...records[0], symbol: 'invented_owner' }, records[1]], validateLinkageConfig],
    ['primary binding', (records) => [{ ...records[0], binding: 'LOCAL' }, records[1]], validateLinkageConfig],
    ['local export', (records) => [records[0], { ...records[1], binding: 'GLOBAL' }], validateLinkageConfig],
    ['reviewed local export', (records) => [records[0], { ...records[1], binding: 'GLOBAL', entryEvidence: 'reviewed-local-body' }], validateLinkageConfig],
    ['unknown evidence', (records) => [records[0], { ...records[1], entryEvidence: 'guessed' }], validateLinkageConfig],
    ['unaligned offset', (records) => [records[0], { ...records[1], offset: '0x00000002' }], validateLinkageConfig],
    ['duplicate symbol', (records) => [records[0], { ...records[1], symbol: records[0].symbol }], validateLinkageConfig],
    ['unexpected field', (records) => [records[0], { ...records[1], alias: true }], validateLinkageConfig],
    ['gap', (records) => [records[0], { ...records[1], offset: '0x00000008', bytes: records[1].bytes - 4 }], resolveCompilerTextFunctions],
    ['overlap', (records) => [{ ...records[0], bytes: 8 }, records[1]], resolveCompilerTextFunctions],
    ['short coverage', (records) => [records[0], { ...records[1], bytes: records[1].bytes - 4 }], resolveCompilerTextFunctions],
  ].map(([name, mutate, validator]) => expectRejection(`compiler text ${name}`, () => {
    const mutation = mutateCompilerTextFixture(mutate);
    const reviewed = validateLinkageConfig(mutation, active.minimalConfig.profile);
    if (validator === resolveCompilerTextFunctions) {
      resolveCompilerTextFunctions(canaryTarget, reviewed.targets.get(canaryEntry.symbol.toLowerCase()).compilerTextFunctions);
    }
  }));
  const paddedFixture = {
    ...canaryEntry.auxiliarySections[0],
    entries: 7,
    trailingPaddingBytes: 4,
    expectedTrailingPaddingSha256: 'DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119',
    expectedRelocations: canaryEntry.auxiliarySections[0].expectedRelocations.slice(0, 7),
  };
  const paddedFixtureConfig = {
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      auxiliarySections: [paddedFixture],
    } : entry),
  };
  const normalizedPaddedFixture = validateLinkageConfig(
    paddedFixtureConfig,
    active.minimalConfig.profile,
  ).targets.get(canaryEntry.symbol.toLowerCase()).auxiliarySections[0];
  if (normalizedPaddedFixture.entryBytes !== 28
      || normalizedPaddedFixture.trailingPaddingBytes !== 4
      || normalizedPaddedFixture.bytes !== 32) {
    throw new Error('canonical padded auxiliary switch-table normalization drift');
  }
  const actionDispatcherRow = resolveAcceptedRow(active.model, 'func_0021CBC4');
  const actionDispatcherSlice = actionDispatcherRow.slices.find((slice) => slice.executable);
  if (!actionDispatcherSlice || actionDispatcherSlice.loadSlabId !== 'resource-loader-00213b10') {
    throw new Error('func_0021CBC4 accepted load-slab text placement drift');
  }
  const actionDispatcherTarget = {
    symbol: 'func_0021CBC4',
    targetIndex: -1,
    chunkIndex: actionDispatcherRow.part.chunkIndex,
    overlayDescriptorId: actionDispatcherSlice.overlayDescriptorId,
    bytes: actionDispatcherSlice.bytes,
    vramStartNumber: actionDispatcherSlice.vramStart,
    sectionName: actionDispatcherSlice.sectionName,
    row: actionDispatcherRow,
    textOwners: [{ row: actionDispatcherRow, sectionName: actionDispatcherSlice.sectionName }],
  };
  const actionTableBytes = baserom.subarray(0x00229DF0, 0x00229EF8);
  const hex32 = (value) => `0x${(value >>> 0).toString(16).toUpperCase().padStart(8, '0')}`;
  const actionTableRelocations = Array.from({ length: 65 }, (_, index) => ({
    offset: hex32(index * 4),
    type: 'R_MIPS_32',
    symbol: '.text',
    addend: hex32(actionTableBytes.readUInt32BE(index * 4) - actionDispatcherSlice.vramStart),
    section: '.rel.rodata',
  }));
  const actionTableRawContract = {
    kind: 'switch-table',
    compilerSection: '.rodata',
    outputSection: '.ob64.r4158',
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: 8,
    romStart: '0x00229DF0',
    romEndExclusive: '0x00229EF8',
    vramStart: '0x801E6B20',
    vramEndExclusive: '0x801E6C28',
    bytes: 264,
    entries: 65,
    trailingPaddingBytes: 4,
    expectedTrailingPaddingSha256: 'DF3F619804A92FDB4057192DC43DD748EA778ADC52BC498CE80524C014B81119',
    expectedObjectSha256: 'B8C244F0C4F26E1576796A6E5309C3E951E433CAFDDE9FA15AC524B480599536',
    expectedLinkedSha256: 'D88942BC72126CDB2EAC36D63BCF8B262C671FFFA53ADD17DEBAC7BB6A02D112',
    preservedTail: null,
    expectedRelocations: actionTableRelocations,
  };
  const actionTableContract = normalizeAuxiliarySectionContracts(
    [actionTableRawContract],
    actionDispatcherTarget.symbol,
    'func_0021CBC4 load-slab auxiliary fixture',
  );
  const resolvedActionTable = resolveAuxiliarySectionContracts(
    active.model,
    baserom,
    actionDispatcherTarget,
    actionTableContract,
  )[0];
  if (!resolvedActionTable || resolvedActionTable.ownerRowIndex !== 4158
      || resolvedActionTable.ownerChunkIndex !== 34
      || resolvedActionTable.ownerChunkIndex === actionDispatcherTarget.chunkIndex
      || resolvedActionTable.ownerRomStartNumber !== 0x00229DF0
      || resolvedActionTable.ownerRomEndNumber !== 0x00229EF8
      || resolvedActionTable.ownerVramStartNumber !== 0x801E6B20
      || resolvedActionTable.ownerVramEndNumber !== 0x801E6C28
      || resolvedActionTable.entries !== 65
      || resolvedActionTable.trailingPaddingBytes !== 4
      || resolvedActionTable.ownerTailBytes !== 0) {
    throw new Error('func_0021CBC4 load-slab auxiliary owner relationship drift');
  }
  const mutateActionTableModel = (mutate) => {
    const model = JSON.parse(JSON.stringify(active.model));
    mutate(model.rows.find((row) => row.index === 4158).slices[0]);
    return model;
  };
  const rejectedLoadSlabAuxiliaryMutations = [
    expectRejection('load-slab auxiliary identity mismatch', () => resolveAuxiliarySectionContracts(
      mutateActionTableModel((slice) => { slice.loadSlabId = 'other-load-slab'; }),
      baserom,
      actionDispatcherTarget,
      actionTableContract,
    )),
    expectRejection('load-slab auxiliary placement-kind mismatch', () => resolveAuxiliarySectionContracts(
      mutateActionTableModel((slice) => { slice.placementKind = 'rom-only'; }),
      baserom,
      actionDispatcherTarget,
      actionTableContract,
    )),
    expectRejection('load-slab auxiliary executable drift', () => resolveAuxiliarySectionContracts(
      mutateActionTableModel((slice) => { slice.executable = true; }),
      baserom,
      actionDispatcherTarget,
      actionTableContract,
    )),
  ];
  const legacyUnpaddedFixture = {
    ...canaryEntry.auxiliarySections[0],
    romEndExclusive: '0x00286BAC',
    vramEndExclusive: '0x8022ABDC',
    bytes: 28,
    entries: 7,
    preservedTail: {
      ...canonicalTailFixture,
      romStart: '0x00286BAC',
      vramStart: '0x8022ABDC',
      bytes: 36,
    },
    expectedRelocations: canaryEntry.auxiliarySections[0].expectedRelocations.slice(0, 7),
  };
  const legacyUnpaddedFixtureConfig = {
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      auxiliarySections: [legacyUnpaddedFixture],
    } : entry),
  };
  const normalizedLegacyUnpaddedFixture = validateLinkageConfig(
    legacyUnpaddedFixtureConfig,
    active.minimalConfig.profile,
  ).targets.get(canaryEntry.symbol.toLowerCase()).auxiliarySections[0];
  if (normalizedLegacyUnpaddedFixture.entryBytes !== 28
      || normalizedLegacyUnpaddedFixture.trailingPaddingBytes !== 0
      || normalizedLegacyUnpaddedFixture.bytes !== 28) {
    throw new Error('legacy unpadded auxiliary switch-table compatibility drift');
  }
  const alignedPrefixBytes = Buffer.from(canaryObjectBytes.subarray(0, 28));
  const alignedSourceBytes = Buffer.concat([alignedPrefixBytes, Buffer.alloc(4)]);
  const zeroWordSha256 = sha256Buffer(Buffer.alloc(4));
  const alignedSourceObjectPrefixFixture = {
    ...canaryAuxiliaryRaw,
    romEndExclusive: '0x00286BAC',
    vramEndExclusive: '0x8022ABDC',
    bytes: 28,
    entries: 7,
    expectedObjectSha256: sha256Buffer(alignedPrefixBytes),
    expectedLinkedSha256: sha256Buffer(canaryLinkedBytes.subarray(0, 28)),
    preservedTail: {
      ...canonicalTailFixture,
      romStart: '0x00286BAC',
      romEndExclusive: '0x00286BB0',
      vramStart: '0x8022ABDC',
      vramEndExclusive: '0x8022ABE0',
      bytes: 4,
      expectedSha256: zeroWordSha256,
    },
    expectedRelocations: canaryAuxiliaryRaw.expectedRelocations.slice(0, 7),
    compilerOccurrences: [{
      label: '.L10',
      offset: '0x00000000',
      bytes: 28,
      entries: 7,
      alignment: 8,
      alignmentDirectives: [3, 2],
      expectedObjectSha256: sha256Buffer(alignedPrefixBytes),
      expectedLinkedSha256: sha256Buffer(canaryLinkedBytes.subarray(0, 28)),
    }],
    sourceObjectPrefix: {
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: 8,
      bytes: 32,
      expectedSha256: sha256Buffer(alignedSourceBytes),
      prefixOffset: '0x00000000',
      prefixBytes: 28,
      expectedPrefixSha256: sha256Buffer(alignedPrefixBytes),
      trailingPaddingOffset: '0x0000001C',
      trailingPaddingBytes: 4,
      expectedTrailingPaddingSha256: zeroWordSha256,
    },
  };
  const alignedSourceObjectPrefixConfig = {
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      auxiliarySections: [alignedSourceObjectPrefixFixture],
    } : entry),
  };
  const normalizedAlignedSourceObjectPrefix = validateLinkageConfig(
    alignedSourceObjectPrefixConfig,
    active.minimalConfig.profile,
  ).targets.get(canaryEntry.symbol.toLowerCase()).auxiliarySections[0];
  if (!normalizedAlignedSourceObjectPrefix.sourceObjectPrefix
      || normalizedAlignedSourceObjectPrefix.compilerOccurrences.length !== 1
      || normalizedAlignedSourceObjectPrefix.compilerOccurrences[0].label !== '.L10'
      || normalizedAlignedSourceObjectPrefix.compilerOccurrences[0].expectedRelocations.length !== 7
      || normalizedAlignedSourceObjectPrefix.entryBytes !== 28
      || normalizedAlignedSourceObjectPrefix.trailingPaddingBytes !== 0
      || normalizedAlignedSourceObjectPrefix.sourceObjectPrefix.bytes !== 32
      || normalizedAlignedSourceObjectPrefix.sourceObjectPrefix.prefixOffsetNumber !== 0
      || normalizedAlignedSourceObjectPrefix.sourceObjectPrefix.prefixBytes !== 28
      || normalizedAlignedSourceObjectPrefix.sourceObjectPrefix.trailingPaddingOffsetNumber !== 28
      || normalizedAlignedSourceObjectPrefix.sourceObjectPrefix.trailingPaddingBytes !== 4) {
    throw new Error('aligned auxiliary source-object prefix normalization drift');
  }
  const mutateAlignedSourceObjectPrefix = (mutate) => {
    const changed = JSON.parse(JSON.stringify(alignedSourceObjectPrefixConfig));
    const record = changed.targets.find((entry) => entry.symbol === canaryEntry.symbol).auxiliarySections[0];
    mutate(record);
    return changed;
  };
  const rejectedSourceObjectPrefixMutations = [
    ['missing compiler grammar', (record) => { delete record.compilerOccurrences; }],
    ['empty compiler grammar', (record) => { record.compilerOccurrences = []; }],
    ['missing field', (record) => { delete record.sourceObjectPrefix.expectedSha256; }],
    ['unexpected field', (record) => { record.sourceObjectPrefix.selector = 'prefix'; }],
    ['section type', (record) => { record.sourceObjectPrefix.sectionType = 'SHT_NOBITS'; }],
    ['section flags', (record) => { record.sourceObjectPrefix.sectionFlags = ['SHF_ALLOC', 'SHF_WRITE']; }],
    ['alignment', (record) => { record.sourceObjectPrefix.alignment = 4; }],
    ['nonzero offset', (record) => { record.sourceObjectPrefix.prefixOffset = '0x00000004'; }],
    ['short prefix', (record) => { record.sourceObjectPrefix.prefixBytes = 24; }],
    ['prefix identity', (record) => { record.sourceObjectPrefix.expectedPrefixSha256 = '0'.repeat(64); }],
    ['overlapping tail', (record) => { record.sourceObjectPrefix.trailingPaddingOffset = '0x00000018'; }],
    ['out-of-bounds tail', (record) => {
      record.sourceObjectPrefix.trailingPaddingOffset = '0x00000020';
    }],
    ['tail size', (record) => { record.sourceObjectPrefix.trailingPaddingBytes = 8; }],
    ['whole size', (record) => { record.sourceObjectPrefix.bytes = 36; }],
    ['nonpadding tail identity', (record) => {
      record.sourceObjectPrefix.expectedTrailingPaddingSha256 = '0'.repeat(64);
    }],
    ['assembly tail identity', (record) => { record.preservedTail.expectedSha256 = '0'.repeat(64); }],
    ['logical padding overlap', (record) => {
      record.trailingPaddingBytes = 4;
      record.expectedTrailingPaddingSha256 = zeroWordSha256;
    }],
    ['relocation outside prefix', (record) => {
      record.expectedRelocations[6].offset = '0x0000001C';
    }],
  ].map(([name, mutate]) => expectRejection(`source-object prefix ${name}`, () => validateLinkageConfig(
    mutateAlignedSourceObjectPrefix(mutate),
    active.minimalConfig.profile,
  )));
  const secondOwnerRow = resolveAcceptedRow(active.model, 'func_002861C8');
  const secondOwnerSlice = secondOwnerRow.slices.find((slice) => slice.executable);
  if (!secondOwnerSlice) throw new Error('func_002861C8 accepted executable slice is missing');
  const secondOwnerTarget = {
    symbol: 'func_002861C8',
    textOwners: resolveAcceptedRows(active.model, 'func_002861C8').owners,
    targetIndex: canaryTarget.targetIndex + 1,
    chunkIndex: secondOwnerRow.part.chunkIndex,
    overlayDescriptorId: secondOwnerSlice.overlayDescriptorId,
    bytes: secondOwnerRow.bytes,
    vramStartNumber: secondOwnerSlice.vramStart,
    sectionName: secondOwnerSlice.sectionName,
  };
  const sharedSecondRaw = {
    kind: 'switch-table',
    compilerSection: '.rodata',
    outputSection: '.ob64.r5131',
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: 8,
    romStart: '0x00286BB0',
    romEndExclusive: '0x00286BC8',
    vramStart: '0x8022ABE0',
    vramEndExclusive: '0x8022ABF8',
    bytes: 24,
    entries: 6,
    expectedObjectSha256: 'A9135899EECACABBA7D375B9AAF0F702020116739459D10E049FF5C6FB884EE5',
    expectedLinkedSha256: '8BB46E4A653E8091810D96866D3A5D0CBCECF798DEAE3A6200901709D8642D17',
    preservedTail: {
      ...canonicalTailFixture,
      romStart: '0x00286BC8',
      romEndExclusive: '0x00286BD0',
      vramStart: '0x8022ABF8',
      vramEndExclusive: '0x8022AC00',
      bytes: 8,
      expectedSha256: 'AF5570F5A1810B7AF78CAF4BC70A660F0DF51E42BAF91D4DE5B2328DE0E83DFC',
    },
    expectedRelocations: [
      { offset: '0x00000000', type: 'R_MIPS_32', symbol: '.text', addend: '0x00000054', section: '.rel.rodata' },
      { offset: '0x00000004', type: 'R_MIPS_32', symbol: '.text', addend: '0x00000070', section: '.rel.rodata' },
      { offset: '0x00000008', type: 'R_MIPS_32', symbol: '.text', addend: '0x0000008C', section: '.rel.rodata' },
      { offset: '0x0000000C', type: 'R_MIPS_32', symbol: '.text', addend: '0x000000AC', section: '.rel.rodata' },
      { offset: '0x00000010', type: 'R_MIPS_32', symbol: '.text', addend: '0x000000CC', section: '.rel.rodata' },
      { offset: '0x00000014', type: 'R_MIPS_32', symbol: '.text', addend: '0x000000E0', section: '.rel.rodata' },
    ],
  };
  const makeSharedAuxiliaryTargets = () => {
    const firstContract = normalizeAuxiliarySectionContracts(
      [{ ...canaryEntry.auxiliarySections[0], preservedTail: null }],
      canaryTarget.symbol,
      'shared auxiliary first fixture',
    );
    const secondContract = normalizeAuxiliarySectionContracts(
      [sharedSecondRaw],
      secondOwnerTarget.symbol,
      'shared auxiliary second fixture',
    );
    return [
      {
        ...canaryTarget,
        auxiliarySections: resolveAuxiliarySectionContracts(
          active.model,
          fs.readFileSync(path.join(ROOT, 'build', 'baserom.us_rev0.z64')),
          canaryTarget,
          firstContract,
        ),
      },
      {
        ...secondOwnerTarget,
        auxiliarySections: resolveAuxiliarySectionContracts(
          active.model,
          fs.readFileSync(path.join(ROOT, 'build', 'baserom.us_rev0.z64')),
          secondOwnerTarget,
          secondContract,
        ),
      },
    ];
  };
  const sharedAuxiliaryTargets = makeSharedAuxiliaryTargets();
  validateAuxiliaryOwnerGroups(sharedAuxiliaryTargets, active.model);
  // Explicit model fixtures: archive partitioning and runtime placement are
  // independent. The real two-chunk ROM fixture lives in auxiliary_interior.js.
  const slabFixture = () => {
    const targets = structuredClone(makeSharedAuxiliaryTargets());
    const indices = new Set(targets.flatMap(t => [...t.textOwners.map(o => o.rowIndex),
      ...t.auxiliarySections.map(a => a.ownerRowIndex)]));
    const rows = structuredClone(active.model.rows.filter(row => indices.has(row.index)));
    const start = Math.min(...rows.map(row => row.romStart)), end = Math.max(...rows.map(row => row.romEndExclusive));
    const delta = rows[0].slices[0].vramStart - rows[0].romStart;
    const slab = { id: 'shared-row-test-slab', kind: 'loader-dma', romStart: start, romEndExclusive: end,
      vramStart: start + delta, vramEndExclusive: end + delta, executableRanges: [], nonExecutableRanges: [] };
    const model = { rows, overlays: [], nonDescriptorLoadSlabs: [slab],
      config: { rom: { bytes: active.model.config.rom.bytes }, expected: { nonDescriptorLoadSlabs: 1 }, nonDescriptorLoadSlabs: [structuredClone(slab)] } };
    rows.forEach((row, i) => { row.part.chunkIndex = 70 + i; row.slices.forEach(slice => {
      slice.placementKind = 'non-descriptor-load-slab'; slice.overlayDescriptorId = null;
      slice.overlaySection = null; slice.loadSlabId = slab.id;
    }); });
    targets.forEach(t => {
      t.textOwners = resolveAcceptedRows(model, t.symbol).owners;
      t.chunkIndex = t.textOwners[0].chunkIndex;
      t.row = t.textOwners[0].row;
      if (t.rows) t.rows = t.textOwners.map(o => o.row);
      t.auxiliarySections.forEach(a => { a.ownerChunkIndex = rows.find(r => r.index === a.ownerRowIndex).part.chunkIndex; });
    });
    return { targets, model };
  };
  const crossChunk = slabFixture();
  validateAuxiliaryOwnerGroups(crossChunk.targets, crossChunk.model);
  const rejectedSharedPlacementMutations = [
    ['missing context', f => { f.model = undefined; }],
    ['forged primary chunk', f => { f.targets[1].chunkIndex += 1; }],
    ['coordinated forged chunks', f => { f.targets.forEach(t => { t.chunkIndex = 900; t.textOwners.forEach(o => { o.chunkIndex = 900; }); }); }],
    ['forged data chunk', f => { f.targets.forEach(t => { t.auxiliarySections[0].ownerChunkIndex += 1; }); }],
    ['forged text source', f => { f.targets[0].textOwners[0].originalAssemblySha256 = '0'.repeat(64); }],
    ['forged data symbol', f => { f.targets.forEach(t => { t.auxiliarySections[0].ownerSymbol += '_wrong'; }); }],
    ['missing text census', f => { delete f.targets[0].textOwners; }],
    ['duplicate text owner', f => { f.targets[0].textOwners.push(f.targets[0].textOwners[0]); }],
    ['duplicate model row', f => { f.model.rows.push(f.model.rows[0]); }],
    ['missing slab', f => { f.model.nonDescriptorLoadSlabs = []; }],
    ['missing config slab', f => { f.model.config.nonDescriptorLoadSlabs = []; }],
    ['duplicate slab', f => { f.model.config.nonDescriptorLoadSlabs.push(f.model.config.nonDescriptorLoadSlabs[0]); f.model.config.expected.nonDescriptorLoadSlabs = 2; }],
    ['stale model slab', f => { f.model.nonDescriptorLoadSlabs[0].vramStart += 4; }],
    ['unsupported slab kind', f => { f.model.nonDescriptorLoadSlabs[0].kind = f.model.config.nonDescriptorLoadSlabs[0].kind = 'boot-initialized-data'; }],
    ['unrelated equal-address slab', f => { f.targets[1].textOwners[0].row.slices[0].loadSlabId = 'other-slab'; }],
    ['contradictory overlay', f => { f.targets[1].textOwners[0].row.slices[0].overlayDescriptorId = 7; }],
    ['wrong ROM containment', f => { const s = f.model.nonDescriptorLoadSlabs[0]; s.romStart += 4; s.vramStart += 4; f.model.config.nonDescriptorLoadSlabs = [structuredClone(s)]; }],
    ['wrong endpoint equation', f => { const s = f.targets[1].textOwners[0].row.slices[0]; s.vramStart += 4; s.vramEndExclusive += 4; }],
    ['ROM-only placement', f => { f.targets[1].textOwners[0].row.slices[0].placementKind = 'rom-only'; }],
    ['cross-chunk fixed overlay', f => { f.model.rows.forEach(row => row.slices.forEach(s => {
      s.placementKind = 'overlay'; s.overlayDescriptorId = 99; s.loadSlabId = null;
      s.overlaySection = s.executable ? 'text' : 'data-rodata';
    })); }],
    ['forged data primary owner', f => { f.targets.forEach(t => { t.auxiliarySections[0].ownerPrimaryId = 'forged'; }); }],
    ['forged data extent', f => { f.targets.forEach(t => { t.auxiliarySections[0].ownerRomEndNumber += 4; }); }],
    ['later constituent provenance', f => {
      const t = f.targets[0], next = structuredClone(f.targets[1].textOwners[0]);
      next.logicalOffset = t.bytes; next.logicalEnd = t.bytes + next.bytes; next.chunkIndex += 1;
      t.textOwners.push(next); t.bytes += next.bytes; if (t.rows) t.rows.push(next.row);
    }],
  ].map(([name, mutate]) => expectRejection(`shared placement ${name}`, () => {
    const fixture = slabFixture(); mutate(fixture); validateAuxiliaryOwnerGroups(fixture.targets, fixture.model);
  }));
  if (sharedAuxiliaryTargets[0].auxiliarySections[0].ownerFragmentIndex !== 0
      || sharedAuxiliaryTargets[1].auxiliarySections[0].ownerFragmentIndex !== 1
      || sharedAuxiliaryTargets[1].auxiliarySections[0].ownerTailBytes !== 8) {
    throw new Error('shared auxiliary accepted-owner partition normalization drift');
  }
  const reversedShared = makeSharedAuxiliaryTargets().reverse();
  const reversedGroups = validateAuxiliaryOwnerGroups(reversedShared, active.model);
  const reversedMembers = [...reversedGroups.values()][0];
  if (reversedMembers[0].target.symbol !== sharedAuxiliaryTargets[0].symbol
      || reversedMembers[1].target.symbol !== sharedAuxiliaryTargets[1].symbol
      || reversedMembers[0].auxiliary.ownerFragmentIndex !== 0
      || reversedMembers[1].auxiliary.ownerFragmentIndex !== 1) {
    throw new Error('shared auxiliary fragments did not normalize to ascending ROM order');
  }
  const rejectedSharedAuxiliaryMutations = [
    ['gap', (targets) => {
      targets[1].auxiliarySections[0].romStartNumber += 4;
      targets[1].auxiliarySections[0].vramStartNumber += 4;
      return targets;
    }],
    ['overlap', (targets) => {
      targets[1].auxiliarySections[0].romStartNumber -= 4;
      targets[1].auxiliarySections[0].vramStartNumber -= 4;
      return targets;
    }],
    ['duplicate tail', (targets) => {
      Object.assign(targets[0].auxiliarySections[0], {
        ownerTailSection: '.ob64.r5131.tail',
        ownerTailBytes: 32,
      });
      return targets;
    }],
    ['missing final tail', (targets) => {
      const auxiliary = targets[1].auxiliarySections[0];
      Object.assign(auxiliary, {
        ownerTailSection: null,
        ownerTailBytes: 0,
        ownerTailRomStartNumber: auxiliary.romEndNumber,
        ownerTailRomEndNumber: auxiliary.romEndNumber,
        ownerTailVramStartNumber: auxiliary.vramEndNumber,
        ownerTailVramEndNumber: auxiliary.vramEndNumber,
      });
      return targets;
    }],
    ['alignment', (targets) => {
      targets[1].auxiliarySections[0].alignment = 4;
      return targets;
    }],
    ['assembly chunk', (targets) => {
      targets[1].chunkIndex += 1;
      return targets;
    }],
    ['output section', (targets) => {
      targets[1].auxiliarySections[0].outputSection = '.ob64.r5130';
      return targets;
    }],
  ].map(([name, mutate]) => expectRejection(`shared auxiliary ${name}`, () => (
    validateAuxiliaryOwnerGroups(mutate(makeSharedAuxiliaryTargets()), active.model)
  )));
  const mutateCanaryAuxiliary = (mutate) => ({
    ...linkage,
    targets: linkage.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      auxiliarySections: [mutate({
        ...entry.auxiliarySections[0],
        preservedTail: { ...canonicalTailFixture },
      })],
    } : entry),
  });
  const validateAuxiliaryPlacementMutation = (mutation) => {
    const reviewed = validateLinkageConfig(mutation, active.minimalConfig.profile);
    return resolveAuxiliarySectionContracts(
      active.model,
      fs.readFileSync(path.join(ROOT, 'build', 'baserom.us_rev0.z64')),
      canaryTarget,
      reviewed.targets.get(canaryEntry.symbol.toLowerCase()).auxiliarySections,
    );
  };
  const rejectedLinkageMutations = [
    ['schema', { ...linkage, schemaVersion: 0 }],
    ['profile', { ...linkage, profile: 'other' }],
    ['unexpected root field', { ...linkage, note: 'unreviewed' }],
    ['duplicate symbol', { ...linkage, symbols: [...linkage.symbols, linkage.symbols[0]] }],
    ['unsafe symbol', { ...linkage, symbols: [{ name: 'bad symbol', address: '0x80000000' }] }],
    ['symbol address', { ...linkage, symbols: [{ name: 'good_symbol', address: '80000000' }] }],
    ['duplicate target', { ...linkage, targets: [...linkage.targets, linkage.targets[0]] }],
    ['ancillary relocation', {
      ...linkage,
      targets: [{
        symbol: 'fixture_target',
        expectedRelocations: [{ offset: '0x00000000', type: 'R_MIPS_26', symbol: '.text', section: '.rel.pdr' }],
      }],
    }],
    ['relocation offset', {
      ...linkage,
      targets: [{
        symbol: 'fixture_target',
        expectedRelocations: [{ offset: '0x00000002', type: 'R_MIPS_26', symbol: '.text', section: '.rel.text' }],
      }],
    }],
  ].map(([name, mutation]) => expectRejection(name, () => validateLinkageConfig(mutation, active.minimalConfig.profile)));
  const rejectedAuxiliaryMutations = [
    ['unexpected field', (record) => ({ ...record, permissive: true }), validateLinkageConfig],
    ['unknown compiler section', (record) => ({ ...record, compilerSection: '.mystery' }), validateLinkageConfig],
    ['writable data section', (record) => ({ ...record, compilerSection: '.data' }), validateLinkageConfig],
    ['bss section', (record) => ({ ...record, compilerSection: '.bss' }), validateLinkageConfig],
    ['unknown output section', (record) => ({ ...record, outputSection: '.rodata' }), validateLinkageConfig],
    ['writable flags', (record) => ({ ...record, sectionFlags: ['SHF_ALLOC', 'SHF_WRITE'] }), validateLinkageConfig],
    ['NOBITS type', (record) => ({ ...record, sectionType: 'SHT_NOBITS' }), validateLinkageConfig],
    ['malformed alignment', (record) => ({ ...record, alignment: 3 }), validateLinkageConfig],
    ['table count', (record) => ({ ...record, entries: record.entries + 1 }), validateLinkageConfig],
    ['table byte count', (record) => ({ ...record, bytes: record.bytes + 4 }), validateLinkageConfig],
    ['relocation count', (record) => ({ ...record, expectedRelocations: record.expectedRelocations.slice(0, -1) }), validateLinkageConfig],
    ['relocation type', (record) => ({
      ...record,
      expectedRelocations: record.expectedRelocations.map((relocation, index) => index === 0
        ? { ...relocation, type: 'R_MIPS_26' }
        : relocation),
    }), validateLinkageConfig],
    ['ROM placement', (record) => ({ ...record, romStart: '0x00286B94', romEndExclusive: '0x00286BB4' }), validateAuxiliaryPlacementMutation],
    ['VMA placement', (record) => ({ ...record, vramStart: '0x8022ABC8', vramEndExclusive: '0x8022ABE8' }), validateAuxiliaryPlacementMutation],
    ['linked byte hash', (record) => ({ ...record, expectedLinkedSha256: '0'.repeat(64) }), validateAuxiliaryPlacementMutation],
    ['object byte hash', (record) => ({ ...record, expectedObjectSha256: '0'.repeat(64) }), validateAuxiliaryPlacementMutation],
    ['tail conventional data section', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, inputSection: '.data' },
    }), validateLinkageConfig],
    ['tail bss section', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, inputSection: '.bss' },
    }), validateLinkageConfig],
    ['tail unknown section', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, inputSection: '.ob64.r9999.tail' },
    }), validateLinkageConfig],
    ['tail writable flags', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, sectionFlags: ['SHF_ALLOC', 'SHF_WRITE'] },
    }), validateLinkageConfig],
    ['tail executable flags', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, sectionFlags: ['SHF_ALLOC', 'SHF_EXECINSTR'] },
    }), validateLinkageConfig],
    ['tail NOBITS type', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, sectionType: 'SHT_NOBITS' },
    }), validateLinkageConfig],
    ['tail byte count', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, bytes: record.preservedTail.bytes + 4 },
    }), validateLinkageConfig],
    ['tail ROM placement', (record) => ({
      ...record,
      preservedTail: {
        ...record.preservedTail,
        romStart: '0x00286BB4',
        romEndExclusive: '0x00286BD4',
      },
    }), validateAuxiliaryPlacementMutation],
    ['tail VMA placement', (record) => ({
      ...record,
      preservedTail: {
        ...record.preservedTail,
        vramStart: '0x8022ABE4',
        vramEndExclusive: '0x8022AC04',
      },
    }), validateAuxiliaryPlacementMutation],
    ['tail byte hash', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, expectedSha256: '0'.repeat(64) },
    }), validateAuxiliaryPlacementMutation],
    ['tail assembly owner', (record) => ({
      ...record,
      preservedTail: { ...record.preservedTail, ownerOriginalAssembly: 'asm/original/rev0/lib/other.s' },
    }), validateAuxiliaryPlacementMutation],
    ['relocation addend', (record) => ({
      ...record,
      expectedRelocations: record.expectedRelocations.map((relocation, index) => index === 0
        ? { ...relocation, addend: '0x00000100' }
        : relocation),
    }), validateAuxiliaryPlacementMutation],
    ['text ownership collision', (record) => ({ ...record, outputSection: canaryTarget.sectionName }), validateAuxiliaryPlacementMutation],
  ].map(([name, mutate, validator]) => expectRejection(`auxiliary ${name}`, () => {
    const mutation = mutateCanaryAuxiliary(mutate);
    if (validator === validateLinkageConfig) validator(mutation, active.minimalConfig.profile);
    else validator(mutation);
  }));
  const mutatePaddedFixture = (mutate) => ({
    ...paddedFixtureConfig,
    targets: paddedFixtureConfig.targets.map((entry) => entry.symbol === canaryEntry.symbol ? {
      ...entry,
      auxiliarySections: [mutate({ ...entry.auxiliarySections[0] })],
    } : entry),
  });
  const rejectedPaddingMutations = [
    ['missing padding hash', (record) => {
      const { expectedTrailingPaddingSha256, ...rest } = record;
      return rest;
    }],
    ['missing padding byte count', (record) => {
      const { trailingPaddingBytes, ...rest } = record;
      return rest;
    }],
    ['zero explicit padding', (record) => ({ ...record, trailingPaddingBytes: 0 })],
    ['arbitrary padding length', (record) => ({ ...record, trailingPaddingBytes: 8 })],
    ['nonzero padding hash', (record) => ({ ...record, expectedTrailingPaddingSha256: '0'.repeat(64) })],
    ['relocation in padding', (record) => ({
      ...record,
      expectedRelocations: record.expectedRelocations.map((relocation, index) => index === 6
        ? { ...relocation, offset: '0x0000001C' }
        : relocation),
    })],
  ].map(([name, mutate]) => expectRejection(`auxiliary ${name}`, () => validateLinkageConfig(
    mutatePaddedFixture(mutate),
    active.minimalConfig.profile,
  )));
  const rejectedActiveLinkSymbolShadows = [
    expectRejection('active target absolute-symbol shadow', () => validateNoActiveLinkSymbolShadows(
      [{ symbol: 'fixture_target' }],
      { fixture_target: '0x80000000' },
    )),
    expectRejection('renamed active target ownerSymbol absolute-symbol shadow', () => validateNoActiveLinkSymbolShadows(
      [{ symbol: 'renamed_target', ownerSymbol: 'func_0004501C' }],
      { func_0004501C: '0x8016F11C' },
    )),
  ];
  // ownerSymbol rename metadata validation + fail-closed controls
  const validRenamedEntry = validateActiveTargetEntry(
    { symbol: 'character_init_stats_to_level', ownerSymbol: 'func_0004501C', source: 'src/lib/character_init_stats_to_level.c' },
    0,
    [],
  );
  assert.strictEqual(validRenamedEntry.hasOwnerSymbol, true);
  assert.strictEqual(validRenamedEntry.ownerKey, 'func_0004501C');
  assert.throws(() => validateActiveTargetEntry(
    { symbol: 'func_0004501C', ownerSymbol: 'func_0004501c', source: 'src/lib/func_0004501C.c' }, 0, [],
  ), /invalid or redundant/);
  assert.throws(() => validateActiveTargetEntry(
    { symbol: 'bad_owner', ownerSymbol: 'bad sym', source: 'src/lib/bad_owner.c' }, 0, [],
  ), /invalid or redundant/);
  assert.throws(() => validateActiveTargetEntry(
    { symbol: 'bad_owner', ownerSymbol: 123, source: 'src/lib/bad_owner.c' }, 0, [],
  ), /invalid or redundant/);
  assert.throws(() => validateActiveTargetEntry(
    { symbol: 'bad sym', ownerSymbol: 'func_0004501C', source: 'src/lib/bad_owner.c' }, 0, [],
  ), /renamed active target symbol is invalid/);
  assert.throws(() => validateActiveTargetEntry(
    { symbol: 'grp_sym', ownerSymbol: 'func_0004501C', compilationGroup: 'g1' }, 0, [{ id: 'g1', source: 'src/lib/g1.c' }],
  ), /invalid compilation group producer reference/);
  // ownerSymbol coupled producer mode controls: allow schemaVersion 2 nativeTextTail, reject schemaVersion 1 and other coupled modes
  validateOwnerSymbolProducerMode({ symbol: 'renamed_native_v2', ownerSymbol: 'func_00043000' }, {}, null, { nativeTextTail: { schemaVersion: 2 } });
  for (const [label, rowArg, multiArg, relocArg] of [
    ['nativeTextTail schemaVersion 1', {}, null, { nativeTextTail: { schemaVersion: 1 } }],
    ['retainedPadding', { retainedPadding: {} }, null, {}],
    ['multiOwnerContract', {}, { id: 'm' }, {}],
    ['atomicText', {}, null, { atomicText: {} }],
    ['auxiliaryProjection', {}, null, { auxiliaryProjection: {} }],
  ]) {
    assert.throws(
      () => validateOwnerSymbolProducerMode({ symbol: 'bad_' + label, ownerSymbol: 'func_00043000' }, rowArg, multiArg, relocArg),
      /ownerSymbol rename is unsupported for coupled producer mode/,
    );
  }
  const nativeV2Sample = active.targets.find((target) => target.nativeTextTail?.schemaVersion === 2 && !target.ownerSymbol);
  assert.ok(nativeV2Sample, 'expected at least one schemaVersion 2 nativeTextTail target');
  const renamedNativeV2Contract = textContract.resolveTextContract({
    ...nativeV2Sample,
    symbol: 'renamed_native_v2_probe',
    ownerSymbol: nativeV2Sample.symbol,
  });
  assert.strictEqual(renamedNativeV2Contract.compilerTextFunctions[0].symbol, 'renamed_native_v2_probe');
  const missingContract = selectRelocationContract('fixture_target', null, null, true);
  if (missingContract.source !== 'missing-diff-only' || missingContract.expectedRelocations.length !== 0) {
    throw new Error('diff-only missing relocation contract state drift');
  }
  // A hybrid's literal address has no relocation. Its PURE_C replacement can add
  // HI16/LO16 without changing any linked instruction or structural owner.
  const historicalCall = { offset: '0x00000000', type: 'R_MIPS_26', symbol: 'fixture_callee', section: '.rel.text' };
  const currentRelocations = [
    historicalCall,
    { offset: '0x00000004', type: 'R_MIPS_HI16', symbol: 'fixture_data', section: '.rel.text' },
    { offset: '0x00000008', type: 'R_MIPS_LO16', symbol: 'fixture_data', section: '.rel.text' },
  ];
  const canonicalFixture = (records) => validateLinkageConfig({
    schemaVersion: 4, profile: active.minimalConfig.profile, symbols: [],
    targets: [{ symbol: 'fixture_target', expectedRelocations: records }],
  }, active.minimalConfig.profile).targets.get('fixture_target');
  const legacyFixture = { expectedRelocations: [historicalCall,
    { offset: '0x00000000', type: 'R_MIPS_32', symbol: 'fixture_target', section: '.rel.pdr' }] };
  const changedCanonical = selectRelocationContract('fixture_target', canonicalFixture(currentRelocations), legacyFixture);
  assert.strictEqual(changedCanonical.source, 'canonical');
  assert.strictEqual(changedCanonical.canonicalLegacyEquivalent, false);
  assert.deepStrictEqual(changedCanonical.expectedRelocations, currentRelocations);
  const equalCanonical = selectRelocationContract('fixture_target', canonicalFixture([historicalCall]), legacyFixture);
  assert.strictEqual(equalCanonical.canonicalLegacyEquivalent, true);
  const noLegacyCanonical = selectRelocationContract('fixture_target', canonicalFixture(currentRelocations), null);
  assert.strictEqual(noLegacyCanonical.canonicalLegacyEquivalent, null);
  assert.deepStrictEqual(noLegacyCanonical.expectedRelocations, currentRelocations);
  const emptyCanonical = selectRelocationContract('fixture_target', canonicalFixture([]), legacyFixture);
  assert.strictEqual(emptyCanonical.source, 'canonical');
  assert.strictEqual(emptyCanonical.canonicalLegacyEquivalent, false);
  assert.deepStrictEqual(emptyCanonical.expectedRelocations, []);
  const legacyOnly = selectRelocationContract('fixture_target', null, legacyFixture);
  assert.strictEqual(legacyOnly.source, 'legacy-compatibility');
  assert.strictEqual(legacyOnly.canonicalLegacyEquivalent, null);
  assert.deepStrictEqual(legacyOnly.expectedRelocations, [historicalCall]);
  const relocationPrecedence = { changedCanonical: true, equalCanonical: true,
    noLegacyCanonical: true, emptyCanonical: true, legacyOnly: true };
  const rejectedContractMutations = [
    expectRejection('missing strict contract', () => selectRelocationContract('fixture_target', null, null, false)),
    expectRejection('malformed legacy with explicit canonical', () => selectRelocationContract(
      'fixture_target', canonicalFixture(currentRelocations),
      { expectedRelocations: [{ ...historicalCall, offset: '0x00000001' }] },
    )),
    ...[
      ['duplicate', [historicalCall, historicalCall]],
      ['unaligned offset', [{ ...historicalCall, offset: '0x00000001' }]],
      ['unsupported type', [{ ...historicalCall, type: 'R_MIPS_32' }]],
      ['malformed symbol', [{ ...historicalCall, symbol: 'not a symbol' }]],
      ['ancillary section', [{ ...historicalCall, section: '.rel.pdr' }]],
      ['unordered', [...currentRelocations].reverse()],
      ['absent relocation array', undefined],
    ].map(([label, records]) => expectRejection(`canonical ${label}`, () => canonicalFixture(records))),
  ];

  let retiredPdrRelocations = 0;
  let loadRelevantRelocations = 0;
  for (const target of active.targets) {
    if (target.expectedRelocations.some((record) => record.section === '.rel.pdr')) {
      throw new Error(`active load-relevant relocation contract contains .pdr: ${target.symbol}`);
    }
    if (!target.legacyAncillaryRelocations.every((record) => record.section === '.rel.pdr')) {
      throw new Error(`retired ancillary relocation census drift: ${target.symbol}`);
    }
    loadRelevantRelocations += target.expectedRelocations.length;
    retiredPdrRelocations += target.legacyAncillaryRelocations.length;
    if (target.relocationContractSource === 'compilation-group') {
      const groupSupport = require('../tools/lib/compilation_groups');
      const group = target.compilationGroup;
      const members = groupSupport.members(active, target);
      if (!group || members.length !== group.members.length
          || members.some((member, index) => !member || member.source !== group.source
            || member.symbol !== group.members[index].symbol || member.groupMemberIndex !== index
            || member.rowIndex !== group.members[index].ownerRowIndex
            || member.compilationGroup !== group)) {
        throw new Error(`compilation-group relocation binding drift: ${target.symbol}`);
      }
      const owner = group.owners[target.groupMemberIndex];
      const relevant = group.relocations.filter(rel => rel.offset >= owner.groupOffset && rel.offset < owner.groupOffset + owner.bytes);
      const types = { 4: 'R_MIPS_26', 5: 'R_MIPS_HI16', 6: 'R_MIPS_LO16' };
      if (relevant.length !== target.expectedRelocations.length || relevant.some((rel, i) => {
        const actual = target.expectedRelocations[i];
        return Number(actual.offset) !== rel.offset - owner.groupOffset || actual.groupOffset !== rel.offset
          || actual.type !== types[rel.type] || actual.symbol !== rel.symbol || actual.symbolValue !== rel.symbolValue
          || actual.symbolSection !== rel.symbolSection || actual.word !== rel.word || actual.section !== '.rel.text';
      })) throw new Error(`group-relative relocation evidence drift: ${target.symbol}`);
    } else if (!['canonical', 'legacy-compatibility'].includes(target.relocationContractSource)) {
      throw new Error(`unreviewed relocation contract entered strict model: ${target.symbol}`);
    }
  }
  const memcpy = active.targets.find((target) => target.symbol === 'memcpy_bytewise');
  const func135a0 = active.targets.find((target) => target.symbol === 'func_000135a0');
  const func135a0Compatibility = active.compatibility.find((target) => target.symbol === 'func_000135a0');
  if (!memcpy || memcpy.relocationContractSource !== 'canonical' || memcpy.expectedRelocations.length !== 0
      || !func135a0 || func135a0.relocationContractSource !== 'canonical' || func135a0.expectedRelocations.length !== 2
      || !func135a0Compatibility || func135a0Compatibility.legacyRecord !== false
      || !active.linkSymbols.__CartRomHandle || Object.keys(active.linkSymbols).length !== linkage.symbols.length) {
    throw new Error('canonical matching-C linkage migration drift');
  }
  // Retired legacy alias controls: tracked ASM code exports & retired interior target labels
  const legacyAsmModel = {
    rows: [
      { index: 443, ownerKind: 'tracked-assembly-part', primaryClass: 'code', part: { hasOwnerLabel: true, symbolByteOffset: 0 }, slices: [{ vramStart: 0x8008B820 }] },
      { index: 444, ownerKind: 'tracked-assembly-part', primaryClass: 'data', part: { hasOwnerLabel: true, symbolByteOffset: 0 }, slices: [{ vramStart: 0x8008B900 }] },
    ],
  };
  const legacyOwnTarget = { symbol: 'func_0015DF10', rowIndex: 2780, vramStartNumber: 0x8020CDA0, bytes: 88, expectedRelocations: [] };
  validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_000241f8', rowIndex: 565, linkSymbols: { func_0008B820: '0x8008B820' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [legacyOwnTarget],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  });
  validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_0015DF10', rowIndex: 2780, linkSymbols: { func_0020CDE4: '0x8020CDE4' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [legacyOwnTarget],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  });
  assert.throws(() => validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_000241f8', rowIndex: 565, linkSymbols: { func_0008B820: '0x8008B820' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [{ ...legacyOwnTarget, expectedRelocations: [{ symbol: 'func_0008B820' }] }],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  }), /canonical\/legacy link symbol mismatch: func_0008B820/);
  assert.throws(() => validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_000241f8', rowIndex: 565, linkSymbols: { data_alias: '0x8008B900' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [legacyOwnTarget],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  }), /canonical\/legacy link symbol mismatch: data_alias/);
  assert.throws(() => validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_0015DF10', rowIndex: 2780, linkSymbols: { func_0020CE00: '0x8020CE00' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [legacyOwnTarget],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  }), /canonical\/legacy link symbol mismatch: func_0020CE00/);
  assert.throws(() => validateLegacyLinkSymbols({
    legacyTargets: [{ symbol: 'func_0015DF10', rowIndex: 2781, linkSymbols: { func_0020CDE4: '0x8020CDE4' } }],
    reviewedLinkage: { linkSymbols: {}, units: new Map() },
    targets: [legacyOwnTarget],
    boundTranslationUnits: [],
    model: legacyAsmModel,
  }), /canonical\/legacy link symbol mismatch: func_0020CDE4/);
  for (const record of active.compatibility) {
    if (!record.comparisons.every((comparison) => comparison.equivalent)) {
      throw new Error(`legacy structural contract mismatch: ${record.symbol}`);
    }
    if (record.relocationContractSource === 'legacy-compatibility'
        && record.relocationComparison !== 'legacy-load-relevant-contract-retained') {
      throw new Error(`relocation retirement status drift: ${record.symbol}`);
    }
    if (record.relocationContractSource === 'canonical'
        && record.relocationComparison !== 'canonical-reviewed-contract') {
      throw new Error(`canonical relocation status drift: ${record.symbol}`);
    }
  }

  // Compact schemaVersion 5 linkage format round-trip and fail-closed controls
  const linkageFormat = require('../tools/lib/linkage_format');
  const emptySymRels = [
    { offset: '0x000001E8', type: 'R_MIPS_HI16', symbol: '', section: '.rel.text' },
    { offset: '0x000001EC', type: 'R_MIPS_LO16', symbol: '', section: '.rel.text' },
    { offset: '0x000001F4', type: 'R_MIPS_26', symbol: 'func_000135a0', section: '.rel.text' },
    { offset: '0x000001FC', type: 'R_MIPS_26', symbol: 'func_000135a0', section: '.rel.text' },
  ];
  const encodedEmpty = linkageFormat.encodeRelocations(emptySymRels, '.rel.text');
  assert.strictEqual(encodedEmpty, '1e8:H: 1ec:L:= 1f4:26:func_000135a0 1fc:26:=');
  assert.deepStrictEqual(linkageFormat.decodeRelocations(encodedEmpty, '.rel.text'), emptySymRels);
  assert.strictEqual(linkageFormat.encodeRelocations([], '.rel.text'), '');
  assert.deepStrictEqual(linkageFormat.decodeRelocations('', '.rel.text'), []);
  const auxRelsSample = [
    { offset: '0x00000000', type: 'R_MIPS_32', symbol: '.text', addend: '0x00000058', section: '.rel.rodata' },
    { offset: '0x00000004', type: 'R_MIPS_32', symbol: '.text', addend: '0x00000184', section: '.rel.rodata' },
  ];
  const encodedAux = linkageFormat.encodeRelocations(auxRelsSample, '.rel.rodata');
  assert.strictEqual(encodedAux, '0:32:.text@58 4:32:=@184');
  assert.deepStrictEqual(linkageFormat.decodeRelocations(encodedAux, '.rel.rodata'), auxRelsSample);
  for (const bad of ['0:26:=', ' 0:26:.text', '0:26:.text ', '0:26:.text  4:26:=', '00:26:.text', '0:BAD:.text', '0:constructor:x', '0:toString:x', '0:__proto__:x', '0:26', '0:26:.text@1@2', '0:26:.text/a/b']) {
    assert.throws(() => linkageFormat.decodeRelocations(bad, '.rel.text', 'bad compact'), /compact|token|whitespace|repeat|type|separator|offset/i);
  }
  assert.throws(() => linkageFormat.encodeRelocations([{ offset: '0x00000000', type: 'constructor', symbol: 'x', section: '.rel.text' }]), /unsupported type/i);
  assert.throws(() => normalizeRelocationRecords('0:26:.text', 'func_000135a0', 'non-schema5 text'), /is not an array/);
  assert.throws(() => normalizeAuxiliaryRelocationRecords('0:32:.text@58', 'non-schema5 aux'), /is not an array/);
  assert.throws(() => validateLinkageConfig({
    schemaVersion: 5, profile: active.minimalConfig.profile, symbols: [],
    targets: [{ symbol: 'func_000135a0', expectedRelocations: [] }],
  }, active.minimalConfig.profile), /compact string under schemaVersion 5/);
  assert.throws(() => validateLinkageConfig({
    schemaVersion: 4, profile: active.minimalConfig.profile, symbols: [],
    targets: [{ symbol: 'func_000135a0', expectedRelocations: '' }],
  }, active.minimalConfig.profile), /array under schemaVersion 4/);

  // Multi-slice non-executable overlay data owner checks (row 2700 dataRowCut slices & row 2113 .s0) + fail-closed controls
  const r2700Members = active.targets.filter((t) => t.auxiliarySections.some((a) => a.ownerRowIndex === 2700));
  const r2113Members = active.targets.filter((t) => t.auxiliarySections.some((a) => a.outputSection === '.ob64.r2113.s0'));
  assert.strictEqual(r2700Members.length, 6, 'row 2700 must have 6 switch-table contributors');
  assert.deepStrictEqual(
    [...new Set(r2700Members.map((t) => t.auxiliarySections[0].outputSection))].sort(),
    ['.ob64.r2700.s11', '.ob64.r2700.s7', '.ob64.r2700.s9'],
  );
  assert.strictEqual(r2113Members.length, 3, 'row 2113 .s0 must have 3 switch-table contributors');
  assert.strictEqual(new Set(r2113Members.map((t) => t.chunkIndex)).size, 2, 'row 2113 contributors must span chunks 14 and 15');
  assert.ok(r2700Members.every((t) => t.auxiliarySections[0].ownerSymbolInSlice === true && /^__ob64_row_2700_slice_\d+$/.test(t.auxiliarySections[0].ownerSymbol)));
  assert.ok(r2113Members.every((t) => t.auxiliarySections[0].ownerSymbolInSlice === true && t.auxiliarySections[0].ownerSymbolVram === 0x801AD134));
  const t2700First = r2700Members.find((t) => t.symbol === 'func_00145290');
  const raw2700First = structuredClone(active.linkageConfig.targets.find((t) => t.symbol === 'func_00145290').auxiliarySections[0]);
  raw2700First.preservedPrefix = {
    inputSection: '.ob64.r2700.s7.prefix',
    sectionType: 'SHT_PROGBITS',
    sectionFlags: ['SHF_ALLOC'],
    alignment: 1,
    romStart: '0x0014EA68',
    romEndExclusive: '0x0014EA70',
    vramStart: '0x801FD888',
    vramEndExclusive: '0x801FD890',
    bytes: 8,
    expectedSha256: sha256Buffer(baserom.subarray(0x0014EA68, 0x0014EA70)),
    ownerOriginalAssembly: 'asm/original/rev0/lib/data_0014DE88.s',
    ownerOriginalAssemblySha256: active.model.rows[2700].part.sha256,
  };
  assert.throws(() => resolveAuxiliarySectionContracts(active.model, baserom, t2700First,
    normalizeAuxiliarySectionContracts([raw2700First], t2700First.symbol, 'spill prefix into sibling s6')), /baserom range|malformed|slice|prefix/i);
  const t2113Last = r2113Members.find((t) => t.symbol === 'func_000f44b4');
  const raw2113Last = structuredClone(active.linkageConfig.targets.find((t) => t.symbol === 'func_000f44b4').auxiliarySections[0]);
  raw2113Last.preservedTail.romEndExclusive = '0x000F9FF8';
  raw2113Last.preservedTail.vramEndExclusive = '0x801AD298';
  raw2113Last.preservedTail.bytes += 8;
  raw2113Last.preservedTail.expectedSha256 = sha256Buffer(baserom.subarray(0x000F9FD8, 0x000F9FF8));
  assert.throws(() => resolveAuxiliarySectionContracts(active.model, baserom, t2113Last,
    normalizeAuxiliarySectionContracts([raw2113Last], t2113Last.symbol, 'spill tail into sibling s1')), /baserom range|malformed/i);
  const execSiblingModel = structuredClone(active.model);
  execSiblingModel.rows[2700].slices[0].executable = true;
  assert.throws(() => validateAuxiliaryOwnerGroups(r2700Members, execSiblingModel), /identity or placement drift/);
  const forgedSymbolInSlice = structuredClone(r2700Members);
  forgedSymbolInSlice[0].auxiliarySections[0].ownerSymbolInSlice = false;
  assert.throws(() => validateAuxiliaryOwnerGroups(forgedSymbolInSlice, active.model), /identity or placement drift/);
  const nonOverlayMulti = structuredClone(active.model);
  nonOverlayMulti.rows[2700].slices[7].placementKind = 'non-descriptor-load-slab';
  nonOverlayMulti.rows[2700].slices[7].overlayDescriptorId = null;
  nonOverlayMulti.rows[2700].slices[7].overlaySection = null;
  assert.throws(() => validateAuxiliaryOwnerGroups(r2700Members, nonOverlayMulti), /identity or placement drift/);

  const retiredPaths = [
    path.join(ROOT, 'config', 'compiler-assembly-dialect.json'),
    path.join(ROOT, 'tools', 'lib', 'compiler_assembly_dialect.js'),
  ];
  if (retiredPaths.some((file) => fs.existsSync(file))) throw new Error('retired compiler-assembly adapter remains active');
  const minimalText = fs.readFileSync(CONFIG_PATH, 'utf8');
  if (/compilerAssemblyDialect|compiler[-_ ]assembly[-_ ]dialect/i.test(minimalText)) {
    throw new Error('active target configuration still references the retired adapter');
  }

  const report = {
    schemaVersion: 3,
    status: 'pass',
    activeConfig: { path: path.relative(ROOT, CONFIG_PATH).replace(/\\/g, '/'), sha256: sha256File(CONFIG_PATH) },
    linkageContract: { path: path.relative(ROOT, LINKAGE_CONFIG_PATH).replace(/\\/g, '/'), sha256: sha256File(LINKAGE_CONFIG_PATH) },
    multiOwnerContract: { path: path.relative(ROOT, MULTI_OWNER_CONFIG_PATH).replace(/\\/g, '/'), sha256: sha256File(MULTI_OWNER_CONFIG_PATH) },
    legacyContract: { path: path.relative(ROOT, LEGACY_CONFIG_PATH).replace(/\\/g, '/'), sha256: sha256File(LEGACY_CONFIG_PATH) },
    targetCount: active.targets.length,
    toolchain: active.toolchain.identity,
    rejectedToolchainMutations,
    rejectedLinkageMutations,
    rejectedCompilerTextMutations,
    rejectedFunctionPaddingMutations,
    rejectedMultiOwnerMutations,
    rejectedAuxiliaryMutations,
    rejectedLoadSlabAuxiliaryMutations,
    rejectedSharedAuxiliaryMutations,
    rejectedSharedPlacementMutations,
    rejectedRepeatedOccurrenceMutations,
    rejectedPaddingMutations,
    rejectedSourceObjectPrefixMutations,
    rejectedActiveLinkSymbolShadows,
    rejectedContractMutations,
    relocationPrecedence,
    rowSymbolSourceReuse,
    structuralFieldsEquivalent: true,
    sharedLinkSymbols: Object.keys(active.linkSymbols).length,
    loadRelevantRelocations,
    retiredPdrRelocations,
    compilerAssemblyAdapterRetired: true,
    compatibility: active.compatibility,
  };
  const evidenceRoot = path.join(ROOT, 'build/tests/active-targets');
  fs.mkdirSync(evidenceRoot, { recursive: true });
  const reportFile = path.join(fs.mkdtempSync(path.join(evidenceRoot, 'run-')), 'active-targets.json');
  writeJson(reportFile, report);
  console.log(JSON.stringify({ status: 'pass', targets: active.targets.length, report: reportFile }, null, 2));
}

main();
