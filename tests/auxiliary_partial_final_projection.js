'use strict';

const assert = require('assert/strict');
const cp = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const ROOT = path.resolve(__dirname, '..');
const act = require(path.join(ROOT, 'tools/lib/active_targets'));
const aux = require(path.join(ROOT, 'tools/lib/auxiliary_projection'));
const p7 = require(path.join(ROOT, 'tools/lib/phase7_conventional'));
const p8 = require(path.join(ROOT, 'tools/lib/phase8_matching_c'));
const sp = require(path.join(ROOT, 'tools/lib/source_policy'));
const accounting = require(path.join(ROOT, 'tools/lib/status_accounting'));

const rom = fs.readFileSync(path.join(ROOT, 'build/baserom.us_rev0.z64'));
const active = act.loadActiveTargetModel({ baserom: rom });
const model = active.model;
const target = active.targets.find((t) => t.symbol === 'func_0006b488');
assert.ok(target && target.auxiliaryProjection?.schemaVersion === 2, 'func_0006b488 schema-2 target required');

// Positive 1: status_accounting reports 208 C auxiliary bytes and 104 retained ASM bytes on rows 1335-1336
{
  const summary = accounting.summarizeAcceptedOwnership(model, active.targets);
  const cAux = target.auxiliarySections.reduce((s, a) => s + a.bytes, 0);
  const retained1336 = target.auxiliarySections[1].ownerPrefixBytes + target.auxiliarySections[1].ownerTailBytes;
  assert.strictEqual(cAux, 208, '208 C auxiliary bytes');
  assert.strictEqual(retained1336, 104, '104 retained ASM bytes on row 1336');
  assert.strictEqual(target.auxiliaryProjection.bytes - cAux, 8, '8 native check-only bytes');
  const retained1336Recs = summary.retainedAuxiliary.records.filter(
    (r) => r.sectionName === '.ob64.r1336' && r.symbol === 'func_0006b488',
  );
  assert.strictEqual(retained1336Recs.length, 2, 'row 1336 retained prefix + tail records in status accounting');
  assert.deepStrictEqual(retained1336Recs.map((r) => r.bytes), [4, 100], 'row 1336 retained 4 B prefix + 100 B tail');
  assert.strictEqual(retained1336Recs.reduce((s, r) => s + r.bytes, 0), 104, '104 retained ASM bytes on row 1336 in status accounting');
  assert.ok(summary.replacements.bytes > 0, 'accounting summary succeeded');
}

const lt = JSON.parse(fs.readFileSync(path.join(ROOT, 'config/local-tools.json'), 'utf8'));
const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
const ldExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-ld.exe');
const objcopyExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-objcopy.exe');
const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-aux-partial-'));

