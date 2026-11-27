# Optional Matching Workbench

## Explicit accepted inputs for private checks

The production owner may capture an already verified CURRENT with
`node tools/match.js capture-inputs --output build/inputs-v1`. This creates a new ignored data
directory and manifest, retaining authenticated references to shared tools, original input and accepted
build artifacts. It does not build CURRENT, copy a code installation or publish acceptance.

Guarded private `intake`, `watch --source` and `probe --source` accept
`--inputs build/inputs-v1/manifest.json`. Other selected-input branches are rejected. The selected set
owns mutable reads and include membership for that whole invocation; shared references must stay intact.
Ordinary canonical integration may proceed independently. Refresh and release are explicit Director
actions under [the private workflow](WORKFLOW.md#private-candidate-workers).

Input-set identity participates in private caches and target/comparison/probe provenance. Previous
results remain historical when a worker selects another set. Missing or changed required inputs abort;
uncaptured research references remain unavailable. Only the complete wave's current-input canonical
verification can establish matching acceptance.

On a bundle that supports `watch --batch-sources`, two to eight candidate sources for the same
symbol can share one target preparation. Pass the first file with `--source` and a JSON array of
the remaining file paths with `--batch-sources`. Both the list and every source belong inside the
selected scratch root. Use absolute paths or paths relative to the checkout when launching from
the checkout. For example, a list paired with `build/matching/my-root/first.c` could contain
`["build/matching/my-root/second.c"]`. The `--inputs` and `--scratch-root` arguments apply to
the entire command.

Each source gets its own fresh native compile and comparison. The command authenticates shared
inputs between candidates and checks the full set of consumed inputs before completion. With
`--json`, read the individual entries in `results` and retain their input-set and artifact
identities. If a store response fails, the output identifies the acknowledged prefix and the
member whose final store status needs checking. Use ordinary `watch` when the next change depends
on the result of the first.

See [logical functions and physical owners](LOGICAL_FUNCTIONS.md) for complete
multi-body preparation, corrected entry aliases, coverage limits, and history identity.

## Executable prefix with retained original assembly

The existing symbol selector also supports one accepted executable prefix followed by
one non-executable original-ASM tail in the same complete owner. Target bounds and
expected bytes describe only the executable slice. `originalOwner` retains the full
row, immutable ASM identity, accepted structural identity, and ordered slice census.
`entryEvidence` distinguishes an actual owner label from the existing accepted
owner-metadata fallback at offset zero; it does not invent a source label. The live
accepted resolver and multi-owner membership map authenticate both routes.

Analysis and generation stop at the executable prefix. Compiler section rounding
is independently reported and remains subject to the existing twelve-byte zero-tail
limit; it never substitutes for retained ASM. Fresh and cached comparisons state
`fullOriginalOwnerCompared:false` and an unavailable `originalOwnerComparison`.
Inactive ASM targets still provide symbolic-object diagnostics only. An isolated
linked comparison remains diagnostic and cannot establish matching-C acceptance.

Target-model contract 6 binds the selection and complete original-owner metadata.
Old candidates retain their source files, but old target/comparison identities are
stale; import useful source through the current target rather than relabeling old
evidence. Multiple executable slices, interior entries, overlapping/gapped slices,
different placement contexts, and members of multi-owner producers remain unsupported.

## Research intake

`node tools/match.js intake <symbol> --limit 20 --json` reads preserved dossier observations
and supplements them with the optional local store. It neither generates code nor initializes
a missing database. A missing ROM permits reference-only discovery; a present invalid ROM
still fails canonical authentication. This path does not modify accepted target identities.

Normal `prepare` and the one-shot `watch` result include fresh `researchIntake`. Standalone
analysis packets include the same presentation on cache misses and hits. Archived research
never becomes compiler input or a decompiler context oracle automatically. The current active
source hash and `matchesCurrentSource` are separate from an author's historical `selectedBest`.

Each record reports context, effect, remaining failure, exact source/dossier links and parent/
related IDs. `valid` means the candidate binds to the current exact target and its source,
expanded input, headers, preprocessor and references agree. It does not verify authored claims.
`reference-only` means that file closure agrees but ROM-dependent candidate/target identity
cannot be verified. `stale`, `malformed`, `target-mismatch` and `unavailable` are explicit limits.
Archive observation IDs remain opaque historical provenance: the original source-path metadata
needed to recompute them is not in the envelope. Candidate IDs are independently checked when
the ROM is available. Relations separately report `verified`, `unverified` or `invalid`; a missing
or foreign predecessor is not silently accepted as a verified pair.

Missing stores and empty history are normal visible states. Corrupt stores and failed discovery
are distinct from no history. Counts and truncation are explicit (display limit 1–200; optional
store query at most 200). Matching archive records are authenticated before display truncation.
Optional SQLite reads use immutable mode under a Windows handle that denies concurrent writes
and deletion. Main database and WAL/SHM/journal census, sizes and hashes must agree before and
after the query. Preexisting unchanged SHM and empty WAL are allowed; nonempty WAL/journal or
a concurrent writable handle makes the store unavailable. No sidecars are created or cleaned up.
Other platforms currently report this optional store guard unavailable; archival discovery remains
usable. Full database hashing is intentional (measured 6.819 s for a complete real 427 MB-store
intake lookup, including source authentication); no persistent history cache hides changed evidence.
Groups can read history, with current-producer applicability stated; existing single-member
compile/import/preserve exclusions remain unchanged. Optional history failure cannot turn a
successful decompiler packet into matching acceptance or failure.

For a new useful observation, write authored claims with path-only references and omit
`expected`, then run:

```text
node tools/match.js import <symbol> --source <candidate.c> --observation <claims.json> --capture-identities --json
node tools/match.js preserve <candidateId> --observation <observationId> --note "Why this context is useful"
```

`--capture-identities` computes source/expanded/dependency and reference hashes with the
existing source policy, then uses the normal validated import route. It rejects supplied
`expected` or reference hashes instead of silently replacing stale identity data. Claims,
effects, selected-best role and parent/related IDs remain authored. Without the option, the
existing fully specified observation format and strict checks are unchanged.

Minimal claims example (replace the statements with the actual observation):

```json
{
  "schemaVersion": 1,
  "label": "descriptive-state",
  "role": "effect-example",
  "context": "The relevant source context.",
  "sourceChange": "The bounded change made.",
  "effects": ["observed-effect-tag"],
  "observedEffect": "What the recorded evidence showed.",
  "remainingFailure": "What is still unresolved.",
  "selectedBest": false,
  "parentCandidateId": null,
  "relatedCandidateIds": [],
  "references": [{"path": "docs/path-to-existing-evidence.md"}]
}
```

## Import and retrieve authored research

`node tools/match.js import <symbol> --source <repo-relative.c> --observation <authored.json> --json`
records an existing independently authored candidate and a tagged observation. It authenticates
the exact source, expanded input, dependency closure and references through source policy;
it preprocesses but does not invoke KMC code generation or record a compile run. Grouped
targets are excluded. No schema migration is needed: candidates and observations use the existing store.

The version 1 authored JSON contains `label`, `role`, `context`, `sourceChange`, `effects`,
`observedEffect`, `remainingFailure`, `selectedBest`, `parentCandidateId`, `relatedCandidateIds`,
`references` (path/SHA-256) and `expected` (source/expanded SHA-256 and dependency records).
See the [five-state pilot](research/w8-pro-research/reuse-pilot.md) for complete examples.
Parent and related IDs must already exist for the same target and identify distinct candidates.
Claims are authored annotations; computed source class, preprocessor and file identities are separate.
Roles and `selectedBest` describe research state and never establish matching acceptance.

`node tools/match.js observations <symbol> --effect <tag> --limit 20 --json` retrieves bounded
research observations (limit 1–200). `preserve <candidateId> --observation <observationId>
--note "context"` exports the exact C, selected observation envelope and neutral dossier.
Preservation rechecks current scratch eligibility (or the source-only producer binding below), original include context and preprocessor;
the archive must independently preprocess to the identical expanded input and dependency closure.
Sibling files in a generated source snapshot reject. Expanded C and compiler dumps remain ignored.
Existing preservation without `--observation` retains its prior route.

Exported observation envelopes contain `.authored` plus authenticated metadata. To re-import,
extract `.authored` to ignored temporary JSON and pass the archived C as `--source`, in parent/related
dependency order. Fresh import recomputes identities/provenance; candidate IDs stay stable for
the same target/source, while observation IDs may change with source path. The pilot includes
a complete recipe requiring no historical build directory. Replay uses the ordinary research
`probe <symbol> --source <archived.c>` command and retains all its authentication rules.

`tools/match.js` is a generated research layer for finding and improving C
candidates. It resolves accepted US Rev 0 targets, generates drafts with pinned
m2c, compiles scratch candidates with the authenticated KMC/GNU chain, and keeps
local experiment history.

It cannot activate, promote, or accept a target. A high score, exact scratch
object, exact isolated diagnostic link, matching CFG, or preserved candidate is
still research evidence. Use the canonical development and complete-wave gates:

```text
node tools/diff.js <symbol>
→ confirm PURE_C and the exact reviewed relocation contract
→ repeat for every assigned wave target
→ after the complete wave, node tools/verify.js once
→ confirm every wave target is PURE_C in the final report
```

Per-function results remain provisional. Do not run the full verifier per target
or add a redundant final build. The completed-wave proof establishes the final
linked targets, sole C ownership, reviewed relocations, source class, and
complete-ROM identity. Ordinary matching waves require no independent review. See
[the canonical workflow](WORKFLOW.md).

## Setup

Active compilation groups remain visible as individual accepted function targets.
Each view reports the actual shared source, producer identifier, complete ordered
membership and selected member index. This live producer state does not change
the function's retail target identity or stored structural record.

Inspection, context and history support these member views. Use `rank
--include-solved` or `rank --explain <member>` to include active entries. Active
source presence is workflow state; it does not establish matching acceptance.

`scratchCompilation` reports standalone candidate support separately from the
existing owner-prefix eligibility field. Grouped prepare, watch and probe
requests reject before generation, candidate storage or compilation. Automatic
sweeps exclude grouped members and report their reasons in `excludedTargets`,
including with `--include-solved` and the smallest-leaves preset. Complete-group
scratch candidates remain unsupported. On a provisioned contributor fork or in
the integrator's checkout, edit the shared source and run `node tools/diff.js <member>`
for whole-group work. A private worker reports an unsupported group to the Director.

The workbench uses the same normalized baserom and authenticated production
compiler, assembler, preprocessing, and host tools as the normal workflow. It
also needs the m2c commit and tree pinned in
`config/matching-workbench.json`. The default checkout is `../tools/m2c`.
Select another with `OB64_M2C_ROOT` or `--m2c-root <path>`.

The repository authenticates supplied dependencies but does not install them.
After completing [the local setup](../README.md#local-prerequisites), run:

```powershell
node tools/match.js doctor
node tools/match.js --help
```

`doctor` validates the accepted target model, normalized baserom, workbench
store, pinned m2c tree, and configured compiler chain. Its success proves setup,
not a source match.

Routine outputs stay under ignored `build/matching/`. The SQLite database at
`build/matching/workbench.sqlite` is designed to persist between local sessions;
back it up if the experiment history matters.

## A small useful loop

Inspect an accepted target and any prior experiments:

```powershell
node tools/match.js inspect <symbol>
node tools/match.js history <symbol>
node tools/match.js best <symbol>
```

Generate one ordinary structured draft:

```powershell
node tools/match.js prepare <symbol> --variant structured
```

Edit a candidate outside canonical `src/` while experimenting, then compile it:

```powershell
node tools/match.js watch <symbol> --source <candidate.c>
```

For a new target, perform scratch experiments before adding its activation record.
An active target without a relocation contract can make `watch` fail during
session preparation, before compilation. Use canonical `diff.js` to discover the
actual relocations after activation, then review and record the exact contract.
Do not guess a contract or remove an accepted target to bypass this check.

When a source is promising, deliberately adapt it into `src/`, activate the
target with the smallest configuration entry, and return to `diff.js`. Do not
copy a workbench status label into a matching claim.

## Candidate history and identity

A schema-2 candidate identity covers the exact accepted target and every byte of
source text. Generation origin, ruleset, parent candidate, and tool arguments
are separate observations. The same C found through several routes is compiled
once without losing provenance.

The workbench stores successful compilation artifacts for exact-input reuse. A
compile identity includes the authored candidate, exact preprocessed KMC input,
and every repository-local header dependency. The scratch compiler consumes the
retained `candidate.input.c` bytes that source policy scanned; it does not
preprocess a second time. A header change invalidates reuse even when candidate
source text is unchanged.

Scratch compiler contract 11 feeds native COP1 mnemonics to the authenticated
assembler. The only assembly changes are the existing text-section assignments;
the scratch read-only auxiliary allowance and stricter native-tail contract remain
unchanged. Reports bind the native instruction policy and both assembly hashes.
Cache reuse reconstructs the allowed section assignment from retained compiler
output and rejects rewritten instructions. Earlier transformed compilations remain
historical research and cannot be reused as current native diagnostics.

The pinned assembler's VR4300 multiply workaround must remain enabled. Scratch
compilation and live probes reject `VR4300MUL` values beginning with `OFF`
(case-insensitive, after leading ASCII whitespace, including `OFFsuffix`) before
creating snapshots, touching the store, or reusing a cache. The command leaves the
environment unchanged; remove the disabling override before retrying. Help and
historical read-only queries remain available. This guard does not alter the
canonical compiler, assembler flags, or verification path.
Failed attempts remain visible and can be retried after an environmental repair.
A change to the accepted target model creates a new model identity and makes old
experiments stale rather than silently applying them to new structure.

Use these commands to reopen or compare stored work:

```powershell
node tools/match.js classify <candidate-id>
node tools/match.js classify <candidate-id> --include-details --include-source
node tools/match.js compare <candidate-id> <candidate-id>
```

`compare` requires two successfully compiled candidates for the same exact
target. It compares candidates with each other; it is not canonical retail
acceptance.

Accepted source-part rows named as one contiguous function head and tail are
composed into one target only after the workbench validates ROM, VMA, placement,
and source ownership. A tail is not exposed as a new function.

## Diagnostics and relocation-aware interpretation

Scratch diagnostics exist to answer “what source change should I try next?”
They do not answer “is this matching C?”

Unresolved raw-object addresses can make otherwise equivalent `j` and `jal`
instructions look different. Do not infer a CFG mismatch merely from those
unresolved operands. The selected diagnostic mode is explicit:

- `authenticated-isolated-link` requires a fresh verified CURRENT ELF, fixed
  accepted VMA, exact active single-function control object, supported text
  relocations, unique symbols, and no auxiliary or multi-owner content. The
  candidate is linked in isolation at the accepted VMA for comparison.
- `symbolic-object` is the conservative fallback. It resolves supported
  section-relative internal jumps, abstracts known external calls, and leaves
  unsupported or ambiguous control targets indeterminate rather than inventing
  a CFG mismatch.

`primaryClass`, `score`, CFG evidence, differing counts, and `firstDifference`
come from the selected diagnostic evidence. `rawObjectExactBytes` and the
existing `exactScratchBytes` remain raw-object facts; `diagnosticExactBytes` is
separate and can become true after an isolated link. `acceptanceEligible` is
always false.

Inspect the emitted relocation census separately from expected provenance.
Missing expected provenance does not prove that the candidate emitted relocations.
Current symbolic fallback wording can suggest unresolved relocations even when
the actual census is zero. Preserve the conservative diagnostic result; use the
census and provenance fields to explain its limits.

When the isolated path is unavailable, `diagnostic.status`, `.code`, and
`.reason` retain the concrete cause, such as a nonactive assembly owner, missing
relocation contract, ROM-only or unknown placement, stale CURRENT evidence,
auxiliary/multi-owner content, unsupported relocation, ambiguous symbol, or
link/control failure. Keep that reason; do not treat a raw fallback score as
equivalent evidence.

Authentic cached compilation artifacts remain reusable when only comparison
semantics or linked provenance changes. `comparisonRefreshed` reports that the
stored compile was reused and its stale comparison recomputed. The `compare`
command uses symbolic relocation-aware object evidence between candidates and proves
neither linked addresses nor acceptance.

An isolated diagnostic link still does not prove that the production linker
selected the C object as sole owner, that every active replacement and
relocation contract is valid, or that the complete ROM is exact. Useful fields
and full comparison details are available through `classify`,
`history --include-details`, `best --include-details`, and `--json`. Treat the
current `node tools/match.js --help` output and report schema as the command and
field authority.

## Draft generation

With no `--variant`, `prepare` runs the complete configured ruleset ensemble.
Repeat `--variant` to select a subset:

```powershell
node tools/match.js prepare <symbol>
node tools/match.js prepare <symbol> --variant structured --variant gotos
```

Context is generated for human inspection by default, but it is passed to m2c
only with `--with-context`. Use `--no-context` to skip generation and
`--no-compile` to stop after draft generation.

An explicitly supplied context file is also passed to m2c. Inspect the recorded
m2c arguments when determining which context a draft actually consumed.
Generating context alone does not establish that it affected the draft.

The configured variants are:

| Variant | Bounded hypothesis |
| --- | --- |
| `structured` | Ordinary deterministic structured m2c output. |
| `structured-abi-gaps` | Preserve a literal missing general-purpose argument slot. |
| `structured-load-first` | Test one recognized byte-load-before-zero-store shape. |
| `structured-return-flow` | Test direct conditional returns and a widened narrow result. |
| `structured-cursor-steps` | Retain recognized explicit byte-cursor advances. |
| `structured-masked-local` | Materialize one recognized masked comparison temporary. |
| `gotos` | Use m2c's goto-only mode. |
| `stack` | Use m2c's stack-structure mode. |

The calibrated transforms fail closed on unrecognized source shapes. They are
candidate-generation hypotheses, not global compiler rules. m2c output usually
needs human reconstruction and diff-guided changes. It does not replace the KMC
matching compiler, canonical linker, or verifier.

Rulesets form an ensemble rather than a contest for one permanent winner. A
variant can remain useful when it finds a unique exact candidate even if another
variant performs better elsewhere. Identical m2c inputs share one generator
invocation; identical generated source shares one scratch compilation while all
ruleset observations remain recorded.

## Bounded sweeps

Sweeps checkpoint after every target and resume interrupted work:

```powershell
node tools/match.js sweep --max-size 64 --leaf-only --limit 200
node tools/match.js sweep --set smallest-leaves-200 --variant structured --no-context
node tools/match.js sweep --max-size 256 --variant structured-return-flow --no-context --jobs 8
node tools/match.js sweep-status
node tools/match.js sweep-status --include-targets
```

Bare `sweep` selects every unsolved ordinary target and the full ensemble. Give
it an explicit set, maximum size, or limit unless that broad run is intentional.
General sweeps omit active matching targets unless `--include-solved` is set.
The fixed `smallest-leaves-200` set includes solved targets so calibration runs
remain comparable.

Parallel sweeps currently require `--no-context`. They keep one target's
rulesets together and use an authenticated temporary snapshot of the pinned m2c
tree. Start with a bounded canary before increasing `--jobs`.

Use `summary.ensemble.exactTargetCount` for the distinct exact-target total. The
legacy `exactBytes` field counts exact variant runs and can count one function
more than once. Default output is bounded; request full membership only with
`sweep-status --include-targets`.

The fixed-corpus results and their limits are recorded in
[the workbench calibration](matching-c/matching-workbench-calibration-20260823.md)
and [ensemble report](matching-c/matching-workbench-ensemble-20260823.md). Easy
zero-relocation leaves are not sufficient calibration for difficult,
relocation-bearing frontier targets.

## Families, context, and ranking

```powershell
node tools/match.js family build
node tools/match.js family <symbol>
node tools/match.js family list --tier exact --include-members
node tools/match.js context <symbol>
node tools/match.js rank --lane leverage
node tools/match.js rank --explain <symbol>
```

Family tiers are collision-checked representations. Only the exact-byte tier is
byte equality, and exact clones remain distinct physical targets. The
relocation-normalized tier ignores only external `J`/`JAL` target fields; it
does not infer `HI16`/`LO16` intent or common meaning.

Context reports mix evidence of different strengths. Decoded instruction facts
are exact to the tracked bytes. Read-before-write results and near-call windows
are bounded lexical candidates, not path-sensitive dataflow proof; inferred
arguments and types are hypotheses. Parent/context leads do not become accepted
structure or semantics. `context --runtime` performs an optional read-only Total
Resolver lookup. It does not start capture and requires neither a live
Project64 session nor Project64 for normal workbench use. Read
`../tools/total_resolver/AGENTS.md` before broader Total Resolver work.

The current generated prototype uses bounded caller reads of `v0` to choose
between `s32` and `void`. Absence of those reads does not prove a void return;
floating-point and unused integer results can be missed. Field labels identify
memory operations through argument-numbered registers, even after those registers
were overwritten. Check the incoming value's lifetime before interpreting an
`argN+offset` label as an argument field. Keep unsupported types and meanings unresolved.

A bounded direct-call regression can be inspected with:

```powershell
node tools/match.js context func_00054e24 --include-context
```

In the incoming `func_00215CF0` window at call PC `0x801D338C`, the sixth stack
store at `sp+0x24` occupies the supported non-control `jal` delay slot at
`0x801D3390`; the report retains its exact PC and marks `delaySlot: true`. The
other incoming call at `0x801D34B8` has all six stack stores before the `jal`.
Both remain lexical observations inside the 12-predecessor bound. They do not
infer a callee signature, prove that the callee has ten parameters, map every C
call to one retail call, or establish support for every delay-slot or branch
form.

Ranking keeps reviewed value and mechanical matchability separate. Treat it as
an inspectable queue aid and apply the priorities in [NEXT_STEPS.md](NEXT_STEPS.md).

## Large-dispatcher comparison

`case-cfg` compares bounded command regions and named shared tails for a
large comparison-driven dispatcher:

```powershell
node tools/match.js case-cfg <candidate-id> --case-map <map.json> --actual-dispatch <offset> --actual-body <offset> --actual-tail <name=offset>
```

The command map supplies accepted command values, dispatch bounds, fixed
dispatch-time registers, and expected shared tails. Actual dispatch, body, and
tail offsets remain explicit because they can move during reconstruction. A
schema-2 map can bind those inputs to one exact candidate ID, source hash, and
source class. Missing, duplicated, ambiguous, changed, or unsupported inputs
fail closed.

Reports align retail and candidate regions per command and record block, call,
successor, and tail parity. Region totals can count a shared interior block once
per command and are not whole-function metrics. Register names and supported
external jump relocations are normalized for this comparison. A case-CFG report
does not establish semantics, exact bytes, linked ownership, or full-ROM
identity.

The tracked `func_00284288` comparison can be reproduced in an isolated local
database:

```powershell
node tools/reproduce_func_00284288_case_cfg.js --actual-dispatch 0x80 --actual-body 0x8A0 --actual-tail post-command=0x1EC8
```

Its m2c delay-slot adapter regression is:

```powershell
node tools/reproduce_func_00284288_m2c_delay_slot.js --m2c-root <pinned-m2c-checkout>
```

Both are target-specific research evidence.

## Compiler probes

Use a probe only to answer a specific compiler-pass question:

```powershell
node tools/match.js probe <symbol> --source <candidate.c>
node tools/match.js probe <symbol> --candidate <candidate-id>
node tools/match.js probe <symbol> --candidate <candidate-id> --source-origin <original.c>
node tools/match.js probe compare <left-report.json> <right-report.json>
```

Probe output is always research-only, including output from the accepted
compiler. A compiler supplied with `--research-compiler` is confined to the
probe interface and cannot enter `build`, `diff`, or `verify`. Alternative flags
or compilers need bounded evidence; a better scratch score is not authority to
change the pinned production contract.

Probes use the existing authenticated source-policy preprocessing path and compile
its exact expanded bytes. Explicit or active sources keep their original quoted-include
directory. Stored candidates use immutable text snapshots and their recorded source
directory; `--source-origin` supplies or disambiguates that directory without reading
the origin file as candidate source. With no known origin, only the snapshot directory
and configured project include paths are available. Sources and dependencies must stay
inside the repository under the normal source-policy rules. Candidate snapshots retain
their own filename for filename-sensitive macros such as `__FILE__`.

Schema-3 probe identities bind source/dependency/preprocessor identities, exact expanded
bytes, compiler identity and designation, effective flags, requested passes, and probe
implementation identities. Every request reauthenticates/preprocesses the current inputs;
a cache hit skips the compiler only. Reuse and comparison check the retained authored
source, expanded source, assembly, and every requested nonempty dump, including the
artifact census and report digest. Missing/tampered/failed/incomplete caches reject;
preserve the affected ignored cache directory outside its keyed location before retrying.
Historical schema-3 probes with the original four implementation identities remain
readable. New probes additionally bind the scratch environment guard; their cache
identity differs, so a historical report cannot satisfy a new run. Older unsupported
schemas must be regenerated, not relabeled. A failed new compilation returns
a failed report and CLI exit 2; it cannot become a complete cache hit.

Report identities also validate required record shapes and cross-field bindings,
including preprocessing/source-policy digests and source-class reasons. The stored
filename must be `probe-report.json`, its directory basename must equal `probeId`, and
the public source/expanded-source/assembly paths must point to that actual directory's
`authored.c`, `input.c`, and `output.s`. To copy historical evidence within the repository,
preserve the complete keyed directory and artifact bytes, rebase only those three public
paths to the new directory, and recompute the report digest; the identity and `probeId`
remain unchanged. Snapshot input directories must contain only `authored.c`, preventing
extra sibling headers from shadowing the original source directory. This census is
checked before preprocessing and on live rechecks, including cache requests.

Comparisons authenticate the retained artifacts rather than requiring historical source
headers or compiler binaries to still match today's files. They expose input, target,
compiler, flags, implementation and requested-pass differences. Cross-compiler research
comparison remains allowed. `firstTextualDivergence` (also returned through the legacy
`firstDivergentPass` alias) identifies unequal dump text, with missing pass coverage
reported separately. Pseudo/UID numbers remain intact; textual divergence does not
establish the origin or cause of a matching difference.

See [the KMC matching notes](KMC_GCC_MATCHING_NOTES.md) for reproduced,
scope-limited source-shape observations. Treat those observations as experiment
ideas, not universal register-allocation recipes.

### Allocator owner-order study

The bounded allocator scheduling study is reproducible but is not a general
candidate generator. It requires a clean `mips-gcc-2.7.2` source checkout at
commit `43d1cdb67ed135879869b5266f01efaaada5e35a`:

```powershell
node tests/matching_studies.js
node tools/matching_studies/allocator_owner_order.js run --compiler-source 'C:\path\to\mips-gcc-2.7.2'
```

`OB64_KMC_GCC_SOURCE` can select the checkout instead. Generated output stays
under ignored `build/matching-studies/allocator-owner-order/` and does not use
the shared `build/matching/` cache.

The completed run reproduced four archived `PURE_C` baselines and all five of
their declared 12-byte scheduling residual sites, plus two exact `PURE_C`
controls. Three bounded variants remained non-exact and produced two distinct
final object-plus-relocation states. Their earlier compiler-pass states remain
distinct and recorded even when final emission converges.

At the decisive scheduler choice, the return save's anti-dependence cost is
zeroed and then normalized to cost 1, leaving both candidates in class 3;
original LUID decides the backward-scheduling order. This result falsifies only
the three tested source hypotheses. It does not prove that matching `PURE_C` is
impossible, produce a candidate ready for promotion, or make the isolated links
acceptance evidence. See
[the complete study note](matching-c/allocator-owner-order-study.md) for the
contract, results, limits, and next discriminating experiment.

## Preserve a blocked candidate

`preserve` is the deliberate tracked export:

```powershell
node tools/match.js preserve <candidate-id> --note "why this is worth keeping"
```

It copies the exact candidate and a short dossier into tracked archive paths. It
does not activate or promote the source. Candidate identity includes trailing
whitespace; editing preserved source creates a successor candidate and requires
new identity and dossier references. Do not weaken repository-wide whitespace
checks to accommodate one archived input.

All other routine workbench commands write ignored generated state.

## Scratch compiler limits

Scratch compilation can retain compiler-generated read-only `.rodata` and can
encode supported numeric COP1 operations for the pinned assembler. These are
research allowances only. Canonical build, diff, and verification reject
auxiliary output without a reviewed contract that fixes its read-only section,
bytes, relocations, placement, and ownership.

Shared headers are supported only through the authenticated preprocessing and
dependency contract. Treat moving declarations into a header as cross-target
work: keep the declaration's evidence strength unchanged, limit the consumer
set deliberately, run exact diffs for every affected target, and finish with
fresh CURRENT plus the structural audit. Do not consolidate merely similar or
partial struct views as routine cleanup. External and symlinked includes are not
accepted compiler inputs.

Use `--include-details`, `--include-source`, `--include-members`,
`--include-context`, or `--include-targets` only when complete rows are needed;
use `--json` for machine-readable output. The executable help is authoritative
for the current option surface:

```powershell
node tools/match.js --help
```

## Native text diagnostics

Compiler contract 11, scratch/report schema 3, candidate cache schema 4, and comparison contract 2 invalidate earlier diagnostic evidence. Native mode resolves only from an authenticated active descriptor. It retains the full owner and tail separately from function bytes and prohibits scratch auxiliary or instruction-legalization allowances. The production func_00204A70 is active PURE_C at accepted canonical 497181d. Other targets cannot claim its target-specific native contract. Isolated diagnostic links remain ineligible for production acceptance.

Native fresh, cached, and diagnostic objects share the rejection of nonzero COMMON storage and nonempty writable sections.
Native diagnostic links require exactly the intended text load, with no extra load segment.

Native scratch reports retain compiler-assembly, assembler-input, and raw-object identities. Cached native diagnostics recheck those identities, untouched input, section shape, complete function census, and relocations.

Compilation groups use a separate accepted producer contract; they do not extend the art function's standalone native descriptor.
The optional standalone workbench rejects grouped members until it supports complete group candidates.
For an assigned group source wave, edit its one authored translation unit and use `node tools/diff.js <member>`.
The canonical diff compiles that complete group once, freshly links all active members, and compares the selected complete owner.
Use [the group workflow](WORKFLOW.md#compilation-group-workflow) for admission and complete-wave verification; scratch results do not bypass producer checks.

## Accepted representation capabilities

The earlier capabilities were consolidated at canonical `497181d`; compilation groups were added at `45904b5` and accepted by review `31dc838`.
A capability does not activate another target or accept an incomplete wave.
The [frozen-family restart index](RESUMING_FROZEN_FAMILIES.md) identifies retained candidates and their remaining blockers.

| Observed shape or failure | Accepted mechanism | Implementation / correction | Focused reference |
|---|---|---|---|
| Art function plus four native text bytes | Target-specific `nativeTextTail`; untouched compiler assembly, complete owner and allocation proof | `3abe047` + `6b83756` | `tools/lib/text_contract.js`, `tests/native_text_tail.js`; only `func_00204A70` |
| Contiguous single-function owners requiring shared native section context | One authenticated compilation-group producer, existing public entries/owners, optional terminal padding only in the final owner | `45904b5`; Accepted review `31dc838` | [Group contract](SOURCE_POLICY.md#compilation-groups), [implementation review](Plans/task-logs/compilation-groups-implementation-review-r1.md), `tests/compilation_groups.js` |
| Original data before/after compiler tables | `preservedPrefix` / `preservedTail` | `8fb0097` | `tests/func_0021B438_0021B894_switch_tables.js` |
| Repeated compiler table sections | Ordered `compilerOccurrences` with grammar and real relocations | `8fb0097` | Same switch-table suite |
| Table prefix of an aligned source section | `sourceObjectPrefix`, with authenticated producer grammar | `a4c46b6` + `4b017ff` | Same switch-table suite; explicit extra words are not padding |
| Equivalent occurrence objects with different key order | Deep equality for recorded occurrence evidence; arrays/material values remain strict | `bdbef28` | `tests/phase8_matching_c.js` |
| Necessary zero alignment between compiler tables | `compilerOccurrences[].paddingBefore` | `d77600e` | `tests/auxiliary_internal_padding.js` |
| Original data between C table fragments | `preservedInteriorBefore`, literal whole-row relocation-free boundary | `6e0ccd3` | [Interior contract](AUXILIARY_INTERIOR_ASSEMBLY.md), `tests/auxiliary_interior.js` |
| Resource-load code using ROM-only addresses | `resource-loader-0022a280` in existing `nonDescriptorLoadSlabs`, rows 4166–4248 | `efb1725` | `tests/phase7_conventional_build.js`; preserve proven full-load endpoints |
| Audit rejects already accepted Squad migration | Current PURE_C/activity/owner checks, including p3066 active | `497181d` | `tests/audit_squad_migration.js` |

Compiler alignment bytes, original retained bytes, function text, and relocated table entries are distinct evidence classes.
Use the accepted contract that fits the actual producer. Missing fields or a different target-specific shape require diagnosis, not analogy-based widening.
The first group mode admits contiguous single-function owners in one placement context; art-native, continuation/multi-owner, local-function, auxiliary, and mixed-slice combinations reject.
Classification covers the complete authenticated translation unit; all members inherit its class and retain separate acceptance results.
The accepted producer preserves native bytes, public entries, relocation semantics, and sole object ownership without inventing retail compilation-unit boundaries.
Tooling review subject `45904b5` had an empty production group registry. Activate all members together through a separately assigned source wave; activation remains provisional until the complete-wave verifier passes.
The mixed pose fixture proves the bounded group mechanism, not production activation or completed Combat W5 acceptance.
The pose tail is not an extension of standalone art-native support. Scratch exactness never replaces the canonical complete-wave verifier.
Ordinary matching needs no independent source review; structural/tooling changes retain their applicable audit and review requirements.


### Complete inactive multi-owner private diagnostics

Ordinary selected-input watch/probe-source can hydrate a complete inactive ASM
span when its logical bodies and contiguous physical owners close without gaps.
One GLOBAL body or exactly one GLOBAL plus one fixed-address-call LOCAL body is
supported. The latter requires selected accepted caller object/proof/actual REL,
encoded addend, unique fixed provider and independently mapped original JAL.
Physical markers are not callable bodies or producer selections. Groups, active
multi-owner producers, padding, partial/atomic/auxiliary shapes remain excluded.
The existing single-owner successful path adds no source/object reads or scans.

Expected body and physical partitions remain separate from actual native extents.
The whole native text/tail is reported, including honest changed-size nonmatches.
Census-admissible names/order/bindings allow reporting; census-exact offsets/sizes
and byte equality are separate diagnostic gates. Identical bytes with a different
function census remain a producer nonmatch. LOCAL permission comes only from the
fresh context's immutable expectation for its exact target, rechecked on replay.
Isolated linking remains unavailable for these complete inactive envelopes.
These results do not establish canonical registration or matching acceptance.

`node tests/matching_multi_owner_diagnostic.js` runs pure geometry/census checks.
Its explicit `--native --inputs <manifest> --output <new-build-directory>` mode
runs bounded fixture compilation/replay using the same production APIs. A separately
reviewed staged-module fixture may substitute only approved existing production
module IDs and the two test IDs, with exact installed-preimage/replacement guards.
Staged results establish fixture behavior, never supported-watch lineage or
canonical acceptance. Installed checks, changed-tool audit/fresh acceptance and
one fresh capture remain required before combined release. Failure of either
single-body or composed gates blocks the whole package; no partial release.

For this new complete-owner native route, select the exact original physical
primary spelling (for example `func_002664b0`). Case-insensitive metadata lookup
still resolves the owner, but the generic workbench selector clones differently
spelled requests; a clone deliberately gains no immutable context authority.
Existing single-owner selector behavior is unchanged. Supporting cloned aliases
would require a separately reviewed resolver change, not relaxed target identity.

### Source-only research for an active multi-owner producer

Import/preserve may publish historical C for an active standalone multi-owner producer only
when the current public selection covers its entire authenticated producer envelope. The
research layer binds the current complete ordered owners, extent, target identity and production
source identity in observation metadata. Historical candidate C may differ from production C;
its exact source, expanded input, headers and references retain their own authentication.
Partial logical bodies, groups, atomic/auxiliary producers and research/diagnostic input contexts
are excluded. Prepare/watch/probe/compile retain their existing scratch restrictions.

A bound observation must still match fresh current producer identity on preserve, even if the
selection later becomes scratch-supported. Import/export perform no code generation and confer
no matching acceptance. Import's post-insertion snapshot failure remains retryable, nonaccepting
persistence. Export closes its producer check after final-path preprocessing, with existing
rollback on failure. The unchanged archive format retains the original observation ID label,
source and authored claims, but omits the store-only producer binding; it does not establish
current producer eligibility. Re-import freshly admits and binds the source, potentially yielding
a new observation ID for the same current-target candidate. Import parents first and use returned
same-target candidate IDs for child links. Scratch replay of these archives is unsupported; use
the complete canonical producer workflow for any later byte comparison.
