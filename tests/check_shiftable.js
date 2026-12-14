'use strict';

// Synthetic unit tests for tools/check_shiftable.js:
// 1. Positive 2-TU KMC +0x10 shift proof covering .text, .rodata, .data, .bss, SHN_COMMON,
//    R_MIPS_26 (jal), and R_MIPS_HI16/R_MIPS_LO16 data references.
// 2. Negative control: unshifted symbol address fails closed.
// 3. Negative control: hardcoded unshifted R_MIPS_26 word fails closed.
// 4. Negative control: hardcoded unshifted R_MIPS_HI16/LO16 pair fails closed.
// 5. Negative control: overlay VRAM budget overflow fails closed.
// 6. Multi-slice rows use the owning section for scope selection.
// 7. Named and section-relative R_MIPS_32 pointers must move in the linked image.
// 8. A fallback alias must not pin an active definition to its retail VRAM.
// 9. Only unrelocated .data words in the loaded code range are flagged.

const assert = require('assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const realTc = require('../tools/lib/real_mips_toolchain');
const shiftable = require('../tools/check_shiftable');
const n64 = require('../tools/lib/n64_rom');

const ROOT = p7.ROOT;

function main() {
  const tc = realTc.assertToolchainAvailable(realTc.loadToolchainConfig());
  const local = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'local-tools.json'), 'utf8'));
  const profiles = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'compiler-profiles.json'), 'utf8'));
  const kmcFlags = profiles.profiles['kmc-o2'].compileFlags;

  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-shiftable-test-'));
  try {
    const tuA = [
      'extern int g_shared_data;',
      'extern int g_shared_comm;',
      'extern const int g_shared_ro[2];',
      'extern int helper_b(int x);',
      'static int s_bss_a[4];',
      'int *g_data_ptr = &g_shared_data;',
      'int *const g_ro_ptr = s_bss_a;',
      'void *g_literal = (void *)0x801B41E8;',
      'unsigned int g_gfx = 0x80008000;',
      'int entry_a(int x) {',
      '  s_bss_a[0] = g_shared_data + g_shared_comm + g_shared_ro[1];',
      '  return helper_b(x + s_bss_a[0]);',
      '}',
      '',
    ].join('\n');
    const tuB = [
      'const int g_shared_ro[2] = { 11, 22 };',
      'int g_shared_data = 33;',
      'int g_shared_comm;',
      'static int s_bss_b;',
      'int helper_b(int x) {',
      '  s_bss_b += x;',
      '  return s_bss_b + g_shared_data;',
      '}',
      '',
    ].join('\n');

    const compileUnprojected = (name, src) => {
      const cPath = path.join(tmp, `${name}.c`);
      const sPath = path.join(tmp, `${name}.s`);
      const rawPath = path.join(tmp, `${name}.raw.o`);
      const oPath = path.join(tmp, `${name}.o`);
      fs.writeFileSync(cPath, src);
      realTc.runTool(local.compiler, [...kmcFlags, '-o', sPath, cPath], { cwd: tmp });
      realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', rawPath, sPath], { cwd: tmp });
      realTc.runTool(
        tc.objcopyAbs,
        ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', rawPath, oPath],
        { cwd: tmp },
      );
      const elf = p7.parseElfFile(oPath);
      const rels = shiftable.readRelRecords(elf, '.rel.text');
      return {
        elf,
        outObjAbs: oPath,
        outObjRel: `${name}.o`,
        dataRel32: shiftable.readRelRecords(elf, '.rel.data').filter((r) => r.type === 2),
        rodataRel32: shiftable.readRelRecords(elf, '.rel.rodata').filter((r) => r.type === 2),
        textRel26: rels.filter((r) => r.type === 4),
        textRelHiLo: rels.filter((r) => r.type === 5 || r.type === 6),
      };
    };

    const prodA = compileUnprojected('tu_a', tuA);
    const prodB = compileUnprojected('tu_b', tuB);

    const linkSynthetic = (shift) => {
      const tag = shift ? 'shifted' : 'base';
      const ldPath = path.join(tmp, `${tag}.ld`);
      const elfPath = path.join(tmp, `${tag}.elf`);
      const mapPath = path.join(tmp, `${tag}.map`);
      const ldText = [
        'OUTPUT_ARCH(mips)',
        'SECTIONS {',
        '  .text 0x80210000 : {',
        ...(shift > 0 ? [`    . = . + ${p7.hex(shift)};`] : []),
        '    *(.text)',
        '  }',
        '  . = ALIGN(16);',
        '  .rodata : { *(.rodata) }',
        '  . = ALIGN(16);',
        '  .data : { *(.data) }',
        '  . = ALIGN(16);',
        '  .bss (NOLOAD) : { *(.bss) *(.sbss) *(.scommon) *(COMMON) }',
        '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
        '}',
        '',
      ].join('\n');
      fs.writeFileSync(ldPath, ldText);
      realTc.runTool(
        tc.toolsAbs.linker,
        [...tc.linkerFlags, '-Map', mapPath, '-T', ldPath, '-o', elfPath, prodA.outObjAbs, prodB.outObjAbs],
        { cwd: tmp },
      );
      const elf = p7.parseElfFile(elfPath);
      const parsed = shiftable.parseLinkSymbols(elf);
      const mapText = fs.readFileSync(mapPath, 'utf8');
      const objSectionAddr = shiftable.parseMapSectionAddresses(mapText);
      const objTextAddr = shiftable.parseMapTextAddresses(mapText);
      assert.deepEqual(objSectionAddr.text, objTextAddr);
      const secSize = (n) => (elf.sections.find((s) => s.name === n)?.size || 0);
      return {
        elf,
        parsed,
        objTextAddr,
        objSectionAddr,
        sizes: { text: secSize('.text'), rodata: secSize('.rodata'), data: secSize('.data'), bss: secSize('.bss') },
      };
    };

    const baseRes = linkSynthetic(0);
    const shiftRes = linkSynthetic(0x10);
    const scopeEntry = { scope: 'synthetic_ovl', overlayId: 99, producers: [prodA, prodB] };
    const overlayById = new Map([[99, {
      descriptor_id: 99,
      text_start: 0x80210000,
      text_end_exclusive: 0x80210400,
      data_rodata_start: 0x80210400,
      data_rodata_end_exclusive: 0x80210500,
      bss_start: 0x80210500,
      bss_end_exclusive: 0x80210600,
    }]]);

    // 1. Positive synthetic 2-TU +0x10 shift proof
    const ok = shiftable.verifyShiftPair(scopeEntry, baseRes, shiftRes, { shift: 0x10, overlayById, shiftedExternalTargets: null });
    assert.equal(ok.funcsChecked, 2, 'both C functions shifted');
    assert.ok(ok.objsChecked >= 5, `all .rodata/.data/.bss/COMMON objects shifted (got ${ok.objsChecked})`);
    assert.ok(ok.jalChecked >= 1, 'cross-TU R_MIPS_26 jal verified');
    assert.ok(ok.hiLoChecked >= 3, `cross-TU R_MIPS_HI16/LO16 data pairs verified (got ${ok.hiLoChecked})`);

    // 2. Negative control: unshifted function address rejected
    assert.throws(
      () => shiftable.verifyShiftPair(scopeEntry, baseRes, baseRes, { shift: 0x10, overlayById, shiftedExternalTargets: null }),
      /failed to shift/,
    );

    // 3. Negative control: unshifted R_MIPS_26 jal word rejected
    {
      const tampered = {
        ...shiftRes,
        elf: {
          ...shiftRes.elf,
          buffer: Buffer.from(shiftRes.elf.buffer),
        },
      };
      const tSec1 = tampered.elf.sections.find((s) => s.name === '.text');
      const tSec0 = baseRes.elf.sections.find((s) => s.name === '.text');
      const addrA0 = baseRes.objTextAddr.get('tu_a.o');
      const addrA1 = tampered.objTextAddr.get('tu_a.o');
      const jalRel = prodA.textRel26.find((r) => r.symName === 'helper_b');
      assert.ok(jalRel, 'expected jal reloc to helper_b');
      const oldWord = baseRes.elf.buffer.readUInt32BE(tSec0.offset + (addrA0 - tSec0.address) + jalRel.offset);
      tampered.elf.buffer.writeUInt32BE(oldWord, tSec1.offset + (addrA1 - tSec1.address) + jalRel.offset);
      assert.throws(
        () => shiftable.verifyShiftPair(scopeEntry, baseRes, tampered, { shift: 0x10, overlayById, shiftedExternalTargets: null }),
        /R_MIPS_26 word did not track shifted target/,
      );
    }

    // 4. Negative control: unshifted R_MIPS_HI16/LO16 pair rejected
    {
      const tampered = {
        ...shiftRes,
        elf: {
          ...shiftRes.elf,
          buffer: Buffer.from(shiftRes.elf.buffer),
        },
      };
      const tSec1 = tampered.elf.sections.find((s) => s.name === '.text');
      const tSec0 = baseRes.elf.sections.find((s) => s.name === '.text');
      const addrA0 = baseRes.objTextAddr.get('tu_a.o');
      const addrA1 = tampered.objTextAddr.get('tu_a.o');
      const loRel = prodA.textRelHiLo.find((r) => r.type === 6 && r.symName === 'g_shared_data');
      assert.ok(loRel, 'expected LO16 reloc to g_shared_data');
      const oldWord = baseRes.elf.buffer.readUInt32BE(tSec0.offset + (addrA0 - tSec0.address) + loRel.offset);
      tampered.elf.buffer.writeUInt32BE(oldWord, tSec1.offset + (addrA1 - tSec1.address) + loRel.offset);
      assert.throws(
        () => shiftable.verifyShiftPair(scopeEntry, baseRes, tampered, { shift: 0x10, overlayById, shiftedExternalTargets: null }),
        /R_MIPS_HI16\/LO16 pair did not track shifted target/,
      );
    }

    // 5. Negative control: overlay budget overflow rejected
    {
      const tinyOverlay = new Map([[99, {
        descriptor_id: 99,
        text_start: 0x80210000,
        text_end_exclusive: 0x80210010,
        data_rodata_start: 0x80210010,
        data_rodata_end_exclusive: 0x80210020,
        bss_start: 0x80210020,
        bss_end_exclusive: 0x80210030,
      }]]);
      assert.throws(
        () => shiftable.verifyShiftPair(scopeEntry, baseRes, shiftRes, { shift: 0x10, overlayById: tinyOverlay, shiftedExternalTargets: null }),
        /exceeds overlay budget/,
      );
    }

    // 6. Row 3413 spans two loaders. The second slice belongs to tu_001c9050.
    {
      const slices = [
        { sectionName: '.ob64.r3413.s0', loadSlabId: 'ovl18-table-loader-001c3300' },
        { sectionName: '.ob64.r3413.s1', loadSlabId: 'ovl18-table-loader-001c9050' },
      ];
      const target = { overlayDescriptorId: null, row: { slices }, sectionName: slices[1].sectionName };
      assert.equal(shiftable.resolveTargetScope(target), 'slab:ovl18-table-loader-001c9050');
      assert.equal(shiftable.resolveTargetScope({ ...target, overlayDescriptorId: 3 }), 'ovl_03');
    }

    // 7. Copy an original word into each shifted section, leaving its symbols intact.
    {
      assert.ok(ok.dataRel32Checked >= 1, 'named .data pointer verified');
      assert.ok(ok.rodataRel32Checked >= 1, 'section-relative .rodata pointer verified');
      const named = prodA.dataRel32.find((r) => r.symName === 'g_shared_data');
      const local = prodA.rodataRel32.find((r) => r.symType === 3);
      assert.ok(named && local, 'expected named and STT_SECTION pointer records');
      for (const [section, rel] of [['data', named], ['rodata', local]]) {
        const wordOffset = (res) => {
          const sec = res.elf.sections.find((s) => s.name === `.${section}`);
          return sec.offset + res.objSectionAddr[section].get('tu_a.o') - sec.address + rel.offset;
        };
        const buffer = Buffer.from(shiftRes.elf.buffer);
        buffer.writeUInt32BE(baseRes.elf.buffer.readUInt32BE(wordOffset(baseRes)), wordOffset(shiftRes));
        const tampered = { ...shiftRes, elf: { ...shiftRes.elf, buffer } };
        assert.throws(
          () => shiftable.verifyShiftPair(scopeEntry, baseRes, tampered, { shift: 0x10, overlayById }),
          /R_MIPS_32 word did not track shifted target/,
        );
      }
    }

    // 8. A private C function may have the same name as a pinned external reference.
    {
      const scope = 'ovl_03';
      const own = [{ scope, symbol: 'own' }];
      const resident = [{ scope: 'slab:early-boot-linear', symbol: 'resident' }];
      const local = [{ scope: 'ovl_02', symbol: 'private_fn' }];
      const violations = shiftable.detectAliasPinViolations({
        scope,
        undefinedInScope: new Set(['own', 'own_alias', 'resident', 'resident_alias', 'private_fn', 'unrelated', 'unknown']),
        definedInScope: new Set(['own']),
        externalOverrides: new Map([['resident', 0x80071010]]),
        fallbackVram: new Map([
          ['own', 0x80210000], ['own_alias', 0x80210000], ['resident', 0x80071000],
          ['resident_alias', 0x80071000], ['private_fn', 0x801B0000], ['unrelated', 0x80220000],
        ]),
        shiftedCanonicalByVram: new Map([[0x80210000, own], [0x80071000, resident], [0x801B0000, local]]),
      });
      assert.deepEqual(violations, [
        { scope, alias: 'own_alias', vram: p7.hex(0x80210000), canonical: own },
        { scope, alias: 'resident_alias', vram: p7.hex(0x80071000), canonical: resident },
        { scope, alias: 'private_fn', vram: p7.hex(0x801B0000), canonical: local },
      ]);
      // Segment boundary symbols used only for HI16/LO16 DMA/cache bounds are exempt,
      // but calling or storing a pointer to one fails closed as an alias pin.
      const boundaryBase = {
        scope: 'ovl_14',
        undefinedInScope: new Set(['overlay_29a4c0_dma_text_start', 'overlay_29a4c0_bss_end']),
        definedInScope: new Set(),
        externalOverrides: new Map(),
        fallbackVram: new Map([['overlay_29a4c0_dma_text_start', 0x8022AC90], ['overlay_29a4c0_bss_end', 0x802395C0]]),
        shiftedCanonicalByVram: new Map([
          [0x8022AC90, [{ scope: 'slab:loader-dma-0029a4c0', symbol: 'func_0029A4C0' }]],
          [0x802395C0, [{ scope: 'slab:resource-dispatcher-002ae3c0', symbol: 'func_002AE3C0' }]],
        ]),
      };
      assert.deepEqual(shiftable.detectAliasPinViolations({ ...boundaryBase, calledOrPointerInScope: new Set() }), []);
      assert.deepEqual(
        shiftable.detectAliasPinViolations({ ...boundaryBase, calledOrPointerInScope: new Set(['overlay_29a4c0_bss_end']) }),
        [{ scope: 'ovl_14', alias: 'overlay_29a4c0_bss_end', vram: p7.hex(0x802395C0), canonical: [{ scope: 'slab:resource-dispatcher-002ae3c0', symbol: 'func_002AE3C0' }] }],
      );
    }

    // 9. Even a RAM-valued addend on the symbolic pointer must be skipped.
    {
      const { elf } = prodA;
      const data = elf.sections.find((s) => s.name === '.data');
      const literal = elf.symbols.find((s) => s.name === 'g_literal');
      const gfx = elf.symbols.find((s) => s.name === 'g_gfx');
      assert.equal(literal.sectionIndex, data.index);
      assert.equal(gfx.sectionIndex, data.index);
      assert.equal(elf.buffer.readUInt32BE(data.offset + gfx.value), 0x80008000);
      const expected = [{
        scope: scopeEntry.scope, section: '.data', producer: prodA.outObjRel, offset: p7.hex(literal.value), value: p7.hex(0x801B41E8),
      }];
      const scan = (input) => shiftable.scanUnrelocatedDataPointers(input, prodA.outObjRel, scopeEntry.scope);
      assert.deepEqual(scan(elf), expected);
      const buffer = Buffer.from(elf.buffer);
      const rel = prodA.dataRel32.find((r) => r.symName === 'g_shared_data');
      buffer.writeUInt32BE(0x801B41E8, data.offset + rel.offset);
      assert.deepEqual(scan({ ...elf, buffer }), expected);

      // An unrelocated RAM pointer in .rodata must also be caught.
      const roProd = compileUnprojected('tu_ro_lit', 'void *const g_ro_lit = (void *)0x801C1234;\n');
      assert.deepEqual(
        shiftable.scanUnrelocatedDataPointers(roProd.elf, roProd.outObjRel, scopeEntry.scope),
        [{ scope: scopeEntry.scope, section: '.rodata', producer: roProd.outObjRel, offset: p7.hex(0), value: p7.hex(0x801C1234) }],
      );
    }

    // 10. Direct R_MIPS_26 alias calls to globally unique functions fail closed,
    // while __ob64_r*_vram_start DMA bounds remain exempt when not called.
    {
      const uniqueGlobalFuncByVram = new Map([
        [0x801A39F0, [{ scope: 'ovl_15', symbol: 'campaign_intro_init' }]],
      ]);
      const violations = shiftable.detectAliasPinViolations({
        scope: 'slab:cold-boot-loader-00040e80',
        undefinedInScope: new Set(['D_801A39F0', '__ob64_r0790_vram_start']),
        definedInScope: new Set(),
        externalOverrides: new Map(),
        fallbackVram: new Map([['D_801A39F0', 0x801A39F0], ['__ob64_r0790_vram_start', 0x800E9C20]]),
        shiftedCanonicalByVram: new Map([[0x800E9C20, [{ scope: 'slab:boot-resource-loader-0003f1b0', symbol: 'func_0003f1b0' }]]]),
        calledOrPointerInScope: new Set(['D_801A39F0']),
        calledInScope: new Set(['D_801A39F0']),
        uniqueGlobalFuncByVram,
      });
      assert.deepEqual(violations, [{
        scope: 'slab:cold-boot-loader-00040e80',
        alias: 'D_801A39F0',
        vram: p7.hex(0x801A39F0),
        canonical: [{ scope: 'ovl_15', symbol: 'campaign_intro_init' }],
      }]);
    }

    // 11. Pairwise overlay group disjointness check rejects overlapping retail-disjoint
    // co-resident overlays and RDRAM ceiling overflows while allowing slot-sharing pairs.
    {
      const retail = new Map([
        [0, { descriptor_id: 0, text_start: 0x80197B70, bss_end_exclusive: 0x8019A670 }],
        [1, { descriptor_id: 1, text_start: 0x80197B70, bss_end_exclusive: 0x8019C000 }],
        [11, { descriptor_id: 11, text_start: 0x801F70E0, bss_end_exclusive: 0x8020A2E0 }],
        [12, { descriptor_id: 12, text_start: 0x8020A2E0, bss_end_exclusive: 0x802210C0 }],
      ]);
      const groups = [
        { physicalGroupId: 0, memberIds: [0, 1] },
        { physicalGroupId: 2, memberIds: [11, 12] },
      ];
      const okLayout = new Map([
        [0, { vramStart: 0x80197B80, vramEnd: 0x8019A680 }],
        [1, { vramStart: 0x80197B80, vramEnd: 0x8019C010 }],
        [11, { vramStart: 0x801F70F0, vramEnd: 0x8020A310 }],
        [12, { vramStart: 0x8020A310, vramEnd: 0x802210F0 }],
      ]);
      const okRes = n64.verifyOverlayGroupDisjointness(okLayout, retail, groups);
      assert.equal(okRes.overlaps.length, 0);
      assert.equal(okRes.rdramOverflows.length, 0);
      assert.equal(okRes.pairsChecked, 1);

      const badLayout = new Map(okLayout);
      badLayout.set(12, { vramStart: 0x8020A2F0, vramEnd: 0x80400010 });
      const badRes = n64.verifyOverlayGroupDisjointness(badLayout, retail, groups);
      assert.equal(badRes.overlaps.length, 1);
      assert.equal(badRes.overlaps[0].lower, 'ovl_11');
      assert.equal(badRes.overlaps[0].higher, 'ovl_12');
      assert.equal(badRes.rdramOverflows.length, 1);
    }

    // 12. Negative control: C-defined global pinned to SHN_ABS (0xFFF1) fails closed.
    {
      const absPinned = {
        ...shiftRes,
        parsed: {
          ...shiftRes.parsed,
          absNames: new Set(['g_shared_comm']),
        },
      };
      const scopedWithDefs = { ...scopeEntry, definedInScope: new Set(['g_shared_comm']) };
      assert.throws(
        () => shiftable.verifyShiftPair(scopedWithDefs, baseRes, absPinned, { shift: 0x10, overlayById, shiftedExternalTargets: null }),
        /was pinned to SHN_ABS/,
      );
    }

    // 13. Reservation-ceiling disjointness rejects ovl_09/ovl_10 reservation overlaps into
    //     retail-disjoint successors (ovl_18/ovl_11) while allowing ovl_01's union-group headroom.
    {
      const retail = new Map([
        [1, { descriptor_id: 1, text_start: 0x80197B70, bss_end_exclusive: 0x8019A7A0 }],
        [7, { descriptor_id: 7, text_start: 0x801AD5A0, bss_end_exclusive: 0x801F3000 }],
        [9, { descriptor_id: 9, text_start: 0x801FDA70, bss_end_exclusive: 0x80214F80 }],
        [18, { descriptor_id: 18, text_start: 0x80220F40, bss_end_exclusive: 0x8022A840 }],
      ]);
      const retailDescEnd = new Map([
        [1, 0x801F1510],
        [7, 0x801F3000],
        [9, 0x80220F40],
        [18, 0x802305E0],
      ]);
      const groups = [
        { physicalGroupId: 6, memberIds: [1, 7] },
        { physicalGroupId: 9, memberIds: [9, 18] },
      ];
      const badReservationLayout = new Map([
        [1, { vramStart: 0x80197B70, vramEnd: 0x8019A7A0, descriptorVramEnd: 0x801F1510 }],
        [7, { vramStart: 0x801AD5A0, vramEnd: 0x801F3000, descriptorVramEnd: 0x801F3000 }],
        [9, { vramStart: 0x801FDA80, vramEnd: 0x80214F90, descriptorVramEnd: 0x80220F50 }],
        [18, { vramStart: 0x80220F40, vramEnd: 0x8022A840, descriptorVramEnd: 0x802305E0 }],
      ]);
      const res = n64.verifyOverlayGroupDisjointness(badReservationLayout, retail, groups, retailDescEnd);
      assert.equal(res.overlaps.length, 1);
      assert.equal(res.overlaps[0].lower, 'ovl_09');
      assert.equal(res.overlaps[0].higher, 'ovl_18');
      assert.equal(res.overlaps[0].kind, 'reservation');
    }

    // 14. Co-resident overlay/slab and slab/slab disjointness rejects overlaps.
    {
      const scopeRetail = new Map([
        ['ovl_18', { vramStart: 0x80220F40, vramEnd: 0x8022A1F0, bssCeiling: 0x8022A840, hasAsmCode: false }],
        ['slab:ovl18-table-loader-001c3300', { vramStart: 0x8022A840, vramEnd: 0x80230590, bssCeiling: 0x802305D0, hasAsmCode: false }],
        ['slab:resource-loader-00213b10', { vramStart: 0x801D0840, vramEnd: 0x801E6FB0, bssCeiling: 0x801E6FB0, hasAsmCode: false }],
        ['slab:resource-loader-0022a280', { vramStart: 0x801E6FB0, vramEnd: 0x801F70D0, bssCeiling: 0x801F70D0, hasAsmCode: false }],
      ]);
      const names = [...scopeRetail.keys()];
      const badLayout = new Map([
        ['ovl_18', { vramStart: 0x80220F40, vramEnd: 0x8022B670 }],
        ['slab:ovl18-table-loader-001c3300', { vramStart: 0x8022A840, vramEnd: 0x802305D0 }],
        ['slab:resource-loader-00213b10', { vramStart: 0x801D0850, vramEnd: 0x801E70D0 }],
        ['slab:resource-loader-0022a280', { vramStart: 0x801E6FC0, vramEnd: 0x801F70E0 }],
      ]);
      const res = n64.verifyCoResidentSlabDisjointness(badLayout, scopeRetail, names);
      assert.equal(res.overlaps.length, 2);
    }

    console.log(JSON.stringify({ status: 'pass', checks: 14, syntheticProof: ok }));
  } finally {
    for (const entry of fs.readdirSync(tmp, { withFileTypes: true })) {
      assert.ok(entry.isFile(), `unexpected temporary entry ${entry.name}`);
      fs.unlinkSync(path.join(tmp, entry.name));
    }
    fs.rmdirSync(tmp);
  }
}

main();
