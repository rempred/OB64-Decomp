# OB64 Decomp — Source Policy

Exact retail bytes prove output equivalence, not that a `.c` file is genuinely decompiled C. This
mechanical policy prevents assembly from being hidden inside C and counted as matching C.

## Source Classes

The source-policy tool (`.\.toolchains\node-v24.13.1-win-x64\node.exe tools/source_policy.js`)
classifies every active target before compilation. Agents never self-certify source class.

### `PURE_C`

Implementation expressed strictly through C/compiler semantics with **no assembler escape hatches
after preprocessing**. Only `PURE_C` counts toward official matching-C totals.

Awkward compiler-matching C is allowed and does **not** violate `PURE_C`: `volatile`, pointer/int
casts, redundant temporaries, `goto`, unusual loops, explicit integer widths, statement ordering,
macro-expanded pure C, and standard pinned toolchain flags.

### `HYBRID_C`

Compiled as C, but contains any assembler escape hatch after preprocessing — there is **no "small
enough" inline-asm exception** (even one instruction makes the unit `HYBRID_C`):

- `asm(...)`, `asm volatile(...)`, `__asm`, `__asm__`, or equivalent compiler spellings;
- register-bound variables (`register int x asm("$2")`);
- inline MIPS instructions or raw `.word`/`.byte`/`.insn` directives via inline asm;
- included assembly, naked-function bodies, or section/alias tricks injecting executable bytes;
- macros or headers that expand to any of the above.

A `HYBRID_C` target may be byte-exact and remain in the exact baseline as **MATCHING HYBRID**, but
it never counts as matching C. Treat a new exact hybrid as final for a `PURE_C` assignment only when
assembly is inherently required or a genuine pure-C attempt hits a documented concrete blocker (size,
scheduling difficulty, or exact hybrid bytes alone are insufficient).

### `ASM`

Active implementation is assembly source (not a matching-compiler input).

### `UNKNOWN`

Preprocessing, dependency authentication, or classification failed safely. Always fails closed.

## Mechanical Classifier Contract

Run with the pinned Node runtime (`$node = ".\.toolchains\node-v24.13.1-win-x64\node.exe"`):

```powershell
& $node tools/source_policy.js
& $node tools/source_policy.js --target <symbol>
```

For each active C target, the deterministic lexer-based classifier:

1. Authenticates every executable in the pinned preprocessing chain (by path, byte size, and SHA-256).
2. Preprocesses once with accepted `-I` paths and emits an authenticated depfile; every dependency
   must resolve to a regular non-symlink file inside the repository (external/escaping paths -> `UNKNOWN`).
3. Supplies those **exact** preprocessed stdout bytes to KMC GCC 2.7.2 and inspects those same bytes
   (so asm hidden in macros/headers is caught, while `asm` inside comments or string literals stays `PURE_C`).
4. Feeds authored `.c`, header dependencies, and preprocessed-input hashes into CURRENT, diff-cache,
   and workbench identities so header edits automatically invalidate every consuming unit.

## Acceptance & Reporting Rules

- **Matching-C acceptance** requires `PURE_C` + sole C linker ownership + reviewed relocations +
  exact linked target bytes + exact complete US Rev 0 ROM in one fresh wave-boundary `tools/verify.js`
  run. Neither `source_policy.js` alone nor a ROM build alone establishes acceptance.
- **No per-function full-ROM checks:** use `tools/diff.js` (or private `match.js watch`) during
  iteration and verify once per complete wave. PR replies/merges follow
  [the PR review policy](../AGENTS.md#pull-request-notifications-and-review).
- **Legacy hybrids:** existing accepted `HYBRID_C` sources do not fail the baseline. When converting
  one to `PURE_C`, preserve the exact hybrid as reference until the `PURE_C` replacement regains
  exact target and full-ROM bytes.
- **Reporting:** run `.\tools\status.ps1` (or `--snapshot`) for authoritative counts; never combine
  `PURE_C + HYBRID_C` as "matching C."

## Compiler-Assembly & Advanced Producer Contracts

Source classification finishes before compilation and never changes downstream; no assembler step
can turn `HYBRID_C` into `PURE_C`. In production, KMC assembly is preserved byte-for-byte (only
assigning accepted `.text` / read-only `.rodata` section directives, never rewriting instructions or
relocations) and verified via deterministic source-to-object proof.

- **Native alignment & retained ASM:** native section alignment (`nativeTextTail`), registered
  original-ASM edge cuts, and retained original-ASM switch-table/literal intervals remain distinct
  from `PURE_C` accounting — retained original ASM and discarded compiler padding never add
  matching-C bytes. See [AUXILIARY_INTERIOR_ASSEMBLY.md](AUXILIARY_INTERIOR_ASSEMBLY.md) and
  [AUXILIARY_PROJECTION.md](AUXILIARY_PROJECTION.md).

## Compilation groups

A compilation group (`config/matching-c-compilation-groups.json`) compiles one C producer for
multiple contiguous targets (`{ "symbol": "func_XXXXXXXX", "compilationGroup": "group_id" }`).
Source classification evaluates the complete preprocessed producer once and applies to every
member: an assembler escape anywhere makes the entire group `HYBRID_C`; `UNKNOWN` rejects. All
members activate together and count only after complete-wave verification passes. See
[Compilation-group workflow](INTEGRATION.md#compilation-group-workflow) and [AUDIT.md](AUDIT.md) for
the full ELF projection, `.reginfo`, and mixed-readonly contracts.
