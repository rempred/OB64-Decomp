# GNU Binutils 2.6 toolchain

The production Rev 0 build uses an authenticated Windows KMC GCC 2.7.2 compiler and a complete
native Windows/MSYS2 GNU Binutils 2.6 target chain.

```text
tracked assembly/data -> GNU 2.6 assembler
KMC GCC 2.7.2 C -> untouched compiler assembly -> target-section adjustment -> GNU 2.6 assembler
all objects -> GNU 2.6 linker -> GNU 2.6 objcopy -> canonical Rev 0 ROM
```

No compiler-assembly rewriting stage exists. GNU Binutils from another version may be used for
research, but it is not part of the active production configuration.

## Tracked contracts

- `config/toolchain.json` selects the production bundle, flags, and ignored local install root.
- `config/gnu-binutils-2.6-build.json` pins source, build host packages, patches, versions, every
  production executable, and the MSYS2 runtime.
- `config/phase7/conventional-build.json` pins the same production hashes for the baseline build.
- `config/matching-c-targets.json` pins the toolchain and build-provenance manifests for active C
  owners.
- `config/matching-c-linkage.json` supplies the shared absolute-symbol registry and reviewed
  load-relevant relocation contracts used by active C objects.
- `config/matching-workbench.json` pins the optional m2c checkout and target plus the bounded
  generation ruleset ensemble. It does not participate in canonical build acceptance.

The source identity is Decompals `mips-binutils-2.6` commit
`54514ded39ceb32165a125ddba04ca5b551773a2`. The v0.3 Linux release is supporting comparison
evidence and is pinned by archive SHA-256
`5A612CD28344E5B410C3344EC5DCFB92D9D03947756F190CD12404055B4A624D`; a moving release URL is
not an identity.

The ignored production install root is:

```text
.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/
```

It contains `as`, `ld`, `objcopy`, `objdump`, `nm`, `size`, `strings`, `strip`, and the pinned
`msys-2.0.dll`. Production resolution fails closed on the size and SHA-256 of every file.

## Reproducible build

Before building from a local source checkout, read every governing `AGENTS.md` from the checkout
root through the affected subtree, plus the source repository's `README` and build workflow.
Verify the checkout is exactly the pinned commit, then use an empty external work root and output
root:

```powershell
node tools/build_gnu_binutils_2_6.js `
  --source <pinned-mips-binutils-2.6-checkout> `
  --msys-root <pinned-msys64-root> `
  --work <empty-external-work-root> `
  --output <empty-external-bundle-root>
```

The script authenticates the source commit, build recipe, MSYS2 package inventory, all tracked
patches, output versions, and final executable/runtime hashes. It sets the reproducibility epoch
and rejects a nonempty work or bundle root.

After a successful build, populate the ignored local root from the authenticated bundle. Do not
commit tool binaries or generated compiler output.

When approving a changed binary identity, first review the primary build manifest and reproduce
the complete bundle in two distinct clean work/output roots. Refresh dependent pins from those
authenticated bytes with:

```powershell
node tools/refresh_gnu_binutils_pins.js --bundle <first-bundle> --second-bundle <second-bundle>
node tools/refresh_gnu_binutils_pins.js --bundle <first-bundle> --second-bundle <second-bundle> --write
```

The first command reports the proposed delta. The second updates only existing toolchain hash
fields in the Phase 7 and matching-target contracts, preserving unrelated content. It checks both
complete bundles and their build records against the reviewed primary manifest; it cannot approve
a new executable identity. Build records are unsigned, so independent execution/review remains
necessary. Use a stable source/build window and preserve backups: interrupted dependent-file writes
may leave inconsistent pins that fail validation until refresh is rerun. Structural audit and
independent review remain required before accepting the change.

## Patches and structural scope

The source build carries one host-compatibility patch and three narrow, opt-in target patches:

- modern MSYS2 host compilation compatibility and overlap-safe KMC input-buffer shifting;
- one allocated output section per `PT_LOAD`, dynamically sized program-header storage, and exact
  output-section LMA mapping;
- binary extraction in LMA order, required by fixed ROM loads and overlapping runtime overlays;
- symbol-matched MIPS `HI16`/`LO16` pairing across an intervening relocation emitted by KMC GCC.