try {
  // Compile real func_0006b488 through phase8 compileTarget so we have exact native assembler object + projected object
  const phase8 = p8.loadPhase8Model();
  const p8Target = phase8.targets.find((t) => t.symbol === 'func_0006b488');
  const spEntry = sp.classifyTargetSources([p8Target]).targets[0];
  p8.compileTarget(phase8, p8Target, tmpDir, path.resolve(lt.compiler), asExe, objcopyExe, { classification: spEntry });

  const nativeBytes = fs.readFileSync(path.join(tmpDir, 'objects/c/func_0006b488.assembler-object.o'));
  const proj = aux.project(nativeBytes, target);
  assert.strictEqual(proj.evidence.payloadBytes, 208);
  assert.strictEqual(proj.evidence.checkOnlyBytes, 8);
  assert.strictEqual(proj.evidence.retained.length, 2);
  assert.strictEqual(proj.evidence.retained[0].retainedEdge, 'prefix');
  assert.strictEqual(proj.evidence.retained[1].retainedEdge, 'tail');

  // Build real 4/28/100 linked ELF + map for row 1336 using pinned mips-kmc-elf-ld to test linkedEvidence() + validateRetainedProof()
  const r1336 = model.rows[1336];
  const chunkName = String(r1336.part.chunkIndex).padStart(3, '0');
  const auxDir = path.join(tmpDir, 'objects/assembly/auxiliary');
  fs.mkdirSync(auxDir, { recursive: true });
  const mkEdgeObj = (edge, start, end) => {
    const sPath = path.join(auxDir, `chunk_${chunkName}_r1336_${edge}.s`);
    const oPath = path.join(auxDir, `chunk_${chunkName}_r1336_${edge}.o`);
    const bytes = [...rom.subarray(start, end)].map((b) => `0x${b.toString(16).padStart(2, '0')}`).join(', ');
    fs.writeFileSync(sPath, `.section .ob64.r1336.${edge},"a",@progbits\n.byte ${bytes}\n`, 'utf8');
    cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', oPath, sPath]);
    cp.execFileSync(objcopyExe, ['--remove-section=.reginfo', '--remove-section=.pdr', '--remove-section=.comment', '--remove-section=.note', oPath]);
    return `objects/assembly/auxiliary/chunk_${chunkName}_r1336_${edge}.o`;
  };
  const prefixRel = mkEdgeObj('prefix', 0x0006E5DC, 0x0006E5E0);
  const tailRel = mkEdgeObj('tail', 0x0006E5FC, 0x0006E660);
  // Provide exact retail external symbol addresses so deriveSourceObjectProof() + validateSourceObjectProofBytes() run end-to-end
  const symAddr = new Map(Object.entries(phase8.linkSymbols || {}));
  for (const r of model.rows) {
    if (r.part?.name && r.slices?.[0]?.vramStart !== undefined && !symAddr.has(r.part.name)) {
      symAddr.set(r.part.name, `0x${r.slices[0].vramStart.toString(16).toUpperCase().padStart(8, '0')}`);
    }
  }
  for (const t of phase8.targets) {
    if (t.symbol && t.vramStart && !symAddr.has(t.symbol)) symAddr.set(t.symbol, t.vramStart);
  }
  const extSyms = [...new Set(target.expectedRelocations.map((r) => r.symbol).filter((s) => s && !s.startsWith('.')))];
  const ldScript = [
    'OUTPUT_FORMAT("elf32-bigmips")',
    ...extSyms.map((s) => `PROVIDE(${s} = ${symAddr.get(s) || '0x80000000'});`),
    'SECTIONS {',
    '  .ob64.r1319 0x801996F8 : AT(0x0006B488) { objects/c/func_0006b488.o(.ob64.r1319) }',
    `  .ob64.r1335 0x8019C798 : AT(0x0006E528) { ${target.auxiliarySections[0].ownerSymbol} = .; objects/c/func_0006b488.o(.ob64.r1335) }`,
    `  .ob64.r1336 0x8019C84C : AT(0x0006E5DC) { ${target.auxiliarySections[1].ownerSymbol} = .; ${prefixRel}(.ob64.r1336.prefix) objects/c/func_0006b488.o(.ob64.r1336) ${tailRel}(.ob64.r1336.tail) }`,
    '}',
  ].join('\n');
  fs.writeFileSync(path.join(tmpDir, 'phase8.ld'), ldScript, 'utf8');
  cp.execFileSync(ldExe, ['-EB', '-m', 'elf32bmip', '-Map=phase8.map', '-T', 'phase8.ld', '-o', 'phase8.elf', 'objects/c/func_0006b488.o', prefixRel, tailRel], { cwd: tmpDir });
  const linkedElf = p7.parseElfFile(path.join(tmpDir, 'phase8.elf'));
  const mapText = fs.readFileSync(path.join(tmpDir, 'phase8.map'), 'utf8');
  const linkedRetained = aux.linkedEvidence(target, tmpDir, { canonicalBaserom: rom, elf: linkedElf, mapText });
  assert.strictEqual(linkedRetained.length, 2);
  assert.strictEqual(linkedRetained[0].retainedEdge, 'prefix');
  assert.strictEqual(linkedRetained[1].retainedEdge, 'tail');
  assert.strictEqual(linkedRetained[0].contributionCount, 3);

  // Positive 1b: real production deriveSourceObjectProof() -> validateSourceObjectProofBytes() round-trip
  const derived = p8.deriveSourceObjectProof(phase8, p8Target, tmpDir, spEntry, linkedElf, rom);
  p8.validateSourceObjectProofBytes(derived.proofBytes, derived.proofBytes);
  const validProof = derived.proof;
  aux.validateRetainedProof(validProof);

  // Positive 2: tail-only partial final row with omitted ownerPrefixBytes passes BOTH checkTarget() and validateCensus()
  {
    const tailOnly = structuredClone(target);
    const firstAux = tailOnly.auxiliarySections[0];
    firstAux.bytes = 184;
    firstAux.entries = 46;
    firstAux.ownerSectionBytes = 184;
    firstAux.romEndNumber = firstAux.romStartNumber + 184;
    firstAux.ownerRomEndNumber = firstAux.romEndNumber;
    firstAux.vramEndNumber = firstAux.vramStartNumber + 184;
    firstAux.ownerVramEndNumber = firstAux.vramEndNumber;
    const tailAux = tailOnly.auxiliarySections[1];
    delete tailAux.preservedPrefix;
    delete tailAux.ownerPrefixBytes;
    tailAux.ownerRomStartNumber = tailAux.romStartNumber;
    tailAux.ownerVramStartNumber = tailAux.vramStartNumber;
    tailAux.ownerSectionBytes = tailAux.bytes + tailAux.ownerTailBytes;
    const p = tailOnly.auxiliaryProjection;
    p.segments = [p.segments[0], p.segments[2], p.segments[3]];
    p.segments[0].bytes = 184;
    p.segments[1].offset = 184;
    p.segments[2].offset = 212;
    p.segments[2].ownerOffset = 28;
    p.segments[2].ownerBytes = tailAux.ownerSectionBytes;
    p.bytes = 216;
    aux.checkTarget(tailOnly);
    aux.validateCensus([tailOnly]);
  }

  let negatives = 0;

  // Negative 1: move zero interval into C payload (ownerOffset: 4)
  {
    const bad = structuredClone(target.auxiliaryProjection);
    bad.segments[1].ownerOffset = 4;
    assert.throws(() => aux.normalize(bad, target.auxiliarySections), /payload\/zero census/);
    negatives++;
  }

  // Negative 2: move terminal zero interval from ownerOffset 32 -> 36 (still zeros, violates fixed placement)
  {
    const badTarget = { ...target, auxiliaryProjection: structuredClone(target.auxiliaryProjection) };
    badTarget.auxiliaryProjection.segments[3].ownerOffset = 36;
    assert.throws(() => aux.retainedBindings(badTarget, model, rom), /retained original row or spacing/);
    negatives++;
  }

  // Negative 3: change a checked native zero byte (0xB4)
  {
    const parsed = p7.parseElf32BigEndian(nativeBytes);
    const ro = parsed.sections.find((s) => s.name === '.ob64.r1335');
    const tampered = Buffer.from(nativeBytes);
    tampered[ro.offset + 0xB4] = 1;
    const badTarget = { ...target, auxiliaryProjection: { ...structuredClone(target.auxiliaryProjection), expectedObjectSha256: p7.sha256Buffer(tampered.subarray(ro.offset, ro.offset + ro.size)) } };
    assert.throws(() => aux.project(tampered, badTarget), /nonzero native padding/);
    negatives++;
  }

  // Negative 4: change a checked retail zero byte (0x6E5DC) while updating BOTH full-row and prefix edge hashes -> zero-content check rejects
  {
    const badRom = Buffer.from(rom);
    badRom[0x0006E5DC] = 1;
    const badTarget = structuredClone(target);
    const badRowHash = p7.sha256Buffer(badRom.subarray(r1336.romStart, r1336.romEndExclusive));
    badTarget.auxiliaryProjection.segments[1].expectedOwnerSha256 = badRowHash;
    badTarget.auxiliaryProjection.segments[3].expectedOwnerSha256 = badRowHash;
    badTarget.auxiliarySections[1].ownerPrefixSha256 = p7.sha256Buffer(badRom.subarray(0x0006E5DC, 0x0006E5E0));
    assert.throws(() => aux.retainedBindings(badTarget, model, badRom), /retained partial zero bytes/);
    negatives++;
  }

  // Negative 5: change an unchecked retail byte farther into the retained tail (0x6E650) while updating tail edge hash -> full-row hash rejects
  {
    const badRom = Buffer.from(rom);
    badRom[0x0006E650] ^= 1;
    const badTarget = structuredClone(target);
    badTarget.auxiliarySections[1].ownerTailSha256 = p7.sha256Buffer(badRom.subarray(0x0006E5FC, 0x0006E660));
    assert.throws(() => aux.retainedBindings(badTarget, model, badRom), /retained partial zero bytes/);
    negatives++;
  }

  // Negative 6: move a table relocation place into check-only gap (0xB4)
  {
    const parsed = p7.parseElf32BigEndian(nativeBytes);
    const rel = parsed.sections.find((s) => s.name === '.rel.ob64.r1335');
    const tampered = Buffer.from(nativeBytes);
    tampered.writeUInt32BE(0xB4, rel.offset);
    assert.throws(() => aux.project(tampered, target), /unmapped, crossing, duplicate or unsupported raw relocation/);
    negatives++;
  }

  // Negative 7: move a dispatch LO16 reference addend into check-only gap (0xB4)
  {
    const parsed = p7.parseElf32BigEndian(nativeBytes);
    const textSec = parsed.sections.find((s) => s.name === '.ob64.r1319');
    const loPlace = proj.evidence.references[0].lowPlace;
    const tampered = Buffer.from(nativeBytes);
    const word = tampered.readUInt32BE(textSec.offset + loPlace);
    tampered.writeUInt32BE(((word & 0xFFFF0000) | 0xB4) >>> 0, textSec.offset + loPlace);
    assert.throws(() => aux.project(tampered, target), /reference into padding or outside native payloads/);
    negatives++;
  }

  // Negative 8: partial first payload rejected
  {
    const badAux = structuredClone(target.auxiliarySections);
    badAux[0].preservedPrefix = structuredClone(badAux[1].preservedPrefix);
    assert.throws(() => aux.normalize(target.auxiliaryProjection, badAux), /payload occurrence or complete-row contract/);
    negatives++;
  }

  // Negative 9: second C claimant on row 1336 rejected by validateCensus()
  {
    const secondClaimant = { symbol: 'synthetic_second', textOwners: [], auxiliarySections: [{ outputSection: '.ob64.r1336' }] };
    assert.throws(() => aux.validateCensus([target, secondClaimant]), /check-only row also has a C owner/);
    negatives++;
  }

  // Negative 10 & 11: swap or drop the two row-1336 records in recorded proof -> rejected
  {
    const swapped = structuredClone(validProof);
    swapped.linkEvidence.auxiliaryProjectionRetained.reverse();
    assert.throws(() => aux.validateRetainedProof(swapped), /recorded retained proof binding/);
    negatives++;
    const dropped = structuredClone(validProof);
    dropped.linkEvidence.auxiliaryProjectionRetained.pop();
    assert.throws(() => aux.validateRetainedProof(dropped), /recorded retained proof census/);
    negatives++;
  }

  // Negative 12 & 13: substitute full-row fallback chunk_*.o in recorded proof AND *fill* line in linkedEvidence() -> rejected
  {
    const fallbackProof = structuredClone(validProof);
    fallbackProof.linkEvidence.auxiliaryProjectionRetained[1].objectPath = `objects/assembly/chunk_${chunkName}.o`;
    assert.throws(() => aux.validateRetainedProof(fallbackProof), /recorded retained partial proof binding/);
    negatives++;
    const fillMap = mapText.replace(/^(\s+\.ob64\.r1336\.tail\b)/m, ' *fill*         0x8019c86c        0x4 00\n$1');
    assert.notStrictEqual(fillMap, mapText, 'fill injection must modify mapText');
    assert.throws(() => aux.linkedEvidence(target, tmpDir, { canonicalBaserom: rom, elf: linkedElf, mapText: fillMap }), /retained sole ASM contribution/);
    negatives++;
  }

  // Negative 14, 15, 16: 12-byte terminal gap, two 4-byte terminal segments, and zero terminal segments rejected
  {
    const gap12 = structuredClone(target.auxiliaryProjection);
    gap12.alignment = 16;
    gap12.bytes = 224;
    gap12.segments[0].alignmentDirectives = [4];
    gap12.segments[0].bytes = 192;
    gap12.segments[1].offset = 192;
    gap12.segments[1].bytes = 0;
    gap12.segments = [gap12.segments[0], gap12.segments[2], gap12.segments[3]];
    gap12.segments[1].alignmentDirectives = [4];
    gap12.segments[1].offset = 192;
    gap12.segments[1].bytes = 20;
    gap12.segments[2].offset = 212;
    gap12.segments[2].ownerOffset = 24;
    gap12.segments[2].bytes = 12;
    const aux16 = structuredClone(target.auxiliarySections);
    aux16[0].alignment = 16; aux16[0].bytes = 192; aux16[0].entries = 48; aux16[0].trailingPaddingBytes = 0;
    aux16[1].alignment = 16; aux16[1].bytes = 20; aux16[1].entries = 5; aux16[1].preservedTail.bytes = 108;
    assert.throws(() => aux.normalize(gap12, aux16), /partial final terminal zero contract/);
    negatives++;

    const two4 = structuredClone(target.auxiliaryProjection);
    two4.segments[2].bytes = 24;
    two4.segments[3].offset = 208;
    two4.segments[3].ownerOffset = 28;
    two4.segments[3].bytes = 4;
    two4.segments.push({ ...structuredClone(two4.segments[3]), offset: 212, ownerOffset: 32, bytes: 4 });
    const auxTwo4 = structuredClone(target.auxiliarySections);
    auxTwo4[1].bytes = 24; auxTwo4[1].entries = 6; auxTwo4[1].preservedTail.bytes = 104;
    assert.throws(() => aux.normalize(two4, auxTwo4), /partial final terminal zero contract/);
    negatives++;

    const noTerm = structuredClone(target.auxiliaryProjection);
    noTerm.segments.pop();
    noTerm.segments[2].bytes = 32;
    noTerm.bytes = 216;
    const auxNoTerm = structuredClone(target.auxiliarySections);
    auxNoTerm[1].bytes = 32; auxNoTerm[1].entries = 8; auxNoTerm[1].preservedTail.bytes = 96;
    assert.throws(() => aux.normalize(noTerm, auxNoTerm), /partial final terminal zero contract/);
    negatives++;
  }

  // Negative 17, 18, 19: validateRetainedProof rejects prefix misattributed to offset 32, whole-row relabeling, and contributionCount 99
  {
    const misattr = structuredClone(validProof);
    for (const arr of [misattr.objectEvidence.auxiliaryProjection.retained, misattr.linkEvidence.auxiliaryProjectionRetained]) {
      arr[1] = { ...arr[0], offset: arr[1].offset, ownerOffset: arr[1].ownerOffset, bytes: arr[1].bytes };
    }
    assert.throws(() => aux.validateRetainedProof(misattr), /recorded retained partial proof binding/);
    negatives++;

    const wholeRow = structuredClone(validProof);
    for (const r of wholeRow.objectEvidence.auxiliaryProjection.retained) {
      delete r.retainedEdge; delete r.edgeSection; delete r.edgeBytes; delete r.edgeVramStart; delete r.edgeSha256;
    }
    for (const r of wholeRow.linkEvidence.auxiliaryProjectionRetained) {
      delete r.retainedEdge; delete r.edgeSection; delete r.edgeBytes; delete r.edgeVramStart; delete r.edgeSha256; delete r.edgeContribution;
      r.objectPath = `objects/assembly/chunk_${chunkName}.o`;
      r.contributionCount = 1;
    }
    assert.throws(() => aux.validateRetainedProof(wholeRow), /recorded retained partial proof binding/);
    negatives++;

    const badCount = structuredClone(validProof);
    badCount.linkEvidence.auxiliaryProjectionRetained[1].contributionCount = 99;
    assert.throws(() => aux.validateRetainedProof(badCount), /recorded retained partial proof binding/);
    negatives++;

    // Negative 20: shift recorded tail address + finalPlacement.vramEndExclusive forward by +4 bytes in coordinated tamper -> rejected
    const shiftedAddr = structuredClone(validProof);
    const shiftedEnd = (parseInt(shiftedAddr.finalObject.auxiliarySections[1].finalPlacement.vramEndExclusive, 16) + 4) >>> 0;
    shiftedAddr.finalObject.auxiliarySections[1].finalPlacement.vramEndExclusive = `0x${shiftedEnd.toString(16).toUpperCase().padStart(8, '0')}`;
    shiftedAddr.objectEvidence.auxiliaryProjection.retained[1].edgeVramStart += 4;
    shiftedAddr.linkEvidence.auxiliaryProjectionRetained[1].edgeVramStart += 4;
    shiftedAddr.linkEvidence.auxiliaryProjectionRetained[1].edgeContribution.address += 4;
    assert.throws(() => aux.validateRetainedProof(shiftedAddr), /recorded retained partial proof binding/);
    negatives++;
  }

  console.log(`auxiliary-partial-final-projection: real func_0006b488 production deriveSourceObjectProof/validateSourceObjectProofBytes (208C/8z/104ASM, 4/28/100) + tail-only positive + ${negatives} negative controls pass`);
} finally {
  fs.rmSync(tmpDir, { recursive: true, force: true });
}
