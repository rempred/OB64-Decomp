'use strict';

// Synthetic unit tests for tools/check_shiftable.js:
// 1. Positive 2-TU KMC +0x10 shift proof covering .text, .rodata, .data, .bss, SHN_COMMON,
//    R_MIPS_26 (jal), and R_MIPS_HI16/R_MIPS_LO16 data references.
// 2. Negative control: unshifted symbol address fails closed.
// 3. Negative control: hardcoded unshifted R_MIPS_26 word fails closed.
// 4. Negative control: hardcoded unshifted R_MIPS_HI16/LO16 pair fails closed.
// 5. Negative control: overlay VRAM budget overflow fails closed.

const assert = require('assert/strict');
const fs = require('fs');
const os = require('os');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const realTc = require('../tools/lib/real_mips_toolchain');
const shiftable = require('../tools/check_shiftable');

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
        outObjAbs: oPath,
        outObjRel: `${name}.o`,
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
      const objTextAddr = shiftable.parseMapTextAddresses(fs.readFileSync(mapPath, 'utf8'));
      const secSize = (n) => (elf.sections.find((s) => s.name === n)?.size || 0);
      return {
        elf,
        parsed,
        objTextAddr,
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

    console.log(JSON.stringify({ status: 'pass', checks: 5, syntheticProof: ok }));
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
}

main();
