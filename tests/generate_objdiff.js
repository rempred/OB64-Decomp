#!/usr/bin/env node
'use strict';

const assert = require('assert/strict');
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const {
  generateObjdiff,
  buildBaseObject,
  compileRawUnitObject,
  writeScopedSymbolTables,
  mergeContiguousSlices,
  pruneStaleObjects,
  parseArgs,
  moduleKeyForSlice,
  moduleLabelForKey,
} = require('../tools/generate_objdiff');
const { resolveLocalTools } = require('../tools/lib/local_tools');
const { loadCompilerProfiles } = require('../tools/lib/compiler_profiles');

const ROOT = path.resolve(__dirname, '..');

function readElf32BeSectionNames(buf) {
  assert.ok(Buffer.isBuffer(buf) && buf.length >= 52);
  assert.equal(buf.subarray(0, 4).toString('binary'), '\x7fELF');
  assert.equal(buf[4], 1, 'ELFCLASS32');
  assert.equal(buf[5], 2, 'ELFDATA2MSB');
  assert.equal(buf.readUInt16BE(16), 1, 'ET_REL');
  assert.equal(buf.readUInt16BE(18), 8, 'EM_MIPS');
  const shoff = buf.readUInt32BE(32);
  const shentsize = buf.readUInt16BE(46);
  const shnum = buf.readUInt16BE(48);
  const shstrndx = buf.readUInt16BE(50);
  const shstrHdr = shoff + shstrndx * shentsize;
  const shstrOff = buf.readUInt32BE(shstrHdr + 16);
  const shstrSize = buf.readUInt32BE(shstrHdr + 20);
  const shstr = buf.subarray(shstrOff, shstrOff + shstrSize);
  const sections = [];
  for (let i = 0; i < shnum; i++) {
    const p = shoff + i * shentsize;
    const nameOff = buf.readUInt32BE(p);
    let end = nameOff;
    while (end < shstr.length && shstr[end] !== 0) end++;
    sections.push({
      name: shstr.subarray(nameOff, end).toString('ascii'),
      offset: buf.readUInt32BE(p + 16),
      size: buf.readUInt32BE(p + 20),
    });
  }
  return sections;
}

