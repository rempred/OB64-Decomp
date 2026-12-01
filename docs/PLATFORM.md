# OB64 Decomp Platform

Status: **structural inventory and historical acceptance chronology**. This is
not the current command guide or progress ledger. Use `node tools/status.js`
for changing counts, `WORKFLOW.md` for the current matching loop, and
`NEXT_STEPS.md` for the active queue.

## Purpose

`OB64 Decomp/` is the dedicated source-level decompilation repository for
*Ogre Battle 64: Person of Lordly Caliber*, US Rev 0. It combines decompiled C,
original/reference MIPS, and structured or byte-owned data into an exact retail
ROM build. The parent workspace remains a research source; only independently
verified facts and curated notes enter this clean-room repository.

## Current source of truth

For ordinary work, follow the shorter task-scoped order in `../AGENTS.md`:

1. `../AGENTS.md`
2. `WORKFLOW.md`
3. `SOURCE_POLICY.md`
4. `NEXT_STEPS.md`
5. only the relevant subsystem or research document

Read `AUDIT.md` for structural changes. Read `TOOLCHAIN.md` when changing or
diagnosing the authenticated compiler/build chain. Do not require this
historical chronology for an ordinary one-function match.

## Current operational surface

The production path is the authenticated Windows KMC GCC 2.7.2 compiler
followed by the project-pinned GNU Binutils 2.6 assembler, linker, and objcopy.
Normal commands are:

```text
node tools/build.js
node tools/diff.js <symbol>
node tools/verify.js [--target <symbol>] [--require-pure]
node tools/status.js
node tools/audit.js
```

The optional generated matching workbench is documented by
`node tools/match.js --help` and `../tools/README.md`. It can generate and
classify candidates but cannot promote them. Total Resolver has a separate
role and permission guide at `../tools/total_resolver/AGENTS.md`.

The source-ownership program established an exact 41,943,040-byte Rev 0 ROM,
no-gap configured ownership, and the pinned executable extent
`0x00001000..0x002B89B8`. The structural tables and dated acceptance sections
below preserve that program's evidence and chronology. Their historical
matching counts and command snapshots must not be treated as current.

## Historical acceptance chronology

The August milestones below established exact build and structural evidence at
specific commits. They do not prove gameplay meaning, runtime behavior or editor
readiness, and their historical matching counts are not current progress.

| Date | Milestone | Recorded source/result commit |
| --- | --- | --- |
| August 1 | Clean-room external intake; overlay-aware assembly/linker build and first C owner | `31e781898a585285f87a4dd3b4edd91bc6319b5a` |
| August 2 | Matching wave 1, resource-pool owner | `0a4c16c765272e6ad4aebcf6d12c4c469dd21c9e` (completed cleanup) |
| August 2 | Matching wave 2, state-slot owner with preserved secondary entry | `f06aea6b5bc8cd9c99ab09881e4f91a55474a602` |
| August 2 | Matching wave 3, resource-record owner | `b0cdbc4d6efcfc1264214959ca17b3bf8c4b0399` |
| August 2 | Matching wave 4, overlay state-handler owner | `db8f7e697bdffc9ed6b3224894db4efe5cd2d6aa` |
| August 2 | Matching wave 5, overlay control-path owner | `470d7c4f9686e73f728d23862601c9d97a9110b2` |
| August 2 | Matching wave 6, overlay selector/dispatcher owner | `7d527a7ff8c3ad01ba00d586aee6ef7dba567d39` |
| August 3 | Row-565 correction; Lane C target remained separate until later integration | `0e2499d35ec34dd7399cfb041cd17cc2c1b99af3` |
| August 3 | Lane A batch 1 | `6ca9a3bdbb3197b4289d9d12e86a15bccc055c01` |
| August 3 | Lane B batch 1 | `76ab996e818c54e23e51a89ae5fd32e96fcd8794` |
| August 3 | Lane D batch 1 | `6b493bf1108e026e516c74029e472ace89d7dd75` |
| August 3 | Lane A batch 2 | `675caf7db95d09ae8e945da9211ef9555983919e` |
| August 3 | Lane C batch 1, including the previously separate target | `66871a108c19253248a8bfe6e91009d5c835cdda` |

