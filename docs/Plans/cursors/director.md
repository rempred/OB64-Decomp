# Director handoff (December 12, 2026)

**Baseline (verified exact US Rev 0 ROM via fresh `tools/verify.js --profile --fresh` and shiftable via `tools/check_shiftable.js`).** `0` definite C-interface findings, `0` reviewed interface exceptions, `0` unparsed producers (`48/49` modules at 100%, remaining permanent MIPS assembly and 6 deferred library rows cataloged in [PERMANENT_ASM.md](../../PERMANENT_ASM.md)).

**Phase 1 Matching Complete (`eb81406e`, `e1978104`):**
- Closed 100% of KMC `-O2` game C, KMC `-O0` boot C, `__osSpSetStatus`, and 24 SGI IDO 5.3 library functions via `compilerProfiles` (`kmc-o2`, `kmc-o0`, direct-object `ido-5.3-o2-mips2`).

**Phase 2 Usability, TU Merging, Cleanup, and Shiftability Complete (`a5548b2b` to `557758ad`):**
- Merged `4,134` functions into `343` multi-function TUs, migrated file-local `.rodata`/`.data`/`.bss`/`SHN_COMMON` ownership across `139` TUs, and completed Step 7A Round 1 (`fa73f3e7`) and Round 2 (`557758ad`) idiomatic C cleanup across 100% of all `343` merged TUs.
- Added cross-TU global `VarDecl` checking (`c5a2a591`), refreshed all routine test suites (`2005bfd1`), and verified `+0x10` `.text` non-matching shiftability and overlay budgets across all 49 scopes (`b331192e`, `tools/check_shiftable.js`).

**Phase 3 Gameplay Semantic Naming, Code Documentation, and Modder Guides Complete (Waves 1 to 5):**
- **Wave 1 (`9d2461ff`):** Core RPG rules and battle mechanics (`28` TUs / `543` fns, `249` renames, [character-class-and-equipment.md](../../subsystems/character-class-and-equipment.md), [battle-formulas-and-mechanics.md](../../subsystems/battle-formulas-and-mechanics.md)).
- **Wave 2 (`9bdc8226`):** Army and legion organization (`34` TUs / `376` fns, `300` renames, [army-and-legion-organization.md](../../subsystems/army-and-legion-organization.md)).
- **Wave 3 (`4854eb6e`):** Stage map, strongholds, movement, fatigue, and ESET AI (`31` TUs / `328` fns, `188` renames, [stage-map-strongholds-and-ai.md](../../subsystems/stage-map-strongholds-and-ai.md)).
- **Wave 4 (`a7102ecc`):** Stage map UI, scenario overlays, rewards, recovery, campaign presets, and cutscene VM (`34` TUs / `427` fns, `303` renames, [scenario-menus-rewards-and-cutscenes.md](../../subsystems/scenario-menus-rewards-and-cutscenes.md)).
- **Wave 5 (current):** World map, campaign start/intro/summary, save/pak and name/date menus, chronicle panels, and battle cutscenes/effects (`32` TUs / `496` fns, `346` renames, [world-map-campaign-and-save-systems.md](../../subsystems/world-map-campaign-and-save-systems.md)).
- **Total:** `159` gameplay TUs (`2,170` functions, `1,386` global renames, `6` modder guides). N64 boot (`src/boot/`), OS/`libultra`, audio driver, and low-level 3D/RDP/RSP rendering TUs remain intentionally outside gameplay scope.

**Optional next work:** graphics/animation/boot TU naming if requested, further shared header consolidation, or revisiting the 6 deferred library rows in [PERMANENT_ASM.md](../../PERMANENT_ASM.md).
