'use strict';

const assert = require('assert/strict');
const cp = require('child_process');
const fs = require('fs');
const os = require('os');
const path = require('path');

const ROOT = path.resolve(__dirname, '..');
const cw = require(path.join(ROOT, 'tools/lib/current_workflow'));
const sp = require(path.join(ROOT, 'tools/lib/source_policy'));
const tc = require(path.join(ROOT, 'tools/lib/text_contract'));
const p7 = require(path.join(ROOT, 'tools/lib/phase7_conventional'));
const p8 = require(path.join(ROOT, 'tools/lib/phase8_matching_c'));
const cg = require(path.join(ROOT, 'tools/lib/compilation_groups'));

function assertOwnedNonReparseRoot(dir, expectedParent) {
  const resolved = path.resolve(dir);
  const parent = path.resolve(expectedParent);
  const rel = path.relative(parent, resolved);
  assert.ok(rel && rel !== '..' && !rel.startsWith(`..${path.sep}`) && !path.isAbsolute(rel), `cleanup root escapes parent: ${resolved}`);
  const root = path.parse(resolved).root;
  const segments = resolved.slice(root.length).split(path.sep).filter(Boolean);
  let cursor = root;
  for (const segment of segments) {
    cursor = path.join(cursor, segment);
    const st = fs.lstatSync(cursor);
    assert.strictEqual(st.isSymbolicLink(), false, `reparse point in cleanup path: ${cursor}`);
    assert.strictEqual(st.isDirectory(), true, `cleanup ancestor is not a directory: ${cursor}`);
  }
}

function removeReparsePoint(linkPath, ownedRoot) {
  assertOwnedNonReparseRoot(ownedRoot, os.tmpdir());
  const rel = path.relative(ownedRoot, linkPath);
  assert.ok(rel && !rel.startsWith('..') && !path.isAbsolute(rel), `reparse point escapes owned root: ${linkPath}`);
  let cursor = ownedRoot;
  const parts = rel.split(path.sep);
  for (const segment of parts.slice(0, -1)) {
    cursor = path.join(cursor, segment);
    const st = fs.lstatSync(cursor);
    assert.strictEqual(st.isSymbolicLink(), false, `reparse point in junction ancestor: ${cursor}`);
    assert.strictEqual(st.isDirectory(), true);
  }
  if (!fs.existsSync(linkPath)) return;
  const st = fs.lstatSync(linkPath);
  if (!st.isSymbolicLink()) return;
  if (process.platform === 'win32') fs.rmdirSync(linkPath);
  else fs.unlinkSync(linkPath);
}

function assertNoReparsePoints(dir, expectedParent) {
  if (expectedParent !== undefined) assertOwnedNonReparseRoot(dir, expectedParent);
  const rootSt = fs.lstatSync(dir);
  assert.strictEqual(rootSt.isSymbolicLink(), false, `unexpected reparse point at root: ${dir}`);
  assert.strictEqual(rootSt.isDirectory(), true, `cleanup root is not a directory: ${dir}`);
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    const st = fs.lstatSync(full);
    assert.strictEqual(st.isSymbolicLink(), false, `unexpected reparse point before cleanup: ${full}`);
    if (st.isDirectory()) assertNoReparsePoints(full);
  }
}