async function run() {
  let checks = 0;

  // 1. CLI option parsing and module label helpers (works in ROM-less CI)
  const parsed = parseArgs([
    '--out', 'build/x',
    '--config', 'build/x/objdiff.json',
    '--index', 'build/x/unit-index.json',
    '--build-base', 'build/x/base/a.o',
    '--fresh-compile',
    '--json',
  ]);
  assert.equal(parsed.outDir, 'build/x');
  assert.equal(parsed.configPath, 'build/x/objdiff.json');
  assert.equal(parsed.indexPath, 'build/x/unit-index.json');
  assert.equal(parsed.buildBase, 'build/x/base/a.o');
  assert.equal(parsed.freshCompile, true);
  assert.equal(parsed.includeHybrid, false);
  assert.equal(parsed.json, true);
  assert.throws(() => parseArgs(['--unknown']), /Unknown option/);
  assert.throws(() => parseArgs(['--build-base']), /requires a value/);
  assert.throws(() => parseArgs(['--out']), /requires a value/);
  assert.equal(moduleKeyForSlice({ placementKind: 'overlay', overlayDescriptorId: 7 }), 'ovl_07');
  assert.equal(moduleLabelForKey('scenario-loader-00165fc0'), 'Scenario 165FC0');
  checks++;

  // 2. Scoped symbol table isolation, MMIO filtering, and interior exclusions (ROM-less CI)
  const tmpBase = path.join(ROOT, 'build', 'tests');
  fs.mkdirSync(tmpBase, { recursive: true });
  const tmp = fs.mkdtempSync(path.join(tmpBase, 'objdiff-'));
  try {
    const symsDir = path.join(tmp, 'syms');
    const symFiles = writeScopedSymbolTables({
      symsDir,
      fnsByScope: new Map([
        ['early-boot-linear', [{ name: 'boot_fn', vram: 0x80071000, size: 0x40 }]],
        ['ovl_01', [{ name: 'ovl1_fn', vram: 0x80198000, size: 0x80 }]],
        ['ovl_02', [{ name: 'ovl2_fn', vram: 0x80198000, size: 0x60 }]],
        ['ovl_10', [{ name: 'ovl10_fn', vram: 0x801B0000, size: 0x40 }]],
        ['resource-loader-00213b10', [{ name: 'battle_fn', vram: 0x801D1000, size: 0x40 }]],
      ]),
      textSpansByScope: new Map([
        ['early-boot-linear', [[0x80071000, 0x80071040]]],
        ['ovl_01', [[0x80198000, 0x80198080]]],
        ['ovl_02', [[0x80198000, 0x80198060]]],
        ['ovl_10', [[0x801B0000, 0x801B0040]]],
        ['resource-loader-00213b10', [[0x801D1000, 0x801D1040]]],
      ]),
      auxRodataByScope: new Map([
        ['ovl_01', [[0x801A0000, 0x801A0040]]],
      ]),
      namedDataByScope: new Map([
        ['ovl_01', [{ name: 'ovl1_data', vram: 0x801A1000, size: 0x20 }]],
      ]),
      linkageSymbols: [
        { name: 'D_A4040000', address: '0xA4040000' }, // MMIO must be excluded
        { name: 'D_80198020', address: '0x80198020' }, // Inside ovl1_fn text span: excluded in ovl_01
        { name: 'D_801A0010', address: '0x801A0010' }, // Inside aux rodata: excluded in ovl_01
        { name: 'D_801A1008', address: '0x801A1008' }, // Inside named data: excluded in ovl_01
        { name: 'g_func_000c4a40_class_records', address: '0x800C0000' }, // Scoped alias loses to canonical
        { name: 'g_valid_ram', address: '0x800C0000' }, // Valid KSEG0 RAM symbol: included
      ],
    });
    const ovl1Text = fs.readFileSync(symFiles.get('ovl_01'), 'utf8');
    const ovl2Text = fs.readFileSync(symFiles.get('ovl_02'), 'utf8');
    const battleText = fs.readFileSync(symFiles.get('resource-loader-00213b10'), 'utf8');
    assert.ok(ovl1Text.includes('boot_fn = 0x80071000; // type:func size:0x40'));
    assert.ok(ovl1Text.includes('ovl1_fn = 0x80198000; // type:func size:0x80'));
    assert.ok(!ovl1Text.includes('ovl2_fn'), 'ovl_01 must not see ovl_02 symbols');
    assert.ok(ovl2Text.includes('ovl2_fn = 0x80198000; // type:func size:0x60'));
    assert.ok(!ovl2Text.includes('ovl1_fn'), 'ovl_02 must not see ovl_01 symbols');
    assert.ok(battleText.includes('ovl10_fn = 0x801B0000; // type:func size:0x40'), 'battle loader must see co-resident ovl_10');
    assert.ok(!ovl1Text.includes('D_A4040000'), 'KSEG1 MMIO registers must be excluded');
    assert.ok(!ovl1Text.includes('D_80198020'), 'Interior text-span addresses must be excluded');
    assert.ok(!ovl1Text.includes('D_801A0010'), 'Interior aux rodata addresses must be excluded');
    assert.ok(!ovl1Text.includes('D_801A1008'), 'Interior named data addresses must be excluded');
    assert.ok(ovl1Text.includes('ovl1_data = 0x801A1000;'));
    assert.ok(ovl1Text.includes('g_valid_ram = 0x800C0000;'));
    assert.ok(!ovl1Text.includes('g_func_000c4a40_class_records'), 'Canonical global must outrank scoped alias');
    checks++;

    // 3. Reject unauthenticated inputs before loading local tools, even in ROM-less CI.
    const fakeRomPath = path.join(tmp, 'wrong.z64');
    const statePath = path.join(tmp, 'state.json');
    const fakeOptions = {
      romPath: fakeRomPath,
      statePath,
      outDir: path.join(tmp, 'fake-out'),
      configPath: path.join(tmp, 'fake.json'),
    };
    fs.writeFileSync(fakeRomPath, 'wrong ROM');
    fs.writeFileSync(statePath, JSON.stringify({ output: tmp }));
    fs.writeFileSync(path.join(tmp, 'build-report.json'), '{}\n');
    await assert.rejects(generateObjdiff(fakeOptions), /Baserom SHA-256 mismatch/);
    await assert.rejects(generateObjdiff({ ...fakeOptions, skipRomHashCheck: true }), /Build report SHA-256 mismatch/);
    fs.writeFileSync(statePath, JSON.stringify({ output: tmp, buildReport: { sha256: '0'.repeat(64) } }));
    await assert.rejects(generateObjdiff({ ...fakeOptions, skipRomHashCheck: true }), /Build report SHA-256 mismatch/);
    assert.ok(!fs.existsSync(fakeOptions.outDir));
    checks++;

    // 4. Only unindexed regular objects are disposable. Leave linked directories alone.
    const objects = path.join(tmp, 'objects');
    const oldDir = path.join(objects, 'old', 'nested');
    const expected = path.join(objects, 'keep.o');
    const outside = path.join(tmp, 'outside');
    const link = path.join(objects, 'linked');
    fs.mkdirSync(oldDir, { recursive: true });
    fs.mkdirSync(outside);
    fs.writeFileSync(expected, 'keep');
    fs.writeFileSync(path.join(objects, 'stale.o'), 'stale');
    fs.writeFileSync(path.join(oldDir, 'stale.o'), 'stale');
    fs.writeFileSync(path.join(objects, 'keep.s'), 'assembly');
    fs.writeFileSync(path.join(outside, 'protected.o'), 'protected');
    fs.symlinkSync(outside, link, process.platform === 'win32' ? 'junction' : 'dir');
    try {
      pruneStaleObjects(objects, new Set([expected]));
      pruneStaleObjects(link, new Set());
      assert.equal(fs.readFileSync(expected, 'utf8'), 'keep');
      assert.ok(!fs.existsSync(path.join(objects, 'stale.o')));
      assert.ok(!fs.existsSync(path.join(objects, 'old')));
      assert.ok(fs.existsSync(path.join(objects, 'keep.s')));
      assert.ok(fs.lstatSync(link).isSymbolicLink());
      assert.equal(fs.readFileSync(path.join(outside, 'protected.o'), 'utf8'), 'protected');
    } finally {
      fs.unlinkSync(link);
    }
    const emptyRoot = path.join(tmp, 'empty');
    fs.mkdirSync(emptyRoot);
    fs.writeFileSync(path.join(emptyRoot, 'last.o'), 'stale');
    pruneStaleObjects(emptyRoot, new Set());
    assert.deepEqual(fs.readdirSync(emptyRoot), []);
    checks++;

    // 5. Real-toolchain end-to-end test (runs when baserom + build/current + local-tools exist)
    const realState = path.join(ROOT, 'build', 'current', 'state.json');
    const realRom = path.join(ROOT, 'build', 'baserom.us_rev0.z64');
    const realLocalTools = path.join(ROOT, 'config', 'local-tools.json');
    if (fs.existsSync(realState) && fs.existsSync(realRom) && fs.existsSync(realLocalTools)) {
      const selected = new Set([
        'lib/loader_00079730/world_map_controller', // kmc-o2 with .rodata jump tables
        'lib/loader_0023b220/class_demo_scene',     // mixed aux + named .rodata ordering and alignment
        'lib/loader_0023b220/class_demo_attack_sequence', // 4-byte-aligned named .rodata (84 B)
        'boot/tu_00002798',                         // bssContract commonSymbols (g_bits_buffer)
        'boot/tu_0000fc80',                         // kmc-o0
        'lib/sin',                                  // ido-5.3-o2-mips2 with .rodata doubles
        'battle/battle_update_actor_command_states', // compilation-group jump table
        'lib/audio_driver_0001c9f0',                // mixed literals and a table at a nonzero offset
        'lib/army_org_navigate_help_points',        // ASM-owned retained literals
        'lib/lookatref_00021eb0',                   // compilation-group retained literals
        'asm/lib/rand',                             // ASM (reverted from legacy HYBRID_C; must omit base_path)
        'asm/lib/__osDisableInt',                   // ASM with COP0 instructions (must omit base_path)
      ]);
      const realOut = path.join(tmp, 'real-out');
      const realCfg = path.join(tmp, 'objdiff.json');
      const unselected = path.join(realOut, 'target', 'unselected.o');
      fs.mkdirSync(path.dirname(unselected), { recursive: true });
      fs.writeFileSync(unselected, 'unselected');
      const res = await generateObjdiff({
        outDir: realOut,
        configPath: realCfg,
        unitFilter: (name) => selected.has(name),
      });
      assert.equal(fs.readFileSync(unselected, 'utf8'), 'unselected');
      assert.equal(res.stats.totalUnits, selected.size);
      assert.equal(res.stats.pureCUnits, 10);
      assert.equal(res.stats.hybridUnits, 0);
      assert.equal(res.stats.asmUnits, 2);
      assert.equal(res.stats.retainedLiteralUnits, 2);
      assert.equal(res.stats.retainedLiteralBytes, 32);

      const cfg = JSON.parse(fs.readFileSync(realCfg, 'utf8'));
      assert.equal(cfg.build_base, true);
      assert.equal(cfg.build_target, false);
      assert.ok(cfg.watch_patterns.includes('third_party/lha/ob64/**/*.c'));
      assert.ok(cfg.custom_make && Array.isArray(cfg.custom_args) && cfg.custom_args.includes('--build-base'));

      const wmc = cfg.units.find((u) => u.name === 'lib/loader_00079730/world_map_controller');
      const tu241610 = cfg.units.find((u) => u.name === 'lib/loader_0023b220/class_demo_scene');
      const tu23b680 = cfg.units.find((u) => u.name === 'lib/loader_0023b220/class_demo_attack_sequence');
      const sinU = cfg.units.find((u) => u.name === 'lib/sin');
      const randU = cfg.units.find((u) => u.name === 'asm/lib/rand');
      const asmU = cfg.units.find((u) => u.name === 'asm/lib/__osDisableInt');
      assert.ok(wmc && wmc.base_path && wmc.metadata.complete === undefined);
      assert.ok(tu241610 && tu241610.base_path);
      assert.ok(tu23b680 && tu23b680.base_path);
      assert.ok(sinU && sinU.base_path);
      assert.ok(randU && !randU.base_path, 'ASM must omit base_path');
      assert.ok(asmU && !asmU.base_path, 'ASM must omit base_path');

      // Compare the raw bytes even when the CLI omits the data score for a writable section.
      for (const [name, bytes] of [['battle/battle_update_actor_command_states', 240], ['lib/audio_driver_0001c9f0', 64]]) {
        const unit = cfg.units.find((u) => u.name === name);
        const [target, base] = [unit.target_path, unit.base_path].map((obj) => {
          const buf = fs.readFileSync(path.join(tmp, obj));
          const ro = readElf32BeSectionNames(buf).find((s) => s.name === '.rodata');
          assert.equal(ro?.size, bytes, obj);
          return buf.subarray(ro.offset, ro.offset + ro.size);
        });
        assert.deepEqual(target, base, name);
      }
      for (const name of ['lib/army_org_navigate_help_points', 'lib/lookatref_00021eb0']) {
        const retained = cfg.units.find((u) => u.name === name);
        const sections = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, retained.target_path)));
        assert.ok(!sections.some((s) => s.name === '.rodata' && s.size), name);
      }

      // Verify both target.o and base.o are genuine relocatable ELF objects with .rel.text
      const wmcTargetSecs = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, wmc.target_path)));
      const wmcBaseSecs = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, wmc.base_path)));
      assert.ok(wmcTargetSecs.some((s) => s.name === '.rel.text' && s.size > 0), 'target.o must have real .rel.text');
      assert.ok(wmcBaseSecs.some((s) => s.name === '.rel.text' && s.size > 0), 'base.o must have real .rel.text');
      assert.ok(wmcTargetSecs.some((s) => s.name === '.rodata' && s.size === 560));
      assert.ok(wmcBaseSecs.some((s) => s.name === '.rodata' && s.size === 560));

      // Verify mixed aux + named .rodata and 4-byte-aligned .rodata section size parity
      const t241610Ro = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, tu241610.target_path))).find((s) => s.name === '.rodata');
      const b241610Ro = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, tu241610.base_path))).find((s) => s.name === '.rodata');
      assert.ok(t241610Ro && b241610Ro && t241610Ro.size === b241610Ro.size && t241610Ro.size === 48);
      const t23b680Ro = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, tu23b680.target_path))).find((s) => s.name === '.rodata');
      const b23b680Ro = readElf32BeSectionNames(fs.readFileSync(path.join(tmp, tu23b680.base_path))).find((s) => s.name === '.rodata');
      assert.ok(t23b680Ro && b23b680Ro && t23b680Ro.size === b23b680Ro.size && t23b680Ro.size === 84);

      // Verify Tier 2 bssContract commonSymbols propagate into scoped symbol tables
      const bootSyms = fs.readFileSync(path.join(realOut, 'syms', 'early-boot-linear.txt'), 'utf8');
      assert.ok(bootSyms.includes('g_bits_buffer = 0x800AEFB0;'), 'bssContract commonSymbols must be in scoped symbol table');
      checks++;

      // 6. Live --build-base on KMC-O2 and IDO 5.3 + fail-closed unknown target + negative control + PURE_C gate
      const builtWmc = buildBaseObject(wmc.base_path, { indexPath: res.indexPath });
      assert.equal(builtWmc.profileId, 'kmc-o2');
      assert.equal(builtWmc.sourceClass, 'PURE_C');

      const builtSin = buildBaseObject(sinU.base_path, { indexPath: res.indexPath });
      assert.equal(builtSin.profileId, 'ido-5.3-o2-mips2');
      assert.equal(builtSin.sourceClass, 'PURE_C');

      assert.throws(() => buildBaseObject('build/objdiff/base/not_in_index.o', { indexPath: res.indexPath }), /not in objdiff unit index/);

      // Negative control: mutate a temporary copy of hypotf.c and verify compiled .text differs
      const localTools = resolveLocalTools({ readOnly: true });
      const toolchainConfig = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'toolchain.json'), 'utf8'));
      const phase8Cfg = JSON.parse(fs.readFileSync(path.join(ROOT, 'config', 'phase8', 'matching-c.json'), 'utf8'));
      const compilerProfiles = loadCompilerProfiles(phase8Cfg.compiler, { expectedProfile: 'us-rev0' });
      const assemblerPath = path.join(ROOT, ...toolchainConfig.localRoot.split('/'), ...toolchainConfig.tools.assembler.split('/'));

      const origC = fs.readFileSync(path.join(ROOT, 'src', 'lib', 'hypotf.c'), 'utf8');
      const goodSrc = path.join(tmp, 'good_hypotf.c');
      const mutSrc = path.join(tmp, 'mut_hypotf.c');
      const hybridSrc = path.join(tmp, 'hybrid_bad.c');
      fs.writeFileSync(goodSrc, origC, 'utf8');
      fs.writeFileSync(mutSrc, origC.replace('x * x + y * y', 'x * x - y * y'), 'utf8');
      fs.writeFileSync(hybridSrc, 'int f(void) { __asm__("nop"); return 0; }\n', 'utf8');

      const goodObj = path.join(tmp, 'good.o');
      const mutObj = path.join(tmp, 'mut.o');
      compileRawUnitObject({
        sourcePath: path.relative(ROOT, goodSrc).replace(/\\/g, '/'),
        profileId: 'ido-5.3-o2-mips2',
        outObjPath: goodObj,
        localTools,
        compilerProfiles,
        toolchainConfig,
        assemblerPath,
      });
      compileRawUnitObject({
        sourcePath: path.relative(ROOT, mutSrc).replace(/\\/g, '/'),
        profileId: 'ido-5.3-o2-mips2',
        outObjPath: mutObj,
        localTools,
        compilerProfiles,
        toolchainConfig,
        assemblerPath,
      });
      const goodBuf = fs.readFileSync(goodObj);
      const mutBuf = fs.readFileSync(mutObj);
      const goodText = readElf32BeSectionNames(goodBuf).find((s) => s.name === '.text');
      const mutText = readElf32BeSectionNames(mutBuf).find((s) => s.name === '.text');
      assert.ok(
        !goodBuf.subarray(goodText.offset, goodText.offset + goodText.size)
          .equals(mutBuf.subarray(mutText.offset, mutText.offset + mutText.size)),
        'Mutated C source must compile to different .text bytes'
      );

      assert.throws(() => compileRawUnitObject({
        sourcePath: path.relative(ROOT, hybridSrc).replace(/\\/g, '/'),
        profileId: 'kmc-o2',
        outObjPath: path.join(tmp, 'hybrid.o'),
        localTools,
        compilerProfiles,
        toolchainConfig,
        assemblerPath,
      }), /Source policy rejected/);
      checks++;

      // 7. Real objdiff-cli verification when local binary is present
      const objdiffCli = path.join(ROOT, 'build', 'objdiff', 'bin', 'objdiff-cli.exe');
      if (fs.existsSync(objdiffCli)) {
        const rep = JSON.parse(execFileSync(objdiffCli, ['report', 'generate', '-p', tmp, '-o', '-', '-f', 'json'], {
          cwd: ROOT,
          encoding: 'utf8',
          maxBuffer: 16 * 1024 * 1024,
        }));
        const byName = new Map(rep.units.map((u) => [u.name, u]));
        assert.equal(byName.get('battle/battle_update_actor_command_states').measures.matched_data_percent, 100);
        assert.equal(byName.get('lib/loader_00079730/world_map_controller').measures.matched_code_percent, 100);
        assert.equal(byName.get('lib/loader_00079730/world_map_controller').measures.matched_data_percent, 100);
        assert.equal(byName.get('lib/loader_0023b220/class_demo_scene').measures.matched_code_percent, 100);
        assert.equal(byName.get('lib/loader_0023b220/class_demo_scene').measures.matched_data_percent, 100);
        assert.equal(byName.get('lib/loader_0023b220/class_demo_attack_sequence').measures.matched_code_percent, 100);
        assert.equal(byName.get('lib/loader_0023b220/class_demo_attack_sequence').measures.matched_data_percent, 100);
        assert.equal(byName.get('boot/tu_00002798').measures.matched_code_percent, 100);
        assert.equal(byName.get('boot/tu_0000fc80').measures.matched_code_percent, 100);
        assert.equal(byName.get('lib/sin').measures.matched_code_percent, 100);
        assert.equal(byName.get('lib/sin').measures.matched_data_percent, 100);
        assert.equal(byName.get('asm/lib/rand').measures.matched_code_percent || 0, 0);
        assert.equal(byName.get('asm/lib/__osDisableInt').measures.matched_code_percent || 0, 0);
        checks++;
      }
    }

    // 8. Preserve verified extents and explicit interior references (ROM-less CI).
    const typed = writeScopedSymbolTables({
      symsDir: path.join(tmp, 'typed'),
      fnsByScope: new Map([['ovl_01', []], ['ovl_03', []], ['ovl_07', []]]),
      textSpansByScope: new Map([['ovl_01', [[0x80193BD0, 0x80193BD8]]]]),
      auxRodataByScope: new Map(),
      namedDataByScope: new Map([
        ['ovl_03', [
          { name: 'partner_data', vram: 0x801A1000, size: 0x18 },
          { name: 'D_80193C16', vram: 0x80193C16, size: 2 },
          { name: 'partial', vram: 0x801A2000, size: 0x30, split: true },
        ]],
      ]),
      linkageSymbols: [
        { name: 'g_player_character_records', address: '0x80193BC0' },
        { name: 'D_80193BD1', address: '0x80193BD1' },
        { name: 'D_80193C12', address: '0x80193C12' },
        { name: 'D_80193C14', address: '0x80193C14' },
        { name: 'named_field', address: '0x80193D00' },
        { name: 'D_801951A0', address: '0x801951A0' },
        { name: 'g_army_org_workspace', address: '0x80196AF8' },
        { name: 'g_squad_records', address: '0x80197000' },
        { name: 'D_801A76B8', address: '0x801A76B8' },
      ],
      unitsByScope: new Map([['ovl_07', [
        { source: 'aggregate.c', names: new Set(['g_player_character_records']) },
        { source: 'both.c', names: new Set(['g_player_character_records', 'D_80193C12']) },
        { source: 'direct.c', names: new Set(['D_80193BD1']) },
      ]]]),
    });
    const table = (key) => fs.readFileSync(typed.get(key), 'utf8');
    const aggregate = table('aggregate.c');
    assert.match(table('ovl_03'), /partner_data = 0x801A1000; .*size:0x18/);
    assert.match(aggregate, /partner_data = 0x801A1000; .*size:0x18/);
    assert.match(aggregate, /g_player_character_records = 0x80193BC0; \/\/ type:data size:0x15e0/);
    assert.doesNotMatch(aggregate, /D_80193BD1|D_80193C12|D_80193C14/);
    assert.match(aggregate, /D_80193C16 = 0x80193C16; \/\/ size:0x2/);
    assert.match(aggregate, /partial = 0x801A2000;\n/);
    assert.match(aggregate, /named_field = 0x80193D00;/);
    assert.match(aggregate, /D_801951A0 = 0x801951A0;/);
    assert.match(aggregate, /g_army_org_workspace = 0x80196AF8;\n/);
    assert.match(aggregate, /g_squad_records = 0x80197000;\n/);
    assert.match(aggregate, /D_801A76B8 = 0x801A76B8;\n/);
    assert.match(table('ovl_01'), /g_player_character_records = 0x80193BC0;\n/);
    assert.match(table('ovl_07'), /D_80193BD1/);
    assert.ok(!typed.has('direct.c'), 'direct-only unit must use the unfiltered scope');
    assert.doesNotMatch(table('both.c'), /D_80193BD1/);
    assert.match(table('both.c'), /D_80193C12/);
    assert.match(table('both.c'), /D_80193C14/);
    checks++;

    // 9. Contiguous slice merging preserves kind boundaries and non-contiguous gaps (ROM-less CI).
    const inputSlices = [
      { romStart: 0x200, romEnd: 0x280, vram: 0x80200200, kind: 'named' },
      { romStart: 0x100, romEnd: 0x180, vram: 0x80200100, kind: 'named' },
      { romStart: 0x180, romEnd: 0x200, vram: 0x80200180, kind: 'named' },
      { romStart: 0x120, romEnd: 0x140, vram: 0x80200120, kind: 'named' },
      { romStart: 0x280, romEnd: 0x2C0, vram: 0x80200280, kind: 'aux' },
      { romStart: 0x300, romEnd: 0x340, vram: 0x80200300, kind: 'named' },
    ];
    const merged = mergeContiguousSlices(inputSlices);
    assert.deepEqual(merged, [
      { romStart: 0x100, romEnd: 0x280, vram: 0x80200100, kind: 'named' },
      { romStart: 0x280, romEnd: 0x2C0, vram: 0x80200280, kind: 'aux' },
      { romStart: 0x300, romEnd: 0x340, vram: 0x80200300, kind: 'named' },
    ]);
    assert.equal(inputSlices.length, 6, 'input array must not be mutated');
    checks++;
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }

  console.log(JSON.stringify({ status: 'pass', checks }));
}

if (require.main === module) {
  run().catch((err) => {
    console.error(err);
    process.exitCode = 1;
  });
}
