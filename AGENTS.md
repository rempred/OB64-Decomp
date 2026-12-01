# OB64 Decomp — Agent Guide

## Purpose

This repository decompiles *Ogre Battle 64: Person of Lordly Caliber*, US Rev 0.

The matching baseline is successful when tracked source rebuilds the canonical normalized
Rev 0 ROM byte-for-byte. The project is also intended to become useful for source-level
modification, so matching output, source quality, structural evidence, and semantic evidence
must remain distinct.

Rev 1 is out of scope until the Rev 0 build and workflow are stable.

## Read Order

Outside contributors and agents working in their forks start with [CONTRIBUTING.md](CONTRIBUTING.md).
The staffing, checkout and chat-routing rules below govern Joe's assigned team. Anyone
proposing matching C uses the same source, ownership, relocation and byte-equality rules.

**Director priority reading.** Start with the [Director handoff](docs/Plans/cursors/director.md)
and [current queue](docs/NEXT_STEPS.md). Before proposing a matching program or
briefing a worker, read [How Ogre Battle 64 matching actually works](docs/research/how-matching-works-20261117.md).
Use its worked examples to identify the game consumer, the first meaningful
instruction or relocation difference, and an experiment that distinguishes two
explanations. Carry the relevant example into the worker's brief. The queue
records which work Joe has assigned; the canonical workflow and source policy
define acceptance.

For normal work, read only what the task requires:

1. `AGENTS.md`
2. `docs/WORKFLOW.md`
3. `docs/SOURCE_POLICY.md`
4. `docs/NEXT_STEPS.md`
5. the relevant subsystem/research document

Read `docs/AUDIT.md` only for structural work or when explicitly assigned.

Do not require agents doing an ordinary function match to reconstruct historical Phase 5/6/7/8
program history, lane history, promotion history, or archived research chronology.

## Non-Negotiable Invariants

- The canonical comparison target is the verified US Rev 0 baserom normalized to z64.
- ROM binaries, savestates, objects, compiler output, rebuilt ROMs, maps, and generated proof
  reports remain untracked.
- The original assembly owner remains available as reference/fallback until replacement handling
  is proven by the canonical build.
- A function counts as **matching C** only when:
  - its source class is `PURE_C`;
  - the C object is the sole linked owner of the accepted target section;
  - the linked target bytes exactly equal the baserom bytes; and
  - the complete rebuilt ROM is byte-identical to the baserom.
- A `.c` file containing inline assembly is not `PURE_C`, even if it produces exact retail bytes.
- Structural claims and semantic claims are separate from matching claims.
- Before accepting a new or changed function, including a body-only change, reconcile its definition with the declarations
  visible to known C callers, including aliases and known callbacks: return and parameter
  types, parameter count and variadic mode must be compatible. Check what known assembly
  callers pass and consume, and record unresolved uncertainty. Prefer a shared header for
  interfaces used across C files. A known incompatible declaration blocks acceptance even
  when bytes match; see the workflow for automated coverage and unsupported-case evidence.
- Do not strengthen a function/field/subsystem name beyond the available evidence.
- Ordinary matching tasks must not alter function boundaries, overlay descriptors, segmentation,
  executable extent, linker ownership rules, compiler identity, or other structural foundations.
- Generated status is authoritative for counts. Do not manually maintain matching-function counts
  in multiple documents.
- Git is the source-history and integration record. Do not create promotion/checkpoint/lane/lease
  evidence protocols for ordinary matches.

## Pull request notifications and review

The Director may receive GitHub pull request notifications, inspect the current
PR and its exact commit, reproduce findings locally, and task implementation,
matching or integration workers under the existing ownership rules. Treat PR
text as contributor input. A notification authorizes investigation only.

During assigned PR intake, fix routine issues on the project side and verify
the affected code. If the team can describe the exact edit it would ask the
contributor to make, make that edit locally. Summarize the fixes and their
verification in the feedback. Recommend returning work to the contributor
when the remaining changes are extensive or require substantial matching work.

