# OB64 Decomp — Next Steps

## Current queue

Updated December 5, 2026.

- **Active high-value priority queue — Legion, Army Organization, Stage Clash & Post-Battle Graduation (`29` open `ASM` targets queued in `config/matching-priorities.json`):**
  - **#7 Legion & Army Organization (`legion-army-organization`, 15 `ASM` targets, `11,836` B in `loader-dma-00087200`):**
    - Core Organize UI & persistent `SquadRec[30]` (`0x801971F0`) / `LegionDesc[10]` (`0x801969B8`) sync: `func_000bbbf0` (`352` B; `0x000BBC84` follower-squad capacity `1 + func_000bbb34`), `func_000bc0bc` (`412` B; `0x000BC130` `func_00043dc4 == 2` Legion creation gate), `func_000c15f0` (`1,912` B; `0x000C188C..0x000C1BE0` unpacks `D_801971F0` and `D_801969B8` into `D_80196AF8`), and `func_000c1d68` (`1,480` B; commits `D_80196AF8` squad/Legion edits back to `D_801971F0` and `D_801969B8`).
    - Legion coordination, eligibility & order lists: `func_000b8300` (`396` B; Legion follower capacity revalidation after squad edits), `func_000bfeec` (`752` B; candidate squad join-Legion eligibility), `func_000c01dc` (`2,132` B; squad-leader and Legion-commander candidate eligibility), `func_000c2f68` (`2,180` B; `0x000C2FEC` 3×3 formation placement and Soldier `(1, 1)` coercion), `func_000da514` (`344` B; appends created Legion to `0x80193AB0` order list), and `func_000da964` (`288` B; finalizes Legion follower join and packed count).
    - Coupled Army menu neighbors: `func_000b75c8` (`552` B; new-squad creation commit and `0x801977D8` order update), `func_000bb8e8` (`252` B; Soldier-slot helper preceding `func_000bbb34`), `func_000be898` (`204` B), `func_000be964` (`208` B), and `func_000beb18` (`376` B; leader/commander predicates flanking accepted `func_000be820` and `func_000bea34`).
  - **#8 Stage-Map Active Legion Gate & Clash Handoff (`legion-stage-deployment`, 5 `ASM` targets, `5,216` B in `descriptor 7`):**
    - Core stage-to-battle Legion activation: `func_0012E12C` (`1,724` B; 5-condition active-Legion check testing `0x0040` membership, living Commander `!(flags & 0xC000)`, non-garrisoned `!(flags & 0x1000)`, `pattern != 0`, and Euclidean distance `<= 1.04f` at `D_801F6CD0` to set `flags |= 0x01`) and `func_001186CC` (`1,600` B; stage clash handoff populating `D_801976DC` / `D_801976E8` side descriptors).
    - Coupled stage engagement & Legion formation march helpers: `func_00118644` (`136` B; clash setup preceding `func_001186CC`), `func_0012A1A0` (`980` B), and `func_0012AEBC` (`776` B; stage Legion formation offset and march helpers).
  - **#9 Post-Battle Soldier Graduation, XP & Stream Reset (`legion-battle-graduation`, 9 `ASM` targets, `6,412` B in `resource-loader-00213b10`):**
    - Core Charge Support simulation and playback (`func_002335E0`, `func_0023370C`, `func_00232D7C`, `func_002317C8`, `func_0022F580`, `func_0021EBBC`, `func_00224790`, `func_0021D230`, `func_0021D2C0`, `func_0020D444`, `func_0020F9AC`, `func_00214560`) are already accepted `PURE_C`; remaining `ASM` owners in this subsystem are:
    - Graduation & Legion lookup: `func_002152FC` (`1,512` B; post-battle state machine `case 5` graduation trigger and `case 9` `+5` Unity + `+2`/`+4` Soldier graduation counter with anchor-squad suppression `legion->squads[0] == group_index`), `func_00213E30` (`1,172` B; Soldier graduation execution to Fighter `3` / Amazon `53`), and `func_002247CC` (`148` B; scans `D_801969B8[0..9]` for active Legion containing `group_index`, paired with `func_00224790`).
    - Post-battle XP & Interrupt stream reset: `func_002190AC` (`964` B; per-member battle XP `1..100` and item `29` 2× multiplier), `func_00219470` (`704` B; `BattleRosterRecord[0..19]` XP award and level-up loop), and `func_0021D3BC` (`148` B; `0x0021D430` `D_801CE8C0` command-stream reset preserving `field82E` Charge mask across Interrupt Commands).
    - Coupled post-battle graduation/result helpers: `func_00213B50` (`272` B), `func_00213C60` (`464` B), and `func_00214D30` (`1,028` B).
