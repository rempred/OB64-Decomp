# OB64 Decomp — Unified Matching Workflow

Ordinary function-matching workflow for *Ogre Battle 64: Person of Lordly Caliber*, US Rev 0.
Always run Node commands with the pinned binary (`.toolchains\node-v24.13.1-win-x64\node.exe`, or
prepend it to `$env:Path` as in [README setup](../README.md#start-here)).

**Document map:**
- **Matching workers:** stay here.
- **Director, integrator, verification, C-interface census, scratch storage & advanced linkage:** [INTEGRATION.md](INTEGRATION.md).
- **Source classes (`PURE_C` vs `HYBRID_C`):** [SOURCE_POLICY.md](SOURCE_POLICY.md).
- **Structural, boundary, overlay, linker, or toolchain changes:** stop and follow [AUDIT.md](AUDIT.md).
- **Outside contributors (forks / PRs):** [CONTRIBUTING.md](../CONTRIBUTING.md).
- **Durable team & role rules:** [AGENTS.md](../AGENTS.md).

## Acceptance boundary

Keep four kinds of evidence separate: **matching** (retail bytes), **source** (`PURE_C`/`HYBRID_C`/`ASM`/`UNKNOWN`),
**structural** (owner/boundary/placement/linker), and **semantic** (meaning/names).

Matching C acceptance requires ALL of: verified Rev 0 baserom + authenticated pinned toolchain +
`PURE_C` source + original assembly excluded + C object sole linked owner + accepted address/size +
reviewed load-relevant relocations + C-interface compatibility + exact linked target bytes + exact
complete ROM.

An exact match does not prove a semantic name or comment, and `HYBRID_C` never counts toward
matching-C totals. `BASELINE` is the accepted ASM/data build; `CURRENT` adds active C owners.
At complete-wave integration, the integrator runs fast preflight (`tools/wave_preflight.js --require-pure`)
before running full-ROM verification (`tools/verify.js`) **once per complete wave**, never per
function (see [Verify the complete wave](INTEGRATION.md#verify-the-complete-wave)).

## Unified matching loop

Work on one assigned target at a time inside your assigned private scratch root (`build/matching/<root>`).
Run Stages 0–4 autonomously until the target matches retail bytes in `PURE_C`.

### 0. Intake and coverage check

Confirm the target resolves to one unambiguous accepted owner and read its intake before editing:

```powershell
$node = ".\.toolchains\node-v24.13.1-win-x64\node.exe"
& $node tools/match.js inspect <symbol>
& $node tools/match.js intake <symbol>
```

Use `--cross-limit 3` or `--symptom <name>` for sibling/symptom leads ([compiler-lessons.json](matching-c/compiler-lessons.json),
[MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md)). For large functions, cached m2c/Kuna packets are
optional ([ANALYSIS_PACKETS.md](ANALYSIS_PACKETS.md)); treat all decompiler output as hypotheses.

#### Check target coverage before tuning

1. Reconcile intake, docs, and full target disassembly to identify every callable body, physical
   owner fragment, and required producer ([LOGICAL_FUNCTIONS.md](LOGICAL_FUNCTIONS.md)).
2. Verify candidate C covers the entire expected byte span — a combined/multi-owner target must not
   silently collapse to its first body.
3. For unexplained length/body gaps, inspect adjacent instructions only far enough to explain delay
   slots, shared tails, padding, or multi-owner splits. An ordinary length mismatch is not a
   structural defect.
4. Preserve `best` and escalate only independently evidenced boundary/tool defects.

#### Use recorded runtime evidence when useful

Read [tools/total_resolver/AGENTS.md](../tools/total_resolver/AGENTS.md) before querying recorded
runtime evidence (no Project64 needed for read-only queries):

```powershell
python -m tools.total_resolver knowledge status
python -m tools.total_resolver knowledge verify
python -m tools.total_resolver explain func_XXXXXXXX
```

Stop if `knowledge verify` fails (never switch/re-init DBs). Route unresolved gameplay questions
requiring a live capture to the Director; keep matching while meaning stays open.

### Stage 1 — Natural C and structural match first

1. **Start clean:** begin from `m2c` (or preserved candidate) + full retail disassembly; verify
   types, prototypes, signedness, access widths, struct layouts, and control flow against assembly.
2. **Reuse proven subsystem idioms:** inspect neighboring accepted C in `src/` for real structs,
   macros, and cursor helpers (checking qualifiers and evaluation order before borrowing).
3. **Fix structure before registers:** match control flow, call order, owned `.rodata`/jump tables,
   stack frame size, and total byte extent before chasing register names or scheduling. Anchor
   shifted sequences against calls/branches so cancelling length changes don't hide the real origin.
4. **Compare early and fast:** run `match.js watch` in your private root early; distinguish genuine
   code/width/frame diffs from unresolved relocation targets (`j`/`jal`, `lui`/`addiu`).
5. **Keep readable `PURE_C`:** explain necessary KMC GCC 2.7.2 workarounds with brief inline
   comments. Keep existing function symbols unless a `CANONICAL` rename is assigned
   ([Naming sidecar](INTEGRATION.md#naming-sidecar)).

#### Naming identifiers

- Name locals/parameters for their observed role (`uses_army_roster`, `slot_index`, `hp` vs
  `max_hp`). Keep neutral/offset names while meaning is uncertain.
- Check writers and readers when naming struct fields; test named member access where width,
  signedness, and qualifiers match, or flag the site if codegen shifts.
- Keep public symbols, layout, and evaluation order unchanged during local renames.

### Stage 2 — Compiler pass dump diagnosis

**Enter when:** byte extent and stack frame match (or nearly match) and remaining diffs are register
swaps, spills, loop induction, or delay-slot scheduling.

1. **Inspect the first diverging KMC GCC 2.7.2 pass:**
   - `-df` (`flow`: live ranges/CFG), `-dS` (`sched`: pre-RA), `-dl` (`lreg`), `-dg` (`greg`:
     hard-reg choices & spills), `-dR` (`sched2`: post-RA & delay slots); or:
   ```powershell
   & $node tools/match.js probe <symbol> --source <file> --scratch-root <root> --passes rtl,flow,global-allocation,delay-slots --json
   ```
   Check whether GCC or the GNU assembler filled a branch delay slot.
2. **Test coherent predictions:** keep `best` recoverable; temporary regressions are allowed when
   testing a justified structural hypothesis.

### Stage 3 — Bounded, targeted `decomp-permuter`

**Enter when:** the source is close, the stuck region is isolated, and several plausible local
shapes/declaration orders could resolve a stubborn register or scheduling diff.

1. **Verify the scorer on the unmodified seed first** (full retail text including continuations +
   exact KMC compile command). **Use GNU 2.39 `objdump`** — GNU 2.6 `objdump` decodes zero
   instructions and returns a false zero score.
2. **Keep searches narrow and bounded:** prefer guided `PERM_GENERAL` choices or localized
   `PERM_RANDOMIZE` (GCC profile) with tight iteration caps. Provisioned copy:
   `build/combat-guided-permuter-trial-r1/upstream/simonlindholm-decomp-permuter-059609d/permuter.py`.
3. **Re-author winners cleanly:** verify defined behavior and interfaces, rewrite into readable
   `PURE_C`, and reproduce via `watch` (or `diff.js`) before adopting a new `best`.

### Stage 4 — Autonomous plateau reset and simplify

#### When matching ideas run out

**Trigger:** ~20–30 trials with no net reduction in differing instructions, or edits keep trading
one register/spill/delay-slot diff for another.

**Do NOT stop to ask the maintainer for matching tactics.** Reset autonomously:

1. **Freeze `best`** as a recoverable checkpoint.
2. **Strip accumulated hacks** in the stuck region (synthetic temporaries, forced wrappers,
   speculative casts) back to plain, natural C matching subsystem idioms.
3. **Re-audit assumptions:** struct/array strides, signed/unsigned widths, pointer vs index
   induction, macro order, call prototypes, and cancelling length shifts.
4. **Re-enter Stage 2** on the simplified variant vs `best` and retail to see the real allocator
   constraint, then continue from whichever branch gives better leverage.

## Autonomous continuation and escalation

- **Handle autonomously:** ordinary C reconstruction across Stages 1–4, plateau resets, temporary
  regressions while preserving `best`, and private scratch iteration.
- **Route to Director:** wave scope/ownership, shared-input drains, private workbench setup, shared
  research publication, or emulator capture requests.
- **Escalate to the project maintainer ONLY for:** (1) tooling/compiler-wrapper/verification defects or changes;
  (2) structural/boundary/overlay/linker defects; (3) any change that could break previously
  matched C; (4) PR comments/reviews/merges ([PR review policy](../AGENTS.md#pull-request-notifications-and-review));
  (5) program-boundary scope decisions.

## Bounded scratch discipline

- Reuse **one in-place working directory** (e.g. `tmp/` inside your private root) during iteration
  and keep only `best` plus a few distinct diagnostic controls or lesson-bearing pairs.
- Never accumulate hundreds of per-trial directories. Before any recursive cleanup or worktree
  removal, follow [Safe filesystem cleanup](INTEGRATION.md#safe-filesystem-cleanup).

## Worker matching approach addendum

Include these rules in every matching worker brief: (1) reconcile full disassembly, owners, and
intake before tuning; (2) fix natural C structure, types, and frame before registers; (3) compare
early and distinguish real diffs from unresolved relocations; (4) progress cleanly through Stages
1–4 without stopping to ask the maintainer for matching tactics; (5) preserve `best`, allow informative
temporary regressions, keep scratch bounded, and escalate only true tooling/structural/scope
blockers; (6) treat all private scratch/isolated-link verdicts as provisional diagnostics, never
canonical acceptance.

## Private candidate workers

Each matching worker gets one exclusive short ignored root under `build/matching/` (or two sibling
roots for parallel variant/permuter searches on its one active target). Run one live command per
root:

```powershell
& $node tools/match.js intake <symbol> --scratch-root build/matching/<root>
& $node tools/match.js watch <symbol> --source build/matching/<root>/candidate.c --scratch-root build/matching/<root> --json
& $node tools/match.js probe <symbol> --source build/matching/<root>/candidate.c --scratch-root build/matching/<root> --passes rtl,flow,global-allocation,delay-slots --json
```

Pass `--inputs <manifest.json>` (or the v2 bundle's `run.ps1`) when assigned an immutable
selected-input set. Keep `rawExactBytes`, `rawRelocationMaskedExact`, and `diagnosticExactBytes`
distinct; all private results are provisional until complete-wave integration. See
[Private candidate worker infrastructure](INTEGRATION.md#private-candidate-worker-infrastructure).

## Stop or change workflows

Stop and report concrete evidence when baserom/toolchain auth fails, owner/boundary/placement looks
wrong, C ownership is ambiguous, source classification is `UNKNOWN`, bytes/relocations differ at a
claimed completion point, or a semantic claim exceeds evidence. Open a structural task
([AUDIT.md](AUDIT.md)) for structural changes.

## Director, integration, and advanced-contract reference

Moved to [INTEGRATION.md](INTEGRATION.md); compatibility anchors remain here:

- <a id="director-event-continuity"></a>[Director event continuity](INTEGRATION.md#director-event-continuity)
- <a id="4-review-relocation-evidence"></a>[Review relocation evidence](INTEGRATION.md#relocation-evidence-review)
- <a id="6-verify-the-complete-wave"></a>[Verify the complete wave](INTEGRATION.md#verify-the-complete-wave)
- <a id="7-integrate-the-completed-wave"></a>[Integrate the completed wave](INTEGRATION.md#integrate-the-completed-wave)
- <a id="8-start-the-next-wave-with-a-fresh-worker"></a>[Staff the next wave](INTEGRATION.md#staff-the-next-wave)
- <a id="c-interface-consistency-at-the-complete-wave-boundary"></a>[C interface consistency at the complete-wave boundary](INTEGRATION.md#c-interface-consistency-at-the-complete-wave-boundary)
- <a id="safe-filesystem-cleanup"></a>[Safe filesystem cleanup](INTEGRATION.md#safe-filesystem-cleanup)
- <a id="complete-wave-preparation-and-immutable-private-tool-selection"></a>[Complete-wave preparation and immutable private tool selection](INTEGRATION.md#complete-wave-preparation-and-immutable-private-tool-selection)
- <a id="naming-sidecar"></a>[Naming sidecar](INTEGRATION.md#naming-sidecar)
- <a id="compilation-group-workflow"></a>[Compilation-group workflow](INTEGRATION.md#compilation-group-workflow)

## Optional references

- [INTEGRATION.md](INTEGRATION.md) — Director, integrator, verification, C-interface census & storage.
- [research/how-matching-works-20261117.md](research/how-matching-works-20261117.md) — worked examples.
- [MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md) — workbench commands & research store.
- [KMC_GCC_MATCHING_NOTES.md](KMC_GCC_MATCHING_NOTES.md) — KMC GCC 2.7.2 compiler notes.
- [templates/matching-c-agent-prompt-guide.md](templates/matching-c-agent-prompt-guide.md) — worker prompt template.
- [tools/README.md](../tools/README.md) — repository tool index.
