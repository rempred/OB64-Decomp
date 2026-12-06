# OB64 Decomp

Clean-room decompilation of *Ogre Battle 64: Person of Lordly Caliber*, US
Rev 0. The matching baseline replaces accepted MIPS assembly owners with C while
continuing to rebuild the normalized retail ROM byte-for-byte. US Rev 1 is out
of scope.

To pick up an Editor request, submit a match, or report a finding, see the
[contributor guide](CONTRIBUTING.md).
For a first look with Node.js and your own ROM, follow the
[fresh-checkout example](CONTRIBUTING.md#try-the-workflow-from-a-fresh-checkout).

<!-- PROGRESS:START -->
**OB64 Decomp Progress**
`[██████████████░░░░░░]` **68.9%** (1.60/2.33 MiB) · **4,054** matched functions · **26/49** modules at 100%
```
✅ ovl_07                100%  234K
✅ ovl_10                100%  133K
✅ Battle Engine 213B10  100% 84.6K
✅ ovl_12                100% 84.1K
✅ ovl_11                100% 73.5K
✅ Battle Engine 22A280  100% 62.3K
✅ Cold Boot 079730      100% 48.2K
✅ Cold Boot 23B220      100% 35.2K
✅ Cold Boot 071280      100% 28.3K
✅ ovl_02                100% 25.5K
✅ Scenario 18F100       100% 24.5K
✅ Dispatcher 2A8D20     100% 21.5K
✅ ovl_14                100% 19.6K
✅ Scenario 1977E0       100% 18.0K
✅ ovl_17                100% 17.6K
✅ ovl_13                100% 17.3K
✅ Scenario 1A4C10       100% 16.8K
✅ Scenario 177ED0       100% 15.5K
✅ Scenario 17F9C0       100% 10.3K
✅ ovl_01                100% 10.0K
✅ ovl_00                100%  9.6K
✅ Scenario 195410       100%  8.8K
✅ Scenario 1A2C20       100%  6.1K
✅ Cold Boot 23A3A0      100%  3.6K
✅ ovl_04                100%  1.5K
✅ ovl_05                100%  16 B
   Resident Core Engine 99.9%  109K
   Cold Boot 2447A0     94.1% 27.1K
   Scenario 188B60      91.9% 25.2K
   Scenario 171EA0      86.9% 16.1K
   ovl_06               81.2% 23.5K
   Boot / OS / Core Lib 76.6%  180K
   ovl_16               72.1% 27.3K
   Boot Res Loader      63.3%  5.1K
   Loader / DMA 29A4C0  56.5% 55.5K
   ovl_09               54.7% 68.0K
   Scenario 1A9290      50.4% 36.0K
   Dispatcher 286BD0    40.8% 76.4K
   ovl_03               40.2% 50.4K
   Dispatcher 2AE3C0    36.8% 41.5K
   ovl_18               35.9% 35.4K
   Ovl18 Table 1C3300   23.2%  8.9K
   Loader / DMA 087200  22.4%  334K
   Scenario 1B2670      17.9% 28.7K
   ovl_15               17.0%  129K
   ovl_08               16.5% 35.1K
   Ovl18 Table 1C9050   15.7% 408 B
   Scenario 165FC0      12.2% 39.0K
   Scenario 19C760      10.5% 25.0K
```
<!-- PROGRESS:END -->

## Start here

This section sets up the pinned build host. Run commands from the repository root. The repository does **not** include an
installer or download the required ROM and toolchains. Before the first build,
provide the authenticated local dependencies described below.

1. Put a legally obtained US Rev 0 ROM in `baserom/`. An external path can
   instead be selected with `romInput`, but the standalone normalization command
   must receive that path explicitly as described below.
2. If it does not already exist, copy `config/local-tools.example.json` to the
   ignored `config/local-tools.json`, then replace its normal-work placeholder
   paths. Keep an existing local configuration.
3. Provision the pinned local tools and m2c checkout; the configuration files
   authenticate them but do not install them.
4. In PowerShell, select the pinned Node runtime for this shell. Normalize the ROM, check the matching workbench, and build the exact current
   baseline.

```powershell
if (-not (Test-Path config/local-tools.json)) {
  Copy-Item config/local-tools.example.json config/local-tools.json
}
# If copied above, replace its normal-work placeholders before continuing.
$contract = Get-Content -Raw config/phase7/conventional-build.json | ConvertFrom-Json
$runtime = Resolve-Path (Join-Path .toolchains ("node-" + $contract.host.nodeVersion + "-win-x64"))
if ((Get-FileHash (Join-Path $runtime node.exe)).Hash -ne $contract.host.nodeExeSha256) {
  throw "Provision the Node executable identified by the production contract."
}
$env:Path = "$runtime;$env:Path"
node tools/verify_baserom.js
node tools/match.js doctor
node tools/build.js
```

The command above assumes exactly one ROM is present in `baserom/`. If the ROM
exists only at the external `romInput` path, use
`node tools/verify_baserom.js --input <rom>` for the normalization step. The
standalone normalizer does not read `config/local-tools.json`; later build and
verification commands do.

`doctor` needs the normalized ROM, the production compiler/assembler chain, and
the pinned m2c checkout. m2c is optional for `build`, `diff`, and `verify`, but it
is part of the recommended matching setup check.

In a provisioned contributor fork or the integration checkout, check each active C target with:

```powershell
node tools/diff.js <symbol>
node tools/source_policy.js --target <symbol>
```

Confirm exact linked bytes and the reviewed relocation contract. Keep each result
provisional and continue through the complete wave. Then run the final verifier once:

```powershell
node tools/verify.js
.\tools\status.ps1
```

Confirm every wave target is `PURE_C` in the final authoritative report.
The final verifier builds CURRENT when needed; do not run a redundant final build first.
Do not run `build.js` or `verify.js --target` after each function; `--target` still
checks the complete ROM and recompiles every active C replacement.
A successful matching-C result requires exact linked target bytes, sole C-object
ownership, `PURE_C` source, and an exact complete ROM for the combined wave.
The canonical verifier and each wave target's final source classification establish
the technical match. The project maintainer reviews and authorizes the Director's public PR actions
under the [PR review policy](AGENTS.md#pull-request-notifications-and-review).
Structural, tooling/verification, and semantic changes retain their applicable review.
Verify changed integration inputs at the completed-wave boundary. An unchanged
commit or handoff does not require another full-ROM run.

Read [the canonical workflow](docs/WORKFLOW.md) before changing a target. It
explains target selection, activation, relocation review, iteration, and stop
conditions.

## Local prerequisites

The tracked contracts pin exact versions, hashes, flags, and host identities.
The normal matching setup needs:

- the Windows and Node.js host described by
  `config/phase7/conventional-build.json`;
- an authenticated Windows KMC GCC 2.7.2 `cc1.exe`;
- an authenticated Windows PowerShell runtime root;
- pinned Splat 0.34.0 Python, entry point, and source snapshot;
- asm-differ;
- the GNU Binutils 2.6/MSYS2 bundle under
  `.toolchains/gnu-binutils-2.6-mips-kmc-elf-msys2/`;
- the GCC 12.2 preprocessing bundle under
  `.toolchains/gcc-toolchain-mips64-win64/`; and
- for `match.js doctor` and candidate generation, m2c at the commit and tree in
  `config/matching-workbench.json` (normally `../tools/m2c`, or selected with
  `OB64_M2C_ROOT` or `--m2c-root`).

`config/local-tools.json` also selects an external `workRoot`; it must be outside
the repository. Every setting has an environment override listed in the example
file. `OB64_LOCAL_TOOLS` selects a different local configuration file.
`phase5aRoot` is needed only for structural audit work. `romInput` is optional
when the ROM is present in `baserom/`.

See [the toolchain reference](docs/TOOLCHAIN.md) for exact identities and the
reproducible GNU Binutils build. It documents authentication, not a complete
bootstrap installer.

## What counts as matching C

A function counts as matching C only when all of these are true:

1. The source-policy result is `PURE_C`.
2. The original assembly target is excluded and the C object is the sole linked
   owner.
3. Address, size, and reviewed load-relevant relocations satisfy the accepted
   contract.
4. The linked target bytes equal the baserom bytes.
5. The complete rebuilt ROM equals the baserom.

A `.c` file with inline assembly or another assembler escape hatch is
`HYBRID_C`. It may be exact, but it does not count as matching C. Read
[the source policy](docs/SOURCE_POLICY.md) for the mechanical classifications.
Use `.\tools\status.ps1 --snapshot` for a quick reading of retained verified artifacts.
Use `.\tools\status.ps1` to authenticate today's sources against that proof. Both
commands select the pinned Node executable; the latter also runs source classification.

Matching, structural, and semantic evidence remain separate. Exact machine code
does not prove a descriptive function name, field name, or gameplay explanation.

## Pick the right workflow

- **Ordinary matching:** keep the accepted owner, boundary, placement, linker
  rules, and pinned toolchain unchanged; follow
  [docs/WORKFLOW.md](docs/WORKFLOW.md).
- **Structural work:** boundaries, segments, overlays, executable extent,
  ownership, linker layout, and toolchain-contract changes require
  [docs/AUDIT.md](docs/AUDIT.md).
- **Semantic research:** establish names or behavior with evidence appropriate
  to the claim. Semantic uncertainty does not block a byte match.
- **Modified-game work:** preserve a known-exact retail baseline, then validate
  intentional differences with changed-byte, layout, and runtime tests.
- **Total Resolver work:** first read
  `tools/total_resolver/AGENTS.md`; Project64 is not required by the normal
  build or verifier.

## Main commands

| Command | Purpose |
| --- | --- |
| `node tools/build.js` | Establish a missing setup baseline; final wave verification builds CURRENT when needed. Never run per function. |
| `node tools/diff.js <symbol>` | Compile and link one active target; report instruction diagnostics and authoritative linked-byte equality. |
| `node tools/source_policy.js --target <symbol>` | Classify one active source; classification alone does not prove a match. |
| `node tools/verify.js --target <symbol> --require-pure` | Full verifier with a target purity assertion; only an alternative final command for a standalone one-function wave. |
| `node tools/verify.js` | Run once for the complete wave; check each wave target's final source class. Verify changed completed-wave integration inputs. |
| `.\tools\status.ps1 --snapshot` | Inspect the retained reports and ROM, without a current-source claim. |
| `.\tools\status.ps1` | Authenticate the current source tree and compare it to the retained acceptance. |
| `node tools/check_source_checkout.js` | Check that the staged source and header files reproduce the retained accepted bytes in a fresh Git checkout. Use after staging an accepted wave or changing checkout rules. |
| `node tools/test.js` | Run the required routine tooling regression manifest; this does not replace canonical verification. |
| `node tools/audit.js` | Run heavyweight structural verification for structural tasks. |

`tools/match.js` is an optional candidate-generation and diagnostic workbench.
Its exact-looking scratch results are never acceptance. See
[the matching workbench reference](docs/MATCHING_WORKBENCH.md) and
`node tools/match.js --help`.

## Architecture & layout note

The current per-function `.c` source layout and Windows/Node verification harness are intentional
Phase-2 matching scaffolding designed for high-parallelism, independent function matching with
strict per-target byte, ownership, relocation, and C-interface verification. Once the ROM reaches
100% matching C, follow-up modernization is planned to reunify translation units into idiomatic
source files and streamline the build system.

## Repository hygiene

ROMs, rebuilt ROMs, objects, maps, compiler output, generated reports,
workbench databases, local toolchains, runtime captures, and machine-specific
configuration remain untracked. Routine generated output belongs under
`build/`, `dist/`, or `scratch/`.

Keep the clean-room boundary: external decompilations can supply leads to verify
independently, but do not copy their source expression, comments,
configuration, or documentation into this repository.

## Documentation map

Read only what the task needs:

1. [AGENTS.md](AGENTS.md) — durable project rules.
2. [docs/WORKFLOW.md](docs/WORKFLOW.md) — the normal matching loop.
3. [docs/SOURCE_POLICY.md](docs/SOURCE_POLICY.md) — source classifications.
4. [docs/NEXT_STEPS.md](docs/NEXT_STEPS.md) — active priorities.
5. The relevant subsystem, dossier, toolchain, or research document.

Useful optional references are
[docs/MATCHING_WORKBENCH.md](docs/MATCHING_WORKBENCH.md) for candidate research,
[docs/KMC_GCC_MATCHING_NOTES.md](docs/KMC_GCC_MATCHING_NOTES.md) for reproduced
compiler-matching observations, [tools/README.md](tools/README.md) for the tool
index, and
[the private matching-worker prompt guide](docs/templates/matching-c-agent-prompt-guide.md)
for assigned matching work.
