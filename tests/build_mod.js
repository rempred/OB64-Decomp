'use strict';

// End-to-end tests for tools/build_mod.js and tools/lib/n64_rom.js:
// 1. N64 CIC-6102 CRC calculation matches the retail US Rev 0 ROM header exactly,
//    and overlay descriptor read/write round-trips cleanly at 0x000387C0.
// 2. Zero-edit mod build produces a byte-identical 40 MiB ROM with valid CRC.
// 3. Real gameplay C edit in ovl_00 adding reachable code and rodata called from
//    func_0006947c, expanding ovl_00 into the 0xFF ROM tail, patching OverlayDescriptor[0]
//    while preserving retail reservation bounds and untouched descriptors, and updating CRC.
// 4. Negative control: mixed-ASM early-boot-linear edit fails closed.
// 5. Real RPG balance edit in resident cold-boot-loader-00040e80 (Knight base HP in
//    g_class_records[5]) patches cleanly in-place with exact ROM byte diff and valid CRC.
// 6. Overlay reservation preservation: full-mode relink of ovl_01 (fit inside retail bssEnd)
//    preserves retail vramEnd (0x801F1510) above linked bssEnd.
// 7. Negative control: shifting ovl_03 symbols called by mixed-ASM early-boot-linear fails closed.
// 8. CLI flag parsing accepts --scope/--scopes and rejects unknown flags or missing values.
// 9. Moving a resident symbol (class_get_front_row_attack_id) in cold-boot-loader-00040e80
//    discovers and patches ALL cross-scope callers across the entire ROM (panel JAL, Army Org
//    function pointer, Stage Map function pointer, and Battle Resolution JAL).
// 10. Negative control: expanding an SHN_COMMON symbol beyond its retail contract size in
//     cold-boot-loader-00040e80 rejects in-place patching (falls back and fails closed).
// 11. Negative control: growing ovl_18 by 4,096 B fails closed instead of overwriting
//     co-resident direct-DMA slabs at 0x8022A840.
// 12. Negative control: unedited --scope ovl_18 fails closed cleanly instead of corrupting
//     D_80229FA0 callbacks or overlapping 0x8022A840.
// 13. Boundary symbol regex covers *_dcache_bss_start and overlay_{a,b,c}_* symbols.
// 14. Negative control: removing a live global function (class_get_unit_size) fails closed
//     instead of zero-filling its slot while leaving dangling callers.
// 15. Negative control: removing a same-TU callback (func_0024BEA0 in ovl_11) while keeping
//     its declaration and callback table fails closed instead of aliasing stale retail VRAM.

const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const n64 = require('../tools/lib/n64_rom');
const { buildModRom, findUnrelocatedPointersInUnclaimedChunks, parseCliArgs } = require('../tools/build_mod');

const ROOT = p7.ROOT;
const BASEROM = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
const TEST_PARENT = path.join(ROOT, 'build', 'tests');