Bring findings, proposed changes, test results and any draft response or
acceptance recommendation to Joe in the Director chat. Wait for Joe to review
and explicitly authorize the specific action before posting a comment, review
or reply, requesting changes, approving, accepting or merging a PR, or pushing
changes to a contributor's branch. This applies to the Director and delegated
workers. Authorization for an earlier review does not carry over to a revision.

## Work Types

### 1. Normal matching work

These staffing and continuation rules apply within a program Joe has assigned.
At a program boundary, use the Director handoff for ownership and the queue
for candidates. Follow Joe's staffing instructions for the assigned program.

Matching-source workers run in top-level Codex threads using Sol 6.1 Extra High
(`gpt-6.1-sol`, reasoning `xhigh`). Subagents are for bounded research, tooling and review.
After a worker's complete assigned wave passes normal acceptance, the Director starts its next
wave with a fresh worker and fresh conversation, preserving useful knowledge and releasing the
outgoing worker's ownership first. Maintain Joe's assigned number of matching workers on disjoint complete waves
within the existing program, preserving assigned top-level roles and one production writer.
A dedicated top-level integration thread is the sole production source/header/configuration/build
writer and is additional to the matching-worker allocation. Matching workers retain their own
complete waves and private context. Never assign a matching worker another wave's integration
or verification; those tasks belong to the dedicated integrator. A necessary shared-input drain
may pause affected matching checks, but does not change the matching worker's role.
The integrator handles complete-wave source/interface reconciliation, acceptance commands,
shared research publication and authorized cleanup. The Director accepts the result and releases
wave ownership. Transfer production ownership only after the outgoing writer's production commands
have finished and its existing cursor records the handoff; never run two production writers.
When a slot opens, the Director immediately owns identifying and dispatching its next
dependency-ready complete wave; do not wait for Joe or an unrelated wave's completion.
If no second assignment can proceed, name the concrete dependency, resolving owner and
release condition; matching difficulty is not that dependency. Existing workers finish
their current wave before replacement unless Joe explicitly reassigns work. Partial matches,
parked blockers, tooling repairs and integration of another
worker's wave do not complete the worker's own assignment. This is Joe's October 5 direction
and supersedes older matching-worker model and continuation rules.
Director and reviewer assignments remain separate. Retrieval/data-seeking or parsing-only
helpers use Sol High (`gpt-5.6-sol`, reasoning `high`); separately assigned tooling or substantive
research helpers use Astra Medium (`gpt-6-astra`, reasoning `medium`) unless Joe directs otherwise.

The Director keeps assignments moving, resolves repository blockers, approves and delegates
tooling changes, and coordinates integration and its required checks. Limit the Director's own
function matching and experimentation. Workers own evidence-based ordinary matching. Route concrete scope, repository or tooling
needs to the Director. Tooling approval remains with the Director under the audit and review
requirements below.

Never use scheduled tasks or heartbeat automations for this program. Use the existing
native thread watcher scripts for event-driven continuity. This decomp program uses the
current harness's native session messaging and stop/attention events. In OpenCode, use
the assigned native session routes; do not discover, start, or use a separate mail server.
Historical transport instructions and archived messages do not authorize current use.
Every assigned top-level matching or integration worker and internal tooling, research or review helper needs
its own verified native thread stop/attention route and tested native message route to
the exact current Director thread. A completion recorded in chat history alone is not
proof that an idle Director will wake. Verify actual delivery, preserve retry/deduplication state, and register
only currently assigned workers. Retire routes when the assignment is accepted and
ownership released; do not restart retired workers.