Their paths, scopes, and hashes are in `config/gnu-binutils-2.6-build.json`. These patches preserve
the already accepted placement model; they do not authorize new boundaries, overlays, segments,
owners, or executable ranges.

The KMC GAS reader inserts a hazard NOP by shifting instruction text forward five bytes. Its
`bcopy` macro expands to `memcpy`, which is invalid for that overlapping shift and can corrupt
operands depending on filename/comment length. The host/runtime patch uses `memmove` at that one
site. Hazard detection, inserted NOPs, input instructions and production flags remain unchanged.
The regression covers filename/comment offsets, LF/CRLF, single/double multiplies, exact encodings
and relocations, and malformed registers. See the
the recovery note (`docs/Plans/task-logs/astra-gnu-as-input-recovery-20260930.md`, in Git history) for acceptance evidence.

The concluded `tools/matching_studies/allocator_source_probe.js` experiment remains bound to its
historical pre-fix assembler and retained artifacts. It is not a production or routine-test entry
point; its manual replay will reject the replacement assembler. A new experiment must establish
successor evidence rather than change that historical pin alone.

GNU ld 2.6 predates the modern `PHDRS` path used by the former linker. The production linker script
therefore uses GNU 2.6 syntax, and the patched BFD backend emits and verifies one load segment per
nonempty allocated section. The project-owned ELF parser supplies structural inspection evidence;
no external modern ELF reader is an active dependency.

## Host runtime

The Phase 7 contract pins the Windows release and architecture, Node executable, PowerShell
version/executable, and the loaded `System.Management.Automation.dll`. The GNU 2.6 bundle pins its
own `msys-2.0.dll`. A normal build fails before assembly or linking if any of these runner
identities drifts.

Windows servicing may replace the ambient PowerShell executable or automation assembly. Keep the
authenticated pinned runtime outside the repository and select its root with
`powershellRuntimeRoot` in ignored `config/local-tools.json` (or
`OB64_POWERSHELL_RUNTIME_ROOT`). Normal build and verification commands pass that root through the
workflow and launch its version check with an isolated matching `WINDIR` and `DEVPATH`; agents do
not need to alter their shell environment. Exact hashes and the pinned version remain mandatory.

## Input flags

Tracked assembly/data uses:

```text
-G 0 -mips3 -mabi=32 -V -EB
```

KMC compiler output uses:

```text
-G 0 -mips3 -mabi=32 -force-n64align -EB
```

The linker uses `-EB -m elf32bmip`; objcopy uses `-O binary` after project-owned ancillary-section
removal. Exact flags remain tracked in the manifests.

## Matching-C compiler and source-to-object evidence

The compiler remains the authenticated Windows KMC GCC 2.7.2 `cc1.exe`, SHA-256
`F3F1C99A322F5B3D8C108C2A44AF1D6D084DD27575C5D60BF0F0D33FFF34B1C6`. Its external path is
resolved through ignored local-tool configuration. `config/phase8/matching-c.json` pins its
manifest, executable identity, and compile flags.

Source-policy preprocessing has a separate two-executable identity chain. The tracked contract
pins the `mips64-elf-cpp.exe` driver and its GCC 12.2 `cc1.exe` preprocessing engine by role, path,
byte size, and SHA-256. The resolver confirms that the driver selects that exact engine before
preprocessing. Missing, changed, or unbound executables fail closed, and both identities appear in
source-policy evidence. One invocation emits both an authenticated depfile and the exact stdout
bytes scanned by source policy. Those same bytes, without regeneration or rewriting, are the input
to the matching KMC compiler. The GCC 12.2 engine is therefore the pinned preprocessing companion,
not the matching code generator.

Every preprocessing dependency must be a regular repository-local file. The build records the
authored `.c` identity, each distinct header identity, and the final compilation-input identity
separately. CURRENT fingerprints, diff object-cache keys, and workbench compile keys include that
closure. External, missing, symlinked, or changed dependencies fail closed.

For every active C or hybrid target, the build retains:

1. the exact authenticated preprocessed KMC input at the target's source-relative path;
2. untouched `<symbol>.compiler.s` output from KMC;
3. `<symbol>.s`, derived only by replacing the sole `.text` directive with the accepted target
   section directive;
4. the raw GNU 2.6 source object before ancillary-section removal;
5. the linked object after removal of `.reginfo`, `.pdr`, `.comment`, and `.note`; and
6. `<symbol>.source-object-proof.json`, independently reproducible from tracked inputs.