async function main() {
  if (!fs.existsSync(BASEROM)) {
    throw new Error(`Normalized baserom missing: ${BASEROM}`);
  }
  const retail = fs.readFileSync(BASEROM);

  // 1. CIC-6102 CRC matches retail US Rev 0 header; overlay descriptor round-trip;
  //    dependentScopesFor bidirectional lookup and unclaimed-pointer fail-closed check.
  assert.equal(n64.alignUp(0x8019A214, 16), 0x8019A220, 'alignUp stays unsigned 32-bit for KSEG0 VRAM');
  {
    const sampleScopes = [
      'ovl_03', 'ovl_07', 'ovl_10', 'ovl_14', 'ovl_16', 'ovl_17', 'ovl_18',
      'slab:ovl18-table-loader-001c3300', 'slab:resource-loader-00213b10', 'slab:scenario-loader-00171ea0',
    ];
    const ovl18Deps = new Set(n64.dependentScopesFor('ovl_18', sampleScopes));
    assert.ok(ovl18Deps.has('ovl_03') && ovl18Deps.has('ovl_17') && ovl18Deps.has('slab:ovl18-table-loader-001c3300'));
    const ovl10Deps = new Set(n64.dependentScopesFor('ovl_10', sampleScopes));
    assert.ok(ovl10Deps.has('ovl_14') && ovl10Deps.has('ovl_16') && ovl10Deps.has('slab:resource-loader-00213b10'));
    const ovl07Deps = new Set(n64.dependentScopesFor('ovl_07', sampleScopes));
    assert.ok(ovl07Deps.has('slab:scenario-loader-00171ea0'));

    const fakeRom = Buffer.alloc(16);
    fakeRom.writeUInt32BE(0x80197EEC, 4);
    const hits = findUnrelocatedPointersInUnclaimedChunks(
      [{ rowIndex: 1311, romStart: 0, romEnd: 16, vramStart: 0x8019A378, vramEnd: 0x8019A388, bytes: 16 }],
      fakeRom,
      [{ scope: 'ovl_00', vramStart: 0x80197B70, vramEnd: 0x8019A670 }],
    );
    assert.equal(hits.length, 1);
    assert.equal(hits[0].value, '0x80197EEC');
  }
  const retailCrc = n64.computeCic6102Crc(retail);
  assert.equal(retailCrc.crc1, retail.readUInt32BE(0x10), 'CIC-6102 CRC1 matches retail US Rev 0');
  assert.equal(retailCrc.crc2, retail.readUInt32BE(0x14), 'CIC-6102 CRC2 matches retail US Rev 0');
  const desc0 = n64.readOverlayDescriptor(retail, 0);
  assert.equal(desc0.vramStart, 0x80197B70);
  assert.equal(desc0.romStart, 0x00066E10);
  assert.equal(desc0.romEnd, 0x00069900);
  {
    const scratchBuf = Buffer.from(retail.subarray(0, 0x00040000));
    const mutated = { ...desc0, romStart: 0x0275DD40, romEnd: 0x02760A00 };
    n64.writeOverlayDescriptor(scratchBuf, 0, mutated);
    assert.deepEqual(n64.readOverlayDescriptor(scratchBuf, 0), mutated);
  }

  fs.mkdirSync(TEST_PARENT, { recursive: true });
  const tmpDir = fs.mkdtempSync(path.join(TEST_PARENT, 'build-mod-'));
  try {
    // 2. Zero-edit mod build produces exact retail ROM and valid CRC.
    const zeroOut = path.join(tmpDir, 'zero.z64');
    const zeroRes = await buildModRom({
      outRom: zeroOut,
      baserom: BASEROM,
      workDir: path.join(tmpDir, 'work-zero'),
    });
    assert.equal(zeroRes.status, 'pass');
    assert.equal(zeroRes.linkedScopes.length, 0);
    assert.equal(zeroRes.romBytes, retail.length);
    const zeroBuf = fs.readFileSync(zeroOut);
    assert.equal(p7.sha256Buffer(zeroBuf), p7.sha256Buffer(retail), 'zero-edit ROM matches retail');

    // 3. Real C edit in ovl_00 expanding code + rodata, shifting downstream functions,
    //    relocating to ROM tail, patching OverlayDescriptor[0], and updating CIC-6102 CRC.
    const targetRel = 'src/overlays/descriptor_00/background_image_decode_tasks.c';
    const origSrc = fs.readFileSync(path.join(ROOT, ...targetRel.split('/')), 'utf8');
    const extraCode = [
      'const u32 mod_test_extra_rodata[64] = {',
      '    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,',
      '    17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32,',
      '    33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48,',
      '    49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64,',
      '};',
      'u32 mod_test_added_helper(u32 idx) {',
      '    u32 acc = mod_test_extra_rodata[idx & 63];',
      '    acc += mod_test_extra_rodata[(idx + 1) & 63];',
      '    acc += mod_test_extra_rodata[(idx + 2) & 63];',
      '    return acc ^ 0x5A5A5A5AU;',
      '}',
      '',
    ].join('\n');
    const modSrcAbs = path.join(tmpDir, 'background_image_decode_tasks_mod.c');
    const modSrcRel = path.relative(ROOT, modSrcAbs).replace(/\\/g, '/');
    const hookedSrc = origSrc.replace(
      'void *func_0006947c(void)',
      'u32 mod_test_added_helper(u32 idx);\nvoid *func_0006947c(void)',
    ).replace(
      '    return (void *)result;\n}',
      '    if (mod_test_added_helper((u32)result) == 0) return (void *)0;\n    return (void *)result;\n}',
    );
    assert.notEqual(hookedSrc, origSrc, 'expected func_0006947c return hook to apply');
    fs.writeFileSync(modSrcAbs, hookedSrc + '\n' + extraCode);

    const modOut = path.join(tmpDir, 'mod_ovl00.z64');
    const modRes = await buildModRom({
      outRom: modOut,
      baserom: BASEROM,
      workDir: path.join(tmpDir, 'work-mod'),
      sourceOverrides: new Map([[targetRel, modSrcRel]]),
    });
    assert.equal(modRes.status, 'pass');
    assert.equal(modRes.romBytes, retail.length, 'expanded overlay stays within 40 MiB cartridge tail slack');
    const ovl00Patch = modRes.patchedOverlays.find((o) => o.overlayId === 0);
    assert.ok(ovl00Patch, 'expected ovl_00 to be patched');
    assert.equal(ovl00Patch.relocatedToTail, true, 'expanded ovl_00 should relocate to 0xFF ROM tail');
    assert.equal(modRes.overlayGroupDisjointness.overlaps.length, 0, 'zero physical overlay group overlaps');
    assert.equal(modRes.overlayGroupDisjointness.rdramOverflows.length, 0, 'zero RDRAM overflows');

    const modBuf = fs.readFileSync(modOut);
    const modCrc = n64.computeCic6102Crc(modBuf);
    assert.equal(modBuf.readUInt32BE(0x10), modCrc.crc1, 'patched CRC1 matches computed CIC-6102 CRC1');
    assert.equal(modBuf.readUInt32BE(0x14), modCrc.crc2, 'patched CRC2 matches computed CIC-6102 CRC2');
    assert.notEqual(modCrc.crc1, retailCrc.crc1, 'CRC1 updated after descriptor modification');

    const patchedDesc0 = n64.readOverlayDescriptor(modBuf, 0);
    assert.ok(patchedDesc0.romStart >= n64.RETAIL_ROM_TAIL_PAD_START, 'desc0 romStart moved into tail');
    assert.equal(
      patchedDesc0.romEnd - patchedDesc0.romStart,
      patchedDesc0.dataRodataEnd - patchedDesc0.vramStart,
      'desc0 ROM span matches initialized VRAM span',
    );
    assert.ok(patchedDesc0.romEnd - patchedDesc0.romStart > desc0.romEnd - desc0.romStart, 'desc0 grew');
    // Untouched descriptors 1..18 must remain identical to retail.
    for (let id = 1; id < n64.OVERLAY_DESCRIPTOR_COUNT; id += 1) {
      assert.deepEqual(
        n64.readOverlayDescriptor(modBuf, id),
        n64.readOverlayDescriptor(retail, id),
        `untouched descriptor ${id} preserved`,
      );
    }

    // 4. Negative control: mixed-ASM early-boot-linear scope fails closed.
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_boot.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad'),
        scopes: ['slab:early-boot-linear'],
      }),
      /mixes C with unreplaced ASM code/,
    );

    // 5. Real RPG balance edit in resident cold-boot-loader-00040e80 (Knight base HP 95 -> 125)
    //    links cleanly in place without shifting early-boot-linear callers.
    const classRel = 'src/engine/class_table_queries.c';
    const classOrig = fs.readFileSync(path.join(ROOT, ...classRel.split('/')), 'utf8');
    const knightBefore = '    /* 5: Knight */ {\n        (const u8 *)g_resident_names.class_knight, 1, 0, 1, 0,\n        95, 4, 0, 70,';
    const knightAfter = '    /* 5: Knight */ {\n        (const u8 *)g_resident_names.class_knight, 1, 0, 1, 0,\n        125, 4, 0, 70,';
    assert.ok(classOrig.includes(knightBefore), 'expected Knight row in class_table_queries.c');
    const classModAbs = path.join(tmpDir, 'class_table_queries_mod.c');
    const classModRel = path.relative(ROOT, classModAbs).replace(/\\/g, '/');
    fs.writeFileSync(classModAbs, classOrig.replace(knightBefore, knightAfter));

    const rpgOut = path.join(tmpDir, 'mod_rpg_knight.z64');
    const rpgRes = await buildModRom({
      outRom: rpgOut,
      baserom: BASEROM,
      workDir: path.join(tmpDir, 'work-rpg'),
      sourceOverrides: new Map([[classRel, classModRel]]),
    });
    assert.equal(rpgRes.status, 'pass');
    assert.equal(rpgRes.patchedSlabs.length, 1);
    assert.equal(rpgRes.patchedSlabs[0].mode, 'in-place');
    const rpgBuf = fs.readFileSync(rpgOut);
    const rpgCrc = n64.computeCic6102Crc(rpgBuf);
    assert.equal(rpgBuf.readUInt32BE(0x10), rpgCrc.crc1, 'RPG mod CRC1 valid');
    assert.equal(rpgBuf.readUInt32BE(0x14), rpgCrc.crc2, 'RPG mod CRC2 valid');
    // Verify exactly one byte outside the CRC header changed: 95 (0x5F) -> 125 (0x7D).
    const diffOffsets = [];
    for (let i = 0; i < retail.length; i += 1) {
      if (i >= 0x10 && i < 0x18) continue;
      if (rpgBuf[i] !== retail[i]) diffOffsets.push(i);
    }
    assert.equal(diffOffsets.length, 1, `expected exactly 1 changed gameplay byte (got ${diffOffsets.length})`);
    assert.equal(retail[diffOffsets[0]], 95);
    assert.equal(rpgBuf[diffOffsets[0]], 125);

    // 6. Overlay reservation preservation: full-mode relink of ovl_01 (with shrunk func_0006e660
    //    so linked bssEnd <= retail 0x8019A7A0) preserves retail vramEnd (0x801F1510) above BSS.
    const desc01Retail = n64.readOverlayDescriptor(retail, 1);
    assert.ok(desc01Retail.vramEnd > desc01Retail.bssEnd, 'retail ovl_01 has reservation headroom above BSS');
    const ovl01Rel = 'src/overlays/descriptor_01/sprite_sequence_player.c';
    const ovl01ModAbs = path.join(tmpDir, 'sprite_sequence_player_shrunk.c');
    const ovl01ModRel = path.relative(ROOT, ovl01ModAbs).replace(/\\/g, '/');
    fs.writeFileSync(ovl01ModAbs, '#include "game/sprite_sequence.h"\ns32 func_0006e660(SpriteSequence *sequence) { return sequence->flags != 0; }\n');
    const ovl01Out = path.join(tmpDir, 'mod_ovl01.z64');
    const ovl01Res = await buildModRom({
      outRom: ovl01Out,
      baserom: BASEROM,
      workDir: path.join(tmpDir, 'work-ovl01'),
      scopes: ['ovl_01'],
      sourceOverrides: new Map([[ovl01Rel, ovl01ModRel]]),
    });
    assert.equal(ovl01Res.status, 'pass');
    const ovl01Buf = fs.readFileSync(ovl01Out);
    const desc01Mod = n64.readOverlayDescriptor(ovl01Buf, 1);
    assert.ok(
      desc01Mod.vramEnd >= desc01Retail.vramEnd,
      `ovl_01 vramEnd (${p7.hex(desc01Mod.vramEnd)}) must preserve retail reservation (${p7.hex(desc01Retail.vramEnd)})`,
    );
    assert.ok(
      desc01Mod.bssEnd <= desc01Retail.bssEnd,
      `ovl_01 bssEnd (${p7.hex(desc01Mod.bssEnd)}) stays disjoint from 0x8019A7A0 slabs`,
    );

    // 7. Negative control: shifting ovl_03 symbols called by mixed-ASM early-boot-linear fails closed.
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_ovl03.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad-ovl03'),
        scopes: ['ovl_03'],
      }),
      /referenced by mixed-ASM scope/,
    );

    // 8. CLI flag parsing accepts --scope and --scopes, and rejects unknown flags / missing values.
    assert.deepEqual(parseCliArgs(['--scope', 'ovl_00', '--json']).opts.scopes, ['ovl_00']);
    assert.deepEqual(parseCliArgs(['--scopes', 'ovl_00,ovl_18']).opts.scopes, ['ovl_00', 'ovl_18']);
    assert.throws(() => parseCliArgs(['--unknown-flag']), /Unknown argument/);
    assert.throws(() => parseCliArgs(['--out']), /Missing value/);

    // 9. Global cross-scope reverse-caller discovery: shrinking class_get_movement_type in
    //    class_table_queries.c shifts class_get_front_row_attack_id (0x8016DC2C -> 0x8016DBE4)
    //    and must update ALL callers across the ROM: intra-slab panel JAL (0x00055F14),
    //    Army Org function pointer (0x000DBDD8), Stage Map function pointer (0x001641EC),
    //    and Battle Resolution JAL (0x00231964).
    const moveBefore = 'u8 class_get_movement_type(int primary_class_id, int secondary_class_id)\n{\n    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, movement_type);\n}';
    const moveAfter = 'u8 class_get_movement_type(int primary_class_id, int secondary_class_id)\n{\n    return (u8)(primary_class_id + secondary_class_id);\n}';
    assert.ok(classOrig.includes(moveBefore), 'expected class_get_movement_type body');
    const classShiftAbs = path.join(tmpDir, 'class_table_queries_shift.c');
    const classShiftRel = path.relative(ROOT, classShiftAbs).replace(/\\/g, '/');
    fs.writeFileSync(classShiftAbs, classOrig.replace(moveBefore, moveAfter));
    const intraOut = path.join(tmpDir, 'mod_intra_slab_shift.z64');
    const intraRes = await buildModRom({
      outRom: intraOut,
      baserom: BASEROM,
      workDir: path.join(tmpDir, 'work-intra-shift'),
      sourceOverrides: new Map([[classRel, classShiftRel]]),
    });
    assert.equal(intraRes.status, 'pass');
    const intraSlab = intraRes.patchedSlabs.find((s) => s.scope === 'slab:cold-boot-loader-00040e80');
    assert.ok(intraSlab && intraSlab.mode === 'in-place', 'expected in-place slab patch');
    assert.ok(
      intraSlab.producers.includes('src/engine/panel_text_input_and_motion.c'),
      `expected intra-slab caller panel_text_input_and_motion.c to be re-linked (got ${intraSlab.producers.join(', ')})`,
    );
    const intraBuf = fs.readFileSync(intraOut);
    assert.equal(intraBuf.readUInt32BE(0x00055F14), 0x0C05B6F9, 'panel JAL updated to 0x8016DBE4');
    assert.equal(intraBuf.readUInt32BE(0x000DBDD8), 0x8016DBE4, 'Army Org fn ptr updated to 0x8016DBE4');
    assert.equal(intraBuf.readUInt32BE(0x001641EC), 0x8016DBE4, 'Stage Map fn ptr updated to 0x8016DBE4');
    assert.equal(intraBuf.readUInt32BE(0x00231964), 0x0C05B6F9, 'Battle Resolution JAL updated to 0x8016DBE4');
    // Verify projected callers preserved .rodata VMA and alignment (zero unintended corruption).
    assert.equal(intraBuf.readUInt32BE(0x000CF704), 0x3C01801F, 'army_org_class_change_preview .rodata HI16 preserved');
    assert.equal(intraBuf.readUInt32BE(0x000CF708), 0xD4200530, 'army_org_class_change_preview .rodata LO16 preserved');
    assert.equal(intraBuf.readUInt32BE(0x000DC410), 0x41F00000, 'army_org_roster_render .rodata double preserved');
    // Count EVERY changed 4-byte word outside class_table_queries.c .text (0x43100..0x44090) and CRC header.
    const externalChangedWords = [];
    for (let off = 0; off < retail.length; off += 4) {
      if (off >= 0x10 && off < 0x18) continue;
      if (off >= 0x00043100 && off < 0x00044090) continue;
      if (intraBuf.readUInt32BE(off) !== retail.readUInt32BE(off)) externalChangedWords.push(off);
    }
    assert.equal(
      externalChangedWords.length,
      50,
      `expected exactly 50 relocated caller words across 13 scopes (got ${externalChangedWords.length})`,
    );

    // 10. Negative control: expanding an SHN_COMMON symbol (D_801951A1, retail 1 B) beyond its
    //     bssContract size must NOT patch in place (must fall back and fail closed on mixed-ASM refs).
    const flagsRel = 'src/engine/stage_flags_and_command_blocks.c';
    const flagsOrig = fs.readFileSync(path.join(ROOT, ...flagsRel.split('/')), 'utf8');
    const flagsModSrc = flagsOrig
      .replace('u8 D_801951A1;', 'u8 D_801951A1[64];')
      .replace('D_801951A1 |= 1;', 'D_801951A1[0] |= 1;');
    assert.notEqual(flagsModSrc, flagsOrig, 'expected D_801951A1 replacement');
    const flagsModAbs = path.join(tmpDir, 'stage_flags_common_grow.c');
    const flagsModRel = path.relative(ROOT, flagsModAbs).replace(/\\/g, '/');
    fs.writeFileSync(flagsModAbs, flagsModSrc);
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_common_grow.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-common-grow'),
        sourceOverrides: new Map([[flagsRel, flagsModRel]]),
      }),
      /referenced by mixed-ASM scope|exceeds its retail/,
    );

    // 11. Negative control: growing ovl_18 by 4,096 B fails closed instead of overwriting
    //     co-resident direct-DMA tutorial slabs at 0x8022A840.
    const tutRel = 'src/overlays/descriptor_18/tutorial_script_interpreter.c';
    const tutOrig = fs.readFileSync(path.join(ROOT, ...tutRel.split('/')), 'utf8');
    const tutModAbs = path.join(tmpDir, 'tutorial_script_interpreter_grow.c');
    const tutModRel = path.relative(ROOT, tutModAbs).replace(/\\/g, '/');
    fs.writeFileSync(tutModAbs, tutOrig + '\nu32 mod_test_ovl18_bloat[1024] = { 1, 2, 3, 4 };\n');
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_ovl18_grow.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad-ovl18-grow'),
        sourceOverrides: new Map([[tutRel, tutModRel]]),
      }),
      /fixed-storage address collision|co-resident overlay\/slab disjointness/,
    );

    // 12. Negative control: unedited --scope ovl_18 fails closed cleanly instead of silently
    //     colliding D_8022A1F0 with D_80229FA0 or overlapping 0x8022A840.
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_ovl18_full.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad-ovl18-full'),
        scopes: ['ovl_18'],
      }),
      /fixed-storage address collision|co-resident overlay\/slab disjointness/,
    );

    // 13. Boundary symbol contract: check_shiftable and build_mod both cover *_dcache_bss_start
    //     and overlay_{a,b,c}_* symbols consistently.
    {
      const shiftable = require('../tools/check_shiftable');
      assert.ok(shiftable.SEGMENT_BOUNDARY_SYMBOL_RE.test('cold_213b10_dcache_bss_start'));
      assert.ok(shiftable.SEGMENT_BOUNDARY_SYMBOL_RE.test('overlay_a_dcache_bss_start'));
      assert.ok(shiftable.SEGMENT_BOUNDARY_SYMBOL_RE.test('overlay_c_bss_end'));
      const bmSrc = fs.readFileSync(path.join(ROOT, 'tools', 'build_mod.js'), 'utf8');
      assert.ok(bmSrc.includes('dcache_bss_start'), 'expected dcache_bss_start boundary tracking');
      assert.ok(bmSrc.includes("'slab:scenario-loader-00171ea0': 'a'"), 'expected overlay_a scenario mapping');
      assert.ok(bmSrc.includes("'slab:scenario-loader-001a2c20': 'b'"), 'expected overlay_b scenario mapping');
      assert.ok(bmSrc.includes("'slab:scenario-loader-001b2670': 'c'"), 'expected overlay_c scenario mapping');
    }

    // 14. Negative control: removing a live global function (class_get_unit_size) fails closed
    //     instead of zero-filling its retail slot while leaving 42 dangling callers.
    const removeBefore = 'u8 class_get_unit_size(int primary_class_id, int secondary_class_id)\n{\n    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, unit_size);\n}';
    assert.ok(classOrig.includes(removeBefore), 'expected class_get_unit_size definition');
    const classRemovedAbs = path.join(tmpDir, 'class_table_queries_removed.c');
    const classRemovedRel = path.relative(ROOT, classRemovedAbs).replace(/\\/g, '/');
    fs.writeFileSync(classRemovedAbs, classOrig.replace(removeBefore, '/* removed class_get_unit_size */'));
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_removed_sym.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad-removed'),
        sourceOverrides: new Map([[classRel, classRemovedRel]]),
      }),
      /removed global symbol\(s\) still have live callers.*class_get_unit_size/,
    );

    // 15. Negative control: removing a same-TU callback (func_0024BEA0 in ovl_11) whose
    //     retail reference was section-relative R_MIPS_32 fails closed via fresh undefinedRefs.
    const cbRel = 'src/overlays/descriptor_11/effect_target_placement_and_object_factories.c';
    const cbOrig = fs.readFileSync(path.join(ROOT, ...cbRel.split('/')), 'utf8');
    const cbBefore = 's32 func_0024BEA0(s32 position)\n{\n    return (position - 47) / 4 * 38 - 171;\n}';
    assert.ok(cbOrig.includes(cbBefore), 'expected func_0024BEA0 definition');
    const cbRemovedAbs = path.join(tmpDir, 'effect_cb_removed.c');
    const cbRemovedRel = path.relative(ROOT, cbRemovedAbs).replace(/\\/g, '/');
    fs.writeFileSync(cbRemovedAbs, cbOrig.replace(cbBefore, '/* removed func_0024BEA0 */'));
    await assert.rejects(
      () => buildModRom({
        outRom: path.join(tmpDir, 'bad_removed_same_tu_cb.z64'),
        baserom: BASEROM,
        workDir: path.join(tmpDir, 'work-bad-removed-cb'),
        sourceOverrides: new Map([[cbRel, cbRemovedRel]]),
      }),
      /removed global symbol\(s\) still have live callers.*func_0024BEA0/,
    );

    console.log(JSON.stringify({
      status: 'pass',
      checks: 15,
      ovl00Patch,
      rpgPatch: { mode: rpgRes.patchedSlabs[0].mode, diffRomOffset: p7.hex(diffOffsets[0]), before: 95, after: 125 },
      crossScopeCallersUpdated: {
        scopesLinked: intraRes.linkedScopes.length,
        exactExternalChangedWords: externalChangedWords.length,
        panelJal: p7.hex(intraBuf.readUInt32BE(0x00055F14)),
        armyOrgPtr: p7.hex(intraBuf.readUInt32BE(0x000DBDD8)),
        stageMapPtr: p7.hex(intraBuf.readUInt32BE(0x001641EC)),
        battleJal: p7.hex(intraBuf.readUInt32BE(0x00231964)),
      },
      ovl01ReservedVramEnd: p7.hex(desc01Mod.vramEnd),
      linkedScopes: modRes.linkedScopes,
      crc1: modRes.crc1,
      crc2: modRes.crc2,
    }));
  } finally {
    fs.rmSync(tmpDir, { recursive: true, force: true });
  }
}

main().catch((err) => {
  console.error(err.stack || err.message || String(err));
  process.exit(1);
});
