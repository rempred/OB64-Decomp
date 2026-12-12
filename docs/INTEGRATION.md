# OB64 Decomp — Director, Integration, and Verification Reference

Operational guide for the Director, dedicated production integrator, complete-wave verification,
C-interface checks, scratch storage, private worker infrastructure, and advanced linkage contracts.
Always run Node tools with the pinned binary: `$node = ".\.toolchains\node-v24.13.1-win-x64\node.exe"`.

See also: [WORKFLOW.md](WORKFLOW.md) (matching workers), [SOURCE_POLICY.md](SOURCE_POLICY.md)
(source classes), [AUDIT.md](AUDIT.md) (structural changes), and [AGENTS.md](../AGENTS.md) (durable
rules).

## Incoming Director

1. Read [docs/Plans/cursors/director.md](Plans/cursors/director.md) for the current verified
   baseline, [docs/NEXT_STEPS.md](NEXT_STEPS.md) for the active queue, and
   [how-matching-works-20261117.md](research/how-matching-works-20261117.md) before briefing workers.
2. On a provisioned checkout, `.\tools\status.ps1 --snapshot` reads the saved proof and ROM;
   `.\tools\status.ps1` also re-authenticates today's source tree. A handoff alone requires no new
   verification run. For fresh setup, follow [README setup](../README.md#start-here).
3. If no program is assigned in `NEXT_STEPS.md`, propose a concrete scope to the project maintainer before starting.

## Program staffing and wave cadence

Work on `main` with **one dedicated production writer/integrator** alongside the assigned
matching workers (following the maintainer's model and staffing instructions for the program).

- **Role separation:** Matching workers own disjoint complete waves inside ignored private scratch
  roots (`build/matching/<root>`) and never edit canonical `src/`, `include/`, `config/`, or shared
  tooling. The integrator alone applies canonical edits, reconciles headers/interfaces, publishes
  curated research, and runs complete-wave `tools/verify.js`. Never run two production writers.
- **Wave cadence:**
  1. Preflight every target in the worker's complete wave before dispatch.
  2. Worker iterates privately (`match.js watch`/`probe`) through Stages 0–4 without stopping to ask
     the maintainer for matching tactics, preserving `best` and distinct controls.
  3. On complete-wave handoff, the integrator stages the wave (`tools/stage_wave.js`), reconciles
     C interfaces, checks linked diffs (`tools/diff.js --batch ...`), runs the fast pre-verify gate
     (`tools/wave_preflight.js --require-pure`), and then runs **one fresh `tools/verify.js`** on
     the combined wave.
  4. Director confirms `PURE_C`, sole ownership, relocations, C-interface pass, and exact full ROM,
     then releases wave ownership.
- **No per-function full-ROM builds:** never run `build.js` or `verify.js --target` after each
  function (`--target` still runs the complete ROM verifier). Ordinary matching waves need no
  separate source reviewer; contributor PRs follow
  [PR review policy](../AGENTS.md#pull-request-notifications-and-review).
- **Tooling changes:** ordinary matchers never edit shared tooling. Separately assigned tooling work
  uses the [single-reviewer rule](../AGENTS.md#tooling-review), runs `& $node tools/test.js`, and
  follows [AUDIT.md](AUDIT.md) whenever canonical behavior or inputs change.

### Staff the next wave

<a id="8-start-the-next-wave-with-a-fresh-worker"></a>

When a wave finishes and is released, stop the outgoing worker's watchers/monitors, release its
private root, and dispatch the next dependency-ready complete wave with a fresh worker session.
An unrelated unfinished wave does not block dispatching or integrating a ready wave.

Include in every fresh worker brief:
- role, complete wave membership, sole writable private root(s), and protected shared inputs;
- concrete first target, caller/consumer context, and relevant worked example from
  [how-matching-works-20261117.md](research/how-matching-works-20261117.md);
- preflighted commands (including `--inputs <manifest>` if using a selected input set),
  [Total Resolver read-only guidance](WORKFLOW.md#use-recorded-runtime-evidence-when-useful), and
  [worker matching approach](WORKFLOW.md#worker-matching-approach-addendum);
- exact Director route for exception-based handoffs/blockers (never per-experiment chatter).

## Director event continuity

Never use scheduled tasks or heartbeat automations. Use the active harness's native session
messaging, background task wakeup, or event-driven stop/attention watchers:

1. Record each assigned worker's session/thread ID, role, private root, and ownership in the
   Director cursor.
2. Verify the wakeup/reply route at startup. Workers send actionable decision requests or final
   handoffs with evidence and end their turn so the Director wakes promptly.
3. On an active worker stop event, check its cursor and diff state. If it stopped only from
   matching difficulty, coach and resume that same assignment (using Stage 4 plateau reset in
   [WORKFLOW.md](WORKFLOW.md#when-matching-ideas-run-out)) rather than parking it indefinitely.
4. Before yielding an autonomous coordination turn, reconcile all finished handoffs/decisions or
   record the concrete blocking owner and release condition.
5. On acceptance and release, retire the worker cleanly; never resume a retired worker from an old
   event.

## Canonical diff, caching, and source activation

Stage a completed wave with `tools/stage_wave.js` (which validates target entries, warns on
`extern inline` definitions, and flags unregistered multi-owner row unions) or add minimal entries
to `config/matching-c-targets.json`:

```json
{ "symbol": "func_XXXXXXXX", "source": "src/path/func_XXXXXXXX.c" }
```

Never add new targets to frozen `config/phase8/matching-c.json`.

Run linked diffs for one or multiple active targets:

```powershell
& $node tools/diff.js <symbol>
& $node tools/diff.js --batch <sym1> <sym2> ... [--profile]
```

- **Exactness:** `EXACT` requires nonempty pairwise decoded match **and** exact final linked bytes.
- **Caches (development-only):** `diff.js` seeds unchanged sibling objects from verified CURRENT
  into `build/diff-object-cache/` and caches sibling preprocessing in `build/cache/diff-preprocess/`
  (cryptographically bound to source, headers, policy, compiler, and contract hashes). Requested
  targets and their compilation groups always preprocess and compile fresh. `verify.js` never
  imports either diff cache.
- **Batching:** `--batch` compiles each distinct requested producer fresh once and links all
  requested targets in one pass.

## Relocation evidence review

<a id="4-review-relocation-evidence"></a>

Load-relevant relocation equality is required for mod-ready matching C. When `diff.js` reports
`Relocation contract ........ MISSING`, inspect its printed candidate relocations against the
linked object, add the smallest exact per-target entry in numeric offset order to
`config/matching-c-linkage.json` (use `expectedRelocations: []` when none exist), and rerun
`diff.js`.

- Internal `j`/`jal` relocations normalize to `.text`; external symbols must resolve through the
  shared symbol registry or an actual linked definition.
- Keep frozen `config/phase8/matching-c.json` unchanged; canonical entries in
  `config/matching-c-linkage.json` take precedence when present.

## Complete-wave verification and integration

### Record a provisional target and continue the wave

<a id="5-record-a-provisional-target-and-continue-the-wave"></a>

Confirm `EXACT` linked bytes, matching relocation contract, and `PURE_C` via `diff.js` (or
`& $node tools/source_policy.js --target <symbol>`). Keep single-function results provisional until
the complete wave passes final verification.

### Verify the complete wave

<a id="6-verify-the-complete-wave"></a>

Before launching the full-ROM verifier, run the fast read-only wave preflight (~20 to 35s) on the
staged wave targets (auto-detected from `git status`, or passed explicitly):

```powershell
& $node tools/wave_preflight.js --require-pure
```

`tools/wave_preflight.js` runs three checks against the active wave before paying for a full
10 to 18 minute verification build:
1. **Wave-only `compileTarget()` smoke pass:** compiles only the wave targets (and their
   compilation-group siblings) through the real Phase 8 split, projection, source-policy, and
   relocation pipeline.
2. **Whole-ROM symbol and padding relocation scan:** catches renamed external symbols, calls to
   leading zero-padding or non-executable prefix labels, invalid `R_MIPS_26` calls to `atomicText`
   continuation markers, and undefined or case-mismatched symbols.
3. **Scoped bidirectional Clang C-interface gate:** parses the wave producers plus all outgoing
   callees/declarations (including fixed-address `ABS` and physical-interface aliases) and incoming
   callers (including transitive header-mediated declarations) using `tools/lib/c_interfaces.js` to
   catch signature conflicts, implicit declarations, and unbaselined builtin attributes upfront.

Wave preflight is diagnostic only and never replaces canonical verification. Once preflight passes,
run the complete verifier **once**:

```powershell
& $node tools/verify.js --fresh --profile
```

For changed inputs, `verify.js` launches **one fresh isolated build** and independently verifies:
1. baserom and pinned toolchain authentication;
2. unique accepted structural owner resolution and original-ASM exclusion;
3. mechanical `PURE_C`/`HYBRID_C` classification (fail closed on `UNKNOWN`);
4. fresh compilation, source-to-object proof, and sole C linker ownership;
5. address, size, reviewed relocations, exact linked target bytes, and exact 40 MB US Rev 0 ROM;
6. full C-interface consistency scan (`0` definite conflicts).

Confirm every wave target is `PURE_C` in the final report (`RESULT: EXACT BASELINE` alone does not
check a specific wave's purity if legacy hybrids remain). For a genuine standalone one-function wave,
`verify.js --target <symbol> --require-pure` may replace the single final run.

### Integrate the completed wave

<a id="7-integrate-the-completed-wave"></a>

1. **Curate wave research before commit:** keep only candidate sources/dossiers tied to a real
   documented lesson (comparison pair or counterexample); prefer accepted canonical C when it
   supplies the same lesson; keep routine trials in ignored scratch.
2. **Check checkout & git hygiene:** run `& $node tools/check_source_checkout.js`,
   `git diff --check`, and `git status --short --branch`.
3. **Commit & push cleanly:** commit only tracked source, headers, minimal config, and curated
   evidence. No promotion manifests, checkpoint receipts, or extra review gates are required for
   ordinary matching waves.

## C interface consistency at the complete-wave boundary

Before accepting any new or changed function (including body-only edits), reconcile its definition
against every visible C caller declaration (including aliases and callbacks) and check known
assembly callers. Prefer a shared header across C files. Incompatible declarations block acceptance
even when bytes match.

- **Automated Clang frontend:** `verify.js` scans the exact authenticated expanded C consumed by
  KMC using the pinned diagnostic Clang frontend (provisioned via
  `& $node tools/setup_c_interfaces.js --clang <exact-clang.exe>` or `--archive <LLVM-21.1.8-tar.xz>`).
  Inspect a retained build with `& $node tools/check_c_interfaces.js --build <output> --report <file>`.
- **Permanent global-zero policy:**
  - `config/c-interface-exceptions.json` is permanently empty (`phase: "permanent"`, `exceptions: []`)
    and `verify.js` requires **0 definite conflicts** and **0 unparsed C producers**.
  - `config/c-interface-baseline.json` holds `findings: []` and only hard AST limitations (e.g.
    Clang `BuiltinAttr` on math/stdio names); benign coverage limitations (ASM-only callees,
    indirect calls, unsupported types) are reported as informational and do not cause baseline churn.
  - Known callback and assembly call-site facts live narrowly in `config/c-interface-sites.json`
    (evidence, never an exemption — stale or missing records fail).

## Shared-header edits and declarations

Check existing headers under `include/` before adding local declarations (`include/README.md`).
Use `& $node tools/declarations.js --target <symbol> --json` (and `--header <h> --check --json`)
for advisory declaration checks (`compilerChecked: false`). When editing a shared header, verify
every affected consumer (including compilation groups) via `diff.js --batch` and one wave-boundary
`verify.js`. Escalate to the project maintainer if a header edit could break previously matched C. Never edit headers
pinned by historical dossier observations (such as `include/common/types.h`) without checking
`tests/matching_knowledge.js`.

## Recording research observations and cursors

- Record observations via [MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md) only when an experiment
  changes future matching decisions (concise starting context, edit, observed effect, remaining
  mismatch). Keep routine trials in ignored scratch.
- The Director maintains `docs/matching-c/compiler-lessons.json` by linking to existing records.
- **Live cursors:** each active worker keeps one concise cursor under `docs/Plans/cursors/`
  (tracked) or inside its private root (candidate-only helpers), strictly **<= 500 words**
  (enforced by `& $node tests/cursor_budget.js`). Replace state in place rather than appending
  chronological journals.

## Comparison scratch storage

`diff.js` retains an immutable diagnostic report and authored/expanded inputs per run under
`.scratch-retention/` and enforces a free-space admission floor (`8 GiB` + `2 GiB` per active
cooperative diff reservation, configurable via `OB64_SCRATCH_*` env vars). It performs **no
automatic deletion**; run read-only inventory with:

```powershell
& $node tools/scratch-retention.js --root <abs-diff-root> --dry-run --docs <abs-docs-root>
```

### Safe filesystem cleanup

Apply to all scratch cleanup and authorized worktree removal:

1. Walk the authorized deletion root, ancestors, and descendants **without traversing reparse
   points** (junctions, symlinks, mount points). Abort if the census is incomplete.
2. Protect `.toolchains/`, configured compiler/PowerShell/Python/runtime roots, baseroms, live
   `build/current/`, `config/local-tools.json` paths, and referenced research evidence.
3. Never pass a subtree containing junctions/symlinks to `Remove-Item -Recurse` or
   `git worktree remove`. Detach links nonrecursively first, or stop and report.
4. Re-check immediately before deleting in one shell, then verify protected targets remain intact.
5. If an authorized disposable item cannot be deleted, move it (using the same safety checks) to a
   uniquely named subfolder of `<local-recycling-dir>`; never auto-empty it.

## Private candidate worker infrastructure

Assign each worker one exclusive short ignored root under `build/matching/` (lowercase basename
<= 24 chars, full path <= 120 chars; validated by `resolvePrivateWorkspace` in
`tools/lib/matching/private_workspace.js`). A worker may hold two sibling roots for parallel
variants/permuter runs on its one active target. Each root permits one live command at a time
(concurrent checks across *different* roots default to `--native-concurrency parallel`; use
`--native-concurrency serial` only if host contention requires it).

### Complete-wave preparation and immutable private tool selection

1. **Preflight before dispatch:**
   ```powershell
   & $node tools/match.js preflight <all wave symbols> --scratch-root build/matching/<root> --output build/matching/<root>/preflight.json --json
   ```
   Pass `--inputs <manifest>` (or the v2 bundle's `run.ps1`) when using a captured input set.
2. **Selected immutable inputs (optional for concurrent integration):** capture verified CURRENT with
   `& $node tools/match.js capture-inputs --output build/inputs-v1` (or publish a reviewed bundle
   via `publish-tools` + `capture-inputs --tool-bundle <ver>`). Pass `--inputs <manifest.json>` to
   `preflight`, `intake`, `history`, `best`, `watch --source`, or `probe --source`.
3. **Drains:** drain live-input private commands before canonical source/header/config integration
   or `verify.js`. Selected-input users may continue through ordinary integration, but must drain
   before their referenced shared tools, original inputs, or accepted outputs change.
4. **Diagnostic boundary:** private `watch`/`probe` runs are target-scoped (`currentAcceptanceCertified: false`).
   Keep `rawExactBytes`, `rawRelocationMaskedExact`, and `diagnosticExactBytes` distinct; inactive
   single- or multi-owner ASM spans without isolated links yield symbolic/object diagnostics only.

## Naming sidecar

Naming never gates a byte match. Evidence classes:
1. `CANDIDATE` — external lead; never a canonical build symbol.
2. `SUPPORTED_ALIAS` — supported by independent static evidence.
3. `CANONICAL` — established by runtime trace, controlled mutation, or SDK/library proof.

Keep address-named symbols (`func_XXXXXXXX`) until `CANONICAL` evidence exists. Assigned renames
update the definition, declarations, call sites, filenames, configs, and live docs together, then
verify full-ROM equality and C interfaces.

## Advanced linkage contracts

Standard targets emit one compiler `.text` function per owner. Reviewed linkage contracts handle
special layouts without rewriting compiler instructions or data:

- **Multi-owner union (`config/matching-c-multi-owner.json`):** one logical C function gaplessly
  replacing contiguous text owners (see [ATOMIC_OWNER_UNION.md](ATOMIC_OWNER_UNION.md)).
- **Read-only switch tables & shared auxiliary rows:** compiler `.rodata` switch tables interleaved
  with retained original-ASM prefixes, interiors (`preservedInteriorBefore`), or tails — all
  explicitly ordered with full-path selectors, zero wildcards, and no matching-C credit for retained
  ASM (see [AUXILIARY_PROJECTION.md](AUXILIARY_PROJECTION.md) and
  [AUXILIARY_INTERIOR_ASSEMBLY.md](AUXILIARY_INTERIOR_ASSEMBLY.md)).
- **Native section alignment (`nativeTextTail` schema 2):** preserves untouched native `.text`
  alignment zeros (4/8/12 bytes) inside an aligned single owner when native extent matches the full
  owner (e.g. `func_002A7010`, `emit_rdp_setup_displaylist`).

## Compilation-group workflow

A compilation group (`config/matching-c-compilation-groups.json`) compiles one C producer for
multiple contiguous targets and projects its untouched native `.text` (and optional attributed
`.rodata` switch table) into each accepted owner section.

- Activate all group members together in one wave. Edit the single authored `.c` file and run
  `& $node tools/diff.js <member>` (compiles the whole group once fresh and links all active
  members).
- Group members inherit one producer source classification, retain individual per-member ownership
  and byte proofs in `verify.js`, and never add credit for retained ASM or alignment padding.
- Full projection, `.reginfo`, literal-run, and mixed-readonly specs live in
  [GROUP_AUXILIARY_PROJECTION.md](GROUP_AUXILIARY_PROJECTION.md) and [AUDIT.md](AUDIT.md).

## Routine terminal-zero suffixes

`match.js watch` flags qualifying `PURE_C` bodies followed by 4, 8, or 12 original zero bytes as
`terminalTail`. At complete-wave integration, the integrator stages the current source and active
entry, then runs:

```powershell
& $node tools/match.js tail-admit <symbol>... [--apply] --json
```

Omit `--apply` to inspect the proposal first. Qualifying targets prefer `nativeTextTail` schema 2
when native alignment covers the full owner, or retain the trailing original bytes as executable ASM
under the registered-edge contract (contributing no matching-C bytes). Strictly qualifying targets
require no bespoke per-target structural package; unsupported shapes (e.g. non-`func_XXXXXXXX`
multi-label owners or complex tails) remain structural work under [AUDIT.md](AUDIT.md).