Full owner tables, original review identities, configuration hashes and evidence
qualifications remain recoverable with:

```text
git show 2ab2b971f157cf226b4dc4005fbefa08f62b42b2:docs/PLATFORM.md
```

Git history (`docs/archive/DECOMP_LOG.md` at prior commits) supplies broader chronology; the
[current queue](NEXT_STEPS.md) and [workflow](WORKFLOW.md) govern new work.
Original assembly remains the comparison fallback. External-derived source and
proof-export records stay outside the clean-room repository; these historical
acceptances grant neither publication authority nor cross-host reproduction.

## Accepted Non-Descriptor Load-Slab Placement — 2026-08-07

Structural audit and independent review accepted a generic Phase 7 placement class for code or
data that retail manually loads at a runtime VMA without using one of the 19 fixed overlay
descriptors. The first accepted record, `scenario-loader-00195410`, maps ROM
`0x00195410..0x001977E0` to runtime `0x80214F80..0x80217350` with delta `+0x8007FB70`.

The conventional linker now uses the runtime address as VMA while preserving the original ROM
address as LMA through `AT(LMA)`. All fixed overlay descriptors, owner boundaries, segmentation,
and retail bytes remain unchanged. Additional slab records require direct evidence for their exact
ROM and runtime endpoints; the scenario-loader delta must not be generalized outside its proven
range. This structural correction does not activate or establish matching C for
`func_0019554C`. See the 2026-08-07 `func_0019554C` structural audit in Git history.

## Structural baseline invariants

- Rev 0 only until the build, compare, and overlay workflow is stable.
- Do not commit ROM binaries, savestates, save files, generated bulk outputs,
  object files, rebuilt ROMs, or local experiments.
- Documentation offsets use z64 byte order.
- Tool input may be `.v64`, `.z64`, or `.n64`, but extraction and comparison use
  canonical z64 bytes.
- Every configured byte must remain represented by source or raw span data. The
  decomp can have incomplete names and imperfect function boundaries; it cannot
  have missing bytes.
- The coverage ledger must keep using an independent archive scan. Do not rely
  on the parent archive catalog alone.
- The canonical build and verifier must remain exact when replacing an accepted
  assembly owner with C. `rebuild_rom.js` remains part of the lower-level
  source-ownership audit rather than the ordinary matching loop.

## Folder Map

```text
baserom/       local ROM inputs, ignored
config/        Rev 0 ROM profile, segments, overlays, symbols, linker inputs
include/       shared C headers and structs
src/           decompiled C source
asm/           original, nonmatching, and handwritten MIPS assembly
data/          tables, rodata, archive manifests, binary data source forms
assets/        extracted art/audio/model source artifacts
tools/         extraction, disassembly, coverage, rebuild, and compare tools
docs/          curated decomp notes and subsystem docs
wiki/          regenerated reports and imported function dossiers
tests/         parser, extraction, compare, and regression tests
build/         generated intermediates, ignored
dist/          rebuilt ROMs and reports, ignored
scratch/       local experiments, ignored
.toolchains/   local toolchains, ignored
```

## Generated Artifacts

These outputs are useful but ignored:

