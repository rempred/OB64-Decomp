# Workflow B — Merged into the Unified Matching Workflow

> **Status:** Retired as a separate workflow. Permuter search, compiler pass dumps,
> bounded scratch discipline, and autonomous plateau resets are now part of the single
> [Unified Matching Workflow](../WORKFLOW.md).

This file remains as a compatibility pointer for active Selection-wave links and
historical references ([run evidence](workflow-b-test.md) ·
[matching examples](../research/how-matching-works-20261117.md) ·
[private workbench](../MATCHING_WORKBENCH.md)).

## Run with one source worker

Follow the 4-stage loop in [WORKFLOW.md](../WORKFLOW.md#unified-matching-loop):

1. **Stage 1 — Natural C & structural match first** (`m2c` / preserved candidate, neighboring
   `src/` macros, control flow, widths, frame, fast in-place compile + word-diff).
2. **Stage 2 — Compiler pass dump diagnosis** (`-df`, `-dS`, `-dl`, `-dg`, `-dR` or
   `match.js probe`).
3. **Stage 3 — Bounded, targeted `decomp-permuter`** (verify scorer first with GNU 2.39
   `objdump` because GNU 2.6 `objdump` decodes zero instructions; use upstream
   `build/combat-guided-permuter-trial-r1/upstream/simonlindholm-decomp-permuter-059609d/permuter.py`).
4. **Stage 4 — Autonomous plateau reset & simplify** (strip accumulated hacks back to natural
   C alongside `best` and continue without stopping to ask the maintainer).

When two exclusive sibling scratch roots are assigned to one worker, they can test
competing whole-function reconstructions or pair guided and `PERM_RANDOMIZE` searches for
the same target under the same selected inputs (one live parent command per root).

## Selection assignment

Selection-wave slot configuration and historical controls remain valid under the unified
workflow:

- **Slots & launchers:** Panel and renderer permuter launchers accept `--slot a` or
  `--slot b` (`build/matching/wb-army-a` and `build/matching/wb-army-b`, one parent command
  per root, default two compiler jobs per root, four combined, up to eight when host
  capacity permits). For R3 batch seeds, pass `--seed-context` with the
  [Director-selected descriptor](../../build/integration/army-records/b-validation-speed/director-seed-context-r3.json).
  See [batched watch](../MATCHING_WORKBENCH.md#explicit-accepted-inputs-for-private-checks).
- **Ownership & roster:** [Roster and handoff](army-record-ownership-program.md#selection-source-assignments) ·
  [Current owner cursor](../../build/matching/wb-army-advisor/cursor.md) ·
  [Private candidate worker rules](../WORKFLOW.md#private-candidate-workers).
- **Historical evidence notes:**
  - **Panel (`func_00159FD4`):** [Panel evidence](../../build/matching/wb-army-a/159fd4-wb-evidence.md)
  - **Renderer (`func_00136C38`):** [Renderer evidence](../../build/matching/wb-army-a/136c38-wb-evidence.md)

## Complete-wave handoff

Keep matched `PURE_C` sources, guarded reports, and unresolved relocation or interface
questions together. At the wave boundary, the integrator reconciles interfaces, confirms
`PURE_C` and sole linked ownership, checks placement, relocations and target bytes, and
verifies the complete Rev 0 ROM ([INTEGRATION.md](../INTEGRATION.md#complete-wave-verification-and-integration)).
The existing `00135EE4` owner from PR #8 counts once across the PR and Selection.
