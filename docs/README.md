# docs

Curated decomp documentation belongs here. Historical reports, superseded plans,
and trial dossiers for already-matched functions are pruned from `HEAD` and
remain recoverable via Git history (`git log --all -- <path>`).

Use the repository guide's task-scoped read order:

1. `../AGENTS.md`
2. `WORKFLOW.md`
3. `SOURCE_POLICY.md`
4. `NEXT_STEPS.md`
5. only the relevant subsystem, toolchain, audit, or research document

Read `AUDIT.md` only for structural work or when explicitly assigned. Total
Resolver work has an additional mandatory guide at
`../tools/total_resolver/AGENTS.md`.

## Consolidated System Docs (`subsystems/`)

- [boot-and-resource-system.md](subsystems/boot-and-resource-system.md) - boot entry, resource allocator/archive loader, LZSS & Huffman/DEFLATE/LZHUF codecs, display-list emitters, and state/command dispatch (`0x00001000..0x00011000`).
- [rom-code-chunk-map.md](subsystems/rom-code-chunk-map.md) - consolidated subsystem & cluster map of Rev 0 code chunks 1–47 (`0x00011000..0x00301000`).
- [rom-data-territory-map.md](subsystems/rom-data-territory-map.md) - consolidated map of Rev 0 non-code data territory (`0x00301000+`, Sections A/B/C and audio/asset pools).
- [cutscene-animation-vm-runtime.md](subsystems/cutscene-animation-vm-runtime.md) - cutscene animation VM runtime architecture.
- [map-ai-eset-runtime.md](subsystems/map-ai-eset-runtime.md) - map AI / ESET runtime architecture.

## Core Guides & References

- `WORKFLOW.md` - unified matching and verification workflow.
- `INTEGRATION.md` - canonical integration, staging (`tools/stage_wave.js`), and verification checklist.
- `SOURCE_POLICY.md` - `PURE_C` vs `HYBRID_C` classification and preprocessor rules.
- `NEXT_STEPS.md` - current assignment boundaries, unresolved goals, and standing priorities.
- `TOOLCHAIN.md` - authenticated KMC GCC 2.7.2 / GNU Binutils 2.6 production setup.
- `PLATFORM.md` - structural inventory and compact historical milestone index.
- `REV0_SCOPE.md` - Rev 0 ROM identity, coverage ledger, and exact rebuild snapshot.
- `AUDIT.md` - heavyweight structural audit procedure.
- `MATCHING_WORKBENCH.md` - diagnostic workbench (`tools/match.js`) reference.
- `KMC_GCC_MATCHING_NOTES.md` - experimentally reproduced KMC GCC 2.7.2 matching notes.
- `FULL_ROM_SOURCE_MANIFEST.md` - full-ROM source ownership policy.
- `dossiers/func-000135a0.md` - worked exact-C example showing how source order, locals, widths, and expression shape affect codegen.
- `matching-c/compiler-lessons.json` - indexed compiler-behavior lessons and reuse examples (paired with retained dossiers/candidates).
- `research/how-matching-works-20261117.md` - matching methodology and worked examples.
- `templates/matching-c-agent-prompt-guide.md` - concise guidance and prompt template for one-function matching workers.

Run `.\tools\status.ps1` for current generated progress and `node tools/match.js --help` for workbench commands.
