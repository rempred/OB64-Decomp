# OB64 Decomp

Clean-room decompilation of *Ogre Battle 64: Person of Lordly Caliber*, US
Rev 0. The matching baseline replaces accepted MIPS assembly owners with C while
continuing to rebuild the normalized retail ROM byte-for-byte. US Rev 1 is out
of scope.

To pick up an Editor request, submit a match, or report a finding, see the
[contributor guide](CONTRIBUTING.md).
For a first look with Node.js and your own ROM, follow the
[fresh-checkout example](CONTRIBUTING.md#try-the-workflow-from-a-fresh-checkout).

<!-- PROGRESS:START -->
**OB64 Decomp Progress**
`[████████████████████]` **99.6%** (2.32/2.33 MiB) · **4,792** matched functions · **48/49** modules at 100%
```
✅ Loader / DMA 087200   100%  334K
✅ ovl_07                100%  234K
✅ ovl_10                100%  133K
✅ ovl_15                100%  129K
✅ Resident Core Engine  100%  109K
✅ Battle Engine 213B10  100% 84.6K
✅ ovl_12                100% 84.1K
✅ Dispatcher 286BD0     100% 76.4K
✅ ovl_11                100% 73.5K
✅ ovl_09                100% 68.0K
✅ Battle Engine 22A280  100% 62.3K
✅ Loader / DMA 29A4C0   100% 55.4K
✅ ovl_03                100% 50.4K
✅ Cold Boot 079730      100% 48.2K
✅ Dispatcher 2AE3C0     100% 41.5K
✅ Scenario 165FC0       100% 38.9K
✅ Scenario 1A9290       100% 36.0K
✅ ovl_18                100% 35.4K
✅ Cold Boot 23B220      100% 35.2K
✅ ovl_08                100% 35.1K
✅ Scenario 1B2670       100% 28.7K
✅ Cold Boot 071280      100% 28.3K
✅ ovl_16                100% 27.3K
✅ Cold Boot 2447A0      100% 27.1K
✅ ovl_02                100% 25.5K
✅ Scenario 188B60       100% 25.2K
✅ Scenario 19C760       100% 25.0K
✅ Scenario 18F100       100% 24.5K
✅ ovl_06                100% 23.5K
✅ Dispatcher 2A8D20     100% 21.5K
✅ ovl_14                100% 19.6K
✅ Scenario 1977E0       100% 18.0K
✅ ovl_17                100% 17.6K
✅ ovl_13                100% 17.3K
✅ Scenario 1A4C10       100% 16.8K
✅ Scenario 171EA0       100% 16.1K
✅ Scenario 177ED0       100% 15.5K
✅ Scenario 17F9C0       100% 10.3K
✅ ovl_01                100% 10.0K
✅ ovl_00                100%  9.6K
✅ Ovl18 Table 1C3300    100%  8.9K
✅ Scenario 195410       100%  8.8K
✅ Scenario 1A2C20       100%  6.1K
✅ Boot Res Loader       100%  5.1K
✅ Cold Boot 23A3A0      100%  3.6K
✅ ovl_04                100%  1.5K
✅ Ovl18 Table 1C9050    100% 408 B
✅ ovl_05                100%  16 B
   Boot / OS / Core Lib 95.0%  179K
```
<!-- PROGRESS:END -->

## Current Status & Gameplay Modding Guides

All **48 game modules** (100% of KMC `-O2` game code), 100% of KMC `-O0` boot C, and 24 SGI IDO 5.3 C/math library functions build as exact matching `PURE_C`. The remaining `0.4%` in `Boot / OS / Core Lib` consists of permanent hand-written MIPS assembly (`libultra` exceptions, COP0/cache/TLB primitives, `gu` matrix routines, 64-bit integer helpers), 7 deferred library rows and a 16-byte retained assembly tail, all cataloged in [docs/PERMANENT_ASM.md](docs/PERMANENT_ASM.md).

The `159` core gameplay Translation Units (`2,170` functions; `1,936 / 4,939` total target functions named repo-wide) include clean-room C documentation, human-readable RPG tables and class/item names (`include/game/resident_names.h`, `src/engine/inventory_and_roster.c`, `src/engine/class_table_queries.c`, `src/engine/item_and_equipment_queries.c`), and six modder-focused guides under `docs/subsystems/`. Across the repository, `697` of `855` `.c` files carry semantic filenames and `607` begin with module header comments:

- [Character, Class & Equipment](docs/subsystems/character-class-and-equipment.md): class tables, level-up growth, promotions, inventory, items, equipment defaults, event flags, calendar, and Chaos Frame.
- [Battle Formulas & Mechanics](docs/subsystems/battle-formulas-and-mechanics.md): battle setup, damage/hit formulas, terrain/element/alignment modifiers, targeting AI, persuasion, rewards, and soldier graduation.
- [Army & Legion Organization](docs/subsystems/army-and-legion-organization.md): organize UI, squad composition, formation rules, class changes, equipment swaps, and shops.
- [Stage Map, Strongholds & AI](docs/subsystems/stage-map-strongholds-and-ai.md): real-time stage map, strongholds, liberation/capture, squad movement, fatigue, legion deployment, clash setup, and ESET AI.
- [Scenario Menus, Rewards & Cutscenes](docs/subsystems/scenario-menus-rewards-and-cutscenes.md): stage map UI, scenario setup overlays, special transformations/rewards, paid recovery/shops, campaign presets, and the 154-opcode cutscene script VM.
- [World Map, Campaign & Save Systems](docs/subsystems/world-map-campaign-and-save-systems.md): world map travel/routes, campaign start/intro/music/summary screens, Controller Pak save/load and name/birthday menus, chronicle panels, and battle cutscenes/effects.

See [docs/README.md](docs/README.md) for the full documentation index (including engine, boot, and ROM data-map references).

## Start here

This section sets up the pinned build host. Run commands from the repository root. The repository does **not** include an
installer or download the required ROM and toolchains. Before the first build,
provide the authenticated local dependencies described below.

1. Put a legally obtained US Rev 0 ROM in `baserom/`. An external path can
   instead be selected with `romInput`, but the standalone normalization command
   must receive that path explicitly as described below.
2. If it does not already exist, copy `config/local-tools.example.json` to the
   ignored `config/local-tools.json`, then replace its normal-work placeholder
   paths. Keep an existing local configuration.
3. Provision the pinned local tools and m2c checkout; the configuration files
   authenticate them but do not install them.
4. In PowerShell, select the pinned Node runtime for this shell. Normalize the ROM, check the matching workbench, and build the exact current
   baseline.

```powershell
if (-not (Test-Path config/local-tools.json)) {
  Copy-Item config/local-tools.example.json config/local-tools.json
}
# If copied above, replace its normal-work placeholders before continuing.
$contract = Get-Content -Raw config/phase7/conventional-build.json | ConvertFrom-Json
$runtime = Resolve-Path (Join-Path .toolchains ("node-" + $contract.host.nodeVersion + "-win-x64"))
if ((Get-FileHash (Join-Path $runtime node.exe)).Hash -ne $contract.host.nodeExeSha256) {
  throw "Provision the Node executable identified by the production contract."
}
$env:Path = "$runtime;$env:Path"
node tools/verify_baserom.js
node tools/match.js doctor
node tools/build.js
```

The command above assumes exactly one ROM is present in `baserom/`. If the ROM
exists only at the external `romInput` path, use
`node tools/verify_baserom.js --input <rom>` for the normalization step. The
standalone normalizer does not read `config/local-tools.json`; later build and
verification commands do.

`doctor` needs the normalized ROM, the production compiler/assembler chain, and
the pinned m2c checkout. m2c is optional for `build`, `diff`, and `verify`, but it
is part of the recommended matching setup check.

In a provisioned contributor fork or the integration checkout, check each active C target with:

```powershell
node tools/diff.js <symbol>
node tools/source_policy.js --target <symbol>
```

Confirm exact linked bytes and the reviewed relocation contract. Keep each result
provisional and continue through the complete wave. Then run the final verifier once:

```powershell
node tools/verify.js
.\tools\status.ps1
```

Confirm every wave target is `PURE_C` in the final authoritative report.
The final verifier builds CURRENT when needed; do not run a redundant final build first.
Do not run `build.js` or `verify.js --target` after each function; `--target` still
checks the complete ROM and recompiles every active C replacement.
A successful matching-C result requires exact linked target bytes, sole C-object
ownership, `PURE_C` source, and an exact complete ROM for the combined wave.
The canonical verifier and each wave target's final source classification establish
the technical match. The project maintainer reviews and authorizes the Director's public PR actions
under the [PR review policy](AGENTS.md#pull-request-notifications-and-review).
Structural, tooling/verification, and semantic changes retain their applicable review.
Verify changed integration inputs at the completed-wave boundary. An unchanged
commit or handoff does not require another full-ROM run.

Read [the canonical workflow](docs/WORKFLOW.md) before changing a target. It
explains target selection, activation, relocation review, iteration, and stop
conditions.

## Local prerequisites

The tracked contracts pin exact versions, hashes, flags, and host identities.
The normal matching setup needs:

- the Windows and Node.js host described by
  `config/phase7/conventional-build.json`;
- an authenticated Windows KMC GCC 2.7.2 `cc1.exe`;
- an authenticated SGI IDO 5.3 compiler/objcopy bundle (`config/ido-5.3-toolchain.json`, used for IDO library profiles);
- an authenticated Windows PowerShell runtime root;
- pinned Splat 0.34.0 Python, entry point, and source snapshot;
- asm-differ;
- the GNU Binutils 2.6/MSYS2 bundle under
  `.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/`;
- the GCC 12.2 preprocessing bundle under
  `.toolchains/gcc-toolchain-mips64-win64/`; and
- for `match.js doctor` and candidate generation, m2c at the commit and tree in
  `config/matching-workbench.json` (normally `../tools/m2c`, or selected with
  `OB64_M2C_ROOT` or `--m2c-root`).

`config/local-tools.json` also selects an external `workRoot`; it must be outside
the repository. Every setting has an environment override listed in the example
file. `OB64_LOCAL_TOOLS` selects a different local configuration file.
`phase5aRoot` is needed only for structural audit work. `romInput` is optional
when the ROM is present in `baserom/`.

See [the toolchain reference](docs/TOOLCHAIN.md) for exact identities and the
reproducible GNU Binutils build. It documents authentication, not a complete
bootstrap installer.

## What counts as matching C

A function counts as matching C only when all of these are true:

1. The source-policy result is `PURE_C`.
2. The original assembly target is excluded and the C object is the sole linked
   owner.
3. Address, size, and reviewed load-relevant relocations satisfy the accepted
   contract.
4. The linked target bytes equal the baserom bytes.
5. The complete rebuilt ROM equals the baserom.

A `.c` file with inline assembly or another assembler escape hatch is
`HYBRID_C`. It may be exact, but it does not count as matching C. Read
[the source policy](docs/SOURCE_POLICY.md) for the mechanical classifications.
Use `.\tools\status.ps1 --snapshot` for a quick reading of retained verified artifacts.
Use `.\tools\status.ps1` to authenticate today's sources against that proof. Both
commands select the pinned Node executable; the latter also runs source classification.

Matching, structural, and semantic evidence remain separate. Exact machine code
does not prove a descriptive function name, field name, or gameplay explanation.

## Pick the right workflow

- **Ordinary matching:** keep the accepted owner, boundary, placement, linker
  rules, and pinned toolchain unchanged; follow
  [docs/WORKFLOW.md](docs/WORKFLOW.md).
- **Structural work:** boundaries, segments, overlays, executable extent,
  ownership, linker layout, and toolchain-contract changes require
  [docs/AUDIT.md](docs/AUDIT.md).
- **Semantic research:** establish names or behavior with evidence appropriate
  to the claim. Semantic uncertainty does not block a byte match.
- **Modified-game work:** preserve a known-exact retail baseline, then validate
  intentional differences with changed-byte, layout, and runtime tests.
- **Total Resolver work:** first read
  `tools/total_resolver/AGENTS.md`; Project64 is not required by the normal
  build or verifier.

## Main commands

| Command | Purpose |
| --- | --- |
| `node tools/build.js` | Establish a missing setup baseline; final wave verification builds CURRENT when needed. Never run per function. |
| `node tools/diff.js <symbol>` | Compile and link one active target; report instruction diagnostics and authoritative linked-byte equality. |
| `node tools/source_policy.js --target <symbol>` | Classify one active source; classification alone does not prove a match. |
| `node tools/verify.js --target <symbol> --require-pure` | Full verifier with a target purity assertion; only an alternative final command for a standalone one-function wave. |
| `node tools/verify.js` | Run once for the complete wave; check each wave target's final source class. Verify changed completed-wave integration inputs. |
| `node tools/wave_preflight.js --require-pure` | Fast pre-verification compile smoke, symbol/padding, and C-interface check before running full `verify.js`. |
| `node tools/check_shiftable.js` | Verify whole-game mutual `+0x10` shiftability across all 49 scopes (`0` alias pins, `0` unrelocated RAM pointers across C objects and unclaimed ASM data) and 11 physical overlay groups (`0` overlaps or RDRAM overflows). See `build/shiftable/report.json`. |
| `node tools/build_mod.js --scope <scope> --out <rom.z64>` | Build a modified N64 `.z64` ROM from edited C files (patching size-preserving direct-DMA/RPG edits in place, relocating enlarged overlays to the ROM tail while preserving overlay VRAM reservations, failing closed on mixed-ASM `early-boot-linear` caller conflicts, and updating N64 CIC-6102 CRCs). |
| `node tools/generate_objdiff.js` | Generate optional `objdiff.json`, retail `target/*.o` files independently disassembled with `spimdisasm`, and unlinked compiler `base/*.o` files with live `--build-base` support. |
| `node tools/ci_non_rom_checks.js` | Non-ROM repository checks (config JSON schemas, live doc links, forbidden tracked binaries, and `AGENTS.md` size). |
| `.\tools\status.ps1 --snapshot` | Inspect the retained reports and ROM, without a current-source claim. |
| `.\tools\status.ps1` | Authenticate the current source tree and compare it to the retained acceptance. |
| `node tools/check_source_checkout.js` | Check that the staged source and header files reproduce the retained accepted bytes in a fresh Git checkout. Use after staging an accepted wave or changing checkout rules. |
| `node tools/test.js` | Run the required routine tooling regression manifest; this does not replace canonical verification. |
| `node tools/audit.js` | Run heavyweight structural verification for structural tasks. |

`tools/match.js` is an optional candidate-generation and diagnostic workbench.
Its exact-looking scratch results are never acceptance. See
[the matching workbench reference](docs/MATCHING_WORKBENCH.md) and
`node tools/match.js --help`.

### Reading the comparison reports

`objdiff-cli report generate` measures instruction matches with `functionRelocDiffs=none`
(relaxed mode: `99.62%` code, `70.32%` initialized data). Strict `name_address` comparisons
(`45.71%` code, `70.32%` data) also check symbol names and addresses, so a function can match
instructions and still show relocation differences (such as `bcopy`/`memcpy` or split-`.rodata`
naming differences). `retainedLiteralBytes` counts literal bytes that remain ASM-owned.
Only the canonical verifier (`tools/verify.js`) establishes linked-byte and full-ROM equality.

`tools/check_shiftable.js` verifies whole-game mutual shiftability across all `49` scopes:
it links unprojected C objects at base and mutually `+0x10`-shifted addresses across resident slabs
and co-resident overlay groups, propagates globally unique C functions and data/BSS symbols across
scopes, verifies `R_MIPS_26`, `R_MIPS_HI16/LO16`, and `R_MIPS_32` words in `.rel.data` and
`.rel.rodata`, enforces zero fallback alias pins and zero `SHN_ABS` pins on active C symbols,
scans both compiled C `.data`/`.rodata` and unclaimed ASM data slices for unrelocated RAM pointers,
checks all `19` overlay VRAM budgets, and verifies that all `11` physical overlay groups (`73`
co-resident pairs) stay disjoint and within 4 MiB RDRAM at both base and shifted addresses. For
building modified ROMs from edited C sources, use `tools/build_mod.js` (which patches size-preserving
direct-DMA/RPG mods in place, relocates enlarged overlays to the ROM tail while preserving retail
overlay VRAM reservations, and fails closed if a moved symbol is called by mixed-ASM `early-boot-linear`
or overflows a fixed direct-DMA slot).

## Architecture & layout

- **Merged Translation Units:** `4,136` matched functions are organized into `344` multi-function Translation Units (`config/translation-units.json`), with file-local `.rodata`, `.data`, static `.bss`, and `SHN_COMMON` ownership migrated across `223` TUs (`522` `.rodata`/`.data` rows and slices totaling `266,732` B across `174` TUs and `109` `.bss` contracts) and idiomatic C cleanup completed across all `344` TUs.
- **Multi-compiler profiles:** `config/compiler-profiles.json` supports pinned KMC GCC 2.7.2 (`kmc-o2`, `kmc-o0`) and direct-object SGI IDO 5.3 (`ido-5.3-o2-mips2`) under one deterministic verification harness.
- **C-interface safety** is part of `tools/verify.js`, which requires zero unwaived cross-file C-interface conflicts (`tools/lib/c_interfaces.js`, with one documented retail-call waiver in `config/c-interface-retail-calls.json`) and byte-for-byte US Rev 0 ROM identity. Whole-game shiftability (`tools/check_shiftable.js`) and mod ROM building (`tools/build_mod.js`) run independently.
- **Gameplay documentation:** `697` of `855` `.c` files carry semantic filenames and `607` begin with module header comments, alongside six modder-focused subsystem guides under `docs/subsystems/`. Only `10` unnamed non-boot/audio files remain (`6` test-pinned paths with header comments and `4` retained address-named files where meaning is uncertain or empty); `148` N64 boot (`src/boot/`), low-level OS/`libultra`, and audio files remain available for optional future naming.

## Repository hygiene

ROMs, rebuilt ROMs, objects, maps, compiler output, generated reports,
workbench databases, local toolchains, runtime captures, and machine-specific
configuration remain untracked. Routine generated output belongs under
`build/`, `dist/`, or `scratch/`.

Keep the clean-room boundary: external decompilations can supply leads to verify
independently, but do not copy their source expression, comments,
configuration, or documentation into this repository.

## Documentation map

Read only what the task needs:

1. [AGENTS.md](AGENTS.md): durable project rules.
2. [docs/README.md](docs/README.md): curated index of gameplay guides, engine docs, and references.
3. [docs/WORKFLOW.md](docs/WORKFLOW.md): the normal matching and TU verification loop.
4. [docs/SOURCE_POLICY.md](docs/SOURCE_POLICY.md): source classifications (`PURE_C` vs `HYBRID_C`).
5. [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md): completed milestones and optional next work.
6. [docs/PERMANENT_ASM.md](docs/PERMANENT_ASM.md): catalog of permanent MIPS assembly and deferred library rows.

Useful optional references are
[docs/MATCHING_WORKBENCH.md](docs/MATCHING_WORKBENCH.md) for candidate research,
[docs/KMC_GCC_MATCHING_NOTES.md](docs/KMC_GCC_MATCHING_NOTES.md) for reproduced
compiler-matching observations, [tools/README.md](tools/README.md) for the tool
index, and
[the private matching-worker prompt guide](docs/templates/matching-c-agent-prompt-guide.md)
for assigned matching work.
