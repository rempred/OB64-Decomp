#!/usr/bin/env node
'use strict';

// Non-matching shiftability proof for OB64 Decomp.
//
// Proves that all active matching-C producers link cleanly as authentic unprojected ELF
// objects (.text, .rodata, .data, .bss, COMMON with zero .ob64.* splits and zero SHN_ABS
// BSS projection) using standard GNU ld 2.6 section collectors at both SHIFT=0x0 and
// SHIFT=+0x10 across every module scope (resident core + 29 load slabs + 19 overlays).
// Verifies symbol deltas, actual linked MIPS R_MIPS_26 and R_MIPS_HI16/LO16 instruction
// relocation deltas, and overlay VRAM budget closure without modifying build/current.
//
// Usage:
//   node tools/check_shiftable.js [--shift 0x10] [--scope <scope>] [--json]

const fs = require('fs');
const path = require('path');
const p7 = require('./lib/phase7_conventional');
const p8 = require('./lib/phase8_matching_c');
const realTc = require('./lib/real_mips_toolchain');
const { mapConcurrent, defaultConcurrency, spawnAsync } = require('./lib/parallel');

const ROOT = p7.ROOT;
const DEFAULT_OUT_ROOT = path.join(ROOT, 'build', 'shiftable');
const DEFAULT_SHIFT = 0x10;
const RDRAM_CEILING = 0x80400000;

async function runToolAsync(exe, args, cwd) {
  const res = await spawnAsync(exe, args, { cwd, encoding: 'utf8', maxBuffer: 32 * 1024 * 1024 });
  if (res.error) throw res.error;
  if (res.status !== 0) {
    throw new Error(`${path.basename(exe)} exited ${res.status}: ${(res.stderr || res.stdout || '').trim().slice(0, 1200)}`);
  }
  return res;
}

function readRelRecords(elf, relSecName) {
  const relSec = elf.sections.find((s) => s.name === relSecName && (s.type === 9 || s.type === 4));
  if (!relSec || relSec.size === 0) return [];
  const bytes = p7.elfSectionBytes(elf, relSec);
  const entrySize = relSec.type === 4 ? 12 : 8;
  const out = [];
  for (let off = 0; off + entrySize <= bytes.length; off += entrySize) {
    const rOffset = bytes.readUInt32BE(off);
    const rInfo = bytes.readUInt32BE(off + 4);
    const symIdx = rInfo >>> 8;
    const type = rInfo & 0xFF;
    const sym = elf.symbols[symIdx];
    out.push({
      offset: rOffset,
      type,
      symIdx,
      symName: sym ? sym.name : '',
      symType: sym ? sym.symbolType : 0,
      symSec: sym ? sym.sectionIndex : 0,
    });
  }
  return out;
}

function parseLinkSymbols(elf) {
  const byName = new Map();
  const funcs = new Map();
  const objs = new Map();
  const secByIdx = new Map(elf.sections.map((s) => [s.index, s]));
  const pushMap = (map, key, val) => {
    let list = map.get(key);
    if (!list) { list = []; map.set(key, list); }
    list.push(val);
  };
  for (const s of elf.symbols) {
    if (!s.name) continue;
    if (s.binding === 1 && s.sectionIndex > 0 && s.sectionIndex < 0xFF00) {
      byName.set(s.name, s);
    }
    if (s.sectionIndex > 0 && s.sectionIndex < 0xFF00) {
      const sec = secByIdx.get(s.sectionIndex);
      if (s.symbolType === 2 && sec && sec.name === '.text') {
        pushMap(funcs, `${s.binding}:${s.name}:${s.size}`, s);
      } else if (s.symbolType === 1 && sec && ['.rodata', '.data', '.bss'].includes(sec.name)) {
        pushMap(objs, `${s.binding}:${sec.name}:${s.name}:${s.size}`, s);
      }
    }
  }
  for (const list of funcs.values()) list.sort((a, b) => a.value - b.value);
  for (const list of objs.values()) list.sort((a, b) => a.value - b.value);
  return { byName, funcs, objs, secByIdx };
}

