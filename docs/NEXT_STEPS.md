# OB64 Decomp: Next Steps

Updated December 14, 2026. Historical wave-by-wave matching logs are archived in Git history (`git log -- docs/NEXT_STEPS.md`). Run `.\tools\status.ps1` or `node tools/progress.js` for live generated progress counts.

## Completed Program Phases

- **Phase 1 Matching Complete (`eb81406e`, `e1978104`):**
  - Closed 100% of KMC `-O2` game C (`48/49` modules at 100%), KMC `-O0` boot C (`func_0000FC80`, `boot_subsystem_init_and_dispatch`), `__osSpSetStatus`, and 24 SGI IDO 5.3 C/math library functions via Pro-approved `compilerProfiles` (`config/compiler-profiles.json`, `config/ido-5.3-toolchain.json`, `tools/lib/compiler_profiles.js`).
  - Documented all remaining permanent hand-written MIPS assembly rows (`46` rows, `7,324` B), `7` deferred library rows (`1,784` B), the `16` B retained row-35 assembly tail, and retirement of all legacy `HYBRID_C` targets (`0` remaining) in [PERMANENT_ASM.md](PERMANENT_ASM.md).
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

- **Phase 4 Purist Remediation Complete (`cdc53d90`):**
  - Eliminated all `51` hardcoded `.data` RAM pointers (`0` unrelocated `.data` pointers across TU-owned `.rodata`/`.data`), retired `945+` duplicate aliases and promoted `74` functions from `static` to `GLOBAL`, removed all `#define FIELD` raw-offset macros (`0` remaining in `src/` and `include/`), migrated `413` additional `.rodata`/`.data` rows, renamed `402` gameplay files with `411` ASCII module header comments, and aligned `objdiff` and `tools/test.js`.
- **Phase 5 and Phase 6 Shiftability, Functional Mod Builder, and RPG Data Readability Complete (local working tree):**
  - **Whole-game mutual shiftability (`tools/check_shiftable.js`, `tools/lib/n64_rom.js`):** Multi-pass mutual resident, co-resident, and globally unique C symbol propagation (`49/49` scopes, `0` `SHN_ABS` pins, `0` stationary cross-scope C calls/data references, `0` unrelocated `.data`/`.rodata`/unclaimed-ASM RAM pointers across shiftable scopes, `0` pairwise overlaps across all `11` physical overlay groups and co-resident direct-DMA slab pairs).
  - **Remaining gameplay pointer tables and `dataRowCuts`:** Migrated `data_00064be0.s` (`Row 1282`, `6,632` B, `14` slices), `ovl_08` `data_0014DE88.s` (`Row 2700`, `3,416` B, `14` slices, `72/72` pointer relocations), and all `7` remaining ASM gameplay pointer tables (`5,340` B) into `PURE_C` (`522` TU-owned `.rodata`/`.data` slices totaling `266,732` B across `174` TUs; `0` retail storage interior BSS aliases).
  - **RPG data readability polish:** Renamed `g_random_name_resource_keys` to `g_resident_names` (`155` named `ResidentNames` string fields), annotated `647` RPG table rows (`g_class_records[]`, `g_attack_table[]`, `g_equipment_table[]`, `D_8018E6CC[]`) with column headers and row names, and cleaned `911` address-stamped local symbols.
  - **Functional mod ROM builder (`tools/build_mod.js`, `tests/build_mod.js`):** Compiles modified `PURE_C` scopes, tracks global reverse callers across all `49` scopes, preserves unowned retail `.data` and `.bss` without collision, enforces overlay reservation and co-resident direct-DMA slab disjointness, supports in-place direct-DMA slab patching for RPG balance edits, relocates expanded overlays into the verified `0xFF` ROM tail, and recalculates the CIC-6102 boot CRC.
  - **`objdiff` polish:** Fixed the `4` `SHF_WRITE` `.rodata` units (`99.62%` relaxed code, `70.32%` data; `45.71%` strict `name_address` code).

## Optional Future Polish (Non-Blocking)

- Semantic naming and documentation for remaining `148` N64 boot/OS/audio files and remaining `func_00xxxxxx` symbols.
- Shared header consolidation and struct field refinement across gameplay modules (including grouping unowned `early-boot-linear` `.bss` addresses).
- Optional future research on the `7` deferred non-permanent IDO/JPEG/CRT rows documented in [PERMANENT_ASM.md](PERMANENT_ASM.md).
