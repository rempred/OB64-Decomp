# OB64 Decomp: Next Steps

Updated December 12, 2026. Historical wave-by-wave matching logs are archived in Git history (`git log -- docs/NEXT_STEPS.md`). Run `.\tools\status.ps1` or `node tools/progress.js` for live generated progress counts.

## Completed Program Phases

- **Phase 1 Matching Complete (`eb81406e`, `e1978104`):**
  - Closed 100% of KMC `-O2` game C (`48/49` modules at 100%), KMC `-O0` boot C (`func_0000FC80`, `boot_subsystem_init_and_dispatch`), `__osSpSetStatus`, and 24 SGI IDO 5.3 C/math library functions via Pro-approved `compilerProfiles` (`config/compiler-profiles.json`, `config/ido-5.3-toolchain.json`, `tools/lib/compiler_profiles.js`).
  - Documented all remaining permanent hand-written MIPS assembly rows, 6 deferred library rows, and the 3 remaining legacy `HYBRID_C` files in [PERMANENT_ASM.md](PERMANENT_ASM.md).
- **Phase 2 Post-100% Usability, TU Merging, Cleanup, and Shiftability Complete (`a5548b2b` to `557758ad`):**
  - **Steps 6A and 6B (TU Merging and Tier 2 Data/Rodata/BSS):** Merged `4,134` functions into `343` multi-function Translation Units and migrated file-local `.rodata`, `.data`, static `.bss`, and `SHN_COMMON` ownership across `139` TUs (`706` retired linkage aliases).
  - **Step 7A Rounds 1 and 2 (`fa73f3e7`, `557758ad`):** Completed idiomatic C cleanup across 100% of all `343` merged TUs (removing raw byte-offset casts, eliminating `goto` spaghetti, deduplicating local structs, and naming register-style locals).
  - **Step 7B (`c5a2a591`, Pro `APPROVE`):** Added cross-TU global `VarDecl` type compatibility checking in `tools/lib/c_interfaces.js` and `tools/wave_preflight.js`, reconciling `D_800AEE78` and `D_8022D0C0`.
  - **Step 7C (`2005bfd1`, Pro `APPROVE`):** Refreshed routine test fixtures for TU ownership, `compilerProfiles`, and `loaderContext` reuse, and registered `translation-units` and `check-shiftable` in `tools/test.js`.
  - **Step 7D (`b331192e`, Pro `APPROVE`):** Added standalone non-matching shiftability verifier `tools/check_shiftable.js` and `tests/check_shiftable.js`, proving `+0x10` `.text` shiftability and overlay RAM budget compliance across all `49` scopes.
- **Phase 3 Gameplay Semantic Naming, Code Documentation, and Modder Guides Complete (`9d2461ff` to `dfeea873`):**
  - **Gameplay Wave 1 (`9d2461ff`, Core RPG Rules and Battle Mechanics):** `28` TUs / `543` functions (`249` global renames, `+5,592` comment lines), plus [character-class-and-equipment.md](subsystems/character-class-and-equipment.md) and [battle-formulas-and-mechanics.md](subsystems/battle-formulas-and-mechanics.md).
  - **Gameplay Wave 2 (`9bdc8226`, Army and Legion Organization):** `34` TUs / `376` functions (`300` global renames, `+5,115` comment lines), plus [army-and-legion-organization.md](subsystems/army-and-legion-organization.md).
  - **Gameplay Wave 3 (`4854eb6e`, Stage Map, Strongholds, Movement, Fatigue, and ESET AI):** `31` TUs / `328` functions (`188` global renames, `+5,224` comment lines), plus [stage-map-strongholds-and-ai.md](subsystems/stage-map-strongholds-and-ai.md).
  - **Gameplay Wave 4 (`a7102ecc`, Stage Map UI, Scenario Overlays, Rewards, Recovery, Campaign Presets, and Cutscene VM):** `34` TUs / `427` functions (`303` global renames, `+5,862` comment lines), plus [scenario-menus-rewards-and-cutscenes.md](subsystems/scenario-menus-rewards-and-cutscenes.md).
  - **Gameplay Wave 5 (`dfeea873`, World Map, Campaign Start/Intro/Summary, Save/Pak and Name/Date Menus, Chronicle Panels, and Battle Cutscenes/Effects):** `32` TUs / `496` functions (`346` global renames, `+5,068` doc/spacing lines), plus [world-map-campaign-and-save-systems.md](subsystems/world-map-campaign-and-save-systems.md).
  - **Scope boundary:** `159` gameplay TUs (`2,170` functions, `1,386` newly named global functions, `6` modder guides) are named and documented. N64 boot (`src/boot/`), OS/`libultra`, audio driver, and low-level 3D/RDP/RSP rendering TUs remain outside the gameplay documentation scope.

## Optional Future Polish (Non-Blocking)

- Semantic naming and documentation for remaining 3D/RDP/RSP graphics, animation, audio, or N64 boot TUs if desired later.
- Shared header consolidation and struct field refinement across gameplay modules.
- Optional future research on the 6 deferred non-permanent IDO/JPEG/CRT rows documented in [PERMANENT_ASM.md](PERMANENT_ASM.md).
