# OB64 Decomp — Next Steps

## Current queue

Updated December 2, 2026.

- **Editor priority queue — 53/55 COMPLETE (Wave 1 verified, 2 remaining for Wave 2).**
  - **#1 Mission suspend/restore — COMPLETE:** `func_0005b008` (2,140 B) and `func_0005b864` (2,040 B + 4 B `tail-admit`).
  - **#3 Story cutscene sound `0x6E` — COMPLETE:** `func_0028308C`.
  - **#4 Army record ownership — COMPLETE (all 41 entries in `config/matching-priorities.json`):** original 33-function program plus the 4 remaining catalog targets (`func_0004196c`, `func_001526AC`, `func_00152930`, `func_0021D450`).
  - **#5 Battle target selection — COMPLETE:** `func_00237E2C` (2,412 B) and `func_00238D94` (1,444 B).
  - **#6 Spell/Pedra impact timing — COMPLETE:** `func_002226D4` (1,492 B).
  - **#2 Battle damage/healing — 5/7 accepted, 2/7 matched in scratch:** `func_00235DC8`, `func_00235FE0`, `func_00234B54`, `func_00234E68`, and `func_00239338` are verified `PURE_C` (`3,461` `PURE_C` / `1,181,716` B; 0 definite C-interface conflicts; exact US Rev 0 ROM). The final two (`func_002351D4`, 968 B; `func_0023697C`, 3,540 B) are matched `PURE_C` in scratch and await a small reviewed tooling extension for interleaved `li.d` + switch-table `.rodata` in `.ob64.r4248` (`0x23A0B8..0x23A320`).
- **Boot display-list ownership — COMPLETE.** `emit_rdp_setup_displaylist` (row 148, `0x0000FF60..0x00010110`) is now active `PURE_C` via the `nativeTextTail` schema 2 contract (424-byte function + 8-byte native alignment zero tail, matching the `set_dl_cursor`/`memset` local-label pattern) with its interface reconciled against `func_000f82bc` in [rdp_setup_displaylist.h](../include/game/rdp_setup_displaylist.h). [PR #3 closeout and evidence](https://github.com/rempred/OB64-Decomp/pull/3#issuecomment-7068054145)
- **Open Editor requests.** See the [Editor family list](Plans/editor-function-families-20261120.md) and [workbench target list](../config/matching-priorities.json). Follow the [contributor guide](../CONTRIBUTING.md#find-or-request-a-target) to coordinate a claim.
- **Editor follow-up.** The Editor Director integrated Decomp `87530794` in local editor commit `5b46b47`, with an exact retail export and a corrected class-comparison declaration. The Editor Director previously received all 39 accepted PR #3 functions for integration and feature work and will flag issues with the accepted C. Existing work includes the two audio corrections in cutscene preview and ROM export, audible story playback with resident audio state, and the alternate directional-input mode for branch previews. [PR #3 merge](https://github.com/rempred/OB64-Decomp/commit/fa42b5e8465332ffd9731acbfd37c3fbdf3791cc) · [Prior Editor closeout](https://github.com/rempred/LordlyCaliber/pull/14#issuecomment-7031488087)

## Unresolved source and research scope

- The descriptor serialization program (closed Oct 26, in Git history)
  accepted a revised D1 result with a HYBRID_C exact encoder. Its PURE_C objective
  and unknown sixteen-byte tail remain unresolved; future work needs a fresh
  assignment. The accepted hybrid contributes no matching-C credit.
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
