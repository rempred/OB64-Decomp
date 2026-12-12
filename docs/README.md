# docs

Curated decomp documentation belongs here. Historical reports, superseded plans,
and trial dossiers for already-matched functions are pruned from `HEAD` and
remain recoverable via Git history (`git log --all -- <path>`).

Use the repository guide's task-scoped read order:

1. [AGENTS.md](../AGENTS.md)
2. [WORKFLOW.md](WORKFLOW.md)
3. [SOURCE_POLICY.md](SOURCE_POLICY.md)
4. [NEXT_STEPS.md](NEXT_STEPS.md)
5. Only the relevant subsystem, toolchain, audit, or research document

Read [AUDIT.md](AUDIT.md) only for structural work or when explicitly assigned.
Total Resolver work has an additional mandatory guide at
[tools/total_resolver/AGENTS.md](../tools/total_resolver/AGENTS.md).

## Gameplay Systems & Modding Guides (`subsystems/`)

- [character-class-and-equipment.md](subsystems/character-class-and-equipment.md): Character/class tables, growth, promotion rules, inventory, items, equipment defaults, event flags, calendar, and Chaos Frame.
- [battle-formulas-and-mechanics.md](subsystems/battle-formulas-and-mechanics.md): Battle setup, damage and hit formulas, terrain/element/alignment modifiers, targeting AI, persuasion, post-battle rewards, and soldier graduation.
- [army-and-legion-organization.md](subsystems/army-and-legion-organization.md): Army and legion organization UI, squad composition, formation checks, class changes, equipment swaps, and shops (`src/ui/dma_00087200/`).
- [stage-map-strongholds-and-ai.md](subsystems/stage-map-strongholds-and-ai.md): Real-time stage map, strongholds, liberation/capture, squad movement, fatigue, legion deployment, clash setup, and ESET AI.
- [scenario-menus-rewards-and-cutscenes.md](subsystems/scenario-menus-rewards-and-cutscenes.md): Stage map UI, scenario setup overlays, special transformations/rewards, paid recovery/shop views, campaign presets, and the 154-opcode cutscene script VM.
- [world-map-campaign-and-save-systems.md](subsystems/world-map-campaign-and-save-systems.md): World map travel and route menus, campaign start/intro/music/summary screens, Controller Pak save/load and name/birthday entry, chronicle panels, and battle cutscenes/effects.

## Engine, Runtime & ROM Reference Docs (`subsystems/`)

- [boot-and-resource-system.md](subsystems/boot-and-resource-system.md): Boot entry, resource allocator/archive loader, LZSS and Huffman/DEFLATE/LZHUF codecs, display-list emitters, and state/command dispatch (`0x00001000..0x00011000`).
- [rom-code-chunk-map.md](subsystems/rom-code-chunk-map.md): Consolidated subsystem and cluster map of Rev 0 code chunks 1 to 47 (`0x00011000..0x00301000`).
- [rom-data-territory-map.md](subsystems/rom-data-territory-map.md): Consolidated map of Rev 0 non-code data territory (`0x00301000+`, Sections A/B/C and audio/asset pools).
- [cutscene-animation-vm-runtime.md](subsystems/cutscene-animation-vm-runtime.md): Cutscene animation VM runtime architecture.
- [map-ai-eset-runtime.md](subsystems/map-ai-eset-runtime.md): Map AI / ESET runtime architecture.

## Core Guides & References

- [WORKFLOW.md](WORKFLOW.md): Unified matching and verification workflow.
- [INTEGRATION.md](INTEGRATION.md): Canonical integration, staging (`tools/stage_wave.js`), and verification checklist.
- [SOURCE_POLICY.md](SOURCE_POLICY.md): `PURE_C` vs `HYBRID_C` classification and preprocessor rules.
- [NEXT_STEPS.md](NEXT_STEPS.md): Completed program milestones and optional future work.
- [PERMANENT_ASM.md](PERMANENT_ASM.md): Catalog of permanent hand-written MIPS assembly and deferred library rows.
- [TOOLCHAIN.md](TOOLCHAIN.md): Authenticated KMC GCC 2.7.2 / GNU Binutils 2.6 / SGI IDO 5.3 production setup.
- [PLATFORM.md](PLATFORM.md): Structural inventory and compact historical milestone index.
- [REV0_SCOPE.md](REV0_SCOPE.md): Rev 0 ROM identity, coverage ledger, and exact rebuild snapshot.
- [AUDIT.md](AUDIT.md): Heavyweight structural audit procedure.
- [MATCHING_WORKBENCH.md](MATCHING_WORKBENCH.md): Diagnostic workbench (`tools/match.js`) reference.
- [KMC_GCC_MATCHING_NOTES.md](KMC_GCC_MATCHING_NOTES.md): Experimentally reproduced KMC GCC 2.7.2 matching notes.
- [FULL_ROM_SOURCE_MANIFEST.md](FULL_ROM_SOURCE_MANIFEST.md): Full-ROM source ownership policy.
- [dossiers/func-000135a0.md](dossiers/func-000135a0.md): Worked exact-C example showing how source order, locals, widths, and expression shape affect codegen.
- [matching-c/compiler-lessons.json](matching-c/compiler-lessons.json): Indexed compiler-behavior lessons for the matching workbench.
- [research/how-matching-works-20261117.md](research/how-matching-works-20261117.md): Matching methodology and worked examples.
- [templates/matching-c-agent-prompt-guide.md](templates/matching-c-agent-prompt-guide.md): Concise guidance and prompt template for one-function matching workers.

Run `.\tools\status.ps1` for current generated progress and `node tools/match.js --help` for workbench commands.