The proof records authored-source, dependency, and compilation-input identities; source class;
preprocessor, compiler, and assembler identities/flags; artifact hashes; target bytes; accepted
load-relevant relocations; ancillary differences; final linked bytes; and sole ownership. GNU 2.6
does not emit the former procedure-descriptor relocation. That retired
metadata remains visible as historical ancillary evidence but is not part of the active
load-relevant relocation contract.

New targets do not receive synthetic records in `config/phase8/matching-c.json`. The diff command
may expose a missing contract as an unaccepted candidate; strict builds require the reviewed
target entry in `config/matching-c-linkage.json`, record that file's identity in the build report,
and reject any later relocation change.

## Optional matching research chain

`tools/match.js` is a generated research layer, not another production
compiler. It authenticates the m2c commit and tree pinned by
`config/matching-workbench.json`, generates candidate C, and scratch-compiles
that source through the same authenticated KMC/GNU chain described above.
`OB64_M2C_ROOT` may select an external m2c checkout; tracked changes or untracked
executable Python inputs fail closed.

The workbench records exact target/source identity, generation provenance,
compiler output, and comparisons under ignored `build/matching/`. Scratch byte
equality does not prove linker ownership, reviewed relocations, linked target
placement, or complete-ROM identity. No m2c checkout, workbench database, or
generated candidate is required by `build.js`, `diff.js`, `verify.js`, or
`status.js`.

## Verification

Run the focused toolchain suite from the repository root:

```powershell
node tests/binutils_smoke.js
node tests/gnu_binutils_pin_refresh.js
node tests/active_targets.js
node tests/local_tools.js
node tests/source_policy.js
```

The smoke suite authenticates the complete bundle and checks big-endian words/instructions,
MIPS3/O32 flags and alignment, delay slots, historical KMC `move` expansion, explicit retail OR,
COP1 forms and the uppercase-prefix falsifier, adjacent `la`/direct-call relocations, numeric-call
behavior, macros/conditionals, custom sections, exact binary extraction, one-section `PT_LOAD`
and LMA behavior, an exact tracked assembly chunk, inactive p3066, and the absence of retired
production dependencies.

Normal build and verification remain:

```powershell
node tools/build.js
node tools/verify.js
node tools/audit.js
```

The normalized full-ROM acceptance hash is
`571E83396BC81E70DA4C0A20313D82DBD7DFE685F2C37418C8E27F927E2CC67A`.

## Splat runtime

The accepted configuration uses Splat 0.34.0 at commit
`999c792fdda1002f29926717d2b7197bb90480a9`. Its external runtime and source checkout must satisfy
`config/splat/splat64-0.34.0.lock.json` and
`config/splat/splat64-0.34.0.provenance.json`. Machine-specific paths in those records are not
portable installation instructions.

## Native text representation

The reviewed nativeTextTail descriptor separates native `.text` input from its accepted `.ob64` output owner. Its input and output are executable, nonwritable PROGBITS with 16-byte alignment. Compiler output is the exact assembler input; no padding directive, instruction legalization, or auxiliary allowance is permitted. Existing ancillary removal remains unchanged. A native object-specific selector preserves the output owner and load mapping. GNU 2.6 requires explicit placement of its empty `.bss` input; native validation rejects any nonempty writable allocation. This empty selector does not reserve runtime bytes.

Native object evidence uses schema 2. Raw and stripped objects reject nonzero `SHN_COMMON`, `SHN_MIPS_ACOMMON`, and `SHN_MIPS_SCOMMON` storage before manifest publication.
The same allocation check applies to diff-cache inspection, fresh scratch compilation, cached scratch objects, and diagnostic objects.
Native link evidence uses schema 2. It authenticates the exact object-specific empty `.bss` map selector and zero-sized writable placement.
Before layout or source-object proof publication, it checks every allocated section and load against the accepted model.
Unexpected writable output, COMMON allocation, or additional loads reject even when ROM bytes remain exact.
Ordinary object and link evidence retain schema 1. CURRENT and diff-cache implementation identities invalidate stale results.

Evidence records retain complete artifact roles, section shapes, function census, relocations, tail identity, and map ownership. The descriptor grants no PURE_C classification or exactness exemption.
