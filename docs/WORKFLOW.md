# OB64 Decomp — Unified Matching Workflow

This document defines the ordinary function-matching workflow for *Ogre Battle 64:
Person of Lordly Caliber*, US Rev 0. It keeps the accepted structural model, pinned
toolchain, and verification gates unchanged.

**Document map:**
- **Matching workers:** stay here.
- **Director, integrator, complete-wave verification, C-interface census, scratch storage,
  private-workbench bundles, and advanced linkage contracts:** see [INTEGRATION.md](INTEGRATION.md).
- **Source classes (`PURE_C` vs `HYBRID_C`):** see [SOURCE_POLICY.md](SOURCE_POLICY.md).
- **Structural, boundary, overlay, linker, or toolchain changes:** stop and follow [AUDIT.md](AUDIT.md).
- **Outside contributors (forks / PRs):** start with [CONTRIBUTING.md](../CONTRIBUTING.md).
- **Durable team and role rules:** see [AGENTS.md](../AGENTS.md).

## Acceptance boundary

The project keeps four kinds of evidence separate:

1. **Matching evidence:** did the linked replacement and complete ROM reproduce retail bytes?
2. **Source evidence:** is the source `PURE_C`, `HYBRID_C`, `ASM`, or `UNKNOWN`?
3. **Structural evidence:** are the accepted owner, boundary, placement, and linker model correct?
4. **Semantic evidence:** what does the code mean?

An ordinary function counts as matching C only when all of these are true:

```text
verified Rev 0 baserom
+ authenticated pinned toolchain
+ PURE_C source
+ original assembly target excluded from the current link
+ C object is the sole linked owner
+ accepted address and size
+ reviewed load-relevant relocations
+ exact linked target bytes
+ exact complete ROM
= accepted matching C
```

An exact match does not prove a descriptive name, comment, field meaning, or gameplay
explanation. An exact `HYBRID_C` replacement remains matching hybrid; it is not matching C
and does not contribute to the matching-C count. Do not paste inline assembly, register-asm
bindings, raw-code injection, naked-function mechanisms, or section tricks into a `PURE_C`
target.

