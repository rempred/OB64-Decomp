'use strict';

const fs = require('fs');
const path = require('path');
const textContract = require('../text_contract');
const atomic = require('../atomic_owner_union');
const {
  ROOT,
  elfSectionBytes,
  fail,
  hex,
  parseElf32BigEndian,
  sha256Buffer,
} = require('../phase7_conventional');
const { splitRelocatableTextSection, validateCompilerFunctionPartition } = require('../elf_text_split');
const { getElfIndex, sameJson, targetTextOwners } = require('./common');
const { relocationRecords } = require('./relocations');

function edgeInterfaceSymbols(phase8) {
  return [...new Set([...Object.keys(phase8.linkSymbols || {}), ...phase8.targets.flatMap(target =>
    [...(target.expectedRelocations || []).map(r=>r.symbol), ...(target.auxiliarySections || []).flatMap(a=>(a.expectedRelocations || []).map(r=>r.symbol))])])];
}

function physicalInterface(target) { return require('../logical_functions').physicalInterface(target); }

function multiOwnerPhysicalInterface(target) { return require('../logical_functions').multiOwnerPhysicalInterface(target); }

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
  const parse = require('../phase7_conventional').parseElf32BigEndian;
  const native = parse(buffer), owners = targetTextOwners(target);
  const source = native.sections.filter(s => s.name === target.sectionName);
  const functions = native.symbols.filter(s => s.symbolType === 2 && s.sectionIndex !== 0);
  const expectedFunctions = target.compilerTextFunctions;
  if (source.length !== 1 || source[0].size !== descriptor.logicalBytes || source[0].type !== 1
      || source[0].flags !== 6 || source[0].address !== 0 || functions.length !== expectedFunctions.length
      || native.symbols.some(s => owners.some(owner => owner.symbol === s.name))) {
    fail('multi-owner physical interface raw compiler census');
  }
  for (const expected of expectedFunctions) {
    const matches = functions.filter(s => s.name === expected.symbol);
    const expectedBinding = expected.binding === 'GLOBAL' ? 1 : 0;
    if (matches.length !== 1 || matches[0].value !== expected.offsetNumber || matches[0].size !== expected.bytes
        || matches[0].binding !== expectedBinding || matches[0].visibility !== 0
        || matches[0].sectionIndex !== source[0].index) {
      fail('multi-owner physical interface raw compiler census');
    }
  }
  const primaryBytes = primaryCompilerFunctionBytes(target);
  // This is a compiler partition, not a replacement of accepted owner identity.
  const split = splitRelocatableTextSection(buffer, target.sectionName, owners.map((owner, i) => ({
    sectionName: owner.sectionName, bytes: owner.bytes, symbol: i === 0 ? target.symbol : owner.symbol,
    symbolSize: i === 0 ? primaryBytes : 0,
  })), expectedFunctions.length > 1 ? expectedFunctions : null);
  const intermediate = parse(split.buffer);
  const sections = owners.map(owner => intermediate.sections.find(s => s.name === owner.sectionName));
  const splitFunctions = intermediate.symbols.filter(s => sections.some(section => section.index === s.sectionIndex) && s.symbolType === 2);
  if (splitFunctions.length !== expectedFunctions.length + owners.length - 1
      || intermediate.symbols.some(s => s.name === descriptor.symbol)) {
    fail('multi-owner physical interface split census');
  }
  for (const [i, owner] of owners.entries()) {
    if (i === 0) continue;
    const matches = splitFunctions.filter(s => s.name === owner.symbol);
    if (matches.length !== 1 || matches[0].sectionIndex !== sections[i].index || matches[0].value !== 0
        || matches[0].size !== 0 || matches[0].binding !== 1
        || matches[0].visibility !== 0) fail('multi-owner physical interface split symbol drift');
  }
  for (const expected of expectedFunctions) {
    const ownerIndex = owners.findIndex(o => expected.offsetNumber >= o.logicalOffset && expected.offsetNumber < o.logicalEnd);
    const matches = splitFunctions.filter(s => s.name === expected.symbol);
    const expectedBinding = expected.binding === 'GLOBAL' ? 1 : 0;
    if (ownerIndex < 0 || matches.length !== 1 || matches[0].sectionIndex !== sections[ownerIndex].index
        || matches[0].value !== expected.offsetNumber - owners[ownerIndex].logicalOffset
        || matches[0].size !== expected.bytes || matches[0].binding !== expectedBinding
        || matches[0].visibility !== 0) fail('multi-owner physical interface split symbol drift');
  }
  const beforeRelocations = relocationRecords(intermediate, target);
  if (!sameJson(beforeRelocations, target.expectedRelocations)) fail('multi-owner physical interface relocation contract drift');
  const appended = require('../elf_text_split').appendPhysicalInterface(split.buffer, {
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
  const elf=require('../phase7_conventional').parseElf32BigEndian(buffer),section=elf.sections.find(s=>s.name===target.sectionName);
  verifyCompilerTextFunctions(elf,target,section,false,true);
  const result=require('../elf_text_split').appendPhysicalInterface(buffer,d);
  verifyPhysicalInterface(require('../phase7_conventional').parseElf32BigEndian(result.buffer),target);
  return result;
}

function edgePadding(target) {
  return require('../logical_functions').isEdgePaddingTarget(target)
    ? require('../phase7_conventional').retainedPaddingSlices(target.row)
    : null;
}

function sliceCustody(allTargets = null) {
  const textBySection = new Map();
  const auxBySection = new Map();
  const dataBySection = new Map();
  for (const candidate of (Array.isArray(allTargets) ? allTargets : [])) {
    for (const owner of targetTextOwners(candidate)) {
      textBySection.set(owner.sectionName, { target: candidate, owner });
    }
    for (const aux of (candidate.auxiliarySections || [])) {
      if (!auxBySection.has(aux.outputSection)) auxBySection.set(aux.outputSection, []);
      auxBySection.get(aux.outputSection).push({ target: candidate, auxiliary: aux });
    }
    if (candidate.translationUnit && candidate.tuMemberIndex === 0) {
      const tu = candidate.translationUnit;
      for (const owner of tu.rodataOwners || []) {
        dataBySection.set(owner.sectionName, { target: candidate, tu, kind: 'rodata', owner });
      }
      for (const owner of tu.dataOwners || []) {
        dataBySection.set(owner.sectionName, { target: candidate, tu, kind: 'data', owner });
      }
    }
  }
  return { textBySection, auxBySection, dataBySection };
}

// Authenticated literal fallback only: no relocation is silently removed with a cut.

function edgeFixedReferenceRecords(target,elf){
  const records=[],body=edgePadding(target)?.body;if(!body)return records;
  const expected=require('../logical_functions').fixedEntryInterfaces(target);
  if(expected.length){const parsed=parseElf32BigEndian(elf.buffer);if(!sameJson(parsed.header,elf.header)||!sameJson(parsed.sections,elf.sections)||!sameJson(parsed.symbols,elf.symbols))fail('fixed entry original native census drift');}
  for(const symbol of elf.symbols.filter(s=>elf.sections[s.sectionIndex]?.name===body.sectionName)){
    const binding=require('../logical_functions').fixedEntryInterface(target,symbol.name);if(!binding)continue;
    const section=elf.sections[symbol.sectionIndex];
    if(elf.symbols.filter(s=>s.name===symbol.name).length!==1||!section||section.name!==body.sectionName
      ||symbol.binding!==0||![0,1].includes(symbol.symbolType)||symbol.value!==0||symbol.size!==0||symbol.visibility!==0)fail('fixed entry original marker census');
    const source=fs.readFileSync(path.join(ROOT,binding.originalAssembly),'utf8'),original=require('../word_asm').assembleWordAsmText(source).bytes;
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
  const body=elf.sections.filter(s=>s.name===edge.body.sectionName);
  if(body.length!==1||body[0].size!==edge.body.bytes)fail('retained padding fallback section census');
  for (const retainedSlice of edge.retainedSlices) {
    const kept = elf.sections.filter(s => s.name === retainedSlice.sectionName);
    if (kept.length !== 1 || kept[0].size !== retainedSlice.bytes) fail('retained padding fallback section census');
  }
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

function verifyEdgePhysicalOwner(target, fallback, pruned, cObject, linked, baserom, interfaces = [], custody = null) {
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
    const siblingC = slice.retainedPaddingId && custody?.textBySection?.get(slice.sectionName);
    if (siblingC) {
      if (siblingC.target === target || pruned.sections.some(s => s.name === slice.sectionName)
          || cObject.sections.some(s => s.name === slice.sectionName)) {
        fail('retained padding sibling C slice mixed custody');
      }
      if (pruned.sections.some(s => [4, 9].includes(s.type) && s.size)) fail('retained padding pruned relocations');
    } else {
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
    }
    chunks.push(result);
  }
  const expected=baserom.subarray(target.row.romStart,target.row.romEndExclusive), bytes=Buffer.concat(chunks);
  if(!bytes.equals(expected)||bytes.length!==target.row.bytes)fail('retained padding full owner union');
  const localPhysical = Boolean(target.isLocalFunction && target.row.part.name === target.symbol);
  const physical=linked.symbols.filter(s=>s.name===target.row.part.name&&s.sectionIndex!==0
    && (!localPhysical || linked.sections[s.sectionIndex]?.name===target.sectionName));
  const physicalAddress=target.row.slices[0].vramStart+target.row.part.symbolByteOffset;
  const expectedBinding = localPhysical ? 0 : 1;
  if(physical.length!==1||physical[0].value!==physicalAddress||physical[0].binding!==expectedBinding||physical[0].symbolType!==2||physical[0].visibility!==0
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

function targetRetainedAssemblySlices(target, allTargets = null) {
  const resolvedTargets = allTargets || require('../active_targets').activeTargetsForModel(target?.model);
  const custody = resolvedTargets ? sliceCustody(resolvedTargets) : null;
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
    const edge = edgePadding(target);
    for (const slice of row.slices) {
      if (replacedSections.has(slice.sectionName)) continue;
      if (custody && (custody.textBySection.has(slice.sectionName) || custody.auxBySection.has(slice.sectionName))) continue;
      if (!edge && target.multiOwner && row.retainedPadding && slice.retainedPaddingId) {
        // Retained zero-padding slices belong to the row's edge-padding producer, not a successor multi-owner tail target.
        continue;
      }
      const isEdgeRetained = Boolean(edge && edge.retainedSlices.some((s) => s.sectionName === slice.sectionName));
      if ((slice.executable !== false && !isEdgeRetained) || !Number.isInteger(slice.bytes) || slice.bytes <= 0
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
    const allowReviewed = require('../logical_functions').isAuthenticatedComposedReviewedPartition(functions);
    validateCompilerFunctionPartition(
      functions,
      target.bytes,
      target.symbol,
      allowReviewed,
      target.translationUnit && target.isLocalFunction ? 'LOCAL' : 'GLOBAL',
    );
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

module.exports = {
  edgeInterfaceSymbols,
  physicalInterface,
  multiOwnerPhysicalInterface,
  verifyMultiOwnerPhysicalInterface,
  projectMultiOwnerPhysicalInterface,
  verifyPhysicalInterface,
  projectPhysicalInterface,
  edgePadding,
  sliceCustody,
  edgeFixedReferenceRecords,
  verifyEdgeFallback,
  verifyEdgePhysicalOwner,
  targetRetainedAssemblySlices,
  primaryCompilerFunctionBytes,
  expectedCompilerTextFunctionEvidence,
  verifyCompilerTextFunctions,
  compareLinkedTargetBytes,
};