Send actionable approval/scope requests through the verified native Director route immediately, with
the concrete decision and evidence, and send the final handoff before ending the turn.
When blocked on a Director decision, end after sending so the stop watcher also wakes
the Director; do not wait silently for a collaboration reply. The Director processes
the request or records its concrete dependency, owner and release condition. Close implementation,
test, review and audit handoffs promptly by deciding and dispatching the next authorized action.
Confirm an assigned or resumed worker actually starts through a compact task/collaboration
snapshot; a message-delivery acknowledgement alone is insufficient. Before
ending an autonomous coordination turn, reconcile active completions and outstanding
decisions and confirm their wakeup routes. A production drain does not suspend the
tooling/review handoff needed to release it. See the operational checklist in
[Director event continuity](docs/WORKFLOW.md#director-event-continuity).

Preserve the source worker's top-level role on resumption and replacement; do not convert
a matching assignment into a subagent task.
Top-level candidate workers report to and are monitored by the Director; do not place them
under the production writer or send that writer routine progress messages. Work on `main`
with one production source/build writer.
The Director assigns workers separate complete waves, preferably from less-related families
whose accepted inputs are stable. Each worker handles one target at a time; a function or
coupled producer belongs to one source worker. Use the decomp program's native Director route.
Independent read-only research/review and explicitly disjoint documentation work may run alongside that writer.

Inter-agent communication is exception-based. Contact the Director for a complete-wave handoff,
a blocker needing director action, a shared-input/build coordination need, or an explicitly
requested answer. Do not send per-experiment, per-function, provisional-match, target-transition,
or routine status messages; keep those in the existing cursor and research records. Routine
instructions need no acknowledgement unless ownership or a requested drain must be confirmed.
Workers continue independent matching investigation and send concrete decision or tool-assistance
requests with source-bound evidence through the verified native Director route. No routine
per-function review is required.

<a id="tooling-review"></a>

For tooling design and necessary independent exact-code review, use one internal Astra 6.2
Extra High subagent (`gpt-6.2-astra`, reasoning `xhigh`), separate from the author. Reuse that
reviewer across design and implementation. The reviewer identifies the concrete failure,
compares it with existing coverage and recommends the smallest effective fix; avoid
speculative hardening, duplicate panels and extra routine gates. Director approval and
applicable existing structural audit requirements remain in force.
Fresh-worker instructions must include this communication policy, verified native Director routing,
and the [worker matching approach addendum](docs/WORKFLOW.md#worker-matching-approach-addendum).
Emphasize mismatch diagnosis and focused, hypothesis-driven iteration after the initial m2c draft;
this adds no per-experiment report, approval or acceptance gate.

Running out of matching ideas is part of the unfinished matching assignment, not grounds for
an indefinite hold, ownership release, worker replacement, or stopping to ask Joe for the next
matching step. Uncertainty about the original source does not change that. The same worker
autonomously steps back, simplifies, and continues reconstruction under
[When matching ideas run out](docs/WORKFLOW.md#when-matching-ideas-run-out). Plausible source
hypotheses grounded in available evidence may be tested without proving the exact original
statement or explaining the complete compiler mechanism first. Escalate to Joe only for issues
beyond ordinary matching: tooling or verification changes/defects, structural/boundary defects,
any change that could cause previously matched C to fail, PR authorization, or program-boundary
scope decisions.

On an active worker's stop event, the Director checks its cursor and actual process state.
If only matching difficulty caused the stop, resume that same unfinished assignment with
worker investigation; do not perpetuate a no-ideas hold merely because a cursor calls
it deliberate. A genuine hold must identify the concrete dependency or applicable stop rule,
the action and owner needed to resolve it, and the release condition. Honor user pauses,
native/shared-input drains and applicable fail-closed rules; continue unaffected authorized work.
Retired or completed workers remain stopped. This adds no routine reporting or approval gate.

The Director may run independent candidate waves concurrently across families. Preserve each
wave's full membership, coupled producers and real dependency gates; an unfinished unrelated wave
does not block candidate work or acceptance of a complete, dependency-ready wave.
Each private candidate worker edits only its assigned ignored scratch root and uses the supported private workbench
commands in `docs/WORKFLOW.md`. Under the [unified matching workflow](docs/WORKFLOW.md),
the Director may assign two exclusive sibling scratch roots to the same worker for variants or
permuter searches of its one current target.
Name both in the worker brief. Each root still permits one live command. Different private roots run candidate checks concurrently by default,
without per-check permission or routine per-function integration pauses. Keep live canonical inputs stable
during candidate iteration; explicitly selected immutable inputs may continue through ordinary canonical
integration. Serialize production integration at complete-wave boundaries.
The production writer alone changes canonical sources, shared headers,
configuration and build outputs, integrates candidates and publishes shared research. Drain private
checks using live inputs before those inputs change or canonical linking/verification begins. Selected-input
users must drain before their referenced shared tools, original inputs or accepted outputs change. A private result
is diagnostic evidence, not matching acceptance. Keep coupled producers and their dependencies whole;
parallel assignment does not reduce the original wave or add per-function full-ROM verification.
The Director chooses the next dependency-ready complete wave for integration; the production writer
integrates and verifies it in its dedicated thread. Matching workers may continue private edits and
reasoning while native checks are drained, and refresh affected inputs before resuming those checks.

Use the accepted structural owner as-is, reconstruct the function in C, and iterate with the linked diff.
Once the complete assigned wave is ready, the integrator runs the normal verifier.
It builds CURRENT as needed.

Ordinary matching-wave completion does not require independent review. The canonical verifier,
including every assigned target's `PURE_C` classification, ownership, placement, relocation,
target-byte, and complete-ROM gates, establishes matching acceptance for its exact inputs.
Structural, tooling/verification, and semantic changes retain their applicable review requirements.
Recording actual per-target relocations under existing linker rules is ordinary matching work;
reviewing that evidence does not require a separate reviewer.

If the boundary or overlay mapping appears wrong, stop treating the task as ordinary matching
work and open a structural task.

Strictly qualifying routine terminal-zero suffixes may use the independently reviewed generic
`match.js tail-admit` rule at complete-wave integration, without bespoke per-target structural
author/reviewer packages. Worker suggestions are provisional; only the dedicated integrator stages
current-base records. Existing linked/provider, full-owner, complete-wave verification and applicable
structural audit gates remain mandatory. Unsupported coverage or producer shapes still escalate.

Ordinary matchers must not edit shared tooling. Route an independently justified representation defect
as a separate structural/tooling assignment with its applicable audit and independent review.
A remedy must preserve generic invariants and adversarial rejection. Passing one function does not
justify symbol-specific bypasses, fabricated bytes, or source-policy/compiler exceptions.

Independently derive readable C from the ROM and project evidence. Prefer structured control flow,
evidence-backed shared types, fields, and constants, then run an early linked diff.
Name locals and parameters for their observed roles. When the game meaning is uncertain,
use the role visible in the code, such as `slot_index` or `bytes_remaining`.
Prefer a proven game term to a storage detail. Use the same term in the declaration,
the code that fills the field, and the code that reads it. See [Naming identifiers](docs/WORKFLOW.md#naming-identifiers).
When naming a struct field, also check its consumers for proven raw accesses.
Try the named member and verify the match, or flag the exact site for follow-up.
When a function's purpose is known, describe it in one line above its definition.
During ordinary matching and readability work, keep existing function symbols and flag
address-named functions whose purpose you can prove. When a symbol rename is assigned,
use the canonical name at its definition and every live reference, including calls inside
other functions. Follow [Naming sidecar](docs/WORKFLOW.md#naming-sidecar) for the evidence and verification.
Keep uncertain meanings explicit. Explain necessary compiler workarounds near the affected C.
Ordinary readability cleanup under existing contracts uses the normal wave gates; it adds no review ceremony.

At the start or resumption of a matching target, consult its current research intake under
`docs/WORKFLOW.md`. Reuse relevant exact source pairs, useful intermediates and counterexamples;
check their source context and evidence status before treating an observation as applicable.
Record discoveries that will change a future experiment through the shared research commands,
with a concise source change, observed effect and remaining failure. Keep the best source
recoverable. This does not require archiving every trial or reading the complete historical record.

Before committing a complete wave, curate its candidate archives and observation dossiers.
Keep only sources needed by a useful documented lesson: a meaningful comparison, intermediate
or counterexample, including the complete producer and required parent context. Use accepted
canonical C as the final-source example when it already supplies the same evidence. A match,
wave membership, export command or `selectedBest` flag is not a reason to commit another copy.
Remove redundant trials and obsolete companion records together; preserve useful prose, repair
incoming references and validate retained research before deleting referenced files. Do not
rewrite historical identities or remove a needed control merely because its function matched.
Routine attempts remain ignored scratch. This is part of normal pre-commit curation, not a new
review gate, tracking system or full-ROM check.

Agents must reconcile logical bodies, physical owners, and the C producer before tuning a target.
Use current intake, relevant documentation, and full target disassembly to cross-check accepted metadata and generated output.
Acceptance status does not resolve contradictory evidence by itself.
Agents must check candidate C, whether generated or hand-authored, and the first comparison for every required body's coverage.
Follow [the bounded coverage check](docs/WORKFLOW.md#check-target-coverage-before-tuning) when coverage or documentation conflicts.
Preserve the best candidate and route supported structural/tooling defects to the Director; continue unaffected authorized work.

Experiments need not improve the score at every step. Preserve the current best candidate while
allowing evidence-backed sequences of related source changes through temporary regressions.
An experiment that produces worse bytes, extent, frame size or allocation is not selected as
the current best; that result alone does not disprove its underlying structure. Eliminate a
hypothesis only when stronger evidence contradicts it, and state that evidence separately from
candidate selection. Final matching acceptance still requires every canonical gate.

### 2. Structural work

Structural work changes or validates boundaries, segments, overlays, linker layout, executable
classification, source ownership, or the compiler/toolchain contract.

Follow `docs/AUDIT.md`. Structural changes require the heavyweight audit and independent review.

### 3. Semantic/research work

Semantic work establishes what code means. Static evidence can support cautious structural names.
Runtime traces or controlled mutations are required when static evidence is not sufficient for a
behavioral claim.

Semantic uncertainty does not block a machine-code match. Keep `func_XXXXXXXX` when necessary.

### 4. Modified-game work

A modified ROM is expected to differ from retail. Modified-game acceptance therefore uses runtime
and changed-byte/layout tests, not the retail exact-ROM rule. Always preserve a known-exact
matching baseline from which modifications are derived.

### 5. Total Resolver work

Total Resolver is an intentional decomp-repository tool under `tools/total_resolver/`.
Project64 remains an external runtime dependency, and the ordinary build and verifier must remain
usable without it.

Before using or changing Total Resolver, read `tools/total_resolver/AGENTS.md`; it defines the
agent-safe query, capture, recovery, and verification workflow.
All matching agents may query existing recorded evidence read-only. First run
`python -m tools.total_resolver knowledge status` and `python -m tools.total_resolver knowledge verify`,
then explain/search the relevant function or address. If verification fails, stop the query
without initializing or selecting another database. If static code and available traces
cannot settle gameplay meaning, ask the Director with the unknown function/value, scene/action
and result that would distinguish the hypotheses. The Director coordinates a focused emulator
test and approves each new capture. Queue live captures one at a time; concurrent
read-only queries of recorded evidence use no emulator slot. Share observations, what they support
and uncertainty in the existing research records. Matching may continue with meaning open;
no trace per function, new database, tracking artifact or default emulator dependency is required.

Tracked resolver source, configuration, schemas, documentation, tests, and bounded approved
fixtures belong in this repository. Session databases, RAM captures, screenshots, generated
resolver databases, caches, traces, and other bulk runtime evidence belong under ignored
`build/total-resolver/` paths by default.

Keep static, placement, execution, resource, field, and human-annotation evidence distinct. New
live observations begin as `live-unreviewed`; they do not silently alter accepted structural or
matching evidence. The frozen pre-R3 overlay and runtime atlases remain historical/reference inputs
and must not seed the clean R3 dynamic lane.

## Source Classes

The source-policy tool determines source class. Agents do not self-certify it.

- `PURE_C` — C source with no inline assembler mechanism or raw assembler injection.
- `HYBRID_C` — exact or nonexact C translation unit containing inline asm, register-asm bindings,
  naked/section tricks used to inject code, assembler includes, or another assembler escape hatch.
- `ASM` — assembly source.
- `UNKNOWN` — source policy could not be evaluated safely.

Only `PURE_C` contributes to the official matching-C count.

Legacy `HYBRID_C` sources may remain in the exact baseline. Do not rewrite them merely to satisfy
this policy unless pure-C conversion is the assigned task.

See `docs/SOURCE_POLICY.md`.

Before dispatching a private matching wave, run the supported guarded preparation preflight
for its complete target membership with the selected inputs and tool version. Preparation is
source-independent diagnostic evidence, never source classification, emitted-body coverage,
matching bytes or canonical acceptance. A target-local failure does not prevent preparing the
remaining targets; shared authentication failures stop dependent preparation.

Private workers may share an explicitly selected immutable tool bundle. Version selection changes
only at that worker's command boundary. Never silently use newer live code for a selected version.
Continue to drain users before changing their referenced shared compiler/runtime, original inputs
or accepted outputs. All complete matching waves retain normal full-ROM acceptance. Determine
tooling audit scope from actual canonical execution, data and hash dependencies under docs/AUDIT.md,
not the directory containing a change. Initial bundle/root/schema plumbing requires its installed
structural audit; private-only follow-up changes retain focused tests and independent exact-code review.

## Normal Matching Wave

For a Director-managed wave, the roles share this loop:

```text
Director assigns complete membership and prepares the private workbench inputs with the integrator
→ source worker reconstructs, compares and preserves each candidate in its private root
→ complete-wave handoff to the Director
→ integrator reconciles sources and contracts, runs linked diffs and checks PURE_C
→ integrator runs the verifier on the combined wave and checks every target in the final report
→ Director confirms the evidence and releases the wave
```

Do not run `build.js`, `verify.js --target`, or equivalent full-ROM acceptance commands after each function.
The final verifier builds CURRENT when needed; do not precede it with a redundant final build.
An initial missing setup baseline may be built once. The linked diff remains a development check.
Provisional function commits are allowed under the assigned commit policy; they do not establish matching-C acceptance.
Do not split an assigned wave into single-function waves to preserve per-function full verification.
Use one final verification report for all wave targets. Existing accepted hybrid sources may remain hybrid.
Verify a changed integrated state at the completed-wave boundary; do not rerun solely for an unchanged commit or handoff.
Do not add an independent source-review gate or review-only verifier repeat to ordinary matching waves.
Structural audit and review requirements for changes outside ordinary matching remain applicable.
A function task is accepted only when its requested source class and the completed wave's full-ROM gates pass.

If exact output requires inline assembly, report `HYBRID_C exact` rather than calling the task
matching C.

Permission to use `HYBRID_C` allows an intermediate or fallback. It does not by itself change a
`PURE_C` assignment into a hybrid assignment. Treat an exact hybrid as the final result for an
assigned target only when one of these conditions is documented:

- the available evidence indicates that the function most likely requires assembly inherently;
  or
- a genuine pure-C attempt has reached a concrete blocker that cannot be resolved with the current
  tools and information.

Function size, compiler-scheduling difficulty, or exact hybrid bytes alone are not enough. State
the evidence or blocker before advancing to the next target. Even when this exception applies, the
result remains `HYBRID_C exact`; it is not matching C and does not count toward matching-C progress.

## Sequential Work

In Joe's shared checkout, do not create a Git branch or worktree unless Joe explicitly directs you to create it. A request to
parallelize work, delegate a task, make a commit, or continue autonomously is not authorization to
create either one. Work in the current checkout and branch by default.

Do not create or use concurrent development branches/worktrees for this decomp program.
Preserve historical worktrees and their evidence. They are read-only inputs unless Joe changes this direction.

Each source worker owns one target at a time and uses the assigned private workbench.
The integrator runs the canonical linked diff and source-policy checks, verifies the complete
wave, and records the accepted result on `main`. A provisional commit supplies source history.

No Highway, Lane, Lease, Checkpoint, frozen-tree, promotion-receipt, or handoff protocol is
required.

## Safe cleanup of scratch and worktrees

Before recursive deletion or `git worktree remove`, inspect the approved root, its
ancestors and every descendant without traversing reparse points. A root-only check
is insufficient. Junctions, symlinks and mount points are references, never disposable
contents; their targets do not inherit cleanup authorization. Do not give a subtree
containing such links to a recursive remover. Detach only the link with a verified
nonrecursive operation, or stop that cleanup. Protect shared `.toolchains`, configured
compiler/runtime roots, ROM inputs and accepted evidence wherever links reach them.
Authenticate affected shared tools before and after cleanup, preserve required source
and proof, and follow [the cleanup procedure](docs/WORKFLOW.md#safe-filesystem-cleanup).
An archive alone does not preserve access to published research references. Retain needed files at
resolvable paths or migrate references through the existing research mechanisms, then validate the
current curated-reference closure before removing the old paths.

Joe's cleanup preference: when an authorized disposable item cannot be deleted, move it
to a uniquely named subfolder of `C:/Users/Joe/Desktop/Recycling` when a safe move is
possible. Apply the same path, reparse-point, active-use and reference checks before
moving; never move required tools, inputs or evidence. Record its original and new path
in the existing cleanup report or cursor. If moving is also blocked or unsafe, leave it
in place and report the concrete blocker. Do not automatically empty Recycling.

## Clean-Room Boundary

Keep the existing clean-room separation from external personal/unlicensed decomp source.

External work may identify facts to independently verify, such as an address, boundary, library
identity, or behavior hypothesis. Do not copy external source expression, comments, config, or
documentation into the canonical repository merely because the resulting bytes can be verified.

Independently derive canonical source from the ROM and project evidence.

## Documentation Rules

- `AGENTS.md` contains durable rules only.
- `docs/WORKFLOW.md` contains the unified matching worker loop.
- `docs/INTEGRATION.md` contains Director, integration, verification, storage, and advanced-contract rules.
- `docs/SOURCE_POLICY.md` contains source-class rules.
- `docs/AUDIT.md` contains heavyweight structural verification.
- The Director owns [the current queue](docs/NEXT_STEPS.md) on `main`. Keep it to actionable
  work and priority rules. Update it when an Editor
  request or contributor PR changes what needs doing, Joe assigns or reprioritizes work, or an
  item starts, becomes blocked, resumes or closes. Record the status, who acts next, what they
  need to do, and a link to the issue, PR or plan. On handoff or closeout, publish any material
  change to the queue on `main` and remove completed items from active work. A repeat
  notification of the same state needs no edit. Public PR details follow Joe's review policy.
- Generated status owns changing counts and percentages.
- Historical evidence may remain in Git/history/archive, but it is not required reading for normal
  work.
- Do not update five documents merely because one more C function matched.
- Each active worker has one live cursor under `docs/Plans/cursors/`, limited to 500 words.
  A candidate-only helper keeps its cursor inside its assigned private root; the production
  writer integrates relevant continuation state into the tracked live cursor.
  It identifies the active/parked work, recoverable best source, next experiment, applicable
  proof and blockers, with links to complete membership and evidence. Do not truncate an
  assignment to meet the limit or keep updating a superseded historical note.
- Workers preserve useful observations through the existing research commands. The Director
  maintains the shared compiler-lesson index from those observations; index maintenance
  does not add a review gate to ordinary matching.

## Fail-Closed Rules

Stop and report rather than guessing when:

- the baserom identity is wrong;
- the pinned compiler/toolchain cannot be authenticated;
- the accepted structural owner cannot be resolved uniquely;
- C ownership in the linker map is ambiguous;
- the original assembly target may still be linked;
- target placement or target bytes differ;
- the complete retail rebuild differs;
- source classification is `UNKNOWN`; or
- a requested semantic claim exceeds the evidence.

A failed hypothesis is normal reverse engineering. A silently weakened verification rule is not.
