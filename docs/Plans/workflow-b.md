# Workflow B — matching with decomp-permuter

One worker owns the C and chooses how to investigate each difference from retail. Start with a preserved whole-function candidate, or with m2c and the original disassembly for a new function. The local `decomp-permuter` can test competing explanations and uncover source changes the worker can interpret, verify and use in the next reconstruction. The integrator verifies the complete wave. [Matching examples](../research/how-matching-works-20261117.md) · [Private workbench](../MATCHING_WORKBENCH.md)

## Run with one source worker

Reproduce the complete authored source with the selected workbench launcher’s `watch`. Check extent, calls, frame, relocation operands and owned data. Keep that source and its report recoverable. Pick a difference that distinguishes plausible explanations. For a shifted instruction sequence, compare its position relative to the calls or branches on both sides. Two earlier length changes can cancel each other and put a sequence at the right address for the wrong reason.

| What the evidence shows | What to try |
| --- | --- |
| The C uses the wrong width, guard, pointer, loop induction value or drawing operation. | Reconstruct the affected operation inside the full function. Follow the value from its producer to its consumer. Compare game types and neighboring accepted C, checking the target’s qualifiers, evaluation order and cursor writes before borrowing a macro. Compile each distinct reconstruction against retail. |
| A plausible source change keeps trading one register, spill or delay-slot difference for another. | Compare compiler dumps at the first pass where the candidates diverge. Check whether the compiler or assembler filled the delay slot. Predict an observable change such as a load staying inside the loop, then test a source form that could produce it. |
| The source is close and the ambiguity can be named. | Use guided upstream `permuter.py` choices for the relevant declaration orders, operand widths, expression shapes or temporary lifetimes. |
| The affected region is known and other source forms could explain it. | Use upstream `PERM_RANDOMIZE` with the GCC profile on that region. Inspect generated C for defined behavior, preserved side effects and the real call interfaces. |

**Pair guided and random searches when they answer complementary questions.** For example, guided choices can test whether a byte local explains a sentinel check while random mutations explore the rest of the opening sequence. Start from the same verified seed when comparing search modes. When the uncertainty is about the original C, the two roots can instead test different whole-function reconstructions of the same target, each with its own reproduced parent and the same selected inputs. A single search or a period of source and dump analysis is also a valid next step.

For a permuter run, prepare the complete retail text, including executable continuation rows, and the selected KMC compile command. Reproduce the unmodified seed through the workbench and permuter paths. Check that the scorer decodes every expected instruction and detects a known difference. The historical GNU 2.6 objdump decoded zero instructions and returned a false zero score. The reviewed trial used GNU 2.39 for scoring. [Tool and scoring review](task-logs/combat-guided-permuter-review-r1.md)

**Select the next source from the compiled results.** Use existing logs and comparisons to group repeated linked text and owned-data outputs. Keep relocation identities and source behavior in view even when the bytes group together. Shortlist results that answer the local question, including a source-valid alternative with a worse whole-function score. Check local extent and instruction alignment, ordered reads and writes, whole-function gains and losses, frame, calls, relocation targets and owned data. Reauthor useful changes in readable C and reproduce them with the selected launcher’s `watch` before choosing a new best. A different frame or extent can be informative during reconstruction.

Keep a few alternatives that explain something distinct, along with their source pair and measured effect in the existing notes. If another batch reproduces the same bodies or a known tradeoff, change the reconstruction, inspect a different compiler pass or test an independent explanation. The useful outcome is a source change or a ruled-out explanation. The existing invocation and result logs distinguish attempts, compiled candidates and distinct outputs. [Worked examples](../research/how-matching-works-20261117.md)

The provisioned checkout contains upstream revision `059609d4aec73eb0650726772954e1ad575825f8` and its Python environment under `build/combat-guided-permuter-trial-r1/`. Its upstream entry point is `upstream/simonlindholm-decomp-permuter-059609d/permuter.py`. Use the current target’s compile wrapper, settings and scoring object. Store generated cases, objects and logs in ignored scratch. Keep the invocation, seed, scored count, best source and associated workbench result recoverable. [Earlier compiler compatibility trial](task-logs/combat-guided-permuter-trial-r1.md) · [Run evidence](workflow-b-test.md)

## Selection assignment

The panel and renderer permuter launchers accept `--slot a` or `--slot b` on a search command. Either scratch root can run a guided or randomized search. Pass the assigned slot explicitly because mode defaults vary. The selected root owns the parent lock, temporary files and results. The `guard-a` and `guard-b` commands use their named roots.

