# OB64 Decomp — Structural Audit

Heavyweight verification protecting the structural foundations that ordinary matching relies on.
Run with the pinned Node binary:

```powershell
.\.toolchains\node-v24.13.1-win-x64\node.exe tools/audit.js
```

(`config/local-tools.json` supplies the external `phase5aRoot` required only by the audit path.)

## When to Run the Audit

Run `tools/audit.js` (with independent exact-code review) when changing or validating:

- baserom/profile identity or ROM byte-order normalization;
- Splat segmentation, owner rows, function/data boundaries, or executable extent;
- overlay descriptors or ROM↔VRAM mapping;
- linker script/layout generation or accepted structural symbol ownership;
- source-ownership/coverage rules or advanced ELF projection/tail contracts;
- compiler, assembler, linker, preprocessor, or PowerShell runtime pins/flags; or
- the build or verification implementation itself.

Also run periodically before major milestones.

**Do NOT require `tools/audit.js` for:** ordinary `PURE_C` matching waves (including per-target
relocation records under existing linker rules and strictly qualifying `match.js tail-admit`), pure-C
readability cleanups that keep boundaries unchanged, documentation edits, or provisional naming.
Ordinary matching uses `tools/verify.js`.

## Single Fresh-Build Acceptance Contract

Construction (`tools/build.js`, status `constructed`) is not acceptance. Verified CURRENT (`schema 7`,
status `verified`) binds fresh compilation, independent verification, and C-interface reports to one
isolated fresh build in an empty directory — verifying source policy, compiler-input/assembly/object
lineage, exclusive C custody, relocations, ELF-to-ROM payload binding, closing input/output seals,
and exact 40 MB retail ROM equality without needing a redundant second compiler pass.

Private-only immutable tool revisions may omit a full structural audit only when independent
exact-code review proves they cannot affect canonical execution, consumed data, or implementation
hashes; any change reachable from canonical verification retains the full audit.

## Required Structural Checks

### 1. ROM Identity & Coverage
- US Rev 0 identity, size (`41,943,040` B), header, canonical `.z64` normalization, and retail SHA-256.
- Complete byte coverage by accepted source strategies, consistent archive/LHA catalog, visible
  overlaps/ambiguities, and no-gap assembly/data reconstruction.

### 2. Executable Classification & Overlay Model
- Accepted executable extent agrees with structural evidence; no unexpected code edge enters a data
  region; code/data totals stay internally consistent.
- Accepted overlay descriptors, groups, load slabs, ROM↔VRAM equations, and linker reservations
  remain valid (never falling back to early-boot linear mapping for overlay sections).

### 3. Toolchain & Compiler-Assembly Pins
- Pinned Node.js, KMC GCC 2.7.2 `cc1.exe`, GNU Binutils 2.6 (deterministic build recipe, patches,
  MSYS2 runner), GCC 12.2 preprocessor closure, Splat 0.34.0, and PowerShell runtime match their
  tracked SHA-256 pins (never falling back to ambient updated runtimes).
- Assembler endianness/ISA/alignment/delay-slot/COP1/relocation smoke tests pass; no retired
  compiler-assembly rewrite pass or modern Binutils dependency re-enters the build.
- Preprocessed compiler inputs and complete repository-local regular-file depfile closures are
  authenticated and independently reproduced (external/symlinked dependencies fail closed).

### 4. Baseline & Current Build Invariants
- **Baseline:** accepted ASM/data build links cleanly and reproduces retail US Rev 0 byte-for-byte.
- **Current:** every active replacement is classified before compilation (`UNKNOWN` rejects),
  original ASM targets are excluded, sole C linker ownership is proven, load-relevant relocations
  match reviewed contracts in `config/matching-c-linkage.json`, target bytes and full 40 MB ROM
  equal retail, and the C-interface consistency gate passes with `0` definite findings.
- **Regression pins:**
  - `func_0002CD70` (SGI IDO 5.3 `PURE_C` target, formerly the legacy `HYBRID_C` OR-encoding regression)
    retains exact retail `0x00801025` encoding at offsets `+0x004` and `+0x028` under `PURE_C`.
  - Accepted Squad migration (`24d0818`) retains `p3063`, `p3064`, and `p3066` as active `PURE_C`
    owners with accepted hashes (`tests/audit_squad_migration.js`).

### 5. Advanced Representation & Projection Contracts
All advanced ELF projection, multi-owner, auxiliary-row, and edge-padding contracts preserve
untouched KMC assembly, conserve every original byte/relocation/anchor, distinguish retained ASM
and alignment padding from `PURE_C` byte counts, and reject stale/forged schemas on fresh, recorded,
and cache-replay paths:

| Contract | Governing Spec & Focused Suites |
| :--- | :--- |
| Multi-owner unions & atomic owner unions | [ATOMIC_OWNER_UNION.md](ATOMIC_OWNER_UNION.md), [LOGICAL_FUNCTIONS.md](LOGICAL_FUNCTIONS.md) |
| Shared `.rodata` switch tables & retained interiors | [AUXILIARY_PROJECTION.md](AUXILIARY_PROJECTION.md), [AUXILIARY_INTERIOR_ASSEMBLY.md](AUXILIARY_INTERIOR_ASSEMBLY.md), `tests/auxiliary_interior.js`, `tests/boot_initialized_data.js` |
| Compilation groups, `.reginfo`, mixed readonly & literal runs | [GROUP_AUXILIARY_PROJECTION.md](GROUP_AUXILIARY_PROJECTION.md), `tests/compilation_groups.js`, `tests/owner_function_groups.js`, `tests/owner_function_readonly_fragments.js` |
| Registered edge padding & terminal-tail composition | [INTEGRATION.md](INTEGRATION.md#routine-terminal-zero-suffixes), `tests/retained_auxiliary_composition.js`, `tests/retained_auxiliary_provenance.js`, `tests/registered_padding_legacy.js` |

Tooling/fixture acceptance alone never activates a production target or accepts an unfinished
matching wave.

## Review Rule & Evidence

Structural changes require independent review (see [tooling-review](../AGENTS.md#tooling-review))
focused on the smallest falsifiers — no Highway/Lane/Checkpoint ceremony:

```text
what structural claim changed?
→ what direct evidence supports it?
→ what test would falsify it?
→ do the full baseline, current rebuild, and audit remain exact?
```

Detailed audit reports write to ignored `build/audit/report.json`. Do not remove or weaken retained
structural checks without proving equivalent coverage in a reviewed structural replacement.