- `build/baserom.us_rev0.z64`
- `build/baserom.us_rev0.report.json`
- `build/original-mips/rev0/`
- `build/original-mips/rev0-report.json`
- `build/coverage/rev0-rom-coverage-ledger.json`
- `build/coverage/rev0-rom-coverage-ledger.md`
- `build/assembled/rev0/code.bin`
- `build/assembled/rev0-report.json`
- `build/segments/rev0/manifest.json`
- `build/segments/rev0/raw/`
- `build/rebuild/rev0-rebuild-report.json`
- `build/source-manifest/rev0-full-source-manifest.json`
- `build/source-manifest/rev0-full-source-manifest.md`
- `build/source-owners/rev0/`
- `build/rebuild/rev0-source-manifest-rebuild-report.json`
- `build/setup/verify-setup-report.json`
- `build/toolchain-smoke/binutils-smoke-report.json`
- `dist/rebuilt.us_rev0.z64`

## Structural Snapshot

Whole-ROM facts:

- ROM size: 41,943,040 bytes; z64 SHA256 `571E8339...2CC67A`.
- Configured code region: `0x00001000..0x0063676C` (fully source-owned).
- Executable MIPS extent: `0x00001000..0x002B89B8` — boundary PINNED and the
  tail RECLASSIFIED as data 2026-07-09 (`owned_data_parts`, 3,661,236 bytes,
  gate-enforced; `docs/CODE_REGION_AUDIT.md` closure section).
- Valid parsed LHA archives: 825 (first at `0x636784`); archive-gap bytes
  2,429,124; tail data `0x275415B..0x275DD40`; trailing `0xFF` padding to
  `0x2800000`; known archive/audio overlap `0x925483..0x9254EF` (108 bytes).

Region map by content family (detail in the FINAL report + dossiers):

| Range | Family |
|---|---|
| `0x1000..0x11000` | Chunk 0 `boot/`: resource loader/allocator, LZSS + Huffman codecs, libc, vec3, display-list core (semantically named; 81 boot dossiers) |
| `0x11000..0x31000` | Statically linked libultra/libc/gu + graphics/unit-script library (named symbols) |
| `0x31000..0x41000` | RSP microcode, overlay descriptor/group tables, residual data, and code tail |
| `0x41000..0x2B89B8` | Overlay-relocated game code (army/char/scenario/combat/menu/world-map/mission-briefing modules) with interleaved data islands; conservative `func_*` naming; per-chunk dossiers |
| `0x2B89B8..0x301000` | Non-code high-entropy asset territory (code→data transition pinned `0x2B89B8` in chunk 43) |
| `0x301000..0x4E3140` | Section A = AUDIO: decoded PtrTablesV2/WaveTables VADPCM sound bank @`0x421000` + flat sample payload |
| `0x4E3140..0x4F0FB0` | Section B index (1,798 records, shape decoded) + payload |
| `0x4F0FB0..0x594280` | Section B: 63 parser-backed cutscene audio-sequence blocks (tag `0x215`, Gate-2 proven) |
| `0x594280..0x63676C` | Section C: 65-entry directory + 29-block 320x240 NJPG "HUFF" image pool (entropy stage decoded; render pending) |

Per-chunk composition (generated from `asm/original/rev0/manifest.json`;
code = named function/straddler/cluster parts, data/zero-fill by part prefix;
6,184 parts total — regenerate this table after any split change):