When several complete C alternatives for the same function are ready together, use the released
[batched watch](../MATCHING_WORKBENCH.md#explicit-accepted-inputs-for-private-checks) to prepare
that target once. Each alternative still gets a fresh compile, object, comparison and receipt.
For an experiment that depends on inspecting its predecessor, use a single watch.
For a seed produced by the R3 batch, pass `--seed-context` and the
[Director-selected descriptor](../../build/integration/army-records/b-validation-speed/director-seed-context-r3.json)
to the panel or renderer permuter launcher. It checks the selected source against the committed
run and rebuilds the parent object in the chosen slot. Earlier B seeds use the original default.

The worker owns the seven-member wave and selects candidates for integration. The worker runs in `build/matching/wb-army-a`. The peer advisor independently writes, compiles and compares panel or renderer variants in `build/matching/wb-army-b`, and shares useful results directly. Each can read the other's sources and reports. Run one parent command per root and use two compiler jobs per root by default, four combined across searches and workbench checks. Up to eight are available for a useful wider search when the host has capacity. Isolate each job’s temporary files. Use distinct usable outputs per minute and the questions they settle to judge whether the extra jobs helped. [Roster and handoff](army-record-ownership-program.md#selection-source-assignments) · [Private worker rules](../WORKFLOW.md#private-candidate-workers)

For the two remaining functions, use the [worker’s current cursor](../../build/matching/wb-army-a/cursor.md) for the latest guarded parents. The following comparisons show where to apply the method.

- **Panel, `func_00159FD4`.** P270 preserves the whole-function result. R358 recovers the retail 411-word fatigue interval, the 488-byte frame and both ordered texture paths, but the interval starts 32 bytes late. Anchor the preceding and following calls to locate where that displacement starts. Trace left and right X through the workspace, stack slots and rectangle writes, and the width of the maximum fatigue value through the bar calculation. Compare competing reconstructions of those operations with both controls. [Panel evidence](../../build/matching/wb-army-a/159fd4-wb-evidence.md)
- **Renderer, `func_00136C38`.** P2773 preserves the marker and packet order. P2774 places more instructions at retail offsets but reads the atlas early. Trace the icon inputs through the alpha store and cursor publications to determine which lifetime accounts for the difference. For the reciprocal and F500 command word, R398 and R434 already show what moving initialization can and cannot recover. Reopen that line of work when a different source form makes a distinct prediction about value creation, materialization or spill assignment. [Renderer evidence](../../build/matching/wb-army-a/136c38-wb-evidence.md)

## Reuse a finding on another function

**Donor.** When an experiment changes the next decision another worker could make, put one compact entry in the existing private cursor or research observation. Keep a resolvable source pair and report. Include the symptom, what was already correct, the source differences that explain the result, the local and whole-function effects, the input set and any known counterexample. A partial fix can be worth sharing.

For the current wave, the same worker can carry a finding directly to the next target. When several workers participate, the Director shares read-only links to their lesson entries. The integrator publishes durable observations and the Director indexes them. [Research intake and publication](../WORKFLOW.md)

**Recipient.** When the current symptom changes, a batch stalls, or a parked target resumes, check relevant new entries and existing intake. With the selected launcher, use `intake <symbol> --inputs <manifest> --scratch-root <primary>` and, where supported by that release, `--symptom register-allocation` or `--cross-limit 3`. Check whether the donor’s preconditions hold. Compare the analogous source change or reconstruction with your own control and record the donor link and measured outcome in your cursor. If another worker owns the parked target, send the lead to its owner.

**Example entry:** “Display, decimal parser. Two registers are now correct, but initializing the flag earlier displaced a literal from a branch delay slot. One short-circuit test with a common assignment restored both positions; the frame and 611-word extent held. Look for duplicate flag-setting paths with the same evaluation order. An unresolved call operand is a different symptom.” [Donor source controls](../../build/matching/army-display/55B28-reconstruction.md)

## Complete-wave handoff

Keep successful sources, their guarded reports, and unresolved relocation or interface questions together. At the wave boundary the integrator reconciles interfaces, confirms `PURE_C` and sole linked ownership, checks placement, relocations and target bytes, and verifies the complete Rev 0 ROM. The existing `00135EE4` owner from PR #8 counts once across the PR and Selection.