(async () => {
  const checks = [];
  const tmpDir = fs.mkdtempSync(path.join(os.tmpdir(), 'ob64-vperf-'));
  const junctions = [];

  try {
    // 1. Artifact confinement with withCanonicalRoot: ordinary nested file, outward junction, root swap, and async callback rejection
    {
      const rootDir = path.join(tmpDir, 'root');
      const outsideDir = path.join(tmpDir, 'outside');
      const juncPath = path.join(rootDir, 'objects', 'junc');
      fs.mkdirSync(path.join(rootDir, 'objects', 'c'), { recursive: true });
      fs.mkdirSync(outsideDir, { recursive: true });
      fs.writeFileSync(path.join(rootDir, 'objects', 'c', 'ok.o'), 'hello-artifact');
      fs.writeFileSync(path.join(outsideDir, 'escape.o'), 'escaped');
      if (process.platform === 'win32') {
        cp.execFileSync('cmd.exe', ['/c', 'mklink', '/J', juncPath, outsideDir]);
      } else {
        fs.symlinkSync(outsideDir, juncPath);
      }
      junctions.push(juncPath);

      cw.withCanonicalRoot(rootDir, () => {
        const ok = cw.confinedArtifactContents(rootDir, 'objects/c/ok.o', 'test nested');
        assert.strictEqual(ok.contents.toString('utf8'), 'hello-artifact');
        assert.throws(
          () => cw.confinedArtifactContents(rootDir, 'objects/junc/escape.o', 'test junction'),
          /resolves outside its root|not a regular nonsymlink/,
        );
      });
      checks.push('withCanonicalRoot ordinary nested file & outward junction rejection');

      // Async callback must be rejected so overlapping scopes cannot leak cached roots
      assert.throws(
        () => cw.withCanonicalRoot(rootDir, async () => 'async-disallowed'),
        /withCanonicalRoot requires a synchronous callback/,
      );
      checks.push('withCanonicalRoot rejects async callbacks');

      // Directory replacement between root check and close
      const swapRoot = path.join(tmpDir, 'swap-root');
      const movedRoot = path.join(tmpDir, 'moved-root');
      const decoyRoot = path.join(tmpDir, 'decoy-root');
      fs.mkdirSync(swapRoot, { recursive: true });
      fs.mkdirSync(decoyRoot, { recursive: true });
      assert.throws(() => {
        cw.withCanonicalRoot(swapRoot, () => {
          fs.renameSync(swapRoot, movedRoot);
          if (process.platform === 'win32') {
            cp.execFileSync('cmd.exe', ['/c', 'mklink', '/J', swapRoot, decoyRoot]);
          } else {
            fs.symlinkSync(decoyRoot, swapRoot);
          }
          junctions.push(swapRoot);
        });
      }, /canonical artifact root changed during verification/);
      checks.push('withCanonicalRoot rejects root directory swap before close');

      // Cleanup ancestor guard must reject a reparse point at the parent itself before enumeration/unlinking
      const parentReal = path.join(tmpDir, 'parent-real');
      const parentJunc = path.join(tmpDir, 'parent-junc');
      fs.mkdirSync(path.join(parentReal, 'child'), { recursive: true });
      if (process.platform === 'win32') {
        cp.execFileSync('cmd.exe', ['/c', 'mklink', '/J', parentJunc, parentReal]);
      } else {
        fs.symlinkSync(parentReal, parentJunc);
      }
      junctions.push(parentJunc);
      assert.throws(
        () => assertNoReparsePoints(path.join(parentJunc, 'child'), parentJunc),
        /reparse point in cleanup path/,
      );
      checks.push('cleanup guard rejects reparse point at expected parent before enumeration');
    }

    // 2. Dependency deduplication: opaque pass, conflicting claims, foreign context, same-length post-use edit, AND real compileTargetsParallel closing sweep
    {
      fs.mkdirSync(path.join(ROOT, 'build', 'tests'), { recursive: true });
      const scratchHdrDir = fs.mkdtempSync(path.join(ROOT, 'build', 'tests', 'vperf-hdr-'));
      const hdrPath = path.join(scratchHdrDir, 'shared.h');
      const srcPath = path.join(scratchHdrDir, 'unit.c');
      const hdrRel = path.relative(ROOT, hdrPath).replace(/\\/g, '/');
      const srcRel = path.relative(ROOT, srcPath).replace(/\\/g, '/');
      try {
        const hdrBytes1 = Buffer.from('typedef int T1;\n');
        const hdrBytes2 = Buffer.from('typedef int T2;\n'); // exact same length!
        const srcBytes = Buffer.from('int f(void) { return 0; }\n');
        fs.writeFileSync(hdrPath, hdrBytes1);
        fs.writeFileSync(srcPath, srcBytes);
        const mkClass = (hdrSha) => {
          const rec = {
            source: srcRel,
            sourceBytes: srcBytes.length,
            sourceSha256: p7.sha256Buffer(srcBytes),
            dependencies: [{ path: hdrRel, bytes: hdrBytes1.length, sha256: hdrSha }],
            compilationInput: { bytes: srcBytes.length, sha256: p7.sha256Buffer(srcBytes) },
          };
          rec[sp.COMPILATION_INPUT_BYTES] = srcBytes;
          return rec;
        };
        const pass = sp.createVerifiedInputPass(undefined);
        assert.strictEqual(pass.files, undefined, 'verifiedPass internal map must remain private');
        sp.verifyClassificationInputs(mkClass(p7.sha256Buffer(hdrBytes1)), { verifiedPass: pass });
        assert.throws(
          () => sp.verifyClassificationInputs(mkClass(p7.sha256Buffer(hdrBytes2)), { verifiedPass: pass }),
          /source dependency identity drift/,
        );
        assert.throws(
          () => sp.verifyClassificationInputs(mkClass(p7.sha256Buffer(hdrBytes1)), { inputs: {}, verifiedPass: pass }),
          /verified-input pass context drift/,
        );
        fs.writeFileSync(hdrPath, hdrBytes2);
        assert.throws(() => sp.verifyRecordedInputsFresh(pass), /source dependency identity drift/);
        checks.push('verifiedPass private state rejects conflicting header claims, foreign context, and same-length post-use edit');

        // Exercise real compileTargetsParallel closing sweep: mutate shared header to same-length bytes mid-compile
        fs.writeFileSync(hdrPath, hdrBytes1);
        const cl = {
          symbol: 'func_vperf_test',
          source: srcRel,
          bytes: 16,
          sourceBytes: srcBytes.length,
          sourceSha256: p7.sha256Buffer(srcBytes),
          class: sp.SOURCE_CLASSES.PURE_C,
          digest: 'A'.repeat(64),
          preprocessedSha256: p7.sha256Buffer(srcBytes),
          preprocessor: { config: { path: 'config/source-policy.json' } },
          dependencies: [{ path: hdrRel, bytes: hdrBytes1.length, sha256: p7.sha256Buffer(hdrBytes1) }],
          compilationInput: { bytes: srcBytes.length, sha256: p7.sha256Buffer(srcBytes) },
        };
        cl[sp.COMPILATION_INPUT_BYTES] = srcBytes;
        const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
        const objcopyExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-objcopy.exe');
        const fakeCcScript = path.join(tmpDir, 'fake_cc1.js');
        fs.writeFileSync(fakeCcScript, [
          'const fs = require("fs");',
          'const outIdx = process.argv.indexOf("-o");',
          'const outFile = process.argv[outIdx + 1];',
          `fs.writeFileSync(${JSON.stringify(hdrPath)}, ${JSON.stringify(hdrBytes2.toString('utf8'))});`,
          'fs.writeFileSync(outFile, "\\t.text\\n\\t.align\\t2\\n\\t.globl\\tfunc_vperf_test\\n\\t.ent\\tfunc_vperf_test\\n\\t.type\\tfunc_vperf_test,@function\\nfunc_vperf_test:\\n\\t.set\\tnoreorder\\n\\tjr\\t$31\\n\\tnop\\n\\tnop\\n\\tnop\\n\\t.end\\tfunc_vperf_test\\n\\t.size\\tfunc_vperf_test,16\\n");',
        ].join('\n'));
        const synthPhase8 = {
          config: { compiler: { compileFlags: [fakeCcScript] } },
          model: { config: { binutils: { compilerAssemblerFlags: ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB'] } } },
          targets: [{
            symbol: 'func_vperf_test',
            source: srcRel,
            sourceSha256: p7.sha256Buffer(srcBytes),
            sectionName: '.ob64.r9999',
            bytes: 16,
            auxiliarySections: [],
            expectedRelocations: [],
            compilerTextFunctions: [{ symbol: 'func_vperf_test', offset: '0x00000000', offsetNumber: 0, bytes: 16, binding: 'GLOBAL' }],
            textOwners: [{ ownerIndex: 0, rowIndex: 9999, sectionName: '.ob64.r9999', bytes: 16, symbol: 'func_vperf_test', logicalOffset: 0, logicalEnd: 16 }],
          }],
        };
        const outDir = path.join(tmpDir, 'compile-sweep-out');
        fs.mkdirSync(outDir, { recursive: true });
        await assert.rejects(
          () => p8.compileTargetsParallel(
            synthPhase8, outDir, process.execPath, asExe, objcopyExe, new Map([['func_vperf_test', cl]]),
          ),
          /source dependency identity drift/,
        );
        checks.push('compileTargetsParallel closing sweep catches same-length header edit mid-compile');
      } finally {
        assertNoReparsePoints(scratchHdrDir, path.join(ROOT, 'build', 'tests'));
        fs.rmSync(scratchHdrDir, { recursive: true, force: true });
      }
    }

    // 3. singleFragmentCanonical rejects foreign model/ROM pair
    {
      const fakeGroup = { id: 'synthetic-single-fragment', mode: 'native-text-readonly-single-owner-projection' };
      const fakeModel = { config: { rom: { sha256: '0'.repeat(64) } }, rows: [] };
      const fakeRom = Buffer.alloc(16);
      assert.throws(
        () => cg.bindSingleFragmentContext(fakeGroup, null, { model: fakeModel, baserom: fakeRom }),
        /single fragment foreign model\/ROM provenance/,
      );
      checks.push('singleFragmentCanonical rejects foreign model/ROM provenance');
    }

    // 4. Report index rejects duplicate symbols AND rejects replacing an array entry after indexing
    {
      const dup = [{ symbol: 'func_A' }, { symbol: 'func_A' }];
      assert.throws(() => tc.createReportIndex(dup, 2), /compact target census drift/);
      const valid = [{ symbol: 'func_A' }, { symbol: 'func_B' }];
      const idx = tc.createReportIndex(valid, 2);
      assert.strictEqual(tc.uniqueReportTarget(valid, 'func_B', 2, idx).symbol, 'func_B');
      assert.throws(() => tc.uniqueReportTarget(valid, 'func_C', 2, idx), /compact target identity drift/);
      // Replace one entry keeping length unchanged -> must reject!
      valid[1] = { symbol: 'func_REPLACED' };
      assert.throws(() => tc.uniqueReportTarget(valid, 'func_B', 2, idx), /compact target census drift/);
      // Two-lookup regression: lookup A, replace already-visited slot 0 with B -> [B, B], lookup B, closing verifyReportIndex MUST reject!
      const pair = [{ symbol: 'func_A' }, { symbol: 'func_B' }];
      const pairIdx = tc.createReportIndex(pair, 2);
      assert.strictEqual(tc.uniqueReportTarget(pair, 'func_A', 2, pairIdx).symbol, 'func_A');
      pair[0] = pair[1];
      assert.strictEqual(tc.uniqueReportTarget(pair, 'func_B', 2, pairIdx).symbol, 'func_B');
      assert.throws(() => tc.verifyReportIndex(pairIdx), /compact target census drift/);
      checks.push('report index rejects duplicate symbols, post-index replacement, and visited-slot duplicate');
    }

    // 5. Chunk ELF cache keys by full path and rejects same-size post-use mutation
    {
      const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
      const dirA = path.join(tmpDir, 'comparison', 'original');
      const dirB = path.join(tmpDir, 'objects', 'assembly');
      fs.mkdirSync(dirA, { recursive: true });
      fs.mkdirSync(dirB, { recursive: true });
      const sA = path.join(dirA, 'chunk_000.s');
      const oA = path.join(dirA, 'chunk_000.o');
      const sB = path.join(dirB, 'chunk_000.s');
      const oB = path.join(dirB, 'chunk_000.o');
      fs.writeFileSync(sA, '.section .ob64.r0001,"a",@progbits\n.word 0x11223344\n');
      fs.writeFileSync(sB, '.section .ob64.r0002,"a",@progbits\n.word 0x55667788\n');
      cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', oA, sA]);
      cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', oB, sB]);

      const cache = p8.createChunkElfCache();
      const elfA = cache.parse(oA);
      const elfB = cache.parse(oB);
      assert.notStrictEqual(elfA, elfB, 'distinct paths must not collide');
      assert.ok(elfA.sections.some((s) => s.name === '.ob64.r0001'));
      assert.ok(elfB.sections.some((s) => s.name === '.ob64.r0002'));
      assert.strictEqual(cache.parse(oA), elfA, 'repeat parse returns cached ELF');
      assert.strictEqual(cache.verifyFresh(), 2);

      // Same-size 1-byte mutation after first use must fail verifyFresh()
      const raw = fs.readFileSync(oB);
      raw[raw.length - 1] ^= 0x01;
      fs.writeFileSync(oB, raw);
      assert.throws(() => cache.verifyFresh(), /cached chunk ELF changed during verification/);
      checks.push('chunk ELF cache distinguishes full paths and rejects same-size post-use edit');
    }

    // 6. defaultConcurrency honors OB64_JOBS and respects cap
    {
      const parallel = require('../tools/lib/parallel');
      const prev = process.env.OB64_JOBS;
      try {
        process.env.OB64_JOBS = '7';
        assert.strictEqual(parallel.defaultConcurrency(), 7);
        delete process.env.OB64_JOBS;
        const auto = parallel.defaultConcurrency();
        assert.ok(auto >= 1 && auto <= 12);
      } finally {
        if (prev === undefined) delete process.env.OB64_JOBS;
        else process.env.OB64_JOBS = prev;
      }
      checks.push('defaultConcurrency honors OB64_JOBS and caps auto concurrency');
    }

    // 7. classifyTargetSourcesAsync cleans up its own PID-scoped scratch pool even on error & rejects foreign scratchPool
    {
      const tmpRoot = os.tmpdir();
      const ownPrefix = `ob64-source-policy-pass-${process.pid}-`;
      const before = new Set(fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix)));
      const scratchBadDir = path.join(ROOT, 'build', 'tests', `vperf-bad-${process.pid}-${Date.now()}`);
      fs.mkdirSync(scratchBadDir, { recursive: true });
      try {
        const badC = path.join(scratchBadDir, 'bad.c');
        fs.writeFileSync(badC, '#error synthetic_preprocess_failure\n', 'utf8');
        const relBad = path.relative(ROOT, badC).replace(/\\/g, '/');
        await assert.rejects(
          () => sp.classifyTargetSourcesAsync([{ symbol: 'func_bad', source: relBad, bytes: 8 }]),
          /active target source classification is UNKNOWN/,
        );
        const after = fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix) && !before.has(n));
        assert.strictEqual(after.length, 0, 'PID-scoped scratch pool directory leaked on error');
        const goodC = path.join(scratchBadDir, 'good.c');
        fs.writeFileSync(goodC, 'void func_good(void) {}\n', 'utf8');
        const relGood = path.relative(ROOT, goodC).replace(/\\/g, '/');
        await assert.rejects(
          () => sp.classifySourceAsync(relGood, { scratchPool: {}, scratchTag: '0' }),
          /source-policy scratch pool handle is foreign or inactive/,
        );

        // Replacement-directory regression: swapping the pool directory before cleanup must fail
        // on dev/ino identity drift AND leave a same-named file inside the replacement directory intact.
        const beforePool = new Set(fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix)));
        const pool = sp.createScratchPool();
        const created = fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix) && !beforePool.has(n));
        assert.strictEqual(created.length, 1);
        const poolDir = path.join(tmpRoot, created[0]);
        const displacedDir = `${poolDir}-displaced`;
        try {
          await sp.classifySourceAsync(relGood, { scratchPool: pool, scratchTag: '0' });
          fs.renameSync(poolDir, displacedDir);
          fs.mkdirSync(poolDir);
          const victimFile = path.join(poolDir, 'dep-0.d');
          fs.writeFileSync(victimFile, 'keep-me\n', 'utf8');
          assert.throws(() => sp.cleanupScratchPool(pool), /scratch pool directory identity drift/);
          assert.strictEqual(fs.readFileSync(victimFile, 'utf8'), 'keep-me\n', 'replacement directory file must survive');

          // Mid-CPP directory replacement regression: swapping the pool directory during preprocessing
          // must fail closed before reading the replacement depfile.
          const beforeMid = new Set(fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix)));
          const midPool = sp.createScratchPool();
          const midCreated = fs.readdirSync(tmpRoot).filter((n) => n.startsWith(ownPrefix) && !beforeMid.has(n));
          assert.strictEqual(midCreated.length, 1);
          const midPoolDir = path.join(tmpRoot, midCreated[0]);
          const midDisplaced = `${midPoolDir}-displaced`;
          const swapCpp = path.join(tmpDir, 'swap-cpp.js');
          fs.writeFileSync(swapCpp, [
            'const fs = require("fs");',
            'const path = require("path");',
            'const mf = process.argv[process.argv.indexOf("-MF") + 1];',
            'const dir = path.dirname(mf);',
            `fs.renameSync(dir, ${JSON.stringify(midDisplaced)});`,
            'fs.mkdirSync(dir);',
            `fs.writeFileSync(mf, "ob64-compilation-input: " + ${JSON.stringify(relGood)} + "\\n");`,
            'process.stdout.write("void func_good(void) {}\\n");',
          ].join('\n'));
          const realPre = sp.resolvePreprocessor();
          try {
            const swappedRes = await sp.preprocessSourceAsync(
              goodC,
              { ...realPre, path: process.execPath, flags: [swapCpp] },
              [],
              { scratchPool: midPool, scratchTag: '0' },
            );
            assert.strictEqual(swappedRes.ok, false);
            assert.match(swappedRes.error, /scratch pool directory identity drift/);
            assert.throws(() => sp.cleanupScratchPool(midPool), /scratch pool directory identity drift/);
          } finally {
            if (fs.existsSync(midPoolDir)) {
              assertNoReparsePoints(midPoolDir, tmpRoot);
              fs.rmSync(midPoolDir, { recursive: true, force: true });
            }
            if (fs.existsSync(midDisplaced)) {
              assertNoReparsePoints(midDisplaced, tmpRoot);
              fs.rmSync(midDisplaced, { recursive: true, force: true });
            }
          }
        } finally {
          if (fs.existsSync(poolDir)) {
            assertNoReparsePoints(poolDir, tmpRoot);
            fs.rmSync(poolDir, { recursive: true, force: true });
          }
          if (fs.existsSync(displacedDir)) {
            assertNoReparsePoints(displacedDir, tmpRoot);
            fs.rmSync(displacedDir, { recursive: true, force: true });
          }
        }
      } finally {
        assertNoReparsePoints(scratchBadDir, path.join(ROOT, 'build', 'tests'));
        fs.rmSync(scratchBadDir, { recursive: true, force: true });
      }
      checks.push('classifyTargetSourcesAsync cleans up PID-scoped scratch pool, rejects foreign handle, and preserves replaced dir files');
    }

    // 8. Worker eligibility exclusions and deferred compile hash check
    {
      const baseTarget = {
        symbol: 'func_ok',
        textOwners: [{ rowIndex: 1, sectionName: '.ob64.r0001', bytes: 8 }],
        auxiliarySections: [],
      };
      assert.strictEqual(p8.isProofWorkerEligible(baseTarget), true);
      assert.strictEqual(p8.isProofWorkerEligible({ ...baseTarget, row: { retainedPadding: { id: 'pad' } } }), false);
      assert.strictEqual(p8.isProofWorkerEligible({ ...baseTarget, compilationGroup: { id: 'g1' } }), false);
      assert.strictEqual(p8.isProofWorkerEligible({ ...baseTarget, nativeTextTail: { schemaVersion: 2 } }), false);
      assert.strictEqual(p8.isProofWorkerEligible({ ...baseTarget, auxiliarySections: [{ outputSection: '.ob64.r0002' }] }), false);
      assert.strictEqual(p8.isProofWorkerEligible({ ...baseTarget, textOwners: [{ rowIndex: 1 }, { rowIndex: 2 }] }), false);

      const shaA = 'A'.repeat(64);
      const shaB = 'B'.repeat(64);
      const compiledRec = {
        compilationInput: { path: 'src/a.c', bytes: 10, sha256: shaA },
        compilerAssemblyRelative: 'generated/c/func_ok.compiler.s',
        compilerAssemblySha256: shaA,
        linkedAssemblyRelative: 'generated/c/func_ok.s',
        linkedAssemblySha256: shaA,
        proofObjectRelative: 'objects/c/func_ok.source-object.o',
        proofObjectSha256: shaA,
        objectRelative: 'objects/c/func_ok.o',
        objectSha256: shaA,
      };
      const goodWorker = {
        textContract: { mode: 'section-assigned' },
        objectEvidence: {
          artifacts: {
            compilationInput: { path: 'src/a.c', bytes: 10, sha256: shaA },
            compilerAssembly: { path: 'generated/c/func_ok.compiler.s', bytes: 20, sha256: shaA },
            assemblerInput: { path: 'generated/c/func_ok.s', bytes: 20, sha256: shaA },
            rawObject: { path: 'objects/c/func_ok.source-object.o', bytes: 30, sha256: shaA },
            strippedObject: { path: 'objects/c/func_ok.o', bytes: 24, sha256: shaA },
            unsplitAssemblerObject: null,
          },
        },
      };
      p8.verifyDeferredCompileRecords(baseTarget, compiledRec, goodWorker);
      const badWorker = structuredClone(goodWorker);
      badWorker.objectEvidence.artifacts.strippedObject.sha256 = shaB;
      assert.throws(() => p8.verifyDeferredCompileRecords(baseTarget, compiledRec, badWorker), /deferred compile artifact identity drift/);
      checks.push('worker eligibility excludes special targets and deferred compile check rejects tampered hashes');
    }

    // 9. writeLayout rejects foreign/caller-supplied constructionProofs
    {
      const fakeLayoutFile = path.join(tmpDir, 'fake-phase7-layout.json');
      fs.writeFileSync(fakeLayoutFile, JSON.stringify({ owners: [] }));
      const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
      const ldExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-ld.exe');
      const layOut = path.join(tmpDir, 'layout-handoff-out');
      fs.mkdirSync(layOut, { recursive: true });
      const s = path.join(layOut, 't.s');
      const o = path.join(layOut, 't.o');
      const ld = path.join(layOut, 't.ld');
      fs.writeFileSync(s, '.section .ob64.r0001,"ax",@progbits\n.globl f\n.type f,@function\nf:\njr $ra\nnop\n.size f, 8\n');
      cp.execFileSync(asExe, ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB', '-o', o, s]);
      fs.writeFileSync(ld, 'SECTIONS { .ob64.r0001 0x80000000 : AT(0x0) { *(.ob64.r0001) } }\n');
      cp.execFileSync(ldExe, ['-EB', '-T', ld, '-Map', path.join(layOut, 'phase8.map'), '-o', path.join(layOut, 'phase8.elf'), o]);
      const fakeRom = Buffer.alloc(8);
      const ctx = tc.linkContext(layOut, fakeRom);
      try {
        assert.throws(
          () => p8.writeLayout(
            { targets: [] },
            { files: { layout: fakeLayoutFile } },
            layOut,
            new Map(),
            { linkContext: ctx, constructionProofs: new Map() },
          ),
          /construction representation handoff is foreign or inactive/,
        );
      } finally {
        tc.finishLinkContext(ctx);
      }
      checks.push('writeLayout rejects foreign caller-supplied constructionProofs');
    }

    // 10. Serial vs parallel proof generation & verification byte-for-byte equality with reversed worker order
    {
      const asExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-as.exe');
      const objcopyExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-objcopy.exe');
      const ldExe = path.join(ROOT, '.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/bin/mips-kmc-elf-ld.exe');
      const scratchSrcDir = path.join(ROOT, 'build', 'tests', `vperf-par-${process.pid}-${Date.now()}`);
      fs.mkdirSync(scratchSrcDir, { recursive: true });
      try {
        const fakeCc1 = path.join(tmpDir, 'fake-par-cc1.js');
        fs.writeFileSync(fakeCc1, [
          'const fs = require("fs");',
          'const outIdx = process.argv.indexOf("-o");',
          'const outFile = process.argv[outIdx + 1];',
          'const sym = require("path").basename(outFile, ".compiler.s");',
          'fs.writeFileSync(outFile, `\\t.text\\n\\t.align\\t2\\n\\t.globl\\t${sym}\\n\\t.ent\\t${sym}\\n\\t.type\\t${sym},@function\\n${sym}:\\n\\t.set\\tnoreorder\\n\\tnop\\n\\tnop\\n\\tjr\\t$31\\n\\tnop\\n\\t.end\\t${sym}\\n\\t.size\\t${sym},16\\n`);',
        ].join('\n'));
        const symbols = ['func_par_a', 'func_par_b', 'func_par_c', 'func_par_d'];
        const romBytes = Buffer.alloc(symbols.length * 16);
        const targetDefs = [];
        const classifications = [];
        const clBySym = new Map();
        for (let i = 0; i < symbols.length; i += 1) {
          const sym = symbols[i];
          const srcFile = path.join(scratchSrcDir, `${sym}.c`);
          fs.writeFileSync(srcFile, `void ${sym}(void) {}\n`, 'utf8');
          const relSrc = path.relative(ROOT, srcFile).replace(/\\/g, '/');
          const cl = sp.classifySource(relSrc);
          const clTarget = { symbol: sym, bytes: 16, ...cl };
          sp.attachCompilationInput(clTarget, sp.compilationInputBytes(cl));
          classifications.push(clTarget);
          clBySym.set(sym, clTarget);
          // Expected bytes for nop; nop; jr $ra; nop
          romBytes.writeUInt32BE(0x00000000, i * 16);
          romBytes.writeUInt32BE(0x00000000, i * 16 + 4);
          romBytes.writeUInt32BE(0x03E00008, i * 16 + 8);
          romBytes.writeUInt32BE(0x00000000, i * 16 + 12);
          const sec = `.ob64.r000${i + 1}`;
          const expectedSha = p7.sha256Buffer(romBytes.subarray(i * 16, i * 16 + 16));
          const vram = 0x80001000 + i * 0x1000;
          const rowObj = {
            index: i + 1,
            primaryId: `primary:par${i + 1}`,
            inputKind: 'tracked-assembly',
            part: {
              chunkIndex: 0,
              file: `asm/${sym}.s`,
              sha256: expectedSha,
            },
            slices: [{
              sectionName: sec,
              romStart: i * 16,
              romEndExclusive: i * 16 + 16,
              vramStart: vram,
              vramEndExclusive: vram + 16,
              bytes: 16,
              executable: true,
            }],
          };
          const owner = {
            ownerIndex: 0,
            rowIndex: i + 1,
            primaryId: `primary:par${i + 1}`,
            chunkIndex: 0,
            sectionName: sec,
            logicalOffset: 0,
            logicalEnd: 16,
            bytes: 16,
            romStartNumber: i * 16,
            romEndNumber: i * 16 + 16,
            vramStartNumber: vram,
            vramEndNumber: vram + 16,
            symbol: sym,
            expectedTextSha256: expectedSha,
            originalAssembly: `asm/${sym}.s`,
            originalAssemblySha256: expectedSha,
            row: rowObj,
          };
          targetDefs.push({
            symbol: sym,
            rowIndex: i + 1,
            row: rowObj,
            rows: [rowObj],
            primaryId: owner.primaryId,
            chunkIndex: 0,
            sectionName: sec,
            source: relSrc,
            sourceSha256: cl.sourceSha256,
            bytes: 16,
            romStart: `0x${(i * 16).toString(16).toUpperCase().padStart(8, '0')}`,
            romEndExclusive: `0x${(i * 16 + 16).toString(16).toUpperCase().padStart(8, '0')}`,
            vramStart: `0x${vram.toString(16).toUpperCase().padStart(8, '0')}`,
            romStartNumber: i * 16,
            romEndNumber: i * 16 + 16,
            vramStartNumber: vram,
            expectedTextSha256: expectedSha,
            originalAssembly: owner.originalAssembly,
            originalAssemblySha256: expectedSha,
            compilerTextFunctions: [{ symbol: sym, offsetNumber: 0, bytes: 16, binding: 'GLOBAL' }],
            textOwners: [owner],
            auxiliarySections: [],
            expectedRelocations: [],
            legacyAncillaryRelocations: [],
            relocationContractSource: 'canonical',
          });
        }
        const synthPhase8 = {
          targets: targetDefs,
          config: { compiler: { manifest: 'm', manifestSha256: '0'.repeat(64), executableSha256: '0'.repeat(64), compileFlags: [fakeCc1] } },
          toolchain: { identity: { manifestPath: 't', manifestSha256: '0'.repeat(64), buildProvenancePath: 'p', buildProvenanceSha256: '0'.repeat(64) } },
          model: { config: { binutils: { compilerAssemblerFlags: ['-G', '0', '-mips3', '-mabi=32', '-force-n64align', '-EB'] } } },
        };
        const sourcePolicy = {
          schemaVersion: 2,
          status: 'pass',
          preprocessor: classifications[0].preprocessor,
          counts: { PURE_C: symbols.length, HYBRID_C: 0, ASM: 0, UNKNOWN: 0 },
          bytes: { PURE_C: symbols.length * 16, HYBRID_C: 0, ASM: 0, UNKNOWN: 0 },
          targets: classifications,
        };

        async function runFixture(outDir, opts) {
          fs.mkdirSync(outDir, { recursive: true });
          const compiled = await p8.compileTargetsParallel(
            synthPhase8, outDir, process.execPath, asExe, objcopyExe, clBySym, opts,
          );
          const ldFile = path.join(outDir, 'phase8.ld');
          const secLines = targetDefs.map((t) => `  ${t.sectionName} 0x${t.vramStartNumber.toString(16)} : AT(0x${t.romStartNumber.toString(16)}) { *(${t.sectionName}) }`);
          fs.writeFileSync(ldFile, `SECTIONS {\n${secLines.join('\n')}\n}\n`);
          const objArgs = targetDefs.map((t) => `objects/c/${t.symbol}.o`);
          cp.execFileSync(ldExe, ['-EB', '-T', 'phase8.ld', '-Map', 'phase8.map', '-o', 'phase8.elf', ...objArgs], { cwd: outDir });
          const linkCtx = tc.linkContext(outDir, romBytes);
          if (opts.parallel) {
            // Swapping a target entry in phase8.targets while workers are running must fail closed on collection
            const origTarget = synthPhase8.targets[0];
            const inFlightPromise = p8.writeSourceObjectProofsAsync(synthPhase8, {
              output: outDir, compiled, sourcePolicy, linkContext: linkCtx, linkedElf: linkCtx.elf, canonicalBaserom: romBytes, ...opts,
            });
            synthPhase8.targets[0] = { ...origTarget, source: 'src/mutated_mid_flight.c' };
            try {
              await assert.rejects(() => inFlightPromise, /target mutated during execution/);
            } finally {
              synthPhase8.targets[0] = origTarget;
            }
          }
          const proofs = opts.parallel
            ? await p8.writeSourceObjectProofsAsync(synthPhase8, {
              output: outDir, compiled, sourcePolicy, linkContext: linkCtx, linkedElf: linkCtx.elf, canonicalBaserom: romBytes, ...opts,
            })
            : p8.writeSourceObjectProofs(synthPhase8, {
              output: outDir, compiled, sourcePolicy, linkContext: linkCtx, linkedElf: linkCtx.elf, canonicalBaserom: romBytes,
            });
          const phase7LayoutFile = path.join(outDir, 'phase7-layout.json');
          fs.writeFileSync(phase7LayoutFile, JSON.stringify({
            owners: targetDefs.map((t) => ({
              index: t.rowIndex,
              primaryId: t.primaryId,
              inputKind: 'tracked-assembly',
              slices: [{
                sectionName: t.sectionName,
                romStart: t.romStartNumber,
                romEndExclusive: t.romEndNumber,
                vramStart: t.vramStartNumber,
                vramEndExclusive: t.vramStartNumber + 16,
                executable: true,
              }],
            })),
          }));
          const replacements = new Map([[0, { fallbackRelative: 'comparison/original/chunk_000.o', auxiliaryPrefixes: [], auxiliaryTails: [] }]]);
          if (opts.parallel) {
            // Mutating a target entry in phase8.targets (same symbol, different source) must fail closed in writeLayout
            const origTarget = synthPhase8.targets[0];
            synthPhase8.targets[0] = { ...origTarget, source: 'src/forged_source.c' };
            try {
              assert.throws(() => cw.withCanonicalRoot(outDir, () => {
                p8.writeLayout(synthPhase8, { files: { layout: phase7LayoutFile } }, outDir, replacements, {
                  linkContext: linkCtx,
                  compiledBySymbol: compiled,
                  constructionProofs: proofs,
                });
              }), /construction representation target binding drift/);
            } finally {
              synthPhase8.targets[0] = origTarget;
            }
          }
          cw.withCanonicalRoot(outDir, () => {
            p8.writeLayout(synthPhase8, { files: { layout: phase7LayoutFile } }, outDir, replacements, {
              linkContext: linkCtx,
              compiledBySymbol: compiled,
              ...(opts.parallel ? { constructionProofs: proofs } : {}),
            });
          });
          fs.mkdirSync(path.join(outDir, 'objects'), { recursive: true });
          fs.writeFileSync(path.join(outDir, 'objects', 'manifest.json'), JSON.stringify({
            schemaVersion: 5,
            linkedObjects: targetDefs.map((t) => ({
              path: `objects/c/${t.symbol}.o`,
              ownerKind: 'matching-c-target',
              targetSymbol: t.symbol,
              textContract: compiled.get(t.symbol).textContract,
              objectEvidence: compiled.get(t.symbol).objectEvidence,
            })),
          }));
          tc.finishLinkContext(linkCtx);
          if (opts.parallel) {
            // Finished (inactive) controller linkContext must fail closed before worker dispatch
            await assert.rejects(
              () => p8.verifySourceObjectProofsAsync(synthPhase8, {
                output: outDir, linkedElf: linkCtx.elf, canonicalBaserom: romBytes, linkContext: linkCtx, sourcePolicy, ...opts,
              }),
              /inactive or foreign context/,
            );
          }
          const verifyCtx = tc.linkContext(outDir, romBytes);
          const verified = opts.parallel
            ? await p8.verifySourceObjectProofsAsync(synthPhase8, {
              output: outDir, linkedElf: verifyCtx.elf, canonicalBaserom: romBytes, linkContext: verifyCtx, sourcePolicy, ...opts,
            })
            : cw.withCanonicalRoot(outDir, () => p8.verifySourceObjectProofs(synthPhase8, {
              output: outDir, linkedElf: verifyCtx.elf, canonicalBaserom: romBytes, linkContext: verifyCtx, sourcePolicy,
            }));
          tc.finishLinkContext(verifyCtx);
          const proofFiles = Object.fromEntries(symbols.map((sym) => [
            sym,
            fs.readFileSync(path.join(outDir, 'generated', 'c', `${sym}.source-object-proof.json`)),
          ]));
          const layoutBytes = fs.readFileSync(path.join(outDir, 'layout.json'));
          return { proofs, verified, proofFiles, layoutBytes };
        }

        const serial = await runFixture(path.join(tmpDir, 'par-serial'), { parallel: false, workerCount: 1 });
        const parallelRev = await runFixture(path.join(tmpDir, 'par-workers-rev'), {
          parallel: true, workerCount: 2, forceWorkers: true, reverseShardOrder: true,
        });
        for (const sym of symbols) {
          assert.ok(serial.proofFiles[sym].equals(parallelRev.proofFiles[sym]), `proof bytes differ for ${sym}`);
        }
        assert.ok(serial.layoutBytes.equals(parallelRev.layoutBytes), 'layout.json bytes differ between serial and parallel handoff');
        assert.deepStrictEqual(serial.verified, parallelRev.verified);
      } finally {
        assertNoReparsePoints(scratchSrcDir, path.join(ROOT, 'build', 'tests'));
        fs.rmSync(scratchSrcDir, { recursive: true, force: true });
      }
      checks.push('serial and reversed-order parallel proofs, layout, and verification match byte-for-byte');
    }

    console.log(JSON.stringify({ status: 'pass', checks }));
  } finally {
    assertOwnedNonReparseRoot(tmpDir, os.tmpdir());
    for (const j of junctions) removeReparsePoint(j, tmpDir);
    assertNoReparsePoints(tmpDir, os.tmpdir());
    fs.rmSync(tmpDir, { recursive: true, force: true });
  }
})().catch((err) => {
  console.error(err);
  process.exitCode = 1;
});
