# OB64 Decomp — Agent Guide

## Purpose

This repository decompiles *Ogre Battle 64: Person of Lordly Caliber*, US Rev 0.

The matching baseline succeeds when tracked source rebuilds the canonical normalized US Rev 0 ROM
byte-for-byte. Matching output, source quality, structural evidence, and semantic evidence must
remain distinct. Rev 1 is out of scope until Rev 0 is stable.

## Read Order

Outside contributors working in forks start with [CONTRIBUTING.md](CONTRIBUTING.md). The team,
checkout, and routing rules below govern the project's assigned team; everyone proposing matching C uses
the same source, ownership, relocation, and byte-equality rules.

- **Director:** start with [docs/Plans/cursors/director.md](docs/Plans/cursors/director.md),
  [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md), and
  [docs/research/how-matching-works-20261117.md](docs/research/how-matching-works-20261117.md).
- **Normal matching:** read `AGENTS.md`, [docs/WORKFLOW.md](docs/WORKFLOW.md),
  [docs/SOURCE_POLICY.md](docs/SOURCE_POLICY.md), [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md),
  and only the relevant subsystem doc.
- **Integration / Director ops:** see [docs/INTEGRATION.md](docs/INTEGRATION.md).
- **Structural work:** read [docs/AUDIT.md](docs/AUDIT.md) only when changing or validating
  structural foundations.
- **Total Resolver:** read [tools/total_resolver/AGENTS.md](tools/total_resolver/AGENTS.md) before
  using or modifying it.

Do not reconstruct historical Phase 5/6/7/8 chronology for ordinary matching work.

## Non-Negotiable Invariants

- The canonical target is the verified US Rev 0 baserom normalized to `.z64`.
- Always run project Node tools with the pinned binary: `.\.toolchains\node-v24.13.1-win-x64\node.exe`.
- ROM binaries, savestates, objects, compiler output, rebuilt ROMs, maps, and generated proof
  reports remain untracked.
- Original assembly owners remain available as reference/fallback until replacement handling is
  proven by the canonical build.
- A function counts as **matching C** only when:
  - its source class is `PURE_C` (determined mechanically by the source-policy tool, never self-certified);
  - the C object is the sole linked owner of the accepted target section;
  - the linked target bytes exactly equal the baserom bytes; and
  - the complete rebuilt ROM is byte-identical to the baserom.
- Any `.c` file containing inline assembly or register-asm escape hatches is `HYBRID_C`, never
  `PURE_C`, even when bytes match.
- Before accepting any new or changed function (including body-only edits), reconcile its
  definition with every visible C caller declaration (including aliases/callbacks) and check
  known assembly callers. Prefer shared headers across C files. Known incompatible declarations
  block acceptance even when bytes match.
- Do not strengthen function/field/subsystem names beyond available evidence; keep `func_XXXXXXXX`
  when meaning is uncertain.
- Ordinary matching tasks must not alter function boundaries, overlay descriptors, segmentation,
  executable extent, linker ownership rules, compiler identity, or shared tooling.
- Generated verification output is authoritative for counts; do not duplicate counts across docs.
- Git is the source-history record; do not invent lane/lease/checkpoint/promotion-receipt protocols.

## Pull request notifications and review

PR notifications authorize investigation only (reproducing locally and inspecting the exact commit).
During assigned PR intake, fix routine issues locally and summarize fixes and verification; recommend
returning work when remaining changes are extensive.

Bring findings, proposed changes, test results, and any draft reply or acceptance recommendation to
the project maintainer first. **Wait for the maintainer's explicit authorization** before posting a GitHub comment/review/reply,
requesting changes, approving, merging a PR, or pushing to a contributor's branch. Earlier
authorization does not carry over to a new revision.

## Work Types

### 1. Normal matching work

Follow the maintainer's staffing and model instructions for the assigned program, with detailed Director,
private-root, drain, and integration procedures in [docs/INTEGRATION.md](docs/INTEGRATION.md)
and the worker matching loop in [docs/WORKFLOW.md](docs/WORKFLOW.md).

- **Roles:** The Director assigns disjoint complete waves, coaches stuck workers, approves tooling
  changes, and coordinates integration. Matching workers iterate privately inside their assigned
  ignored scratch root (`build/matching/...`) without editing canonical `src/`, `include/`,
  `config/`, or shared tooling. One dedicated production writer/integrator applies canonical edits,
  reconciles C interfaces, and runs `tools/verify.js` at complete-wave boundaries.
