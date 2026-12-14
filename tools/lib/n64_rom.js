'use strict';

// Shared N64 ROM and OB64 overlay layout helpers used by shiftability
// verification, objdiff generation, and mod ROM linking.

const fs = require('fs');
const path = require('path');

const ROOT = path.resolve(__dirname, '..', '..');
const DEFAULT_OVERLAYS_CONFIG = path.join(ROOT, 'config', 'overlays', 'us_rev0.json');

const RDRAM_CEILING = 0x80400000;
const OVERLAY_TABLE_ROM_START = 0x000387C0;
const OVERLAY_DESCRIPTOR_STRIDE = 40;
const OVERLAY_DESCRIPTOR_COUNT = 19;
const ROM_CRC_START = 0x00001000;
const ROM_CRC_END = 0x00101000;
const CIC_6102_SEED = 0xF8CA4DDC >>> 0;
// Verified trailing 0xFF cartridge padding (row 7241: 0x0275DD40..0x02800000).
const RETAIL_ROM_TAIL_PAD_START = 0x0275DD40;

const STAGE_MAP_CO_RESIDENT = Object.freeze(['ovl_02', 'ovl_03', 'ovl_07', 'ovl_08', 'ovl_09']);

// Directed runtime co-resident partner table for non-overlapping disassembly and
// link namespaces (callers list their co-resident callees so a shared callee like
// ovl_10 or ovl_18 does not merge two mutually exclusive VRAM-sharing callers into
// a single link namespace). Shared by check_shiftable, generate_objdiff, and build_mod.
const CO_RESIDENT_SCOPES = Object.freeze({
  ovl_02: ['ovl_03', 'ovl_06', 'ovl_07', 'ovl_08', 'ovl_09'],
  ovl_03: ['ovl_02', 'ovl_06', 'ovl_07', 'ovl_08', 'ovl_09', 'ovl_18', 'ovl18-table-loader-001c3300'],
  ovl_04: ['ovl_02', 'ovl_10', 'ovl_16'],
  ovl_06: ['ovl_02', 'ovl_03'],
  ovl_07: ['ovl_02', 'ovl_03', 'ovl_08', 'ovl_09'],
  ovl_08: ['ovl_02', 'ovl_03', 'ovl_07', 'ovl_09'],
  ovl_09: ['ovl_02', 'ovl_03', 'ovl_07', 'ovl_08', 'ovl18-table-loader-001c3300'],
  ovl_10: ['ovl_12'],
  ovl_11: ['ovl_10', 'ovl_12', 'ovl_13'],
  ovl_12: ['ovl_10', 'ovl_11', 'ovl_13'],
  ovl_13: ['ovl_10', 'ovl_11', 'ovl_12'],
  ovl_14: [
    'ovl_10',
    'ovl_12',
    'resource-loader-00213b10',
    'resource-dispatcher-00286bd0',
    'loader-dma-0029a4c0',
    'resource-dispatcher-002a8d20',
    'resource-dispatcher-002ae3c0',
  ],
  ovl_16: ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_12', 'resource-loader-00213b10'],
  ovl_17: ['ovl_18', 'ovl18-table-loader-001c3300'],
  ovl_18: ['ovl18-table-loader-001c3300', 'ovl18-table-loader-001c9050'],
  'cold-boot-loader-00071280': ['ovl_01'],
  'cold-boot-loader-00079730': ['ovl_01'],
  'loader-dma-00087200': ['ovl_01', 'ovl_18', 'ovl18-table-loader-001c9050'],
  'ovl18-table-loader-001c3300': ['ovl_03', 'ovl_07', 'ovl_08', 'ovl_09', 'ovl_17', 'ovl_18'],
  'ovl18-table-loader-001c9050': ['ovl_17', 'ovl_18'],
  'resource-loader-00213b10': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14', 'resource-loader-0022a280'],
  'resource-loader-0022a280': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14', 'resource-loader-00213b10'],
  'cold-boot-loader-0023a3a0': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14'],
  'cold-boot-loader-0023b220': ['ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'resource-loader-00213b10'],
  'cold-boot-loader-002447a0': ['ovl_10', 'ovl_11', 'ovl_12', 'ovl_13'],
  'loader-dma-0029a4c0': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14', 'resource-dispatcher-002a8d20', 'resource-dispatcher-002ae3c0'],
  'resource-dispatcher-00286bd0': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14'],
  'resource-dispatcher-002a8d20': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14', 'loader-dma-0029a4c0'],
  'resource-dispatcher-002ae3c0': ['ovl_02', 'ovl_04', 'ovl_10', 'ovl_11', 'ovl_12', 'ovl_13', 'ovl_14', 'loader-dma-0029a4c0'],
});

function coResidentScopeKeysFor(scopeKey) {
  if (CO_RESIDENT_SCOPES[scopeKey]) return CO_RESIDENT_SCOPES[scopeKey];
  if (scopeKey.startsWith('scenario-loader-')) return STAGE_MAP_CO_RESIDENT;
  return [];
}

function coResidentScopesFor(scope) {
  const key = scope.replace(/^slab:/, '');
  return coResidentScopeKeysFor(key).map((name) => (name.startsWith('ovl_') ? name : `slab:${name}`));
}

// Return every scope that is either a direct co-resident partner of `scope` or
// lists `scope` as a co-resident partner (reverse callers, including all
// scenario-loader-* slabs when a stage-map overlay moves). Used by build_mod.js
// to pull in every caller that must re-link when `scope` shifts.
function dependentScopesFor(scope, allScopeNames) {
  const deps = new Set(coResidentScopesFor(scope));
  for (const other of allScopeNames) {
    if (other === scope) continue;
    if (coResidentScopesFor(other).includes(scope)) deps.add(other);
  }
  return [...deps];
}

function alignUp(value, alignment) {
  const mask = alignment - 1;
  return ((value + mask) & ~mask) >>> 0;
}

function computeCic6102Crc(romBuffer) {
  if (!Buffer.isBuffer(romBuffer) || romBuffer.length < ROM_CRC_END) {
    throw new Error(`ROM buffer must be at least ${ROM_CRC_END} bytes for CIC-6102 CRC`);
  }
  let t1 = CIC_6102_SEED;
  let t2 = CIC_6102_SEED;
  let t3 = CIC_6102_SEED;
  let t4 = CIC_6102_SEED;
  let t5 = CIC_6102_SEED;
  let t6 = CIC_6102_SEED;
  for (let i = ROM_CRC_START; i < ROM_CRC_END; i += 4) {
    const d = romBuffer.readUInt32BE(i);
    if (((t6 + d) >>> 0) < t6) t4 = (t4 + 1) >>> 0;
    t6 = (t6 + d) >>> 0;
    t3 = (t3 ^ d) >>> 0;
    const shift = d & 0x1F;
    const r = shift === 0 ? d : (((d << shift) | (d >>> (32 - shift))) >>> 0);
    t5 = (t5 + r) >>> 0;
    if (t2 > d) {
      t2 = (t2 ^ r) >>> 0;
    } else {
      t2 = (t2 ^ t6 ^ d) >>> 0;
    }
    t1 = (t1 + (t5 ^ d)) >>> 0;
  }
  return {
    crc1: (t6 ^ t4 ^ t3) >>> 0,
    crc2: (t5 ^ t2 ^ t1) >>> 0,
  };
}

function patchCic6102Crc(romBuffer) {
  const { crc1, crc2 } = computeCic6102Crc(romBuffer);
  romBuffer.writeUInt32BE(crc1, 0x10);
  romBuffer.writeUInt32BE(crc2, 0x14);
  return { crc1, crc2 };
}

function readOverlayDescriptor(romBuffer, id) {
  if (!Number.isInteger(id) || id < 0 || id >= OVERLAY_DESCRIPTOR_COUNT) {
    throw new Error(`Overlay descriptor id out of range: ${id}`);
  }
  const off = OVERLAY_TABLE_ROM_START + id * OVERLAY_DESCRIPTOR_STRIDE;
  return {
    id,
    vramStart: romBuffer.readUInt32BE(off + 0x00),
    vramEnd: romBuffer.readUInt32BE(off + 0x04),
    romStart: romBuffer.readUInt32BE(off + 0x08),
    romEnd: romBuffer.readUInt32BE(off + 0x0C),
    bssStart: romBuffer.readUInt32BE(off + 0x10),
    bssEnd: romBuffer.readUInt32BE(off + 0x14),
    textStart: romBuffer.readUInt32BE(off + 0x18),
    textEnd: romBuffer.readUInt32BE(off + 0x1C),
    dataRodataStart: romBuffer.readUInt32BE(off + 0x20),
    dataRodataEnd: romBuffer.readUInt32BE(off + 0x24),
  };
}

function writeOverlayDescriptor(romBuffer, id, fields) {
  if (!Number.isInteger(id) || id < 0 || id >= OVERLAY_DESCRIPTOR_COUNT) {
    throw new Error(`Overlay descriptor id out of range: ${id}`);
  }
  const off = OVERLAY_TABLE_ROM_START + id * OVERLAY_DESCRIPTOR_STRIDE;
  const words = [
    fields.vramStart,
    fields.vramEnd,
    fields.romStart,
    fields.romEnd,
    fields.bssStart,
    fields.bssEnd,
    fields.textStart,
    fields.textEnd,
    fields.dataRodataStart,
    fields.dataRodataEnd,
  ];
  for (let i = 0; i < words.length; i += 1) {
    if (!Number.isInteger(words[i]) || words[i] < 0 || words[i] > 0xFFFFFFFF) {
      throw new Error(`Invalid overlay ${id} descriptor word[${i}]: ${words[i]}`);
    }
    romBuffer.writeUInt32BE(words[i] >>> 0, off + i * 4);
  }
}

function loadOverlayGroups(configPath = DEFAULT_OVERLAYS_CONFIG) {
  const cfg = JSON.parse(fs.readFileSync(configPath, 'utf8'));
  return (cfg.groups || []).map((g) => ({
    physicalGroupId: g.physicalGroupId,
    memberIds: [...g.memberIds],
  }));
}

// Return predecessor overlay IDs for each overlay across all physical groups,
// considering only pairs that were strictly disjoint in retail VRAM.
function buildOverlayPredecessors(overlayById, groups) {
  const preds = new Map();
  for (const id of overlayById.keys()) preds.set(id, new Set());
  for (const group of groups) {
    const members = group.memberIds.filter((id) => overlayById.has(id));
    for (let i = 0; i < members.length; i += 1) {
      for (let j = i + 1; j < members.length; j += 1) {
        const a = overlayById.get(members[i]);
        const b = overlayById.get(members[j]);
        if (a.bss_end_exclusive <= b.text_start) {
          preds.get(b.descriptor_id).add(a.descriptor_id);
        } else if (b.bss_end_exclusive <= a.text_start) {
          preds.get(a.descriptor_id).add(b.descriptor_id);
        }
      }
    }
  }
  return preds;
}

// Verify zero pairwise VRAM overlap among all retail-disjoint overlay pairs
// that share any physical group, enforce reservation-ceiling disjointness for
// pairs whose retail descriptor vramEnd sat strictly below the successor (such
// as ovl_09 -> ovl_18 and ovl_10 -> ovl_11), and verify every overlay stays
// below RDRAM_CEILING.
function verifyOverlayGroupDisjointness(layoutById, overlayById, groups, retailDescVramEndById = null) {
  const checkedPairs = new Set();
  const overlaps = [];
  for (const group of groups) {
    const members = group.memberIds.filter((id) => overlayById.has(id) && layoutById.has(id));
    for (let i = 0; i < members.length; i += 1) {
      for (let j = i + 1; j < members.length; j += 1) {
        const idA = members[i];
        const idB = members[j];
        const retA = overlayById.get(idA);
        const retB = overlayById.get(idB);
        let loId = null;
        let hiId = null;
        if (retA.bss_end_exclusive <= retB.text_start) {
          loId = idA;
          hiId = idB;
        } else if (retB.bss_end_exclusive <= retA.text_start) {
          loId = idB;
          hiId = idA;
        } else {
          // Mutually exclusive slot-sharing pair in a union group.
          continue;
        }
        const pairKey = `${loId}:${hiId}`;
        checkedPairs.add(pairKey);
        const layLo = layoutById.get(loId);
        const layHi = layoutById.get(hiId);
        const retLoDescEnd = retailDescVramEndById?.get(loId);
        const retHiStart = overlayById.get(hiId).text_start;
        const enforceReservation = Number.isInteger(retLoDescEnd) && retLoDescEnd <= retHiStart;
        const effectiveLoEnd = enforceReservation && Number.isInteger(layLo.descriptorVramEnd)
          ? Math.max(layLo.vramEnd, layLo.descriptorVramEnd)
          : layLo.vramEnd;
        if (effectiveLoEnd > layHi.vramStart) {
          overlaps.push({
            physicalGroupId: group.physicalGroupId,
            lower: `ovl_${String(loId).padStart(2, '0')}`,
            higher: `ovl_${String(hiId).padStart(2, '0')}`,
            kind: layLo.vramEnd > layHi.vramStart ? 'bss' : 'reservation',
            lowerEnd: `0x${(effectiveLoEnd >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
            higherStart: `0x${(layHi.vramStart >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
            overlapBytes: effectiveLoEnd - layHi.vramStart,
          });
        }
      }
    }
  }
  const rdramOverflows = [];
  for (const [id, lay] of layoutById.entries()) {
    const ceilingEnd = Number.isInteger(lay.descriptorVramEnd)
      ? Math.max(lay.vramEnd, lay.descriptorVramEnd)
      : lay.vramEnd;
    if (ceilingEnd > RDRAM_CEILING) {
      rdramOverflows.push({
        overlay: `ovl_${String(id).padStart(2, '0')}`,
        vramEnd: `0x${(ceilingEnd >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
        overflowBytes: ceilingEnd - RDRAM_CEILING,
      });
    }
  }
  return {
    groupsChecked: groups.length,
    pairsChecked: checkedPairs.size,
    overlaps,
    rdramOverflows,
  };
}

// Build retail-disjoint co-resident predecessor map for all pairs involving at
// least one direct-DMA slab (overlay <-> slab and slab <-> slab).
function buildCoResidentSlabPredecessors(scopeRetail, allScopeNames) {
  const preds = new Map();
  for (const s of allScopeNames) preds.set(s, new Set());
  const seen = new Set();
  for (const a of allScopeNames) {
    const ra = scopeRetail.get(a);
    if (!ra || ra.hasAsmCode) continue;
    for (const b of coResidentScopesFor(a)) {
      const rb = scopeRetail.get(b);
      if (!rb || rb.hasAsmCode) continue;
      if (a.startsWith('ovl_') && b.startsWith('ovl_')) continue;
      const key = a < b ? `${a}|${b}` : `${b}|${a}`;
      if (seen.has(key)) continue;
      seen.add(key);
      if (ra.bssCeiling <= rb.vramStart) {
        preds.get(b).add(a);
      } else if (rb.bssCeiling <= ra.vramStart) {
        preds.get(a).add(b);
      }
    }
  }
  return preds;
}

// Verify zero pairwise VRAM overlap among all retail-disjoint co-resident pairs
// involving at least one direct-DMA slab (e.g. ovl_18 vs ovl18-table-loader-*,
// resource-loader-00213b10 vs 0022a280/0023b220, loader-dma-0029a4c0 vs 002a8d20).
function verifyCoResidentSlabDisjointness(layoutByScope, scopeRetail, allScopeNames) {
  const seen = new Set();
  const overlaps = [];
  for (const a of allScopeNames) {
    const ra = scopeRetail.get(a);
    const la = layoutByScope.get(a);
    if (!ra || !la || ra.hasAsmCode) continue;
    for (const b of coResidentScopesFor(a)) {
      const rb = scopeRetail.get(b);
      const lb = layoutByScope.get(b);
      if (!rb || !lb || rb.hasAsmCode) continue;
      if (a.startsWith('ovl_') && b.startsWith('ovl_')) continue;
      const key = a < b ? `${a}|${b}` : `${b}|${a}`;
      if (seen.has(key)) continue;
      seen.add(key);
      let lo = null;
      let hi = null;
      if (ra.bssCeiling <= rb.vramStart) {
        lo = a;
        hi = b;
      } else if (rb.bssCeiling <= ra.vramStart) {
        lo = b;
        hi = a;
      } else {
        continue;
      }
      const layLo = layoutByScope.get(lo);
      const layHi = layoutByScope.get(hi);
      if (layLo.vramEnd > layHi.vramStart) {
        overlaps.push({
          lower: lo,
          higher: hi,
          lowerEnd: `0x${(layLo.vramEnd >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
          higherStart: `0x${(layHi.vramStart >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
          overlapBytes: layLo.vramEnd - layHi.vramStart,
        });
      }
    }
  }
  return {
    pairsChecked: seen.size,
    overlaps,
  };
}

// GNU binutils 2.6 marks flagless `.section\t.rodata` emitted by KMC GCC 2.7.2
// with SHF_WRITE (0x1) instead of SHF_ALLOC (0x2) when no `.rdata` appears in
// the unit. Detect that exact quirk so callers can normalize it with objcopy.
function hasWritableUnallocatedRodata(elf) {
  const ro = elf.sections.find((s) => s.name === '.rodata');
  return Boolean(ro && ro.size > 0 && ro.flags === 0x1);
}

function resolveSliceScope(slice) {
  if (slice.overlayDescriptorId !== null) {
    return `ovl_${String(slice.overlayDescriptorId).padStart(2, '0')}`;
  }
  return `slab:${slice.loadSlabId || slice.placementKind}`;
}

function resolveTargetScopeFromTarget(target) {
  if (target.overlayDescriptorId !== null) {
    return `ovl_${String(target.overlayDescriptorId).padStart(2, '0')}`;
  }
  const sl = (target.row?.slices || []).find((s) => s.sectionName === target.sectionName) || target.row?.slices?.[0];
  return `slab:${sl?.loadSlabId || sl?.placementKind || 'unknown'}`;
}

// Compute unclaimed retail ASM data intervals per scope (data slices not owned
// by any C translation unit, target auxiliarySection, or group auxiliary range),
// plus retail ROM/VRAM/BSS extents for every scope.
function analyzeScopeRetailLayout(phase8, rep) {
  const rowByIdx = new Map(phase8.model.rows.map((r) => [r.index, r]));
  const claimedRom = [];
  for (const tu of phase8.translationUnits || []) {
    for (const o of [...(tu.rodataOwners || []), ...(tu.dataOwners || [])]) {
      if (Number.isInteger(o.romStartNumber) && Number.isInteger(o.romEndNumber)) {
        claimedRom.push([o.romStartNumber, o.romEndNumber]);
      } else {
        const row = rowByIdx.get(o.rowIndex);
        if (row) claimedRom.push([row.romStart, row.romEndExclusive]);
      }
    }
  }
  const linkCfg = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'matching-c-linkage.json'), 'utf8'));
  for (const t of linkCfg.targets || []) {
    for (const s of t.auxiliarySections || []) {
      const rs = Number(s.romStart);
      const re = Number(s.romEndExclusive);
      if (Number.isInteger(rs) && Number.isInteger(re) && re > rs) claimedRom.push([rs, re]);
    }
  }
  const grpCfg = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'matching-c-compilation-groups.json'), 'utf8'));
  for (const g of grpCfg.groups || []) {
    for (const s of g.auxiliary?.sections || []) {
      let rs = Number(s.romStart);
      let re = Number(s.romEndExclusive);
      if (g.auxiliary?.mixed) {
        rs -= g.auxiliary.mixed.tableOffset;
        re = rs + g.auxiliary.mixed.bytes;
      }
      if (Number.isInteger(rs) && Number.isInteger(re) && re > rs) claimedRom.push([rs, re]);
    }
  }

  function subtractClaimed(start, end) {
    const clipped = claimedRom
      .filter(([a, b]) => b > start && a < end)
      .map(([a, b]) => [Math.max(a, start), Math.min(b, end)])
      .sort((x, y) => x[0] - y[0]);
    const gaps = [];
    let cur = start;
    for (const [a, b] of clipped) {
      if (a > cur) gaps.push([cur, a]);
      if (b > cur) cur = b;
    }
    if (cur < end) gaps.push([cur, end]);
    return gaps;
  }

  const scopeRetail = new Map();
  const unclaimedByScope = new Map();
  const cCodeSections = new Set();
  for (const r of rep?.targetReplacements || []) {
    for (const o of r.owners || [{ sectionName: r.sectionName }]) cCodeSections.add(o.sectionName);
  }
  if (cCodeSections.size === 0) {
    for (const t of phase8.targets || []) {
      for (const o of t.textOwners || [{ sectionName: t.sectionName }]) cCodeSections.add(o.sectionName);
    }
  }

  for (const row of phase8.model.rows) {
    if (!['code', 'data'].includes(row.primaryClass)) continue;
    for (const sl of row.slices) {
      if (sl.overlayDescriptorId === null && !sl.loadSlabId && sl.placementKind !== 'early-boot-linear') continue;
      const scope = resolveSliceScope(sl);
      if (!scopeRetail.has(scope)) {
        scopeRetail.set(scope, {
          romStart: Infinity,
          romEnd: 0,
          vramStart: Infinity,
          vramEnd: 0,
          bssCeiling: 0,
          hasAsmCode: false,
        });
      }
      const meta = scopeRetail.get(scope);
      if (sl.romStart < meta.romStart) meta.romStart = sl.romStart;
      if (sl.romEndExclusive > meta.romEnd) meta.romEnd = sl.romEndExclusive;
      if (sl.vramStart < meta.vramStart) meta.vramStart = sl.vramStart;
      if (sl.vramEndExclusive > meta.vramEnd) meta.vramEnd = sl.vramEndExclusive;
      if (row.primaryClass === 'code' && !cCodeSections.has(sl.sectionName) && sl.bytes > 16) {
        meta.hasAsmCode = true;
      }
      if (row.primaryClass !== 'data') continue;
      const gaps = subtractClaimed(sl.romStart, sl.romEndExclusive);
      if (gaps.length > 0) {
        if (!unclaimedByScope.has(scope)) unclaimedByScope.set(scope, []);
        for (const [a, b] of gaps) {
          const delta = a - sl.romStart;
          unclaimedByScope.get(scope).push({
            rowIndex: row.index,
            romStart: a,
            romEnd: b,
            vramStart: (sl.vramStart + delta) >>> 0,
            vramEnd: (sl.vramStart + delta + (b - a)) >>> 0,
            bytes: b - a,
          });
        }
      }
    }
  }

  // Record known retail BSS extents per non-overlay slab from TU bssContracts.
  const targetBySource = new Map(phase8.targets.map((t) => [t.source, t]));
  for (const tu of phase8.translationUnits || []) {
    const t = targetBySource.get(tu.source);
    if (!t || t.overlayDescriptorId !== null || !tu.bssContract) continue;
    const scope = resolveTargetScopeFromTarget(t);
    const meta = scopeRetail.get(scope);
    if (!meta) continue;
    for (const s of tu.bssContract.commonSymbols || []) {
      const end = (s.vramNumber + (s.bytes || s.size || 4)) >>> 0;
      if (end > meta.bssCeiling) meta.bssCeiling = end;
    }
    if (Number.isInteger(tu.bssContract.staticBaseNumber) && Number.isInteger(tu.bssContract.staticBytes)) {
      const end = (tu.bssContract.staticBaseNumber + tu.bssContract.staticBytes) >>> 0;
      if (end > meta.bssCeiling) meta.bssCeiling = end;
    }
  }
  for (const ovl of phase8.model.overlays || []) {
    const scope = `ovl_${String(ovl.descriptor_id).padStart(2, '0')}`;
    const meta = scopeRetail.get(scope);
    if (meta && ovl.bss_end_exclusive > meta.bssCeiling) meta.bssCeiling = ovl.bss_end_exclusive;
  }
  for (const meta of scopeRetail.values()) {
    meta.bssCeiling = alignUp(Math.max(meta.vramEnd, meta.bssCeiling), 16);
  }
  return { scopeRetail, unclaimedByScope };
}

// Fail closed if an unclaimed ASM data slice embeds an aligned KSEG0 RAM pointer
// word pointing into any shifted scope's retail VRAM range.
function findUnrelocatedPointersInUnclaimedChunks(chunks, baserom, shiftedVramRanges) {
  const hits = [];
  for (const ch of chunks || []) {
    const startOff = (4 - (ch.vramStart & 3)) & 3;
    for (let off = startOff; off + 4 <= ch.bytes; off += 4) {
      const word = baserom.readUInt32BE(ch.romStart + off);
      if (word < 0x80070C00 || word >= 0x80300000) continue;
      for (const range of shiftedVramRanges) {
        if (word >= range.vramStart && word < range.vramEnd) {
          hits.push({
            rowIndex: ch.rowIndex,
            vram: `0x${((ch.vramStart + off) >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
            rom: `0x${((ch.romStart + off) >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
            value: `0x${(word >>> 0).toString(16).toUpperCase().padStart(8, '0')}`,
            targetScope: range.scope,
          });
          break;
        }
      }
    }
  }
  return hits;
}

module.exports = {
  RDRAM_CEILING,
  OVERLAY_TABLE_ROM_START,
  OVERLAY_DESCRIPTOR_STRIDE,
  OVERLAY_DESCRIPTOR_COUNT,
  RETAIL_ROM_TAIL_PAD_START,
  STAGE_MAP_CO_RESIDENT,
  CO_RESIDENT_SCOPES,
  coResidentScopeKeysFor,
  coResidentScopesFor,
  dependentScopesFor,
  alignUp,
  computeCic6102Crc,
  patchCic6102Crc,
  readOverlayDescriptor,
  writeOverlayDescriptor,
  loadOverlayGroups,
  buildOverlayPredecessors,
  verifyOverlayGroupDisjointness,
  buildCoResidentSlabPredecessors,
  verifyCoResidentSlabDisjointness,
  hasWritableUnallocatedRodata,
  resolveSliceScope,
  analyzeScopeRetailLayout,
  findUnrelocatedPointersInUnclaimedChunks,
};