- **Prior Editor priority queue (#1–#6) — 55/55 COMPLETE (100% accepted `PURE_C`).**
  - **#1 Mission suspend/restore — COMPLETE:** `func_0005b008` (2,140 B) and `func_0005b864` (2,040 B + 4 B `tail-admit`).
  - **#2 Battle damage/healing — COMPLETE (7/7):** `func_00235DC8`, `func_00235FE0`, `func_00234B54`, `func_00234E68`, `func_00239338`, `func_002351D4` (968 B), and `func_0023697C` (3,540 B). Wave 2 also completed the entire `0x2331AC..0x239EC0` battle damage/AI/targeting engine (`func_002331AC` [+12 B `tail-admit`], `func_002335E0` [4 Editor army-hook sites], `func_00233D0C`, `func_00233FF4`, `func_0023431C`, `func_00234544`, `func_002349D0`, `func_00234A88`, `func_002361EC`, `func_0023887C`) plus `func_00222E50` and `func_00227E64`, achieving 100% C switch-table ownership of `.ob64.r4248` (`table_00239ec0.s`) and 100% C ownership of `.ob64.r4164` (`table_0022a1d8.s`).
  - **#3 Story cutscene sound `0x6E` — COMPLETE:** `func_0028308C`.
  - **#4 Army record ownership — COMPLETE (all 41 entries in `config/matching-priorities.json`):** original 33-function program plus `func_0004196c`, `func_001526AC`, `func_00152930`, `func_0021D450` (and `func_002335E0`, closing all 4 remaining army-hook sites there).
  - **#5 Battle target selection — COMPLETE:** `func_00237E2C` (2,412 B) and `func_00238D94` (1,444 B).
  - **#6 Spell/Pedra impact timing — COMPLETE:** `func_002226D4` (1,492 B).
- **Editor `decomp-interest` Wave 3 — +23 `PURE_C` (+19 new ASM → `PURE_C` + 4 Editor `HYBRID_C` → `PURE_C`; 224/227 Editor targets now `PURE_C`):**
  - **New scene/actor/projection/UI/army-hook `PURE_C` (+19):** `func_0029DC0C`, `func_002A0EF0` (multi-owner rows 5366–5367), `func_0029D634`, `func_0029D4F0`, `func_0020FEEC`, `func_0029CBDC`, `func_002A1484`, `func_0029EAFC`, `func_002AE654`, `func_002AEB48`, `func_002B25DC`, `func_002B24F0`, `func_002B118C`, `func_000ea184`, `func_000ea930` (`.ob64.r2005` switch table), `func_000c3dac` (+12 B `tail-admit`), `func_000b86f8`, `func_000b7c7c`, and `func_00153898` (`.ob64.r2853` switch table), with shared projection header [scene_projection.h](../include/game/scene_projection.h).
  - **Editor `HYBRID_C` → `PURE_C` (+4):** `func_002A13EC`, `func_002A0680`, `func_000bf248`, and `func_000c91a0`.
  - **Remaining deferred items:** `func_002A0B14` (queued in Wave 4 hybrid conversion), `func_002B3300` (structural split boundary with `func_002B3494` in final 8 B of row 5557), and `func_0023B048` (16 B trailing zeros exceeds current 12 B `tail-admit` cap).
- **Wave 4 (`HYBRID_C` → `PURE_C` sweep) — COMPLETE (+24 `PURE_C`, 28/35 historical hybrids eliminated; 225/227 Editor `decomp-interest` targets `PURE_C`):**
  - **24 `HYBRID_C` → `PURE_C` conversions:** `func_000c6bec`, `func_002A08C0`, `func_002B0D30`, `func_000bec90`, `func_000bd154`, `func_0009ed1c` (1,184 B display list), `func_0006947c` (+8 B `tail-admit`), `func_002a3198` (+8 B `tail-admit`), `func_0004ed60` (+8 B `tail-admit`, true 2-arg ABI in [launch_config.h](../include/game/launch_config.h)), `func_00067fa8` (+4 B `tail-admit`), `func_000c37ec`, `func_000bfebc`, `func_00008564`, `func_00007688` (with `static func_00007714` via `compilerTextFunctions`), `func_00099b1c` (1,128 B display list), `func_000bc984`, `func_000bcee4`, `func_000bf9c8`, `func_000c4a40` (natural 11-entry switch table on `.ob64.r1931`), `func_000a00f0`, `func_000bf458`, `func_0015DF10`, `func_00007600`, and `func_002A0B14` (final non-structural Editor hybrid, 0 B `.rodata`).
- **Split-boundary structural fix (`original-asm-tail`, audited via `tools/audit.js`) — COMPLETE (+2 `PURE_C`, -1 `HYBRID_C`; 226/227 Editor `decomp-interest` targets now `PURE_C`):**
  - Added opt-in `retainedKind: "original-asm-tail"` on terminal `retainedPaddingCuts` (preserving all 7,242 Phase 5b primary rows with zero row reindexing, strict nonzero + SHA-256 tail authentication, and successor scratch-binding).
  - Converted `boot_bitstream_descriptor_encode` (row 35, 548 B `PURE_C` + 16 B unresolved original-ASM tail) from `HYBRID_C` → `PURE_C`, activated `func_002B3300` (row 5557, 404 B `PURE_C` + 8 B `func_002B3494` preamble), and decoupled `func_000d0150` (row 1877, 548 B `HYBRID_C` + 20 B alignment/`func_000D0380` preamble) from its trailing ASM tail.
  - **6 documented retained hybrids (`792` B total):** 5 hand-written/non-KMC retail ASM or private-ABI SDK routines (`__osPopThread`, `func_0002CB80`, `func_0002CBCC`, `func_0002CD70`, `func_0002DE10`) and 1 internal branch-likely loop hybrid (`func_000d0150`, 548 B).
  - **Remaining deferred Editor item (1/227):** `func_0023B048` (16 B trailing zeros exceeds current 12 B `tail-admit` cap).
  - Verified baseline: `3,524` `PURE_C` functions / `1,219,972` B (`6` `HYBRID_C` / `792` B; 0 definite C-interface findings; 0 reviewed exceptions; exact US Rev 0 ROM via `tools/audit.js`).
- **Boot display-list ownership — COMPLETE.** `emit_rdp_setup_displaylist` (row 148, `0x0000FF60..0x00010110`) is now active `PURE_C` via the `nativeTextTail` schema 2 contract (424-byte function + 8-byte native alignment zero tail, matching the `set_dl_cursor`/`memset` local-label pattern) with its interface reconciled against `func_000f82bc` in [rdp_setup_displaylist.h](../include/game/rdp_setup_displaylist.h). [PR #3 closeout and evidence](https://github.com/rempred/OB64-Decomp/pull/3#issuecomment-7068054145)
- **Open Editor requests.** See the [Editor family list](Plans/editor-function-families-20261120.md) and [workbench target list](../config/matching-priorities.json). Follow the [contributor guide](../CONTRIBUTING.md#find-or-request-a-target) to coordinate a claim.
- **Editor follow-up.** The Editor Director integrated Decomp `87530794` in local editor commit `5b46b47`, with an exact retail export and a corrected class-comparison declaration. The Editor Director previously received all 39 accepted PR #3 functions for integration and feature work and will flag issues with the accepted C. Existing work includes the two audio corrections in cutscene preview and ROM export, audible story playback with resident audio state, and the alternate directional-input mode for branch previews. [PR #3 merge](https://github.com/rempred/OB64-Decomp/commit/fa42b5e8465332ffd9731acbfd37c3fbdf3791cc) · [Prior Editor closeout](https://github.com/rempred/LordlyCaliber/pull/14#issuecomment-7031488087)

## Unresolved source and research scope

- The descriptor serialization program (closed Oct 26, in Git history)
  originally accepted a HYBRID_C encoder; `boot_bitstream_descriptor_encode`
  (548 B) is now accepted `PURE_C` via `original-asm-tail`, while its
  unknown sixteen-byte trailing stub (`.ob64.r0035.s1`) remains verbatim
  original ASM pending future semantic/boundary evidence.
- D450/D484 remain unconverted conditional DDB4 producer evidence. The
  [retained scope roster](Plans/remaining-program-scope-20261011.md) preserves
  their boundaries, explicit interface exclusions and separate semantic gates.
  Its historical worker states do not reopen the completed October program.
- The 2026-09-23 boot decompression trial (in Git history)
  preserves unfinished owners and source experiments outside its accepted wave.
  Licensed LHa reuse was authorized for that library; custom game routines remain
  independently ROM-derived. Unfinished code is not an accepted assembly exception.
- The [frozen-family restart index](RESUMING_FROZEN_FAMILIES.md) and
  [sequential program](Plans/sequential-main-program.md) retain donor provenance,
  source controls and earlier scope. Check later acceptance before selecting any
  historical remainder; their dated assignments and model instructions are superseded.
- Grouped research export remains an optional tooling limitation recorded by the
  completed standard-library program (Oct 17, in Git history).
  Preserve its source evidence; this limitation is not unfinished library matching.

## Tooling and research follow-ups

The five historical C-interface follow-ups (`func_00280398` task-pointer return, `D_801794C8` byte-pointer argument in `func_001F3714`, `func_00151318` signed third argument & `strcpy_0002c950` `s8 *` return, shared `include/common/bcopy.h` for `bcopy`/`memcpy`/`func_00023460`/`func_80093060`, and the four `D_801EF288` equipment selector caller typedefs), the five November 24 test fixture repairs (`c_interface_prospective`, `boot_initialized_data`, `owner_function_groups`, `late_jump_trace`, and `matching_knowledge` E04 drift handling), and `emit_rdp_setup_displaylist` boot display-list activation are completed and verified byte-identical.

The permanent caller check parses every current compiler input and enforces an empty exception list. The L4 DMA supplier remains a research question pending natural execution of its factory call. Use the current
[private diagnostic workflow](WORKFLOW.md#private-candidate-workers) for candidate
iteration; it now limits work to the target and consumed inputs. The October 2
throughput reports describe an older execution path, not a current bottleneck list.
Later October 29 acceptance (and the Dec 1 parallelized pipeline at `3c6f014b`, ~8.5 min full fresh verify) completed
fresh normal verification in under fifteen minutes, so the old timing goals are
not carried forward as unfinished queue items. Any further performance proposal
needs measurements of the current relevant command, without weakening acceptance.

Retained future directions, subject to concrete scope and evidence:

- Evidence-backed shared-type/header consolidation and knowledge reuse. The
  initial knowledge/declaration rollout
  is complete; cross-target lookup remains opt-in because usefulness thresholds
  were not met. Broader automatic retrieval remains follow-up work.
- Documentation/intake and archive curation preserving useful source pairs,
  counterexamples, complete producer context and resolvable references.
- A reviewed ready-batch acceptance proposal preserving coupled producers,
  structural dependencies and full-wave reporting; current wave rules still apply.
- Bounded permuter, duplicate-family and original-object-boundary experiments.
  The matching-methods studies
  retains completed studies and follow-ups; another allocator-family study needs
  a new causal or semantic lead.

Tooling changes retain Director approval, focused adversarial tests, independent
review and their applicable audit. Preserve content-based authentication and the
pinned production compiler. This queue authorizes neither cached acceptance
verdicts nor antivirus exclusions nor a new source-equivalence class.

## Matching priorities: LordlyCaliber leverage

Choose targets for the runtime-hook or workaround complexity they can remove, not
an easy-function percentage increase. `node tools/match.js rank --lane leverage`
is an inspectable starting point, not automatic source activation. Add priority
annotations only for supported subsystem relationships.

Each family plan must cover its complete supported related family, including
functions the Editor does not modify. A first wave limits execution order, not
completion scope. Preserve coupled producers and genuine discovery/structural gates.

| Priority | Scope |
| --- | --- |
| Runtime hooks and patches | Scenario deployment/enemy construction; mission resource loading/DMA and archive relocation; shop resource/inventory loading; High Attack battle-stream paths; Chaos Frame menu/render paths. |
| Current Editor limits | Multi-window mission archives; combat buffer capacity/ownership; deployment limits/group construction; stronghold/scincsv descriptors; map-sprite/class deployment and reserve/active character validation. |
| Broader subsystem leverage | Battle damage/actions, battle AI, event/script interpretation, world-map state, dialogue and audio/resource consumers. |

The High Attack family plan (in Git history)
retains original scope; reconcile its historical queue with accepted work before
assigning more conversions. A useful nonmatching research reconstruction remains
separate from the exact retail baseline. Matching does not establish runtime meaning.

Convert legacy hybrids opportunistically on valuable call graphs or when they
obscure source modification. PURE_C classification, sole ownership, exact target
bytes and the complete-wave exact-ROM proof remain required.

## Explicitly deferred

- Linux toolchain host/CI until Joe decides.
- Another Splat upgrade or compiler/Binutils replacement.
- Rev 1 support or a native-PC/static-recomp project.
- New segmentation or broad boundary reclassification without a structural task.

Completed-program chronology and past worker schedules remain in Git and their
retained plans/audits. They do not enlarge the current assignment.