function parseMapTextAddresses(mapText) {
  const objTextAddr = new Map();
  for (const line of mapText.split(/\r?\n/)) {
    const m = /^\s+\.text\s+(?:0x)?([0-9a-f]+)\s+(?:0x)?([0-9a-f]+)\s+(.+)$/i.exec(line);
    if (m) {
      const cleaned = m[3].trim().replace(/^elf32-bigmips\s+/, '').replace(/\(overhead.*$/, '').trim();
      objTextAddr.set(path.basename(cleaned), parseInt(m[1], 16));
    }
  }
  return objTextAddr;
}

function verifyShiftPair(scopeEntry, baseRes, shiftRes, options) {
  const { shift, overlayById, shiftedExternalTargets } = options;

  // 1. Every C-defined STT_FUNC in .text must shift by >= shift.
  let funcsChecked = 0;
  for (const [k, list0] of baseRes.parsed.funcs.entries()) {
    const list1 = shiftRes.parsed.funcs.get(k);
    if (!list1 || list1.length !== list0.length) throw new Error(`${scopeEntry.scope}: missing shifted func ${k}`);
    for (let i = 0; i < list0.length; i += 1) {
      if (list1[i].value < list0[i].value + shift) {
        throw new Error(`${scopeEntry.scope}: func ${list0[i].name} failed to shift (${p7.hex(list0[i].value)} -> ${p7.hex(list1[i].value)})`);
      }
      funcsChecked += 1;
    }
  }

  // 2. Every C-defined STT_OBJECT in .rodata/.data/.bss must shift by >= shift.
  let objsChecked = 0;
  for (const [k, list0] of baseRes.parsed.objs.entries()) {
    const list1 = shiftRes.parsed.objs.get(k);
    if (!list1 || list1.length !== list0.length) throw new Error(`${scopeEntry.scope}: missing shifted object ${k}`);
    for (let i = 0; i < list0.length; i += 1) {
      if (list1[i].value < list0[i].value + shift) {
        throw new Error(`${scopeEntry.scope}: object ${list0[i].name} failed to shift (${p7.hex(list0[i].value)} -> ${p7.hex(list1[i].value)})`);
      }
      objsChecked += 1;
    }
  }

  // 3. Verify linked MIPS R_MIPS_26 and R_MIPS_HI16/R_MIPS_LO16 instruction words track shifted targets.
  const textSec0 = baseRes.elf.sections.find((s) => s.name === '.text');
  const textSec1 = shiftRes.elf.sections.find((s) => s.name === '.text');
  const textBytes0 = textSec0 ? p7.elfSectionBytes(baseRes.elf, textSec0) : Buffer.alloc(0);
  const textBytes1 = textSec1 ? p7.elfSectionBytes(shiftRes.elf, textSec1) : Buffer.alloc(0);

  let jalChecked = 0;
  let hiLoChecked = 0;

  const resolveMovedTarget = (symName) => {
    if (!symName) return null;
    if (baseRes.parsed.byName.has(symName) && shiftRes.parsed.byName.has(symName)) {
      const t0 = baseRes.parsed.byName.get(symName).value >>> 0;
      const t1 = shiftRes.parsed.byName.get(symName).value >>> 0;
      return t1 !== t0 ? { t0, t1 } : null;
    }
    if (shiftedExternalTargets
        && shiftedExternalTargets.base.has(symName)
        && shiftedExternalTargets.shifted.has(symName)) {
      const t0 = shiftedExternalTargets.base.get(symName) >>> 0;
      const t1 = shiftedExternalTargets.shifted.get(symName) >>> 0;
      return t1 !== t0 ? { t0, t1 } : null;
    }
    return null;
  };

  for (const prod of scopeEntry.producers) {
    const baseObjAddr0 = baseRes.objTextAddr.get(path.basename(prod.outObjAbs));
    const baseObjAddr1 = shiftRes.objTextAddr.get(path.basename(prod.outObjAbs));
    if (baseObjAddr0 === undefined || baseObjAddr1 === undefined) continue;

    for (const rel of prod.textRel26 || []) {
      const moved = resolveMovedTarget(rel.symName);
      if (!moved) continue;
      const off0 = (baseObjAddr0 - textSec0.address) + rel.offset;
      const off1 = (baseObjAddr1 - textSec1.address) + rel.offset;
      const w0 = textBytes0.readUInt32BE(off0);
      const w1 = textBytes1.readUInt32BE(off1);
      if ((w0 >>> 26) !== (w1 >>> 26)) {
        throw new Error(`${scopeEntry.scope}: opcode drift at ${prod.outObjRel}+${p7.hex(rel.offset)}`);
      }
      const dst0 = (((baseObjAddr0 + rel.offset + 4) & 0xF0000000) | ((w0 & 0x03FFFFFF) << 2)) >>> 0;
      const dst1 = (((baseObjAddr1 + rel.offset + 4) & 0xF0000000) | ((w1 & 0x03FFFFFF) << 2)) >>> 0;
      if (dst0 !== moved.t0 || dst1 !== moved.t1 || dst0 === dst1) {
        throw new Error(
          `${scopeEntry.scope}: R_MIPS_26 word did not track shifted target ${rel.symName} `
          + `(${p7.hex(dst0)}->${p7.hex(dst1)} vs ${p7.hex(moved.t0)}->${p7.hex(moved.t1)})`,
        );
      }
      jalChecked += 1;
    }

    // Check paired R_MIPS_HI16 (5) / R_MIPS_LO16 (6) pairs targeting shifted named symbols.
    const pendingHi = new Map();
    for (const rel of prod.textRelHiLo || []) {
      const moved = resolveMovedTarget(rel.symName);
      if (!moved) continue;
      if (rel.type === 5) {
        if (!pendingHi.has(rel.symName)) pendingHi.set(rel.symName, []);
        pendingHi.get(rel.symName).push(rel);
      } else if (rel.type === 6) {
        const hiList = pendingHi.get(rel.symName) || [];
        const offLo0 = (baseObjAddr0 - textSec0.address) + rel.offset;
        const offLo1 = (baseObjAddr1 - textSec1.address) + rel.offset;
        const loW0 = textBytes0.readUInt32BE(offLo0);
        const loW1 = textBytes1.readUInt32BE(offLo1);
        const loImm0 = (loW0 << 16) >> 16;
        const loImm1 = (loW1 << 16) >> 16;
        for (const hi of hiList) {
          const offHi0 = (baseObjAddr0 - textSec0.address) + hi.offset;
          const offHi1 = (baseObjAddr1 - textSec1.address) + hi.offset;
          const hiW0 = textBytes0.readUInt32BE(offHi0);
          const hiW1 = textBytes1.readUInt32BE(offHi1);
          const addr0 = ((((hiW0 & 0xFFFF) << 16) + loImm0) >>> 0);
          const addr1 = ((((hiW1 & 0xFFFF) << 16) + loImm1) >>> 0);
          const expectedDelta = (moved.t1 - moved.t0) >>> 0;
          const actualDelta = (addr1 - addr0) >>> 0;
          if (actualDelta !== expectedDelta || addr0 === addr1) {
            throw new Error(
              `${scopeEntry.scope}: R_MIPS_HI16/LO16 pair did not track shifted target ${rel.symName} `
              + `(delta ${p7.hex(actualDelta)} vs expected ${p7.hex(expectedDelta)})`,
            );
          }
          hiLoChecked += 1;
        }
        pendingHi.delete(rel.symName);
      }
    }
  }

  // 4. Overlay VRAM budget check (allowing up to 12 B per separate producer for inter-object 16-byte align).
  let budget = null;
  if (scopeEntry.overlayId !== null && overlayById && overlayById.has(scopeEntry.overlayId)) {
    const ovl = overlayById.get(scopeEntry.overlayId);
    const maxText = ovl.text_end_exclusive - ovl.text_start;
    const maxData = ovl.data_rodata_end_exclusive - ovl.data_rodata_start;
    const maxBss = ovl.bss_end_exclusive - ovl.bss_start;
    const maxInterObjPad = Math.max(0, scopeEntry.producers.length - 1) * 12;
    budget = {
      text: `${baseRes.sizes.text}/${maxText}`,
      textPadOverRetail: Math.max(0, baseRes.sizes.text - maxText),
      dataRodata: `${baseRes.sizes.rodata + baseRes.sizes.data}/${maxData}`,
      bss: `${baseRes.sizes.bss}/${maxBss}`,
    };
    if (baseRes.sizes.text > maxText + maxInterObjPad) {
      throw new Error(`${scopeEntry.scope}: C .text (${baseRes.sizes.text}) exceeds overlay budget (${maxText} + ${maxInterObjPad})`);
    }
    if (baseRes.sizes.rodata + baseRes.sizes.data > maxData + maxInterObjPad) {
      throw new Error(`${scopeEntry.scope}: C .rodata+.data exceeds overlay budget (${maxData} + ${maxInterObjPad})`);
    }
    if (baseRes.sizes.bss > maxBss + maxInterObjPad) {
      throw new Error(`${scopeEntry.scope}: C .bss (${baseRes.sizes.bss}) exceeds overlay budget (${maxBss} + ${maxInterObjPad})`);
    }
    const shiftedEnd = ovl.text_start + shift + baseRes.sizes.text + baseRes.sizes.rodata + baseRes.sizes.data + baseRes.sizes.bss + 64;
    if (shiftedEnd > RDRAM_CEILING) {
      throw new Error(`${scopeEntry.scope}: shifted overlay overflows 4 MiB RDRAM (${p7.hex(shiftedEnd)})`);
    }
  }

  return { funcsChecked, objsChecked, jalChecked, hiLoChecked, sizes: baseRes.sizes, budget };
}

async function runShiftableCheck(options = {}) {
  const started = Date.now();
  const shift = options.shift !== undefined ? options.shift : DEFAULT_SHIFT;
  const outRoot = options.outRoot || DEFAULT_OUT_ROOT;
  const scopeFilter = options.scope || null;
  if (!Number.isInteger(shift) || shift <= 0 || shift % 4 !== 0) {
    throw new Error(`--shift must be a positive multiple of 4 bytes (got ${shift})`);
  }

  const phase8 = p8.loadPhase8Model();
  const tc = realTc.assertToolchainAvailable(realTc.loadToolchainConfig());
  const stPath = path.join(ROOT, 'build', 'current', 'state.json');
  if (!fs.existsSync(stPath)) {
    throw new Error('Verified build/current/state.json is required; run tools/verify.js first');
  }
  const st = JSON.parse(fs.readFileSync(stPath, 'utf8'));
  const repBytes = fs.readFileSync(st.report);
  if (st.buildReport?.sha256 && p7.sha256Buffer(repBytes) !== st.buildReport.sha256) {
    throw new Error('build/current build-report.json SHA-256 mismatch');
  }
  const rep = JSON.parse(repBytes.toString('utf8'));

  const idoCfg = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'ido-5.3-toolchain.json'), 'utf8'));
  const idoObjcopy = path.resolve(ROOT, idoCfg.objcopy.path);
  if (!fs.existsSync(idoObjcopy) || p7.sha256File(idoObjcopy) !== idoCfg.objcopy.sha256) {
    throw new Error('Pinned mips64-elf-objcopy.exe missing or hash drift');
  }

  const objDir = path.join(outRoot, 'objects');
  const linkDir = path.join(outRoot, 'links');
  fs.rmSync(outRoot, { recursive: true, force: true });
  fs.mkdirSync(objDir, { recursive: true });
  fs.mkdirSync(linkDir, { recursive: true });

  const targetBySym = new Map(phase8.targets.map((t) => [t.symbol, t]));
  const overlayById = new Map(phase8.model.overlays.map((o) => [o.descriptor_id, o]));

  const producersByKey = new Map();
  const scopes = new Map();
  for (const r of rep.targetReplacements) {
    const t = targetBySym.get(r.symbol);
    if (!t) continue;
    const scope = t.overlayDescriptorId !== null
      ? `ovl_${String(t.overlayDescriptorId).padStart(2, '0')}`
      : `slab:${t.row?.slices?.[0]?.loadSlabId || t.row?.slices?.[0]?.placementKind}`;
    const isKmc = Boolean(r.compilerAssembly);
    const inputRel = isKmc ? r.compilerAssembly : r.sourceObject.replace(/\.source-object\.o$/, '.raw-compiler-object.o');
    const key = `${scope}|${inputRel}`;
    if (!producersByKey.has(key)) {
      const idx = producersByKey.size;
      const safeName = `u_${String(idx).padStart(4, '0')}_${path.basename(inputRel).replace(/[^A-Za-z0-9_.-]/g, '_')}.o`;
      producersByKey.set(key, {
        key,
        scope,
        isKmc,
        inputAbs: path.join(st.output, inputRel),
        expectedAsmSha256: isKmc ? r.compilerAssemblySha256 : null,
        outObjAbs: path.join(objDir, safeName),
        outObjRel: `objects/${safeName}`,
        targets: [],
        minVram: Infinity,
      });
      if (!scopes.has(scope)) scopes.set(scope, { scope, overlayId: t.overlayDescriptorId, producers: [], minVram: Infinity });
      scopes.get(scope).producers.push(producersByKey.get(key));
    }
    const prod = producersByKey.get(key);
    prod.targets.push(t);
    if (t.vramStartNumber < prod.minVram) prod.minVram = t.vramStartNumber;
    if (t.vramStartNumber < scopes.get(scope).minVram) scopes.get(scope).minVram = t.vramStartNumber;
  }

  // Filter scopes if --scope was requested (always include resident core for cross-module links).
  const selectedScopeNames = scopeFilter
    ? new Set(['slab:early-boot-linear', scopeFilter])
    : new Set(scopes.keys());
  if (scopeFilter && !scopes.has(scopeFilter)) {
    throw new Error(`Unknown scope: ${scopeFilter}`);
  }
  const activeProducers = [...producersByKey.values()].filter((p) => selectedScopeNames.has(p.scope));

  await mapConcurrent(activeProducers, defaultConcurrency(), async (prod) => {
    if (!fs.existsSync(prod.inputAbs)) throw new Error(`Missing authenticated build input: ${prod.inputAbs}`);
    if (prod.expectedAsmSha256 && p7.sha256File(prod.inputAbs) !== prod.expectedAsmSha256) {
      throw new Error(`Authenticated compiler assembly hash drift: ${prod.inputAbs}`);
    }
    if (prod.isKmc) {
      const rawObj = prod.outObjAbs + '.raw.o';
      await runToolAsync(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', rawObj, prod.inputAbs], objDir);
      await runToolAsync(
        tc.objcopyAbs,
        ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', rawObj, prod.outObjAbs],
        objDir,
      );
      fs.unlinkSync(rawObj);
    } else {
      await runToolAsync(
        idoObjcopy,
        ['--remove-section=.mdebug', '--remove-section=.reginfo', '--remove-section=.options', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', prod.inputAbs, prod.outObjAbs],
        objDir,
      );
    }
    const elf = p7.parseElfFile(prod.outObjAbs);
    const badSec = elf.sections.find((s) => s.name.startsWith('.ob64.'));
    if (badSec) throw new Error(`Unprojected object unexpectedly contains .ob64 section: ${prod.outObjRel} ${badSec.name}`);
    prod.definedGlobals = new Set();
    prod.undefinedRefs = new Set();
    for (const s of elf.symbols) {
      if (s.name && s.sectionIndex !== 0 && s.binding === 1) prod.definedGlobals.add(s.name);
    }
    for (const relSec of elf.sections.filter((s) => (s.type === 9 || s.type === 4) && s.size > 0)) {
      for (const r of readRelRecords(elf, relSec.name)) {
        if (r.symName && r.symSec === 0) prod.undefinedRefs.add(r.symName);
      }
    }
    const allTextRels = readRelRecords(elf, '.rel.text');
    prod.textRel26 = allTextRels.filter((r) => r.type === 4);
    prod.textRelHiLo = allTextRels.filter((r) => r.type === 5 || r.type === 6);
  });

  // Build unowned fallback VRAM lookup (for unreplaced ASM, unowned data, and cross-slab symbols outside linked scope).
  const fallbackVram = new Map();
  for (const [name, addr] of Object.entries(phase8.linkSymbols || {})) fallbackVram.set(name, Number(addr));
  for (const t of phase8.targets) {
    if (!fallbackVram.has(t.symbol)) fallbackVram.set(t.symbol, t.vramStartNumber);
    for (const fn of t.compilerTextFunctions || []) {
      if (fn.binding === 'GLOBAL' && !fallbackVram.has(fn.symbol)) fallbackVram.set(fn.symbol, t.vramStartNumber + fn.offsetNumber);
    }
    for (const o of t.textOwners.slice(1)) {
      if (o.symbol && !fallbackVram.has(o.symbol)) fallbackVram.set(o.symbol, o.vramStartNumber);
    }
    if (t.ownerSymbol && !fallbackVram.has(t.ownerSymbol)) fallbackVram.set(t.ownerSymbol, t.vramStartNumber);
    const phys = p8.physicalInterface(t);
    if (phys && phys.symbol && !fallbackVram.has(phys.symbol)) fallbackVram.set(phys.symbol, t.vramStartNumber);
  }
  for (const u of phase8.translationUnits || []) {
    for (const s of u.rodataSymbols || []) if (!s.local && !fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, u.rodataVramStart + s.offset);
    for (const s of u.dataSymbols || []) if (!s.local && !fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, u.dataVramStart + s.offset);
    for (const s of u.bssContract?.commonSymbols || []) if (!fallbackVram.has(s.symbol)) fallbackVram.set(s.symbol, s.vramNumber);
  }
  for (const row of phase8.model.rows) {
    const s = row.slices[0];
    if (row.part?.name && s && !fallbackVram.has(row.part.name)) fallbackVram.set(row.part.name, s.vramStart + (row.part.symbolByteOffset || 0));
  }
  const ldRef = p7.renderLinkerScript(phase8.model);
  for (const line of ldRef.split(/\r?\n/)) {
    const m = /^\s*([A-Za-z_.$][A-Za-z0-9_.$]*)\s*=\s*(0x[0-9A-Fa-f]+)\s*;/.exec(line);
    if (m && !fallbackVram.has(m[1])) fallbackVram.set(m[1], parseInt(m[2].slice(2), 16));
  }
  const elfRepPath = path.join(st.output, 'phase8.elf-report.json');
  if (fs.existsSync(elfRepPath)) {
    const elfRep = JSON.parse(fs.readFileSync(elfRepPath, 'utf8'));
    for (const sym of elfRep.symbols || []) {
      if (sym.name && sym.binding === 1 && sym.sectionIndex > 0 && !fallbackVram.has(sym.name)) {
        fallbackVram.set(sym.name, sym.value);
      }
    }
  }

  async function linkScope(scopeEntry, shiftAmt, externalOverrides) {
    const prods = [...scopeEntry.producers].sort((a, b) => a.minVram - b.minVram || a.key.localeCompare(b.key));
    const definedInScope = new Set();
    const undefinedInScope = new Set();
    for (const p of prods) {
      for (const s of p.definedGlobals) definedInScope.add(s);
    }
    for (const p of prods) {
      for (const s of p.undefinedRefs) {
        if (!definedInScope.has(s)) undefinedInScope.add(s);
      }
    }
    const aliasLines = [];
    const missing = [];
    for (const sym of [...undefinedInScope].sort()) {
      // Anti-cheat: never emit ABS alias for any symbol defined inside this scope.
      if (definedInScope.has(sym)) continue;
      if (externalOverrides && externalOverrides.has(sym)) {
        aliasLines.push(`${sym} = ${p7.hex(externalOverrides.get(sym))};`);
      } else if (fallbackVram.has(sym)) {
        aliasLines.push(`${sym} = ${p7.hex(fallbackVram.get(sym))};`);
      } else {
        missing.push(sym);
      }
    }
    if (missing.length > 0) {
      throw new Error(`Scope ${scopeEntry.scope} has unresolved symbols: ${missing.slice(0, 10).join(', ')}`);
    }

    const baseVram = scopeEntry.overlayId !== null ? overlayById.get(scopeEntry.overlayId).text_start : scopeEntry.minVram;
    const safeScope = scopeEntry.scope.replace(/[^A-Za-z0-9_.-]/g, '_');
    const tag = `${safeScope}_${shiftAmt ? 'shifted' : 'base'}`;
    const ldPath = path.join(linkDir, `${tag}.ld`);
    const elfPath = path.join(linkDir, `${tag}.elf`);
    const mapPath = path.join(linkDir, `${tag}.map`);
    const ldText = [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  .text ${p7.hex(baseVram)} : {`,
      ...(shiftAmt > 0 ? [`    . = . + ${p7.hex(shiftAmt)};`] : []),
      '    *(.text)',
      '  }',
      '  . = ALIGN(16);',
      '  .rodata : { *(.rodata) }',
      '  . = ALIGN(16);',
      '  .data : { *(.data) }',
      '  . = ALIGN(16);',
      '  .bss (NOLOAD) : { *(.bss) *(.sbss) *(.scommon) *(COMMON) }',
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) *(.mdebug) *(.options) }',
      '}',
      ...aliasLines,
      '',
    ].join('\n');
    fs.writeFileSync(ldPath, ldText);
    await runToolAsync(
      tc.toolsAbs.linker,
      [...tc.linkerFlags, '-Map', mapPath, '-T', ldPath, '-o', elfPath, ...prods.map((p) => p.outObjAbs)],
      linkDir,
    );
    const elf = p7.parseElfFile(elfPath);
    const allowedAlloc = new Set(['.text', '.rodata', '.data', '.bss']);
    const badSec = elf.sections.find((s) => s.size > 0 && (s.flags & 2) !== 0 && !allowedAlloc.has(s.name));
    if (badSec) throw new Error(`Linked ELF for ${scopeEntry.scope} contains unexpected allocated section: ${badSec.name}`);
    const parsed = parseLinkSymbols(elf);
    const objTextAddr = parseMapTextAddresses(fs.readFileSync(mapPath, 'utf8'));
    const secSize = (n) => (elf.sections.find((s) => s.name === n)?.size || 0);
    return {
      elf,
      parsed,
      objTextAddr,
      sizes: { text: secSize('.text'), rodata: secSize('.rodata'), data: secSize('.data'), bss: secSize('.bss') },
    };
  }

  // Pass 0: Resident core (slab:early-boot-linear)
  const residentScope = scopes.get('slab:early-boot-linear');
  const res0 = await linkScope(residentScope, 0, null);
  const res1 = await linkScope(residentScope, shift, null);
  const residentCheck = verifyShiftPair(residentScope, res0, res1, { shift, overlayById, shiftedExternalTargets: null });
  const residentBaseSyms = new Map([...res0.parsed.byName.entries()].map(([k, s]) => [k, s.value]));
  const residentShiftedSyms = new Map([...res1.parsed.byName.entries()].map(([k, s]) => [k, s.value]));
  const residentExtPair = { base: residentBaseSyms, shifted: residentShiftedSyms };

  const reports = [];
  if (!scopeFilter || scopeFilter === 'slab:early-boot-linear') {
    reports.push({ scope: residentScope.scope, producers: residentScope.producers.length, ...residentCheck });
  }

  const otherScopes = [...scopes.values()]
    .filter((s) => s.scope !== 'slab:early-boot-linear' && selectedScopeNames.has(s.scope))
    .sort((a, b) => a.scope.localeCompare(b.scope));
  for (const sc of otherScopes) {
    const b = await linkScope(sc, 0, residentBaseSyms);
    const s = await linkScope(sc, shift, residentShiftedSyms);
    const chk = verifyShiftPair(sc, b, s, { shift, overlayById, shiftedExternalTargets: residentExtPair });
    reports.push({ scope: sc.scope, producers: sc.producers.length, ...chk });
  }

  const summary = {
    status: 'pass',
    nonMatchingProof: true,
    shiftBytes: shift,
    scopesVerified: reports.length,
    producersLinked: activeProducers.length,
    totalFuncsShifted: reports.reduce((a, r) => a + r.funcsChecked, 0),
    totalObjectsShifted: reports.reduce((a, r) => a + r.objsChecked, 0),
    totalJalWordsVerified: reports.reduce((a, r) => a + r.jalChecked, 0),
    totalHiLoPairsVerified: reports.reduce((a, r) => a + r.hiLoChecked, 0),
    overlaysBudgetChecked: reports.filter((r) => r.budget).length,
    elapsedMs: Date.now() - started,
    scopes: reports,
  };
  fs.writeFileSync(path.join(outRoot, 'report.json'), JSON.stringify(summary, null, 2) + '\n');
  return summary;
}

if (require.main === module) {
  const args = process.argv.slice(2);
  let shift = DEFAULT_SHIFT;
  let scope = null;
  let asJson = false;
  for (let i = 0; i < args.length; i += 1) {
    if (args[i] === '--shift') shift = Number(args[++i]);
    else if (args[i] === '--scope') scope = args[++i];
    else if (args[i] === '--json') asJson = true;
    else if (args[i] === '--help' || args[i] === '-h') {
      console.log('Usage: node tools/check_shiftable.js [--shift 0x10] [--scope <scope>] [--json]');
      process.exit(0);
    }
  }
  runShiftableCheck({ shift, scope }).then((summary) => {
    if (asJson) {
      console.log(JSON.stringify(summary, null, 2));
    } else {
      const { scopes: _s, ...brief } = summary;
      console.log(JSON.stringify(brief, null, 2));
    }
  }).catch((err) => {
    console.error(err.stack || err.message || String(err));
    process.exit(1);
  });
}

module.exports = {
  readRelRecords,
  parseLinkSymbols,
  parseMapTextAddresses,
  verifyShiftPair,
  runShiftableCheck,
};