- **Continuity & communication:** Never use scheduled tasks or heartbeat automations for this
  program; use the active harness's native wakeup/session routes
  ([Director event continuity](docs/WORKFLOW.md#director-event-continuity)). Communication is
  exception-based: contact the Director for a complete-wave handoff, concrete blocker/decision, or
  shared-input drain — not per-experiment or per-function status updates.
- **Autonomous matching:** Reconcile logical bodies, physical owners, and disassembly before tuning
  ([coverage check](docs/WORKFLOW.md#check-target-coverage-before-tuning)). Running out of ideas is
  part of the assignment, not grounds to stop and ask the maintainer for matching tactics — follow
  [When matching ideas run out](docs/WORKFLOW.md#when-matching-ideas-run-out) and preserve the best
  recoverable candidate through temporary regressions. Escalate to the maintainer only for tooling/verification
  defects, structural defects, risk to previously matched C, PR authorization, or program scope.
- **Readability & curation:** Derive readable C independently from ROM/project evidence, name locals
  by observed role ([Naming identifiers](docs/WORKFLOW.md#naming-identifiers)), keep existing
  function symbols unless a rename is assigned ([Naming sidecar](docs/WORKFLOW.md#naming-sidecar)),
  and curate wave research/dossiers before commit so routine attempts stay ignored scratch.
- **Routine terminal-zero suffixes:** Strictly qualifying targets may use `match.js tail-admit` at
  complete-wave integration (integrator-only); unsupported shapes escalate as structural work.
- **Acceptance:** Ordinary matching waves require no separate source reviewer; passing full fresh
  `tools/verify.js` (`PURE_C`, sole ownership, relocations, C-interface gate, exact full ROM)
  establishes acceptance.

<a id="tooling-review"></a>

- **Tooling review:** Tooling design and necessary independent exact-code review use one dedicated
  reviewer separate from the author (reused across design and implementation), recommending the
  smallest effective fix without speculative hardening. Flag only real bugs, verification-gate
  regressions, or concrete contract mismatches — do not request or add speculative in-process
  mutation, synthetic caller, or same-host TOCTOU hardening across extra review rounds. Director
  approval and applicable structural audit gates remain mandatory.

### 2. Structural work

Changes to boundaries, segments, overlays, linker layout, executable classification, source
ownership, or compiler/toolchain/verification contracts follow [docs/AUDIT.md](docs/AUDIT.md)
(`node tools/audit.js`) and require independent review.

### 3. Semantic / research work

Static evidence supports cautious structural names; behavioral claims require runtime traces or
controlled mutations. Semantic uncertainty never blocks a machine-code match.

### 4. Modified-game work

Modified ROMs use runtime and changed-byte/layout tests rather than exact retail equality. Always
preserve a known-exact matching baseline.

### 5. Total Resolver work

`tools/total_resolver/` is optional; ordinary build and verification must never depend on Project64.
Read [tools/total_resolver/AGENTS.md](tools/total_resolver/AGENTS.md) before use. Matching agents
may query recorded knowledge read-only after verifying `knowledge status` and `knowledge verify`;
queue live emulator captures one at a time with Director approval. Bulk captures/DBs stay under
ignored `build/total-resolver/`.

## Source Classes

- `PURE_C` — C source with no inline assembler or assembler escape hatches (only class counted as
  matching C).
- `HYBRID_C` — C containing inline asm, register-asm bindings, or assembler tricks. Legacy accepted
  hybrids may remain exact; treat a new exact hybrid as final for a `PURE_C` target only when
  assembly is inherently required or a genuine pure-C attempt hits a documented concrete blocker
  (size or scheduling difficulty alone is insufficient).
- `ASM` — assembly source.
- `UNKNOWN` — source policy could not be evaluated safely (fail closed).

See [docs/SOURCE_POLICY.md](docs/SOURCE_POLICY.md).

## Normal Matching Wave

```text
Director assigns & preflights complete wave
→ worker matches & preserves candidates in private scratch root
→ complete-wave handoff to Director
→ integrator stages wave, reconciles C interfaces, checks linked diffs & PURE_C
→ integrator runs one fresh tools/verify.js on the complete wave -> Director accepts & releases
```

Do not run `build.js` or `verify.js` after every single function; use `tools/diff.js` /
`tools/match.js watch` during iteration and run `tools/verify.js` once per complete wave.

## Sequential Work

In the shared integration checkout, **do not create a Git branch or worktree** unless the maintainer explicitly directs
you to. Work on `main` with one production writer at a time; matching workers stay in private
ignored scratch roots (`build/matching/...`).

## Safe Cleanup of Scratch and Worktrees

Before recursive deletion or moving files, inspect the target and all descendants **without
traversing reparse points** (junctions, symlinks, mount points). Never pass a subtree containing
junctions/symlinks to a recursive deleter; protect `.toolchains`, configured compiler/runtime roots,
ROM inputs, live `build/current/`, and referenced research evidence
([cleanup procedure](docs/WORKFLOW.md#safe-filesystem-cleanup)).

If an authorized disposable item cannot be deleted, move it to a uniquely named subfolder of
`<local-recycling-dir>` after running the same safety checks; do not automatically empty
it.

## Clean-Room Boundary

Keep strict clean-room separation from external personal/unlicensed decomp source. External work may
identify verifiable facts (addresses, boundaries, library identity, behavior hypotheses), but never
copy external source code, comments, config, or prose into this repository. Independently derive
canonical source from the ROM and project evidence.

## Documentation Rules

- `AGENTS.md` — durable project rules only (keep concise and under 20 KB so agents never truncate it).
- [docs/WORKFLOW.md](docs/WORKFLOW.md) — unified matching worker loop.
- [docs/INTEGRATION.md](docs/INTEGRATION.md) — Director, integration, verification, storage, and advanced contracts.
- [docs/SOURCE_POLICY.md](docs/SOURCE_POLICY.md) — source-class rules.
- [docs/AUDIT.md](docs/AUDIT.md) — heavyweight structural verification.
- [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md) — Director-owned active queue and priorities.
- Live cursors under `docs/Plans/cursors/` are limited to **500 words** (enforced by `tests/cursor_budget.js`).

## Fail-Closed Rules

Stop and report rather than guessing when:

- baserom or pinned toolchain authentication fails;
- the accepted structural owner cannot be resolved uniquely or C ownership in the linker map is ambiguous;
- the original assembly target may still be linked;
- target placement, relocations, target bytes, or full-ROM bytes differ at verification;
- source classification is `UNKNOWN`; or
- a semantic claim exceeds available evidence.

A failed hypothesis is normal reverse engineering. A silently weakened verification rule is not.