`BASELINE` is the accepted assembly/data build and structural model reconstructing retail
Rev 0. `CURRENT` is that baseline with zero or more accepted assembly owners replaced by C
objects. For one-time local provisioning, follow [README setup](../README.md#start-here).
Full-ROM builds and `node tools/verify.js` run once at the **complete-wave boundary**
(owned by the integrator), never after each individual function.

## Unified matching loop

Work on one assigned target at a time in your assigned private scratch root. Complete all
four stages autonomously as needed until the target matches retail bytes cleanly in `PURE_C`.

### 0. Intake and coverage check

Confirm the target resolves to one unambiguous accepted logical owner and read its current
intake before writing code:

```powershell
node tools/match.js inspect <symbol>
node tools/match.js intake <symbol>
```

For opt-in sibling or symptom leads, use `--cross-limit 3` or `--symptom <name>` (see
[compiler-lessons.json](matching-c/compiler-lessons.json) and
[MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md)). For large or difficult functions, you may
prepare or reuse cached m2c and Kuna output via [ANALYSIS_PACKETS.md](ANALYSIS_PACKETS.md).
Keep `m2c` primary and treat both outputs as hypotheses.

#### Check target coverage before tuning

1. Reconcile current intake/dossier and relevant documentation with the full target
   disassembly. Identify callable bodies, physical owner fragments, and the required C
   producer (see [LOGICAL_FUNCTIONS.md](LOGICAL_FUNCTIONS.md)).
2. Check candidate C (generated or hand-authored) and the first comparison: every required
   body and the expected byte interval must be represented. A combined owner must not
   silently collapse to its first body.
3. For a strong unexplained length/body gap, neighboring return-plus-independent-setup
   pattern, or contradictory documentation, inspect adjacent instructions only far enough
   to explain the discrepancy (delay slots, shared tails, padding, producer contract). A
   return alone does not prove a split; an ordinary length mismatch is not a structural defect.
4. Preserve the best candidate and record expected vs. actual coverage in existing notes.
   If evidence independently supports a boundary or tool defect, escalate it rather than
   editing shared tools or owners.

#### Use recorded runtime evidence when useful

All matching agents may query existing Total Resolver evidence read-only. First read
`tools/total_resolver/AGENTS.md`, then run:

```powershell
python -m tools.total_resolver knowledge status
python -m tools.total_resolver knowledge verify
python -m tools.total_resolver explain func_XXXXXXXX
```

If knowledge verification fails, stop the query without initializing or selecting another
database. If static code and recorded traces cannot settle a gameplay meaning, route the
question (unknown function/value, scene/action, and distinguishing observable result) to
the Director for a focused capture. Ordinary byte matching continues while meaning stays
open; Project64 is never required for ordinary matching.

### Stage 1 — Natural C and structural match first

1. **Start clean.** Begin from `m2c` output (or a preserved whole-function candidate) plus
   the full retail disassembly. Verify types, prototypes, signedness, access widths, struct
   layouts, and control flow against the assembly rather than trusting inferred output.
2. **Reuse proven subsystem idioms.** Inspect neighboring accepted C in `src/` for real
   project macros, struct fields, and display-list or cursor helpers. Check qualifiers,
   evaluation order, and side effects before borrowing a macro.
3. **Fix structure before registers.** Match control flow, call sequence, owned `.rodata` /
   jump tables, stack frame size, and total byte extent before chasing register names or
   instruction scheduling. For shifted sequences, anchor relative to surrounding calls or
   branches so two cancelling length changes do not hide the real origin of a shift.
4. **Compare early and fast.** Run a fast in-place compile + word-diff loop (or `match.js
   watch` in your private root) early and often. Distinguish genuine code/width/frame
   differences from unresolved relocation targets (`j`/`jal`, `lui`/`addiu`).
5. **Keep readable `PURE_C`.** Prefer structured C and explain necessary KMC GCC 2.7.2
   workarounds with a brief inline comment. Keep the accepted target symbol unless a
   `CANONICAL` name is already established (see [Naming sidecar](INTEGRATION.md#naming-sidecar)).

#### Naming identifiers

Choose names that explain the decision a reader is looking at (for example,
`uses_army_roster` for a predicate, distinct from `member_index` or `record_stride_bytes`).

- Name values for their observed role at the point of use (`hp` vs `max_hp`, index vs byte
  offset vs count). Keep a neutral or offset-based name while a field's meaning is unclear.
- Trace shared fields across writers and readers. When naming a struct field, check
  consumers for raw byte/offset accesses; try the named member when width, signedness, and
  qualifiers agree, and verify the match (or flag the exact site if it changes codegen).
- Apply renames cleanly to the intended declaration and its uses without changing public
  symbols, layout, or evaluation order.

### Stage 2 — Compiler pass dump diagnosis

**When to enter:** Total byte extent and stack frame are exact (or nearly exact), and
remaining mismatches are register swaps, spills, loop induction choices, or instruction /
delay-slot scheduling.

1. **Inspect the first diverging pass.** Use KMC GCC 2.7.2 RTL dumps or `match.js probe`:
   - `-df` (`flow`) — basic blocks, live ranges, and dead-code/register-life edges
   - `-dS` (`sched` / pre-RA scheduling) — instruction order before register allocation
   - `-dl` (`lreg`) — local register allocation within a basic block
   - `-dg` (`greg`) — global register allocation, hard-reg choices, and reloads/spills
   - `-dR` (`sched2`) — post-RA instruction scheduling and delay-slot filling
   - Or run `node tools/match.js probe <symbol> --source <file> --scratch-root <root> --passes rtl,flow,global-allocation,delay-slots --json`
   Also check whether GCC or the GNU assembler filled a branch delay slot.
2. **Predict and test coherently.** Form a concrete, testable prediction (for example,
   "hoisting this pointer keeps `$s3` free and removes the spill at `+0x4A0`"). Test
   coherent hypotheses—batching independent hypotheses in separate regions when useful—and
   keep `best` recoverable. Temporary regressions are allowed when testing a justified
   structural hypothesis; a worse score alone does not disprove the underlying structure.

### Stage 3 — Bounded, targeted `decomp-permuter`

**When to enter:** The source is already close, the stuck region is isolated, and multiple
plausible declaration orders, expression shapes, operand widths, or temporary lifetimes
could explain a stubborn register or scheduling mismatch.

1. **Verify the scorer on the unmodified seed first.** Prepare complete retail text
   (including executable continuation rows) and the exact KMC compile command. Confirm the
   scorer decodes every expected instruction and detects a known difference. **Use GNU 2.39
   `objdump` for scoring**—the historical GNU 2.6 `objdump` decodes zero instructions and
   returns a false zero score.
2. **Keep searches narrow and bounded.**
   - Use guided `permuter.py` choices (`PERM_GENERAL`, etc.) when the ambiguity can be named.
   - Use `PERM_RANDOMIZE` (GCC profile) restricted strictly to the affected region when
     other local source forms could explain it.
   - Use bounded iteration budgets (do not spin hundreds of fruitless trials reproducing the
     same emitted state).
   - The provisioned checkout provides upstream `decomp-permuter` under
     `build/combat-guided-permuter-trial-r1/upstream/simonlindholm-decomp-permuter-059609d/permuter.py`.
3. **Re-author winners in clean C.** Inspect winning mutations for defined behavior,
   preserved side effects, and real call interfaces. Rewrite useful findings into readable
   `PURE_C` and reproduce them with `watch` (or `diff.js`) before adopting a new `best`.

### Stage 4 — Autonomous plateau reset and simplify

#### When matching ideas run out

**Trigger:** Roughly 20–30 trials with no net reduction in differing instructions, or local
edits keep trading one register, spill, or delay-slot mismatch for another.

**Do NOT stop to ask Joe for the next matching step.** Perform this reset autonomously and
keep going:

1. **Freeze `best` safely.** Keep your best-scoring candidate intact as a recoverable
   checkpoint before touching anything.
2. **Strip accumulated hacks in the stuck region.** Create a clean variant that removes
   layered synthetic temporaries, forced evaluation-order wrappers, `do { ... } while (0)`
   scaffolding, or speculative casts back to plain, natural C matching the subsystem's real
   idioms.
3. **Re-audit structural assumptions.** Re-check struct/array strides, signed vs. unsigned
   widths, pointer vs. index induction, macro expansion order, call prototypes, and whether
   two earlier length shifts cancelled each other.
4. **Re-enter Stage 2 on the simplified C.** Compare RTL/allocator dumps of the simplified
   C against `best` and retail to see the true live-range or allocator constraint, then
   continue iterating from whichever branch gives better leverage.

Running out of ideas or being uncertain about the exact original source statement is a
normal part of an unfinished matching assignment—never grounds for an indefinite hold,
worker replacement, or stopping to ask Joe. A plausible source hypothesis grounded in the
disassembly is enough to test valid `PURE_C` within the accepted contracts.

## Autonomous continuation and when to escalate to Joe

- **Handle autonomously (never stop to ask Joe):** ordinary C reconstruction, choosing among
  Stages 1–4, running Stage 4 plateau resets, testing temporary regressions while preserving
  `best`, and iterating in private scratch until the target matches retail bytes.
- **Route to the Director:** wave scope/ownership questions, shared-input/drain coordination,
  private workbench setup, shared research publication, or emulator capture requests.
- **Escalate to Joe ONLY for issues beyond ordinary matching:**
  1. Tooling, compiler-wrapper, or verification defects or proposed changes;
  2. Structural, boundary, overlay, placement, or linker-model defects;
  3. Any proposed change (shared header, compiler flag, linker contract, baseline, or tool)
     that could cause **previously matched C to fail**;
  4. PR comments, reviews, approvals, or merges ([PR review policy](../AGENTS.md#pull-request-notifications-and-review));
  5. Program-boundary scope decisions when an assigned program finishes.

## Bounded scratch discipline

- During active iteration, reuse **one in-place working folder** (such as `tmp/` inside your
  assigned private root) that is overwritten on each compile/diff and deleted when the
  target is complete.
- Retain only `best` plus a few distinct diagnostic controls or lesson-bearing source pairs.
  Do **not** accumulate hundreds or thousands of per-trial directories or duplicate build
  artifacts for routine edits.
- Reserve immutable capture (`diff.js`, `verify.js`) for wave-boundary diagnostics and
  acceptance. Before any recursive cleanup or worktree removal, follow
  [Safe filesystem cleanup](INTEGRATION.md#safe-filesystem-cleanup).

## Worker matching approach addendum

Include this summary in each matching worker's initial brief:

1. **Understand the complete target.** Reconcile boundaries, physical owners, required body
   coverage, intake/lessons, and assembly control flow before tuning.
2. **Start from natural `PURE_C`.** Use `m2c` (or a preserved candidate) as a hypothesis,
   not ground truth; fix types, widths, macros, control flow, and stack frame first.
3. **Compare early through supported tools.** Use your assigned private root and pinned
   toolchain; distinguish real code diffs from relocations.
4. **Diagnose mismatches with evidence.** Move cleanly across Stage 1 (natural C), Stage 2
   (GCC 2.7.2 pass dumps `-df/-dS/-dl/-dg/-dR`), Stage 3 (bounded `decomp-permuter` with
   GNU 2.39 `objdump`), and Stage 4 (autonomous plateau reset & simplify).
5. **Own the investigation without stopping to ask Joe.** Keep `best` recoverable, allow
   informative temporary regressions, keep scratch bounded, and escalate only true scope,
   tooling, structural, or regression-risk blockers.
6. **Respect the diagnostic boundary.** Scratch scores, raw/masked object equality, and
   isolated private links are development evidence only—never matching acceptance. Always
   confirm the current command produced the report you are citing.

## Private candidate workers

Each matching worker is assigned one exclusive short ignored root under `build/matching/`
(or two exclusive sibling roots when comparing whole-function variants or pairing guided and
randomized permuter searches for its one current target). Run one live command per root:

```powershell
node tools/match.js intake <symbol> --scratch-root build/matching/<root>
node tools/match.js watch <symbol> --source build/matching/<root>/candidate.c --scratch-root build/matching/<root> --json
node tools/match.js probe <symbol> --source build/matching/<root>/candidate.c --scratch-root build/matching/<root> --passes rtl,flow,global-allocation,delay-slots --json
```

Pass `--inputs <manifest.json>` (or use the selected v2 bundle's `run.ps1`) when assigned an
immutable selected-input set so private checks can continue during canonical integration.
Raw/masked object equality (`rawExactBytes`, `rawRelocationMaskedExact`) and isolated links
(`diagnosticExactBytes`) remain provisional diagnostics; canonical `diff.js`, relocation
review, C-interface census, and `verify.js` run at the complete-wave boundary under the
dedicated integrator. For full bundle, capture, refresh, concurrency, and drain rules, see
[Private candidate worker infrastructure](INTEGRATION.md#private-candidate-worker-infrastructure).

## Stop or change workflows

Stop the ordinary loop and report the concrete evidence (to the Director, and to Joe when it
affects tooling, structure, or previously matched C) when:

- the baserom or pinned toolchain cannot be authenticated;
- the accepted owner cannot be resolved uniquely;
- the boundary, overlay, placement, executable classification, or linker model appears wrong;
- original assembly may still be linked or C ownership is ambiguous;
- target placement, relocation structure, target bytes, or full-ROM bytes differ at a
  claimed completion point;
- source classification is `UNKNOWN`; or
- a semantic claim exceeds the available evidence.

Open a structural task ([AUDIT.md](AUDIT.md)) for structural changes. Keep a nonmatching
pure-C reconstruction clearly labeled outside the exact baseline. An exact `HYBRID_C`
fallback is final for a pure-C assignment only when the function most likely requires
assembly inherently or a genuine pure-C attempt has a concrete, documented blocker (size,
scheduling difficulty, or exact hybrid bytes alone are not sufficient).

For a modified game, start from a known-exact retail baseline, make the intentional change,
and use changed-byte, layout, and emulator/runtime tests.

## Director, integration, and advanced-contract reference

The sections below moved to [INTEGRATION.md](INTEGRATION.md) to keep this worker guide lean;
their anchors remain here for backward compatibility:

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

- [INTEGRATION.md](INTEGRATION.md) — Director, integrator, verification, C-interface census,
  storage/cleanup, private-bundle ops, and advanced linkage contracts.
- [research/how-matching-works-20261117.md](research/how-matching-works-20261117.md) — worked
  matching examples and diagnostic commands.
- [MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md) — generated candidate research, history,
  diagnostics, and limits.
- [KMC_GCC_MATCHING_NOTES.md](KMC_GCC_MATCHING_NOTES.md) — reproduced compiler matching notes.
- [templates/matching-c-agent-prompt-guide.md](templates/matching-c-agent-prompt-guide.md) —
  concise prompt template for an assigned task.
- [tools/README.md](../tools/README.md) — repository tool index.