| # | z64 range | parts | code | data | zero-fill | dossier |
|---|---|---|---|---|---|---|
| 0 | `0x00001000..0x00011000` | 177 | 177 | 0 | 0 | `boot-*` |
| 1 | `0x00011000..0x00021000` | 350 | 349 | 1 | 0 | `lib-chunk1-11000-21000` |
| 2 | `0x00021000..0x00031000` | 216 | 214 | 2 | 0 | `lib-chunk2-21000-31000` |
| 3 | `0x00031000..0x00041000` | 70 | 23 | 26 | 21 | `lib-chunk3-31000-41000` |
| 4 | `0x00041000..0x00051000` | 376 | 376 | 0 | 0 | `lib-chunk4-41000-51000` |
| 5 | `0x00051000..0x00061000` | 88 | 77 | 11 | 0 | `lib-chunk5-51000-61000` |
| 6 | `0x00061000..0x00071000` | 78 | 60 | 18 | 0 | `lib-chunk6-61000-71000` |
| 7 | `0x00071000..0x00081000` | 103 | 81 | 22 | 0 | `lib-chunk7-71000-81000` |
| 8 | `0x00081000..0x00091000` | 87 | 63 | 20 | 4 | `lib-chunk8-81000-91000` |
| 9 | `0x00091000..0x000A1000` | 34 | 34 | 0 | 0 | `lib-chunk9-91000-A1000` |
| 10 | `0x000A1000..0x000B1000` | 35 | 35 | 0 | 0 | `lib-chunk10-A1000-B1000` |
| 11 | `0x000B1000..0x000C1000` | 191 | 191 | 0 | 0 | `lib-chunk11-B1000-C1000` |
| 12 | `0x000C1000..0x000D1000` | 74 | 74 | 0 | 0 | `lib-chunk12-C1000-D1000` |
| 13 | `0x000D1000..0x000E1000` | 67 | 27 | 35 | 5 | `lib-chunk13-D1000-E1000` |
| 14 | `0x000E1000..0x000F1000` | 94 | 74 | 16 | 4 | `lib-chunk14-E1000-F1000` |
| 15 | `0x000F1000..0x00101000` | 153 | 134 | 17 | 2 | `lib-chunk15-F1000-101000` |
| 16 | `0x00101000..0x00111000` | 95 | 72 | 20 | 3 | `lib-chunk16-101000-111000` |
| 17 | `0x00111000..0x00121000` | 66 | 66 | 0 | 0 | `lib-chunk17-111000-121000` |
| 18 | `0x00121000..0x00131000` | 95 | 95 | 0 | 0 | `lib-chunk18-121000-131000` |
| 19 | `0x00131000..0x00141000` | 80 | 64 | 15 | 1 | `lib-chunk19-131000-141000` |
| 20 | `0x00141000..0x00151000` | 175 | 89 | 64 | 22 | `lib-chunk20-141000-151000` |
| 21 | `0x00151000..0x00161000` | 99 | 95 | 4 | 0 | `lib-chunk21-151000-161000` |
| 22 | `0x00161000..0x00171000` | 99 | 35 | 60 | 4 | `lib-chunk22-161000-171000` |
| 23 | `0x00171000..0x00181000` | 73 | 40 | 26 | 7 | `lib-chunk23-171000-181000` |
| 24 | `0x00181000..0x00191000` | 63 | 40 | 19 | 4 | `lib-chunk24-181000-191000` |
| 25 | `0x00191000..0x001A1000` | 71 | 59 | 11 | 1 | `lib-chunk25-191000-1A1000` |
| 26 | `0x001A1000..0x001B1000` | 96 | 81 | 12 | 3 | `lib-chunk26-1A1000-1B1000` |
| 27 | `0x001B1000..0x001C1000` | 142 | 128 | 10 | 4 | `lib-chunk27-1B1000-1C1000` |
| 28 | `0x001C1000..0x001D1000` | 97 | 75 | 20 | 2 | `lib-chunk28-1C1000-1D1000` |
| 29 | `0x001D1000..0x001E1000` | 103 | 99 | 0 | 4 | `lib-chunk29-1D1000-1E1000` |
| 30 | `0x001E1000..0x001F1000` | 122 | 91 | 26 | 5 | `lib-chunk30-1E1000-1F1000` |
| 31 | `0x001F1000..0x00201000` | 86 | 86 | 0 | 0 | `lib-chunk31-1F1000-201000` |
| 32 | `0x00201000..0x00211000` | 198 | 198 | 0 | 0 | `lib-chunk32-201000-211000` |
| 33 | `0x00211000..0x00221000` | 109 | 84 | 22 | 3 | `lib-chunk33-211000-221000` |
| 34 | `0x00221000..0x00231000` | 120 | 91 | 28 | 1 | `lib-chunk34-221000-231000` |
| 35 | `0x00231000..0x00241000` | 134 | 129 | 4 | 1 | `lib-chunk35-231000-241000` |
| 36 | `0x00241000..0x00251000` | 164 | 136 | 24 | 4 | `lib-chunk36-241000-251000` |
| 37 | `0x00251000..0x00261000` | 180 | 172 | 6 | 2 | `lib-chunk37-251000-261000` |
| 38 | `0x00261000..0x00271000` | 232 | 232 | 0 | 0 | `lib-chunk38-261000-271000` |
| 39 | `0x00271000..0x00281000` | 155 | 136 | 13 | 6 | `lib-chunk39-271000-281000` |
| 40 | `0x00281000..0x00291000` | 159 | 143 | 15 | 1 | `lib-chunk40-281000-291000` |
| 41 | `0x00291000..0x002A1000` | 160 | 136 | 20 | 4 | `lib-chunk41-291000-2A1000` |
| 42 | `0x002A1000..0x002B1000` | 171 | 159 | 11 | 1 | `lib-chunk42-2A1000-2B1000` |
| 43 | `0x002B1000..0x002C1000` | 90 | 82 | 4 | 4 | `lib-chunk43-2B1000-2C1000` |
| 44 | `0x002C1000..0x002D1000` | 17 | 0 | 9 | 8 | `lib-chunk44-2C1000-2D1000` |
| 45 | `0x002D1000..0x002E1000` | 15 | 0 | 8 | 7 | `lib-chunk45-2D1000-2E1000` |
| 46 | `0x002E1000..0x002F1000` | 17 | 0 | 9 | 8 | `lib-chunk46-2E1000-2F1000` |
| 47 | `0x002F1000..0x00301000` | 27 | 0 | 14 | 13 | `lib-chunk47-2F1000-301000` |
| 48 | `0x00301000..0x00311000` | 9 | 0 | 5 | 4 | `section-a-00301000-00341000-data-ownership` |
| 49 | `0x00311000..0x00321000` | 11 | 0 | 6 | 5 | `section-a-00301000-00341000-data-ownership` |
| 50 | `0x00321000..0x00331000` | 13 | 0 | 7 | 6 | `section-a-00301000-00341000-data-ownership` |
| 51 | `0x00331000..0x00341000` | 13 | 0 | 7 | 6 | `section-a-00301000-00341000-data-ownership` |
| 52 | `0x00341000..0x00351000` | 13 | 0 | 7 | 6 | `section-a-00341000-003E1000-data-ownership` |
| 53 | `0x00351000..0x00361000` | 9 | 0 | 5 | 4 | `section-a-00341000-003E1000-data-ownership` |
| 54 | `0x00361000..0x00371000` | 9 | 0 | 5 | 4 | `section-a-00341000-003E1000-data-ownership` |
| 55 | `0x00371000..0x00381000` | 9 | 0 | 5 | 4 | `section-a-00341000-003E1000-data-ownership` |
| 56 | `0x00381000..0x00391000` | 7 | 0 | 4 | 3 | `section-a-00341000-003E1000-data-ownership` |
| 57 | `0x00391000..0x003A1000` | 1 | 0 | 1 | 0 | `section-a-00341000-003E1000-data-ownership` |
| 58 | `0x003A1000..0x003B1000` | 5 | 0 | 3 | 2 | `section-a-00341000-003E1000-data-ownership` |
| 59 | `0x003B1000..0x003C1000` | 3 | 0 | 2 | 1 | `section-a-00341000-003E1000-data-ownership` |
| 60 | `0x003C1000..0x003D1000` | 3 | 0 | 2 | 1 | `section-a-00341000-003E1000-data-ownership` |
| 61 | `0x003D1000..0x003E1000` | 5 | 0 | 3 | 2 | `section-a-00341000-003E1000-data-ownership` |
| 62 | `0x003E1000..0x003F1000` | 5 | 0 | 3 | 2 | `section-a-003E1000-00421000-data-ownership` |
| 63 | `0x003F1000..0x00401000` | 5 | 0 | 3 | 2 | `section-a-003E1000-00421000-data-ownership` |
| 64 | `0x00401000..0x00411000` | 7 | 0 | 4 | 3 | `section-a-003E1000-00421000-data-ownership` |
| 65 | `0x00411000..0x00421000` | 15 | 0 | 8 | 7 | `section-a-003E1000-00421000-data-ownership` |
| 66 | `0x00421000..0x00431000` | 8 | 0 | 5 | 3 | `section-a-audio-bank-00421000-00431000-data-ownership` |
| 67 | `0x00431000..0x00441000` | 21 | 0 | 11 | 10 | `section-a-audio-bank-tail-00431000-00441000-data-ownership` |
| 68 | `0x00441000..0x00451000` | 33 | 0 | 17 | 16 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 69 | `0x00451000..0x00461000` | 23 | 0 | 12 | 11 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 70 | `0x00461000..0x00471000` | 19 | 0 | 10 | 9 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 71 | `0x00471000..0x00481000` | 23 | 0 | 12 | 11 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 72 | `0x00481000..0x00491000` | 21 | 0 | 11 | 10 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 73 | `0x00491000..0x004A1000` | 33 | 0 | 17 | 16 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 74 | `0x004A1000..0x004B1000` | 13 | 0 | 7 | 6 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 75 | `0x004B1000..0x004C1000` | 7 | 0 | 4 | 3 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 76 | `0x004C1000..0x004D1000` | 7 | 0 | 4 | 3 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 77 | `0x004D1000..0x004E1000` | 15 | 0 | 8 | 7 | `section-a-flat-audio-00441000-004E1000-data-ownership` |
| 78 | `0x004E1000..0x004F1000` | 4 | 0 | 4 | 0 | `section-a-to-b-boundary-004E1000-004F1000-data-ownership` |
| 79 | `0x004F1000..0x00501000` | 11 | 0 | 11 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 80 | `0x00501000..0x00511000` | 5 | 0 | 5 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 81 | `0x00511000..0x00521000` | 4 | 0 | 4 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 82 | `0x00521000..0x00531000` | 4 | 0 | 4 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 83 | `0x00531000..0x00541000` | 5 | 0 | 5 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 84 | `0x00541000..0x00551000` | 9 | 0 | 9 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 85 | `0x00551000..0x00561000` | 9 | 0 | 9 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 86 | `0x00561000..0x00571000` | 11 | 0 | 11 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 87 | `0x00571000..0x00581000` | 4 | 0 | 4 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 88 | `0x00581000..0x00591000` | 9 | 0 | 9 | 0 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 89 | `0x00591000..0x005A1000` | 5 | 0 | 4 | 1 | `section-b-audio-sequence-blocks-004F1000-00595000-data-ownership` |
| 90 | `0x005A1000..0x005B1000` | 3 | 0 | 3 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 91 | `0x005B1000..0x005C1000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 92 | `0x005C1000..0x005D1000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 93 | `0x005D1000..0x005E1000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 94 | `0x005E1000..0x005F1000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 95 | `0x005F1000..0x00601000` | 3 | 0 | 3 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 96 | `0x00601000..0x00611000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 97 | `0x00611000..0x00621000` | 4 | 0 | 4 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 98 | `0x00621000..0x00631000` | 5 | 0 | 5 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |
| 99 | `0x00631000..0x0063676C` | 1 | 0 | 1 | 0 | `section-c-huff-pool-005A1000-0063676C-data-ownership` |

## Historical structural-tool inventory

This inventory describes the source-ownership and external-intake machinery
that produced the structural baseline. The current ordinary interface is the
five-command surface listed near the top of this file; the current matching
workbench reference is `../tools/README.md`.

- `tools/verify_baserom.js` verifies Rev 0 identity and writes canonical z64.
- `tools/extract_original_mips.js` emits no-gap `.word` MIPS reference chunks
  for the configured code region.
- `tools/build_rom_coverage_ledger.js` builds the whole-ROM structural ledger
  and rejects suspicious archive-like signatures outside valid LHA headers.
- `tools/extract_rom_segments.js` extracts the ledger's non-overlapping spans as
  raw rebuild inputs.
- `tools/rebuild_rom.js` rebuilds from the segment manifest and fails on any
  byte mismatch. With `--assembled-code`, it substitutes an assembled code blob
  for the configured code-region span.
- `tools/build_full_source_manifest.js` assigns every ROM byte to a source
  strategy and audits ledger/segment/original-MIPS consistency.
- `tools/promote_non_code_sources.js` promotes selected non-code manifest
  entries into tracked `data/source-owners/rev0/` source owners.
- `tools/extract_non_code_sources.js` verifies tracked non-code source owners
  when present and writes ignored byte-exact fallback source-owner files for
  every unpromoted non-code manifest entry.
- `tools/rebuild_from_source_manifest.js` rebuilds from assembled original MIPS
  plus source-owner files and byte-compares against the baserom.
- `tools/assemble_original_mips.js` assembles tracked/generated source chunks
  into one code-region binary. Tracked chunks use the configured authenticated
  GNU Binutils 2.6 assembler; generated fallback chunks use the minimal `.word`
  assembler. Manifest chunk `parts` are assembled in order for named source
  splits.
- `tools/promote_original_mips.js` promotes generated chunks into tracked
  `asm/original/rev0/` source in deliberate batches.
- `tools/audit_code_region.js` is a read-only code-region audit: it unions the
  parent valid-function intervals and an intrinsic per-window `jr $ra`/opcode/
  pointer/zero/ASCII scan to report the executable extent versus non-code data
  inside the configured code region, and runs a static control-flow edge audit
  (direct branch/J/JAL targets into the suspected data tail). Parent JSON is
  required by default (missing/corrupt = hard error; `--allow-missing-parent-db`
  for intrinsic-only). Reports go to ignored
  `build/coverage/rev0-code-region-audit.json/.md`; it does not touch the rebuild
  path. See `docs/CODE_REGION_AUDIT.md`.
- `tools/dump_function_context.js` is a read-only analysis aid for split passes:
  for a ROM range it joins parent function boundaries, the `symbols_v2` callgraph
  (callees/callers with names), accessed globals, top constants, secondary
  entries, and flags into a per-function context report under ignored
  `build/context/`. Parent JSON required by default (`--allow-missing-parent-db`).
- `tools/split_original_mips_part.js` splits one tracked manifest part into named
  sub-parts (contiguous, no-gap-validated), preserving exact `.word` lines. The
  `--splits-file` entries accept `kind` (`data` / `straddler-head` /
  `straddler-tail`) and `note` for honest data/straddler/recovered-boundary
  headers.
- `tools/plan_chunk.js` → `tools/slice_chunk.js` → (analysis swarm) →
  `tools/integrate_chunk.js` → `tools/check_splits.js` are the chunk-split
  pipeline used for chunks 1+: plan a base partition from the function-context
  report, slice it for the per-slice analysis swarm, integrate the swarm's
  results into a validated `--splits-file`, and run an adversarial fragment check.
  They write only gitignored `build/` artifacts.
- `tools/check_manifest.js` is a read-only manifest integrity audit (contiguity,
  first/last `.word` vs declared range, sha256/textBytes/bytes, and duplicate
  part name/file detection across all chunks). Wired into `verify_setup.js` as
  the `manifestIntegrityAudit` check (2026-07-08).
- `tools/export_function_corrections.js` is a read-only exporter of the loop's
  accumulated function-boundary corrections as a diff against the parent
  function DB (`../scripts/ob64_functions.json`): recovered functions, start
  corrections (preamble-orphan folds), over-merges, data refutes, and
  end-over-extensions, written to ignored `build/corrections/`. The 2026-07-08
  run was delivered parent-side as
  `../scripts/ob64_function_corrections_rev0.json` (parent `docs/mips-decode.md`
  Stage 1b).
- `tools/check_boundaries.js` is a read-only deterministic boundary gate over a
  splits JSON + chunk disasm: overlay-immune invariants (no fragment, no
  cross-boundary PC-relative branch, no prologue-after-return under-split, no
  delay-slot leak, straddler-position sanity) plus a data-island warning. Used
  every chunk alongside `check_splits.js`. `slice_chunk.js` takes `--disasm` to
  slice a code sub-region of a MIXED chunk from the full-chunk disasm.
- `tools/scan_functions.js` seeds the chunk-split pipeline for PARENT-UNDETECTED
  code regions (where `ob64_functions.json`/overlay map have 0 entries, e.g.
  chunks 6–7): framed-function starts = range start + every `addiu $sp,-N`
  prologue; the analysis swarm then recovers frameless leaves. Emits a
  `slice_chunk`-compatible plan. `integrate_chunk.js` treats the context as
  optional so these regions integrate without a parent-DB context file.
- `tools/generate_overlay_config.js` derives the accepted overlay configuration
  from canonical ROM bytes.
- `tools/verify_overlay_config.js` verifies 19 descriptors, groups, pointers,
  source ownership, and hostile controls.
- `tools/generate_phase5b_production_config.js` regenerates the no-gap Splat
  and segment configuration from an accepted Phase 5A product.
- `tools/verify_phase5b_production_config.js` checks configuration identity,
  conservation, unresolved counts, and authenticated Splat provenance.
- `tools/run_phase7_splat.js` runs authenticated Splat into an external output
  directory.
- `tools/build_phase7_conventional.js` produces the conventional ELF, map, and
  exact ROM outside the repository.
- `tools/verify_phase7_conventional.js` rechecks build identities, layout, and
  asm-differ resolution.
- `tools/build_phase8_matching_c.js` replaces configured assembly owners with
  independently written matching C.
- `tools/verify_phase8_matching_c.js` verifies compiler identity, per-target
  section ownership, target bytes, and full-ROM identity.
- `tools/verify_setup.js` retains the historical structural setup gate used
  internally by `tools/audit.js`. Its accepted Phase 5A evidence root comes
  from local configuration or an explicit `--phase5a-root`; ordinary function
  matching uses `tools/verify.js` instead.
- `tests/verify_setup_phase5a_root.js` checks strict argument forwarding and the
  preserved integration-local default.
- `tests/binutils_smoke.js` verifies the GNU MIPS binutils path.
- `tests/word_asm_smoke.js` verifies the minimal `.word` assembler used by the
  generated fallback path.


## Current verification

Use `node tools/verify.js` for ordinary integrated matching work and
`node tools/audit.js` for structural changes. The production compiler is the
authenticated Windows KMC GCC 2.7.2 compiler; compiler assembly and tracked
assembly/data are consumed by the authenticated GNU Binutils 2.6 chain. Splat,
KMC, GNU, asm-differ, and the pinned PowerShell runtime remain external ignored
dependencies selected through `config/local-tools.json`.

Run `node tools/status.js` for the current source-class and byte census. Do not
copy the dated counts above into new current-state prose.

## Next Best Work

The data-ownership and external-intake programs are complete. There is no chunk
frontier or intake correction pending.

1. Use `docs/NEXT_STEPS.md` for the standing decomp queue.
2. Use `node tools/match.js rank --lane leverage` as an inspectable research
   queue, then add matching C deliberately through the accepted build path.
3. Preserve structural names until evidence supports gameplay meaning.
4. Keep `node tools/verify.js` green for ordinary integration; run the
   heavyweight audit after structural or toolchain changes.
