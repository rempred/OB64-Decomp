'use strict';

const assert = require('assert');
const fs = require('fs');
const path = require('path');
const p7 = require('../tools/lib/phase7_conventional');
const p8 = require('../tools/lib/phase8_matching_c');
const activeTargets = require('../tools/lib/active_targets');
const cp = require('../tools/lib/compiler_profiles');
const logical = require('../tools/lib/logical_functions');
const policy = require('../tools/lib/source_policy');
const realTc = require('../tools/lib/real_mips_toolchain');
const diffCache = require('../tools/lib/diff_object_cache');
const auxLib = require('../tools/lib/phase8/auxiliary');
const textContract = require('../tools/lib/text_contract');

function makeScratchRow(out, rom, index, start, bytes, vram, executable, name, slabId = 'boot-initialized-data-test') {
  const file = `row_${index}.s`;
  const words = [];
  for (let i = 0; i < bytes; i += 4) {
    const word = rom.readUInt32BE(start + i);
    words.push(`/* ${p7.hex(start + i)} ${p7.hex(vram + i)} ${p7.hex(word)} */ .word ${p7.hex(word)}`);
  }
  const original = Buffer.from(`.set noat\n.set noreorder\n.text\n${name}:\n${words.join('\n')}\n`);
  fs.writeFileSync(path.join(out, file), original);
  const rel = path.relative(p7.ROOT, path.join(out, file)).replace(/\\/g, '/');
  return {
    index,
    primaryId: `fixture:${index}`,
    primaryClass: executable ? 'code' : 'data',
    ambiguous: false,
    inputKind: 'tracked-assembly',
    romStart: start,
    romEndExclusive: start + bytes,
    bytes,
    part: {
      name,
      file: rel,
      sha256: p7.sha256Buffer(original),
      textBytes: original.length,
      symbolByteOffset: 0,
      chunkIndex: executable ? 16 : 20,
    },
    slices: [{
      ordinal: index,
      rowIndex: index,
      sectionName: `.ob64.r${index}`,
      phdrName: `p${index}`,
      sliceIndex: 0,
      sliceCount: 1,
      romStart: start,
      romEndExclusive: start + bytes,
      bytes,
      vramStart: vram,
      vramEndExclusive: vram + bytes,
      executable,
      placementKind: 'non-descriptor-load-slab',
      overlayDescriptorId: null,
      overlaySection: null,
      loadSlabId: slabId,
      nonExecutableRangeId: null,
      executableRangeId: null,
    }],
  };
}

function writeElfSectionU32(buf, section, offsetInSection, value) {
  const copy = Buffer.from(buf);
  copy.writeUInt32BE(value >>> 0, section.offset + offsetInSection);
  return copy;
}

async function main() {
  const phase8 = p8.loadPhase8Model();
  const tc = realTc.assertToolchainAvailable(realTc.loadToolchainConfig());
  const local = JSON.parse(fs.readFileSync(path.join(p7.ROOT, 'config/local-tools.json'), 'utf8'));

  fs.mkdirSync(path.join(p7.ROOT, 'build/tests'), { recursive: true });
  const out = fs.mkdtempSync(path.join(p7.ROOT, 'build/tests/cp-'));
  const checks = [];
  const pass = (name) => checks.push(name);

  // 1. Registry load & verifyAll
  assert(phase8.compilerProfiles && phase8.compilerProfiles.profilesById instanceof Map);
  assert(phase8.compilerProfiles.profilesById.has('kmc-o2'));
  assert(phase8.compilerProfiles.profilesById.has('kmc-o0'));
  assert(phase8.compilerProfiles.profilesById.has('ido-5.3-o2-mips2'));
  const verifiedAll = cp.verifyCompilerProfiles(phase8, local.compiler, { verifyAll: true });
  assert.deepEqual(Object.keys(verifiedAll).sort(), ['ido-5.3-o2-mips2', 'kmc-o0', 'kmc-o2']);
  assert.equal(verifiedAll['ido-5.3-o2-mips2'].pipeline, 'ido-direct-object');
  assert.equal(verifiedAll['kmc-o0'].pipeline, 'kmc-cc1-as');
  pass('registry-load-and-verifyAll');

  // 2. Negative controls on config/compiler-profiles.json & IDO manifest
  const baseCfg = JSON.parse(fs.readFileSync(cp.COMPILER_PROFILES_CONFIG_PATH, 'utf8'));
  const writeTempCfg = (name, obj) => {
    const file = path.join(out, name);
    fs.writeFileSync(file, JSON.stringify(obj, null, 2));
    return file;
  };
  {
    const badManifestHash = structuredClone(baseCfg);
    badManifestHash.profiles['ido-5.3-o2-mips2'].manifestSha256 = '0'.repeat(64);
    assert.throws(() => cp.loadCompilerProfiles(phase8.config.compiler, { configPath: writeTempCfg('bad-manifest.json', badManifestHash) }), /manifest drift/);

    const badGFlag = structuredClone(baseCfg);
    badGFlag.profiles['ido-5.3-o2-mips2'].compileFlags = badGFlag.profiles['ido-5.3-o2-mips2'].compileFlags.filter((f) => f !== '-G' && f !== '0');
    assert.throws(() => cp.loadCompilerProfiles(phase8.config.compiler, { configPath: writeTempCfg('bad-gflag.json', badGFlag) }), /-G 0/);

    const badDriverHash = structuredClone(baseCfg);
    badDriverHash.profiles['ido-5.3-o2-mips2'].executableSha256 = 'F'.repeat(64);
    assert.throws(() => cp.loadCompilerProfiles(phase8.config.compiler, { configPath: writeTempCfg('bad-driver.json', badDriverHash) }), /driver SHA-256/);

    const badObjcopyHash = structuredClone(baseCfg);
    badObjcopyHash.profiles['ido-5.3-o2-mips2'].objcopySha256 = 'F'.repeat(64);
    assert.throws(() => cp.loadCompilerProfiles(phase8.config.compiler, { configPath: writeTempCfg('bad-objcopy.json', badObjcopyHash) }), /objcopy SHA-256/);

    const badKmcFlags = structuredClone(baseCfg);
    badKmcFlags.profiles['kmc-o2'].compileFlags = ['-O0'];
    assert.throws(() => cp.loadCompilerProfiles(phase8.config.compiler, { configPath: writeTempCfg('bad-kmc-o2.json', badKmcFlags) }), /default kmc-o2/);
  }
  pass('profile-config-negative-controls');

  // 3. LF normalization checks
  assert.deepEqual(cp.normalizeLfInput(Buffer.from('int a;\r\nint b;\r\n', 'utf8')), Buffer.from('int a;\nint b;\n', 'utf8'));
  assert.throws(() => cp.normalizeLfInput(Buffer.from('int a;\rint b;\n', 'utf8')), /bare CR/);
  assert.throws(() => cp.normalizeLfInput(Buffer.from([0xff, 0xfe, 0x00])), /UTF-8/);
  pass('lf-normalization-controls');

  // 4. Target entry validation negative controls (redundant kmc-o2, unknown profile, group incompatibility, rodata-literals)
  {
    const sample = phase8.targets[0];
    assert.throws(() => activeTargets.normalizeAuxiliarySectionContracts([{
      kind: 'rodata-literals',
      compilerSection: '.rodata',
      outputSection: '.ob64.r0789',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: 8,
      romStart: '0x0003F070',
      romEndExclusive: '0x0003F090',
      vramStart: '0x800AF870',
      vramEndExclusive: '0x800AF890',
      bytes: 32,
      entries: 0,
      expectedObjectSha256: 'A'.repeat(64),
      expectedLinkedSha256: 'A'.repeat(64),
      preservedTail: null,
      expectedRelocations: [],
    }], sample.symbol, 'bad-align'), /malformed/);

    assert.throws(() => activeTargets.normalizeAuxiliarySectionContracts([{
      kind: 'rodata-literals',
      compilerSection: '.rodata',
      outputSection: '.ob64.r0789',
      sectionType: 'SHT_PROGBITS',
      sectionFlags: ['SHF_ALLOC'],
      alignment: 16,
      romStart: '0x0003F070',
      romEndExclusive: '0x0003F090',
      vramStart: '0x800AF870',
      vramEndExclusive: '0x800AF890',
      bytes: 32,
      entries: 1,
      expectedObjectSha256: 'A'.repeat(64),
      expectedLinkedSha256: 'A'.repeat(64),
      preservedTail: null,
      expectedRelocations: [],
    }], sample.symbol, 'bad-entries'), /malformed/);
  }
  pass('rodata-literals-schema-negative-controls');

  // 5. Real KMC -O0 compilation (sync + async + proof + diff_object_cache)
  {
    const sym = 'cp_kmc_o0_fn';
    const sec = '.ob64.r9101';
    const srcAbs = path.join(out, `${sym}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    const srcText = 'int cp_kmc_o0_fn(int a, int b) {\r\n    int c = a + b;\r\n    return c;\r\n}\r\n';
    fs.writeFileSync(srcAbs, srcText);
    const cl = policy.classifyTargetSources([{ symbol: sym, source: srcRel, bytes: 4 }]).targets[0];
    assert.equal(cl.class, 'PURE_C');

    // Probe compiled bytes with KMC -O0
    const probeDir = path.join(out, 'kmc-o0-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const kmcO0Profile = phase8.compilerProfiles.profilesById.get('kmc-o0');
    const kmcO2Profile = phase8.compilerProfiles.profilesById.get('kmc-o2');
    fs.writeFileSync(path.join(probeDir, 'in.c'), policy.compilationInputBytes(cl));
    realTc.runTool(local.compiler, [...kmcO0Profile.compileFlags, '-o', 'o0.s', 'in.c'], { cwd: probeDir });
    realTc.runTool(local.compiler, [...kmcO2Profile.compileFlags, '-o', 'o2.s', 'in.c'], { cwd: probeDir });
    const o0Asm = fs.readFileSync(path.join(probeDir, 'o0.s'));
    const o2Asm = fs.readFileSync(path.join(probeDir, 'o2.s'));
    assert(!o0Asm.equals(o2Asm), 'kmc-o0 must emit different assembly from kmc-o2');
    fs.writeFileSync(path.join(probeDir, 'o0.adj.s'), p8.adjustSectionAssembly(o0Asm, sec));
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'o0.o', 'o0.adj.s'], { cwd: probeDir });
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), `OUTPUT_ARCH(mips)\nSECTIONS { ${sec} 0x80010000 : { o0.o(${sec}) } /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) } }\n`);
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'pre.ld', '-o', 'pre.elf', 'o0.o'], { cwd: probeDir });
    const o0Elf = p7.parseElfFile(path.join(probeDir, 'o0.o'));
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const o0Bytes = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === sec)));
    const rom = Buffer.alloc(0x2000);
    o0Bytes.copy(rom, 0x100);
    const row = makeScratchRow(out, rom, 9101, 0x100, o0Bytes.length, 0x80010000, true, sym);
    const owner = {
      ownerIndex: 0, logicalOffset: 0, logicalEnd: o0Bytes.length, rowIndex: 9101, row,
      primaryId: row.primaryId, chunkIndex: 16, sectionName: sec, symbol: sym,
      originalAssembly: row.part.file, originalAssemblySha256: row.part.sha256,
      bytes: o0Bytes.length, romStartNumber: 0x100, romEndNumber: 0x100 + o0Bytes.length,
      vramStartNumber: 0x80010000, vramEndNumber: 0x80010000 + o0Bytes.length,
      expectedTextSha256: p7.sha256Buffer(o0Bytes),
    };
    const target = {
      ...owner, source: srcRel, sourceSha256: p7.sha256File(srcAbs), rows: [row],
      model: phase8.model, textOwners: [owner], multiOwner: false,
      compilerProfileId: 'kmc-o0', compilerProfile: kmcO0Profile,
      compilerTextFunctions: [{ symbol: sym, offset: '0x00000000', offsetNumber: 0, bytes: o0Bytes.length, binding: 'GLOBAL', entryEvidence: 'owner' }],
      compilerTextFunctionsExplicit: false, auxiliarySections: [], legacyAncillaryRelocations: [],
      expectedRelocations: [],
    };
    target.expectedRelocations = p8.relocationRecords(o0Elf, target);
    const clFinal = policy.classifyTargetSources([target]).targets[0];
    assert.equal(clFinal.class, 'PURE_C');
    const subPhase8 = { ...phase8, targets: [target] };
    const syncOut = path.join(out, 'kmc-o0-sync');
    const asyncOut = path.join(out, 'kmc-o0-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const syncRes = p8.compileTarget(subPhase8, target, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clFinal });
    const asyncRes = await p8.compileTargetAsync(subPhase8, target, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clFinal });
    assert.equal(syncRes.objectSha256, asyncRes.objectSha256);
    assert.equal(syncRes.compilerAssemblyRelative, `generated/c/${sym}.compiler.s`);
    assert.equal(syncRes.rawCompilerObjectRelative, null);

    // Link & deriveSourceObjectProof
    fs.writeFileSync(path.join(syncOut, 'link.ld'), `OUTPUT_ARCH(mips)\nSECTIONS { ${sec} 0x80010000 : AT(0x00000100) { objects/c/${sym}.o(${sec}) } /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) } }\n`);
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', `objects/c/${sym}.o`], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clFinal, linkedElf, rom);
    assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
    assert.equal(proofRes.proof.toolchain.compiler.profileId, 'kmc-o0');
    assert.equal(proofRes.proof.toolchain.compiler.pipeline, 'kmc-cc1-as');

    // diff_object_cache miss then hit
    const cacheOpts = {
      phase8: subPhase8, compiler: local.compiler, verifiedCompiler: p8.verifyCompiler(phase8, local.compiler),
      assembler: { bytes: fs.statSync(tc.assemblerAbs).size, sha256: p7.sha256File(tc.assemblerAbs) },
      objcopy: { bytes: fs.statSync(tc.objcopyAbs).size, sha256: p7.sha256File(tc.objcopyAbs) },
      assemblerPath: tc.assemblerAbs, objcopyPath: tc.objcopyAbs,
      preprocessor: policy.classifyTargetSources([target]).preprocessor,
      cacheRoot: path.join(out, 'cache-kmc-o0'),
    };
    const missOut = path.join(out, 'kmc-o0-miss');
    const hitOut = path.join(out, 'kmc-o0-hit');
    fs.mkdirSync(missOut);
    fs.mkdirSync(hitOut);
    assert.equal(diffCache.compileOrReuseTarget({ ...cacheOpts, target, classification: clFinal, output: missOut }).cache.status, 'miss');
    assert.equal(diffCache.compileOrReuseTarget({ ...cacheOpts, target, classification: clFinal, output: hitOut }).cache.status, 'hit');
  }
  pass('kmc-o0-sync-async-proof-cache');

  // 6. Real IDO 5.3 -O2 -mips2 with compilerTextTrailingZeroBytes (sync + async + proof + cache + negative controls)
  const idoProfile = phase8.compilerProfiles.profilesById.get('ido-5.3-o2-mips2');
  {
    const sym = 'cp_ido_pad_fn';
    const sec = '.ob64.r9102';
    const srcAbs = path.join(out, `${sym}.c`);
    const srcRel = path.relative(p7.ROOT, srcAbs).replace(/\\/g, '/');
    // 2 instructions (8 bytes) -> IDO pads .text to 16 bytes -> compilerTextTrailingZeroBytes = 8!
    const srcText = 'int cp_ido_pad_fn(int a, int b) {\r\n    return a + b;\r\n}\r\n';
    fs.writeFileSync(srcAbs, srcText);
    const cl = policy.classifyTargetSources([{ symbol: sym, source: srcRel, bytes: 16 }]).targets[0];
    assert.equal(cl.class, 'PURE_C');

    // Probe IDO output directly via compileIdoDirectObjectSync
    const probeDir = path.join(out, 'ido-pad-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    const probeTarget = { symbol: sym, sectionName: sec, compilerProfileId: 'ido-5.3-o2-mips2', compilerProfile: idoProfile, auxiliarySections: [] };
    cp.compileIdoDirectObjectSync({
      phase8, target: probeTarget, compilationInput: policy.compilationInputBytes(cl),
      rawObjectFile: path.join(probeDir, 'raw.o'),
      proofObjectFile: path.join(probeDir, 'proof.o'),
      objectFile: path.join(probeDir, 'final.o'),
      gnuObjcopyPath: tc.objcopyAbs,
    });
    const probeRawElf = p7.parseElfFile(path.join(probeDir, 'raw.o'));
    const probeProofElf = p7.parseElfFile(path.join(probeDir, 'proof.o'));
    const probeFinalElf = p7.parseElfFile(path.join(probeDir, 'final.o'));
    const rawText = probeRawElf.sections.find((s) => s.name === '.text');
    const fnSym = probeRawElf.symbols.find((s) => s.name === sym && s.symbolType === 2);
    assert.equal(rawText.alignment, 16);
    assert(fnSym.size < rawText.size, 'expected IDO 16-byte section padding after STT_FUNC');
    const padBytes = rawText.size - fnSym.size;
    assert([4, 8, 12].includes(padBytes), `unexpected trailing zero pad: ${padBytes}`);

    const textBytes = Buffer.from(p7.elfSectionBytes(probeRawElf, rawText));
    const rom = Buffer.alloc(0x2000);
    textBytes.copy(rom, 0x200);
    const row = makeScratchRow(out, rom, 9102, 0x200, textBytes.length, 0x80020000, true, sym);
    const owner = {
      ownerIndex: 0, logicalOffset: 0, logicalEnd: textBytes.length, rowIndex: 9102, row,
      primaryId: row.primaryId, chunkIndex: 16, sectionName: sec, symbol: sym,
      originalAssembly: row.part.file, originalAssemblySha256: row.part.sha256,
      bytes: textBytes.length, romStartNumber: 0x200, romEndNumber: 0x200 + textBytes.length,
      vramStartNumber: 0x80020000, vramEndNumber: 0x80020000 + textBytes.length,
      expectedTextSha256: p7.sha256Buffer(textBytes),
    };
    const target = {
      ...owner, source: srcRel, sourceSha256: p7.sha256File(srcAbs), rows: [row],
      model: phase8.model, textOwners: [owner], multiOwner: false,
      compilerProfileId: 'ido-5.3-o2-mips2', compilerProfile: idoProfile,
      compilerTextTrailingZeroBytes: padBytes,
      compilerTextFunctions: [{ symbol: sym, offset: '0x00000000', offsetNumber: 0, bytes: fnSym.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
      compilerTextFunctionsExplicit: false, auxiliarySections: [], legacyAncillaryRelocations: [],
      expectedRelocations: [],
    };
    target.expectedRelocations = p8.relocationRecords(probeProofElf, target);
    const subPhase8 = { ...phase8, targets: [target] };

    // Verify raw-to-renamed & trailing-zero negative controls on real IDO objects
    const rawBuf = fs.readFileSync(path.join(probeDir, 'raw.o'));
    const proofBuf = fs.readFileSync(path.join(probeDir, 'proof.o'));
    cp.verifyRawToRenamedIdoObject(rawBuf, proofBuf, target);
    cp.verifyFinalIdoAncillarySectionsRemoved(probeFinalElf, target);
    cp.verifyIdoTrailingZeroBytes(probeProofElf, target, probeProofElf.sections.find((s) => s.name === sec), [], sym);

    // Tampered e_flags
    const badFlagsRaw = Buffer.from(rawBuf);
    badFlagsRaw.writeUInt32BE(0x20000002, 36); // PIC / MIPS III
    assert.throws(() => cp.verifyRawToRenamedIdoObject(badFlagsRaw, proofBuf, target), /e_flags/);

    // Tampered text byte between raw and renamed
    const proofTextSec = probeProofElf.sections.find((s) => s.name === sec);
    const badTextProof = writeElfSectionU32(proofBuf, proofTextSec, 0, 0x00000000);
    assert.throws(() => cp.verifyRawToRenamedIdoObject(rawBuf, badTextProof, target), /altered text payload/);

    // Nonzero byte inside compilerTextTrailingZeroBytes
    const badTailProof = writeElfSectionU32(proofBuf, proofTextSec, fnSym.size, 0x00000001);
    const badTailElf = p7.parseElf32BigEndian(badTailProof);
    assert.throws(() => cp.verifyIdoTrailingZeroBytes(badTailElf, target, badTailElf.sections.find((s) => s.name === sec), [], sym), /nonzero/);

    // Relocation inside compilerTextTrailingZeroBytes
    assert.throws(() => cp.verifyIdoTrailingZeroBytes(probeProofElf, target, proofTextSec, [{ offset: p7.hex(fnSym.size), type: 'R_MIPS_26', symbol: 'foo' }], sym), /contains a relocation/);

    // Forbidden final ancillary section (raw.o still has .reginfo/.mdebug)
    assert.throws(() => cp.verifyFinalIdoAncillarySectionsRemoved(probeRawElf, target), /forbidden ancillary section/);

    // Sync + Async compileTarget
    const clFinal = policy.classifyTargetSources([target]).targets[0];
    assert.equal(clFinal.class, 'PURE_C');
    const syncOut = path.join(out, 'ido-pad-sync');
    const asyncOut = path.join(out, 'ido-pad-async');
    fs.mkdirSync(syncOut);
    fs.mkdirSync(asyncOut);
    const syncRes = p8.compileTarget(subPhase8, target, syncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clFinal });
    const asyncRes = await p8.compileTargetAsync(subPhase8, target, asyncOut, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: clFinal });
    assert.equal(syncRes.objectSha256, asyncRes.objectSha256);
    assert.equal(syncRes.rawCompilerObjectSha256, asyncRes.rawCompilerObjectSha256);
    assert.equal(syncRes.compilerAssemblyRelative, null);
    assert.equal(syncRes.linkedAssemblyRelative, null);
    // CRLF compilation input preserved at output/<source>
    assert.equal(fs.readFileSync(path.join(syncOut, srcRel)).includes('\r\n'), true);
    assert.equal(p7.sha256File(path.join(syncOut, srcRel)), clFinal.compilationInput.sha256);
    // text_contract.recordsForTarget reports rawCompilerObject and null assembly fields
    const tcRecs = textContract.recordsForTarget(target, syncOut);
    assert.equal(tcRecs.objectEvidence.artifacts.compilerAssembly, null);
    assert.equal(tcRecs.objectEvidence.artifacts.linkedAssembly, null);
    assert.equal(tcRecs.objectEvidence.artifacts.rawCompilerObject.sha256, syncRes.rawCompilerObjectSha256);

    // Link & deriveSourceObjectProof
    fs.writeFileSync(path.join(syncOut, 'link.ld'), `OUTPUT_ARCH(mips)\nSECTIONS { ${sec} 0x80020000 : AT(0x00000200) { objects/c/${sym}.o(${sec}) } /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) } }\n`);
    realTc.runTool(tc.toolsAbs.linker, [...tc.linkerFlags, '-T', 'link.ld', '-Map=phase8.map', '-o', 'phase8.elf', `objects/c/${sym}.o`], { cwd: syncOut });
    const linkedElf = p7.parseElfFile(path.join(syncOut, 'phase8.elf'));
    const proofRes = p8.deriveSourceObjectProof(subPhase8, target, syncOut, clFinal, linkedElf, rom);
    assert.equal(proofRes.proof.finalTarget.rawBytesExact, true);
    assert.equal(proofRes.proof.toolchain.compiler.profileId, 'ido-5.3-o2-mips2');
    assert.equal(proofRes.proof.toolchain.compiler.pipeline, 'ido-direct-object');
    assert.equal(proofRes.proof.toolchain.assembler, null);
    assert.equal(proofRes.proof.artifacts.compilerAssembly, null);
    assert.equal(proofRes.proof.artifacts.rawCompilerObject.sha256, syncRes.rawCompilerObjectSha256);

    // diff_object_cache miss then hit for IDO direct-object
    const cacheOpts = {
      phase8: subPhase8, compiler: local.compiler, verifiedCompiler: p8.verifyCompiler(phase8, local.compiler),
      assembler: { bytes: fs.statSync(tc.assemblerAbs).size, sha256: p7.sha256File(tc.assemblerAbs) },
      objcopy: { bytes: fs.statSync(tc.objcopyAbs).size, sha256: p7.sha256File(tc.objcopyAbs) },
      assemblerPath: tc.assemblerAbs, objcopyPath: tc.objcopyAbs,
      preprocessor: policy.classifyTargetSources([target]).preprocessor,
      cacheRoot: path.join(out, 'cache-ido-pad'),
    };
    const missOut = path.join(out, 'ido-pad-miss');
    const hitOut = path.join(out, 'ido-pad-hit');
    fs.mkdirSync(missOut);
    fs.mkdirSync(hitOut);
    assert.equal(diffCache.compileOrReuseTarget({ ...cacheOpts, target, classification: clFinal, output: missOut }).cache.status, 'miss');
    const hitRes = diffCache.compileOrReuseTarget({ ...cacheOpts, target, classification: clFinal, output: hitOut });
    assert.equal(hitRes.cache.status, 'hit');
    assert(fs.existsSync(path.join(hitOut, 'objects/c', `${sym}.raw-compiler-object.o`)));
    assert.equal(fs.existsSync(path.join(hitOut, 'generated/c', `${sym}.compiler.s`)), false);
  }
  pass('ido-direct-object-trailing-zero-proof-cache-and-controls');

  // 7. Real IDO 5.3 with rodata-literals + retained 4-byte terminal zero padding (Row 729 shape!)
  //    AND shared row with an 8-byte aligned KMC switch-table contributor (Row 789 mixed 8/16 alignment!)
  {
    const idoSym = 'cp_ido_rodata_ret_fn';
    const idoSec = '.ob64.r9201.s0';
    const idoSrcAbs = path.join(out, `${idoSym}.c`);
    const idoSrcRel = path.relative(p7.ROOT, idoSrcAbs).replace(/\\/g, '/');
    // Uses double literal so IDO emits a 16-byte aligned .rodata pool!
    const idoSrc = 'double cp_ido_rodata_ret_fn(double x) {\r\n    return x * 1.23456789012345 + 3.141592653589793;\r\n}\r\n';
    fs.writeFileSync(idoSrcAbs, idoSrc);
    const idoCl = policy.classifyTargetSources([{ symbol: idoSym, source: idoSrcRel, bytes: 16 }]).targets[0];
    assert.equal(idoCl.class, 'PURE_C');

    // Probe IDO .text + .rodata
    const probeDir = path.join(out, 'ido-rodata-probe');
    fs.mkdirSync(probeDir, { recursive: true });
    cp.compileIdoDirectObjectSync({
      phase8,
      target: { symbol: idoSym, sectionName: idoSec, compilerProfileId: 'ido-5.3-o2-mips2', compilerProfile: idoProfile, auxiliarySections: [] },
      compilationInput: policy.compilationInputBytes(idoCl),
      rawObjectFile: path.join(probeDir, 'raw.o'),
      proofObjectFile: path.join(probeDir, 'proof.o'),
      objectFile: path.join(probeDir, 'final.o'),
      gnuObjcopyPath: tc.objcopyAbs,
    });
    const probeElf = p7.parseElfFile(path.join(probeDir, 'proof.o'));
    const probeTextSec = probeElf.sections.find((s) => s.name === idoSec);
    const probeRoSec = probeElf.sections.find((s) => s.name === '.rodata');
    assert(probeRoSec && probeRoSec.size >= 16 && probeRoSec.alignment === 16, 'expected 16-byte aligned IDO .rodata');
    const idoFnSym = probeElf.symbols.find((s) => s.name === idoSym && s.symbolType === 2);
    const idoPad = probeTextSec.size - idoFnSym.size;
    assert(idoPad === 0 || [4, 8, 12].includes(idoPad));

    // Also probe an 8-byte aligned KMC switch-table target to share the same boot-initialized-data row!
    const kmcSym = 'cp_kmc_switch_fn';
    const kmcSec = '.ob64.r9200';
    const kmcSrcAbs = path.join(out, `${kmcSym}.c`);
    const kmcSrcRel = path.relative(p7.ROOT, kmcSrcAbs).replace(/\\/g, '/');
    const kmcSrc = 'extern int ext_fn(int);\nint cp_kmc_switch_fn(int x){switch(x){case 0:return ext_fn(1);case 1:return ext_fn(2);case 2:return ext_fn(3);case 3:return ext_fn(4);case 4:return ext_fn(5);case 5:return ext_fn(6);case 6:return ext_fn(7);case 7:return ext_fn(8);default:return 0;}}\n';
    fs.writeFileSync(kmcSrcAbs, kmcSrc);
    const kmcCl = policy.classifyTargetSources([{ symbol: kmcSym, source: kmcSrcRel, bytes: 4 }]).targets[0];
    fs.writeFileSync(path.join(probeDir, 'kmc.i.c'), policy.compilationInputBytes(kmcCl));
    realTc.runTool(local.compiler, [...phase8.config.compiler.compileFlags, '-o', 'kmc.c.s', 'kmc.i.c'], { cwd: probeDir });
    fs.writeFileSync(path.join(probeDir, 'kmc.s'), p8.adjustSectionAssembly(fs.readFileSync(path.join(probeDir, 'kmc.c.s')), kmcSec, {
      auxiliarySections: [{ kind: 'switch-table', compilerSection: '.rodata', outputSection: '.ob64.r9202' }],
    }));
    realTc.runTool(tc.assemblerAbs, [...tc.compilerAssemblerFlags, '-o', 'kmc.o', 'kmc.s'], { cwd: probeDir });
    const kmcObjElf = p7.parseElfFile(path.join(probeDir, 'kmc.o'));
    const kmcTextSec = kmcObjElf.sections.find((s) => s.name === kmcSec);
    const kmcRoSec = kmcObjElf.sections.find((s) => s.name === '.ob64.r9202');
    assert.equal(kmcRoSec.alignment, 8);
    assert.equal(kmcRoSec.size, 32);

    // Build synthetic ROM with linked bytes from both targets sharing .ob64.r9202:
    // .ob64.r9202 (vram 0x80030000, rom 0x2000):
    //   [0x00..0x20): KMC switch-table (alignment 8, 32 B)
    //   [0x20..0x20+roSize): IDO rodata-literals (alignment 16, vram 0x80030020 % 16 == 0)
    const slabStartRom = 0x100;
    const slabStartVram = 0x8002E100; // so rom 0x2000 -> vram 0x80030000 (16-byte aligned)
    const kmcTextRom = 0x100, kmcTextVram = slabStartVram;
    const idoTextRom = 0x1000, idoTextVram = slabStartVram + (idoTextRom - slabStartRom);
    const sharedRoRom = 0x2000, sharedRoVram = slabStartVram + (sharedRoRom - slabStartRom);
    assert.equal(sharedRoVram, 0x80030000);
    const idoRoRom = sharedRoRom + kmcRoSec.size;
    const idoRoVram = sharedRoVram + kmcRoSec.size;
    assert.equal(idoRoVram % 16, 0);

    // Pre-link both objects at their target addresses to populate exact canonical ROM bytes
    fs.writeFileSync(path.join(probeDir, 'pre.ld'), [
      'OUTPUT_ARCH(mips)',
      'SECTIONS {',
      `  ${kmcSec} ${p7.hex(kmcTextVram)} : { kmc.o(${kmcSec}) }`,
      `  ${idoSec} ${p7.hex(idoTextVram)} : { final.o(${idoSec}) }`,
      `  .ob64.r9202 ${p7.hex(sharedRoVram)} : { kmc.o(.ob64.r9202) final.o(.rodata) }`,
      '  /DISCARD/ : { *(.reginfo) *(.pdr) *(.comment) *(.note) }',
      '}',
      'ext_fn = 0x80001234;',
    ].join('\n') + '\n');
    realTc.runTool(tc.toolsAbs.linker, ['-T', 'pre.ld', '-o', 'pre.elf', 'kmc.o', 'final.o'], { cwd: probeDir });
    const preElf = p7.parseElfFile(path.join(probeDir, 'pre.elf'));
    const rom = Buffer.alloc(0x4000);
    Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === kmcSec))).copy(rom, kmcTextRom);
    Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === idoSec))).copy(rom, idoTextRom);
    // 4 bytes terminal zero retained padding right after idoSec!
    rom.fill(0, idoTextRom + probeTextSec.size, idoTextRom + probeTextSec.size + 4);
    const sharedRoBytes = Buffer.from(p7.elfSectionBytes(preElf, preElf.sections.find((s) => s.name === '.ob64.r9202')));
    assert.equal(sharedRoBytes.length, kmcRoSec.size + probeRoSec.size);
    sharedRoBytes.copy(rom, sharedRoRom);

    // Build rows & model
    const kmcRow = makeScratchRow(out, rom, 9200, kmcTextRom, kmcTextSec.size, kmcTextVram, true, kmcSym, 'fixture-loader-9202');
    const idoRow = makeScratchRow(out, rom, 9201, idoTextRom, probeTextSec.size + 4, idoTextVram, true, idoSym, 'fixture-loader-9202');
    const sharedRow = makeScratchRow(out, rom, 9202, sharedRoRom, sharedRoBytes.length, sharedRoVram, false, 'shared_ro_9202', 'fixture-loader-9202');
    // Split idoRow into s0 (C body + IDO align pad) and s1 (4 B retained terminal zero tail)
    const origSlice = idoRow.slices[0];
    idoRow.retainedPadding = {
      id: 'fixture-ido-terminal',
      rowIndex: 9201,
      romStart: idoTextRom + probeTextSec.size,
      romEndExclusive: idoRow.romEndExclusive,
      edge: 'terminal',
      sourceSha256: idoRow.part.sha256,
      expectedSha256: p7.sha256Buffer(Buffer.alloc(4)),
      compilerFunctions: [{ symbol: idoSym, binding: 'GLOBAL', entryEvidence: 'owner' }],
    };
    idoRow.slices = [
      { ...origSlice, sectionName: idoSec, phdrName: 'p9201s0', romEndExclusive: idoTextRom + probeTextSec.size, vramEndExclusive: idoTextVram + probeTextSec.size, bytes: probeTextSec.size, sliceCount: 2 },
      { ...origSlice, sectionName: '.ob64.r9201.s1', phdrName: 'p9201s1', romStart: idoTextRom + probeTextSec.size, vramStart: idoTextVram + probeTextSec.size, bytes: 4, sliceIndex: 1, sliceCount: 2, retainedPaddingId: 'fixture-ido-terminal' },
    ];

    const slabEndRom = sharedRoRom + sharedRoBytes.length;
    const model = {
      ...phase8.model,
      config: {
        ...phase8.model.config,
        rom: { ...phase8.model.config.rom, bytes: rom.length, sha256: p7.sha256Buffer(rom) },
        expected: { ...phase8.model.config.expected, nonDescriptorLoadSlabs: 1 },
        retainedPaddingCuts: [idoRow.retainedPadding],
        nonDescriptorLoadSlabs: [{
          id: 'fixture-loader-9202',
          kind: 'loader-dma',
          romStart: slabStartRom,
          romEndExclusive: slabEndRom,
          vramStart: slabStartVram,
          vramEndExclusive: slabStartVram + (slabEndRom - slabStartRom),
        }],
      },
      rows: [kmcRow, idoRow, sharedRow],
      slices: [...kmcRow.slices, ...idoRow.slices, ...sharedRow.slices],
      overlays: [],
    };
    model.nonDescriptorLoadSlabs = p7.validateNonDescriptorLoadSlabs(model.config, model.overlays);

    // Check logical_functions.assertRetainedPaddingProducer accepts trailingZeroBytes via ROM-authenticated registry!
    const realLogical = JSON.parse(fs.readFileSync(logical.CONFIG_PATH, 'utf8'));
    const rawLogicalCfg = {
      schemaVersion: 1,
      profile: model.config.profile,
      evidence: realLogical.evidence,
      preservedProductionEnvelopes: [],
      unavailableBodies: [],
      padding: [{
        romStart: idoTextRom + probeTextSec.size,
        romEndExclusive: idoRow.romEndExclusive,
        expectedBytesSha256: p7.sha256Buffer(Buffer.alloc(4)),
        evidence: 'Synthetic IDO terminal zero padding fixture.',
      }],
      bodies: [{
        romStart: idoTextRom,
        romEndExclusive: idoTextRom + probeTextSec.size,
        symbol: idoSym,
        aliases: [],
        expectedBytesSha256: p7.sha256Buffer(rom.subarray(idoTextRom, idoTextRom + probeTextSec.size)),
        evidence: { caseId: 'fixture-ido', status: 'known-entry-or-ownership', rationale: 'Synthetic IDO body.' },
        fragments: [{
          rowIndex: 9201,
          romStart: idoTextRom,
          romEndExclusive: idoTextRom + probeTextSec.size,
          ownerOffset: 0,
          bytes: probeTextSec.size,
          vramStart: idoTextVram,
          sectionName: idoSec,
          placementKind: 'non-descriptor-load-slab',
          overlayDescriptorId: null,
          loadSlabId: 'fixture-loader-9202',
          file: idoRow.part.file,
          sha256: idoRow.part.sha256,
        }],
      }],
    };
    const authLogicalRegistry = logical.loadRegistry(model, rom, rawLogicalCfg);
    if (idoPad > 0) {
      assert.throws(() => logical.assertRetainedPaddingProducer(
        authLogicalRegistry,
        idoRow,
        idoSym,
        [{ symbol: idoSym, offset: '0x00000000', offsetNumber: 0, bytes: idoFnSym.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
        0,
      ), /identity/);
    }
    const boundRetained = logical.assertRetainedPaddingProducer(
      authLogicalRegistry,
      idoRow,
      idoSym,
      [{ symbol: idoSym, offset: '0x00000000', offsetNumber: 0, bytes: idoFnSym.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
      idoPad,
    );
    assert(boundRetained && boundRetained.body.bytes === probeTextSec.size);

    const kmcOwner = {
      ownerIndex: 0, logicalOffset: 0, logicalEnd: kmcTextSec.size, rowIndex: 9200, row: kmcRow,
      primaryId: kmcRow.primaryId, chunkIndex: 16, sectionName: kmcSec, symbol: kmcSym,
      originalAssembly: kmcRow.part.file, originalAssemblySha256: kmcRow.part.sha256,
      bytes: kmcTextSec.size, romStartNumber: kmcTextRom, romEndNumber: kmcTextRom + kmcTextSec.size,
      vramStartNumber: kmcTextVram, vramEndNumber: kmcTextVram + kmcTextSec.size,
      expectedTextSha256: p7.sha256Buffer(rom.subarray(kmcTextRom, kmcTextRom + kmcTextSec.size)),
    };
    const idoOwner = {
      ownerIndex: 0, logicalOffset: 0, logicalEnd: probeTextSec.size, rowIndex: 9201, row: idoRow,
      primaryId: idoRow.primaryId, chunkIndex: 16, sectionName: idoSec, symbol: idoSym,
      originalAssembly: idoRow.part.file, originalAssemblySha256: idoRow.part.sha256,
      bytes: probeTextSec.size, romStartNumber: idoTextRom, romEndNumber: idoTextRom + probeTextSec.size,
      vramStartNumber: idoTextVram, vramEndNumber: idoTextVram + probeTextSec.size,
      expectedTextSha256: p7.sha256Buffer(rom.subarray(idoTextRom, idoTextRom + probeTextSec.size)),
    };
    const kmcRoBytes = Buffer.from(p7.elfSectionBytes(kmcObjElf, kmcRoSec));
    const idoRoBytes = Buffer.from(p7.elfSectionBytes(probeElf, probeRoSec));

    const kmcTarget = {
      ...kmcOwner, source: kmcSrcRel, sourceSha256: p7.sha256File(kmcSrcAbs), rows: [kmcRow],
      model, textOwners: [kmcOwner], multiOwner: false,
      compilerProfileId: 'kmc-o2', compilerProfile: phase8.compilerProfiles.profilesById.get('kmc-o2'),
      compilerTextFunctions: [{ symbol: kmcSym, offset: '0x00000000', offsetNumber: 0, bytes: kmcTextSec.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
      compilerTextFunctionsExplicit: false, auxiliarySections: [], legacyAncillaryRelocations: [],
    };
    const idoTarget = {
      ...idoOwner, source: idoSrcRel, sourceSha256: p7.sha256File(idoSrcAbs), rows: [idoRow],
      model, textOwners: [idoOwner], multiOwner: false,
      compilerProfileId: 'ido-5.3-o2-mips2', compilerProfile: idoProfile,
      ...(idoPad ? { compilerTextTrailingZeroBytes: idoPad } : {}),
      compilerTextFunctions: [{ symbol: idoSym, offset: '0x00000000', offsetNumber: 0, bytes: idoFnSym.size, binding: 'GLOBAL', entryEvidence: 'owner' }],
      compilerTextFunctionsExplicit: false, auxiliarySections: [], legacyAncillaryRelocations: [],
    };

    const kmcAuxRaw = {
      kind: 'switch-table', compilerSection: '.rodata', outputSection: '.ob64.r9202',
      sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 8,
      romStart: p7.hex(sharedRoRom), romEndExclusive: p7.hex(sharedRoRom + kmcRoSec.size),
      vramStart: p7.hex(sharedRoVram), vramEndExclusive: p7.hex(sharedRoVram + kmcRoSec.size),
      bytes: kmcRoSec.size, entries: 8,
      expectedObjectSha256: p7.sha256Buffer(kmcRoBytes),
      expectedLinkedSha256: p7.sha256Buffer(sharedRoBytes.subarray(0, kmcRoSec.size)),
      preservedTail: null,
      expectedRelocations: Array.from({ length: 8 }, (_, i) => ({
        offset: p7.hex(i * 4), type: 'R_MIPS_32', symbol: '.text',
        addend: p7.hex(kmcRoBytes.readUInt32BE(i * 4)), section: '.rel.rodata',
      })),
    };
    const idoAuxRaw = {
      kind: 'rodata-literals', compilerSection: '.rodata', outputSection: '.ob64.r9202',
      sectionType: 'SHT_PROGBITS', sectionFlags: ['SHF_ALLOC'], alignment: 16,
      romStart: p7.hex(idoRoRom), romEndExclusive: p7.hex(idoRoRom + probeRoSec.size),
      vramStart: p7.hex(idoRoVram), vramEndExclusive: p7.hex(idoRoVram + probeRoSec.size),
      bytes: probeRoSec.size, entries: 0,
      expectedObjectSha256: p7.sha256Buffer(idoRoBytes),
      expectedLinkedSha256: p7.sha256Buffer(sharedRoBytes.subarray(kmcRoSec.size)),
      preservedTail: null,
      expectedRelocations: [],
    };
    // Reject rodata-literals on non-IDO KMC target!
    assert.throws(() => activeTargets.resolveAuxiliarySectionContracts(
      model, rom, kmcTarget, activeTargets.normalizeAuxiliarySectionContracts([idoAuxRaw], kmcSym, 'bad-kmc-rodata'),
    ), /IDO direct-object/);

    kmcTarget.auxiliarySections = activeTargets.resolveAuxiliarySectionContracts(
      model, rom, kmcTarget, activeTargets.normalizeAuxiliarySectionContracts([kmcAuxRaw], kmcSym, 'kmc-aux'),
    );
    idoTarget.auxiliarySections = activeTargets.resolveAuxiliarySectionContracts(
      model, rom, idoTarget, activeTargets.normalizeAuxiliarySectionContracts([idoAuxRaw], idoSym, 'ido-aux'),
    );
    kmcTarget.expectedRelocations = p8.relocationRecords(kmcObjElf, kmcTarget);
    idoTarget.expectedRelocations = p8.relocationRecords(probeElf, idoTarget);

    // validateRetainedAuxiliaryComposition succeeds for IDO retained-padding + boot-initialized-data rodata-literals!
    activeTargets.validateRetainedAuxiliaryComposition(idoTarget);
    // validateAuxiliaryOwnerGroups succeeds for mixed alignment 8 + 16 -> sets ownerGroupAlignment = 16!
    activeTargets.validateAuxiliaryOwnerGroups([kmcTarget, idoTarget], model);
    assert.equal(kmcTarget.auxiliarySections[0].ownerGroupAlignment, 16);
    assert.equal(idoTarget.auxiliarySections[0].ownerGroupAlignment, 16);

    // Negative control: verifyRetainedAuxiliaryObject rejects R_MIPS_32 (type 2) or R_MIPS_26 (type 4) targeting retained rodata-literals!
    const relSec = probeElf.sections.find((s) => s.type === 9 && s.info === probeTextSec.index);
    assert(relSec && relSec.size >= 8, 'expected IDO text relocations to .rodata');
    // Find a relocation pointing to .rodata and mutate its type byte from HI16 (5) to R_MIPS_32 (2) and R_MIPS_26 (4)
    const rawProofBuf = fs.readFileSync(path.join(probeDir, 'proof.o'));
    for (const [badType, expectedMsg] of [[2, /forbids R_MIPS_32/], [4, /forbids R_MIPS_26/]]) {
      const mutBuf = Buffer.from(rawProofBuf);
      const origInfo = mutBuf.readUInt32BE(relSec.offset + 4);
      mutBuf.writeUInt32BE(((origInfo & 0xffffff00) | badType) >>> 0, relSec.offset + 4);
      const mutElf = p7.parseElf32BigEndian(mutBuf);
      const mutRo = mutElf.sections.find((s) => s.name === '.rodata');
      assert.throws(() => auxLib.verifyRetainedAuxiliaryObject(mutElf, idoTarget, idoTarget.auxiliarySections[0], mutRo, null), expectedMsg);
    }

    // End-to-end compile, link, verifySharedAuxiliaryScript, compareLinkedAuxiliaryBytes, verifyEdgePhysicalOwner, deriveSourceObjectProof!
    const subPhase8 = { ...phase8, model, targets: [kmcTarget, idoTarget], linkSymbols: { ext_fn: '0x80001234' } };
    const p7Dir = path.join(out, 'shared-p7');
    fs.mkdirSync(path.join(p7Dir, 'objects/assembly'), { recursive: true });
    const strip = ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note'];
    const p7Objects = [];
    for (const rows of [[kmcRow, idoRow], [sharedRow]]) {
      const name = 'chunk_' + String(rows[0].part.chunkIndex).padStart(3, '0');
      const sPath = path.join(out, `${name}.s`);
      fs.writeFileSync(sPath, Buffer.concat(rows.map((r) => Buffer.from(
        require('../tools/build_phase7_conventional').transformTrackedPartSource(r, fs.readFileSync(path.join(p7.ROOT, r.part.file))),
      ))));
      realTc.runTool(tc.assemblerAbs, [...tc.assemblerFlags, '-o', `${name}.raw.o`, `${name}.s`], { cwd: out });
      const rel = `objects/assembly/${name}.o`;
      realTc.runTool(tc.objcopyAbs, [
        ...strip,
        ...rows.flatMap((r) => r.slices.filter((s) => s.executable)).flatMap((s) => ['--set-section-flags', `${s.sectionName}=alloc,load,code,readonly,data,contents`]),
        `${name}.raw.o`,
        path.join(p7Dir, rel),
      ], { cwd: out });
      const f = path.join(p7Dir, rel);
      p7Objects.push({ path: rel, bytes: fs.statSync(f).size, sha256: p7.sha256File(f) });
    }

    const [kmcClFinal, idoClFinal] = policy.classifyTargetSources([kmcTarget, idoTarget]).targets;
    const dest = path.join(out, 'shared-p8');
    fs.mkdirSync(dest);
    p8.copyPhase7Objects(subPhase8, { files: { objectManifest: path.join(p7Dir, 'objects/manifest.json') }, objectManifest: { objects: p7Objects } }, dest, tc.objcopyAbs);
    p8.compileTarget(subPhase8, kmcTarget, dest, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: kmcClFinal });
    p8.compileTarget(subPhase8, idoTarget, dest, local.compiler, tc.assemblerAbs, tc.objcopyAbs, { classification: idoClFinal });
    const manifest = {
      linkedObjects: [
        { path: `objects/c/${kmcSym}.o`, ownerKind: 'matching-c-target', targetSymbol: kmcSym },
        { path: `objects/c/${idoSym}.o`, ownerKind: 'matching-c-target', targetSymbol: idoSym },
      ],
    };
    const script = p8.renderPhase8LinkerScript(subPhase8, manifest);
    p8.verifySharedAuxiliaryScript(subPhase8, script);
    fs.mkdirSync(path.join(dest, 'linker'), { recursive: true });
    fs.writeFileSync(path.join(dest, 'linker/phase8.ld'), script);
    realTc.runTool(tc.toolsAbs.linker, [
      ...tc.linkerFlags, '-T', 'linker/phase8.ld', '-Map=phase8.map', '-o', 'phase8.elf',
      'objects/assembly/chunk_016.o', 'objects/assembly/chunk_020.o',
      `objects/c/${kmcSym}.o`, `objects/c/${idoSym}.o`,
    ], { cwd: dest });

    const linkedElf = p7.parseElfFile(path.join(dest, 'phase8.elf'));
    const mapText = fs.readFileSync(path.join(dest, 'phase8.map'), 'utf8');
    const fallbackElf = p7.parseElfFile(path.join(dest, 'comparison/original/chunk_016.o'));
    const prunedElf = p7.parseElfFile(path.join(dest, 'objects/assembly/chunk_016.o'));
    const idoCObj = p7.parseElfFile(path.join(dest, `objects/c/${idoSym}.o`));

    // Verify linked .ob64.r9202 has alignment 16 and exact bytes for BOTH contributors!
    assert.equal(linkedElf.sections.find((s) => s.name === '.ob64.r9202').alignment, 16);
    assert.equal(auxLib.compareLinkedAuxiliaryBytes(kmcTarget, kmcTarget.auxiliarySections[0], linkedElf, rom).rawBytesExact, true);
    assert.equal(auxLib.compareLinkedAuxiliaryBytes(idoTarget, idoTarget.auxiliarySections[0], linkedElf, rom).rawBytesExact, true);
    p8.verifyEdgePhysicalOwner(idoTarget, fallbackElf, prunedElf, idoCObj, linkedElf, rom);
    p8.verifyEdgeMap(idoTarget, mapText);
    const kmcProof = p8.deriveSourceObjectProof(subPhase8, kmcTarget, dest, kmcClFinal, linkedElf, rom);
    const idoProof = p8.deriveSourceObjectProof(subPhase8, idoTarget, dest, idoClFinal, linkedElf, rom);
    assert.equal(kmcProof.proof.finalTarget.rawBytesExact, true);
    assert.equal(idoProof.proof.finalTarget.rawBytesExact, true);
  }
  pass('ido-rodata-literals-retained-padding-and-mixed-alignment-end-to-end');

  console.log(JSON.stringify({ status: 'pass', checksCount: checks.length, checks, out }, null, 2));
}

main().catch((error) => {
  console.error(error);
  process.exit(1);
});
