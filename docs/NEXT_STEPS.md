# OB64 Decomp — Next Steps

## Current queue

Updated December 5, 2026.

- **High-value priority queue (#1–#9) — 84/84 COMPLETE (100% of `config/matching-priorities.json` accepted `PURE_C`) + 227/227 Editor `decomp-interest` targets COMPLETE:**
  - **#7 Legion & Army Organization (`legion-army-organization`, 15/15 `PURE_C`):** Wave 1A (`func_000bbbf0`, `func_000bc0bc`, `func_000c15f0`, `func_000c1d68` [+8 B `tail-admit`], `func_000b8300`, `func_000da514`, `func_000da964`, `func_000b75c8`, `func_000bb8e8`, `func_000be898`, `func_000be964`, `func_000beb18`) + Wave 1B (`func_000bfeec`, `func_000c01dc` [40 B prefix on `.ob64.r1931`], `func_000c2f68`).
  - **#8 Stage-Map Active Legion Gate & Clash Handoff (`legion-stage-deployment`, 5/5 `PURE_C`):** Wave 1B (`func_00118644`, `func_0012AEBC`, `func_0012A1A0`, `func_001186CC`, `func_0012E12C` [`.ob64.r2586`, `sourceObjectPrefix: 20`]).
  - **#9 Post-Battle Soldier Graduation, XP & Stream Reset (`legion-battle-graduation`, 9/9 `PURE_C`):** Wave 1A (`func_002152FC`, `func_00213E30`, `func_002247CC`, `func_00219470`, `func_00213B50`, `func_00213C60`, `func_00214D30`, plus `func_0021D3BC` already covered by multi-owner `func_0021D374`) + Wave 1B (`func_002190AC` via audited same-slab non-boot `retained_literal_references.js` binding to row 4150 `float_002299a0`).
  - **Final Editor `decomp-interest` target (227/227 COMPLETE):** `func_0023B048` (row 4251, 456 B `PURE_C` + audited 16 B slab-end zero `retainedPaddingCuts` entry in `cold-boot-loader-0023a3a0`).
- **Phase 2A Wave 1 — 100% Completion of `resource-loader-0022a280`, `ovl_11`, `ovl_12`, and `.ob64.r4156` (+24 `PURE_C`):**
  - **100% `resource-loader-0022a280`:** `func_002397D4` (with `const void *` comparator companions `func_00239B74`, `func_00239B84`, `func_001F0F5C`).
  - **100% `ovl_11` & `ovl_12`:** `func_0025DFE0` (closes `ovl_11`; confirmed `ovl_12` already 100% covered by multi-owner C producers).
  - **`resource-loader-00213b10` Batches 1–2 (+22 `PURE_C`):** `func_0021D784`, `func_0021D7A8`, `func_0021D7CC` (+8 B zero cut), `func_0021B3E8` (closes 100% C ownership of `.ob64.r4156`), `func_0021C074`, `func_0021488C`, `func_00214750`, `func_00214BDC`, `func_0021495C` (0 B `.rodata`), `func_0021C5B0` (reconciled `battle_callbacks.h` slot 1 + `func_0020BD2C`/`func_0023B23C`), `func_00226654`, `func_00224930`, `func_002254F8`, `func_002256CC`, `func_00224D18` (+12 B zero cut), `func_00226AFC`, `func_00224AE0`, `func_002267A8`, `func_00224F30`, `func_00225214`, `func_00226060`, and `func_00226D18`, with shared [battle_effect_updates.h](../include/game/battle_effect_updates.h) and [battle_roster_replacement.h](../include/game/battle_roster_replacement.h).
  - **Verified baseline (`3ba29009`, `tools/audit.js` PASS):** `3,577` `PURE_C` functions / `1,256,076` B.
- **Super-Wave 2 — 100% Battle Engine (`resource-loader-00213b10` + `resource-loader-0022a280`, `0x213B10..0x23A3A0`) COMPLETE + 25 Resident Core Engine (`cold-boot-loader-00040e80`) Functions (+35 `PURE_C`, +22,732 B):**
  - **Final 10 Battle Engine functions (100% `resource-loader-00213b10`):** `func_0021AE6C` (row 4022, audited 80 B non-boot `retained_literal_references.js` -> row 4155 `float_00229a60.s` with partition-bounds/straddle-rejection proof checks + 22 negative controls), `func_00217FB0`, `func_002187BC`, `func_0021A5C8`, `func_0021A9B4`, `func_00219F0C`, `func_0021765C`, `func_002272F8`, `func_00227870`, and `func_00216A38` (3,108 B), with shared [battle_scene_steps.h](../include/game/battle_scene_steps.h) and ANSI-reconciled `func_00054e24` / [panel_rect_call.h](../include/game/panel_rect_call.h) (removing 6 old-style baseline limitations).
  - **25 Resident Core Engine (`cold-boot-loader-00040e80`) functions (Batches 1–2):** `func_00041e80`, `func_00041910`, `func_00041f48`, `func_00042050` (+8 B zero cut), `func_00041ec0`, `func_00041fc8`, `func_00040e90` (`compilerTextFunctions` with local `func_00040F70`), `func_00041674`, `func_00042c5c` (+8 B), `func_000497bc` (+4 B), `func_000499cc` (+4 B), `func_00045bec` (+8 B), `func_00042b2c` (+4 B), `func_000428fc`, `func_000493d4` (+4 B), `func_0004e010`, `func_00042168`, `func_000422c4`, `func_0004e834`, `func_00048510`, `func_0004c848`, `func_0004cb6c`, `func_0004e448`, `func_00048b44`, and `func_0004f3c8`.
  - **Verified baseline (`c552d893`, `tools/audit.js` PASS):** `3,612` `PURE_C` functions / `1,278,808` B.
- **Super-Wave 3 — 100% Resident Core Engine (`cold-boot-loader-00040e80`, all 456/456 covered code-owner rows / 454 distinct target symbols) COMPLETE (+26 `PURE_C`, +37,312 B):**
  - **26 Resident Core Engine functions (`p2b2`–`p2b6`):** `func_0004eb64`, `func_0004ec3c`, `func_00050620`, `func_000508b0`, `func_00050d20`, `func_0005148c` (+4 B zero cut), `func_000514ec`, `func_000515b0`, `func_00051674`, `func_00051738` (48 B switch table in `.ob64.r1285`), `func_00051940`, `func_00051f74` (reconciled `panel_constructor.h` across 13 callers), `func_00055454` (28 B switch table in `.ob64.r1285` with `discardedTerminalAlignment`), `func_000559f8`, `func_000564d0`, `func_000566f4`, `func_0005ac70` (+12 B zero cut), `func_00050F98` (multi-owner rows 1189–1190 + 216 B switch table in `.ob64.r1285`, achieving 100% C switch-table ownership of row 1285 `table_00066c28`), `func_00052484`, `func_00056adc`, `func_00057b2c`, `func_0005a0f4` (+4 B zero cut + 100% C switch-table ownership of row 1287 `.ob64.r1287`), `func_000535d0` (2,964 B), `func_0004b7c0` (4,116 B, 0 `.rodata`), `func_0004a150` (5,744 B, 0 `.rodata`), and `func_00058478` (7,096 B, 0 `.rodata`).
  - **Verified baseline (`9157ca9a`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):** `3,638` `PURE_C` functions / `1,316,120` B.
- **Super-Wave 4 — 69 Stage Map / Stronghold / Deployment (`ovl_07`) Functions (+69 `PURE_C`, +59,924 B, zero changes to `tools/`):**
  - **69 `ovl_07` functions (`p2c1`–`p2c8`, `p2c11`–`p2c12`):** brings `ovl_07` to 291/297 physical code rows (98.0%), with multi-function owners `func_00131660` (+ `static func_001316D0`, row 2458) and `func_001361FC` (+ `static func_00136738`, row 2494), 100% C switch-table ownership of rows 2566 (`table_00142B78`), 2591 (`table_00143028`), and all switch tables of row 2605 (`table_00144A08`), 6 append-only zero padding cuts (2 leading: rows 2388/2413; 4 terminal: rows 2224/2291/2467/2482), and shared headers (`stage_map_*.h`, `texture_load_calls.h`, `movement_queue_entry.h`).
  - **Verified baseline (`d244b893`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):** `3,707` `PURE_C` functions / `1,376,044` B.
- **Super-Wave 5 — 100% Stage Map / Stronghold / Deployment (`ovl_07`, all 297/297 physical code rows) COMPLETE + `cold-boot-loader-0023b220` Batch 2/2 + `ovl_10` Batch 1/5 (+20 `PURE_C`, +31,892 B):**
  - **Final 5 `ovl_07` functions (100% `ovl_07`):** `func_00104E34` (504 B switch table achieving 100% C ownership of `.ob64.r2546` alongside `func_00102FA0` via audited `auxiliary_projection.js` shared final-tail support + real 2-target linked map test), `func_00113C8C` (4,020 B + 32 B same-overlay literal pool in row 2561 via audited `retained_literal_references.js` same-overlay descriptor binding + 33 negative controls), `func_00115440` (7,784 B + 8 B terminal zero cut on row 2303), multi-owner `func_00110160` (4,868 B across rows 2288–2289 + 24 B switch table on `.ob64.r2559`), and `func_0011E750` (3,928 B + 100% C ownership of `.ob64.r2568`).
  - **`cold-boot-loader-0023b220` Batch 2/2 (3 functions, 7,160 B):** `func_0023BA34`, `func_0023C114`, `func_00241BE8` with shared `cold_boot_task.h`.
  - **`ovl_10` Batch 1/5 (12 functions, 2,496 B):** multi-owner `func_001F0F90` (rows 3669–3670), `func_001F1E18`, `func_001F3AE8`, `func_001FFBFC` + `func_001FFCC8` + `func_001FFDA4` (100% C switch-table ownership of row 3981 `table_00213620`), `func_00202330`, `func_00202CE8`, `func_0020D4C8`, `func_0020DA30`, `func_0020F1FC`, and `func_00210598`.
  - **Verified baseline (`35d8df04`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):** `3,727` `PURE_C` functions / `1,407,936` B.
- **Super-Wave 6 — 100% `cold-boot-loader-0023b220` + 100% `ovl_10` + 100% `ovl_00` COMPLETE + `cold-boot-loader-00071280` Batch 1/2 + `tools/progress.js` & Live `README.md` Progress Chart (+61 `PURE_C`, +48,436 B):**
  - **100% `cold-boot-loader-0023b220` (`p2d1`, 14 functions):** `func_0023B66C` (+8 B zero cut row 4265), `func_0023B6C4`, `func_0023D544`, `func_0023DCC0`, `func_0023E9E0`, `func_0023F068`, `func_0023F238`, `func_0023F638`, `func_0023FDCC`, `func_002410A0`, `func_002418A8`, `func_002424A4` (`.ob64.r4355` switch table), `func_00242850`, and `func_00242B70`.
  - **100% `ovl_10` (`p2e2`–`p2e5`, 27 functions):** `func_001F1F20`, `func_001F23CC`, `func_001F32C0`, `func_001F7148` + `func_001F7370` + `func_001F7584` + `func_001F7828` (100% C switch-table ownership of row 3976 `.ob64.r3976`), `func_001F8BDC` (+4 B zero cut row 3709), `func_001FADA4` (100% row 3978 `.ob64.r3978`), `func_001FAF0C`, `func_001FF5EC`, `func_00202E44`, `func_0020934C`, `func_002094F8`, `func_00210200`, `func_00210970`, `func_001F265C` (`.ob64.r3974` + 4 B tail), `func_001F91E8`, `func_001F9E00`, `func_001FC538`, `func_001FF2F0`, `func_00209CAC`, `func_001F962C`, multi-owner `func_002006E8` (rows 3755–3756, 2,592 B), `func_002023A4` (208 B odd-double literal pool in row 3983 via audited `trailingZeroPaddingBytes: 8` + 50 negative controls in `tests/retained_literal_nonboot.js`), `func_001FB32C` (4,240 B), and `func_001FDEC8` (2,900 B).
  - **100% `ovl_00` (`p2f1`, 9 functions):** `func_00066e10`, `func_000670dc` + `func_00067600` (`.ob64.r1311` switch tables), `func_00067320` (+12 B zero cut row 1291), `func_00067844`, `func_00067b48`, `func_00067da4`, `func_000680f0`, and `func_000687bc`.
  - **`cold-boot-loader-00071280` Batch 1/2 (`p2f4`, 11 functions):** `func_00071344`, `func_00071744`, `func_00074974`, `func_00074a9c`, `func_000754a0`, `func_00075b9c`, `func_00075f78`, `func_00076b64`, `func_00076c2c`, `func_00077770`, and `func_00078038`.
  - **Live Progress Tooling (`tools/progress.js`, `tests/progress.js`, `README.md`, `tools/ci_non_rom_checks.js`, `.github/workflows/ci-non-rom.yml`):** zero-baserom tracked-config progress reporter (`< 2,000` chars Discord summary + synced opening chart in `README.md` + GitHub Actions `$GITHUB_STEP_SUMMARY`).
  - **Verified baseline (`225bd5f0`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):** `3,788` `PURE_C` functions / `1,456,372` B (`6` `HYBRID_C` / `792` B; `0` definite C-interface findings; `0` reviewed exceptions; exact US Rev 0 ROM).
- **Super-Wave 7 — 100% `ovl_01` + 100% `ovl_17` + 100% `cold-boot-loader-00071280` + 100% `ovl_14` + 100% `ovl_04` COMPLETE (18/49 modules at 100%) + `cold-boot-loader-00079730` Batches 1–3 (+90 `PURE_C`, +64,372 B):**
  - **100% `ovl_01` (`p2f2`, 11 functions):** `func_0006e660` (`.ob64.r1357` switch table), `func_0006e7a4`, `func_0006e908`, `func_0006ec90`, `func_0006ef68`, `func_0006f588`, `func_0006f8dc`, `func_0006f9bc`, `func_0006faf0`, `func_00070114`, and `func_000706c8`.
  - **100% `ovl_17` (`p2f3`, 12 functions):** `func_00068ec0`, `func_00069484`, `func_00069900`, `func_0006a628`, `func_0006af64`, `func_0006b11c`, `func_0006b488` (audited schema-2 partial final `auxiliaryProjection` across `.ob64.r1335` 180 B complete + `.ob64.r1336` 4 B prefix / 28 B payload / 100 B tail + `tests/auxiliary_partial_final_projection.js` production round-trip & 20 negative controls), `func_0006c4ec`, `func_0006ce7c`, `func_0006d2f8` (+8 B zero cut row 1327), `func_0006d3d0`, and `func_0006d634`.
  - **100% `cold-boot-loader-00071280` (`p2f5`, 4 functions):** `func_00071e00` (`.ob64.r1411` 512 B, 4 switch tables), `func_0007315c` (`.ob64.r1413` 1,692 B prefix + 4 B preserved tail), `func_00076cdc` (`.ob64.r1421` 476 B + `discardedTerminalAlignment`), and `func_00077b9c`.
  - **100% `ovl_14` (14 functions) + 100% `ovl_04` (5 functions) (`p2h1`, 19 functions):** `func_00282198`, `func_00282580`, `func_00282B84`, `func_00282F58` (+12 B zero cut row 5078), `func_00283714`, `func_002839A0`, `func_00283AD4`, `func_00283C30`, `func_00283D94` (+12 B zero cut row 5106), `func_00284080`, `func_00284288`, `func_00284B5C`, `func_002854B4`, `func_00285D90`, `func_000fa180`, `func_000fa33c`, `func_000fa3dc`, `func_000fa56c` (+4 B zero cut row 2121), and `func_000fa680`.
  - **`cold-boot-loader-00079730` Batches 1–3 (`p2g1`–`p2g3`, 44 functions):** 44 functions across `0x079730..0x0834f8` (+8 B row 1449, +8 B row 1468, +12 B row 1470), bringing `cold-boot-loader-00079730` to 68.5% with Batch 4 in flight.
  - **Audit tooling (`tools/audit.js`, `tools/lib/current_workflow.js`, `tests/audit_relocation_policy.js`):** switched `tools/audit.js` to parallel `prepareContextAsync` + `verifyCurrentAsync` and restored full parallel `prepareContextAsync` closing input seal in `verifyCurrentAsync`.
  - **Verified baseline (`55ae999f`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):** `3,878` `PURE_C` functions / `1,520,744` B (`6` `HYBRID_C` / `792` B; `0` definite C-interface findings; `0` reviewed exceptions; exact US Rev 0 ROM).
- **Verification & Audit Speedup (`2b362d2e`, `tools/audit.js` PASS, Astra `xhigh` `APPROVE`):**
  - Added parallel proof workers (`tools/lib/proof_worker.js`), overlapped `verify-current-output` + `c-interface-consistency` and `verify-classification` prelude, private WeakMap layout handoff, pooled CPP scratch dirs, lazy `linkedElf` proof checks, and `tests/verification_performance.js` (14 checks); added explicit anti-speculative-hardening tooling-review rule to `AGENTS.md`.
- **Super-Wave 8A — 100% `cold-boot-loader-00079730` + 100% `resource-dispatcher-002a8d20` COMPLETE (20/49 modules at 100%) + `ovl_02` (21/22, 99.95%) + `scenario-loader-00171ea0` (6/8, 86.9%) (+43 `PURE_C`, +49,044 B):**
  - **100% `cold-boot-loader-00079730` (`p2g4` Batch 4/4, 2 functions / 15,544 B):** multi-owner `func_0007ffac` (rows 1458–1459) and `func_00079e7c` (row 1425 + 556 B rodata prefix on `.ob64.r1496`).
  - **100% `resource-dispatcher-002a8d20` (`p2h7`, 14 functions / 8,772 B):** `func_002A8F24`, `func_002A99D0`, `func_002A9AD0`, `func_002AA1EC`, `func_002AA62C`, `func_002AB2A8`, `func_002AC14C`, `func_002AD7B0`, `func_002ADA48` (+12 B `tail-admit` row 5506), `func_002ADA80`, `func_002ADAB4`, `func_002ADAF4`, `func_002ADF30`, and `func_002AE1A4`, with shared [resource_dispatcher.h](../include/game/resource_dispatcher.h) and [resource_dispatcher_types.h](../include/game/resource_dispatcher_types.h).
  - **`ovl_02` (`p2h2`, 21/22 functions / 12,764 B -> 99.95%):** 21 functions in `src/overlays/descriptor_02/` (+12 B `tail-admit` row 1961 `func_000e495c`, switch tables on `.ob64.r2005`, shared `ovl02_*.h` headers; only row 1973 `func_000E595C` 4 B leading-zero boundary deferred to structural batch).
  - **`scenario-loader-00171ea0` (`p2h10`, 6/8 functions / 11,988 B -> 86.9%):** `func_001726A0`, `func_001742D0`, `func_0017456C` (12 B preserved prefix + switch table on `.ob64.r2943`), `func_001752A8`, `func_00175B9C`, and `func_00175C44`, with shared [scenario_loader_171ea0.h](../include/game/scenario_loader_171ea0.h) and [scenario_panel_rect.h](../include/game/scenario_panel_rect.h).
  - **Verified baseline (`9779da4d`, `tools/verify.js --fresh` PASS):** `3,921` `PURE_C` functions / `1,569,788` B (`6` `HYBRID_C` / `792` B; `0` definite C-interface findings; `0` reviewed exceptions; `64.3%` overall; `20/49` modules at 100%; exact US Rev 0 ROM).
- **Super-Wave 8B — +70 `PURE_C` across 6 Subsystems (`66.5%` overall / `3,997` matched functions, +54,124 B):**
  - **`scenario-loader-001a4c10` (`p2h9`, 11/12 functions -> `97.8%`):** `func_001A4C10` (`.ob64.r3178` 52 B switch table + `discardedTerminalAlignment: 4`), `func_001A5388`, `func_001A5968`, `func_001A5BCC`, `func_001A612C`, `func_001A62F4`, `func_001A6D5C`, `func_001A7AC0`, `func_001A7D74`, `func_001A80EC`, and `func_001A838C` (only `func_001A59F0` deferred for `logical_functions.js` comment-line `.word` regex fix).
  - **`ovl18-table-loader-001c3300` & `001c9050` (`p2h5`, 14 single-function zero-rodata targets):** `func_001C3300`, `func_001C332C`, `func_001C3534`, `func_001C3584`, `func_001C35E0`, `func_001C3D14`, `func_001C3E0C`, `func_001C48B0`, `func_001C4FF4`, `func_001C5034`, `func_001C5208`, `func_001C5280`, `func_001C55E8`, and `func_001C91A8` (with reconciled `func_00147D44` `s32` return in `func_00128050`).
  - **`boot-resource-loader-0003f1b0` & `scenario-loader-001a2c20` (`p2h6`, 15 ordinary targets -> `50.2%` / `91.5%`):** `func_0003f1b0`, `func_0003f27c`, `func_0003f3c4`, `func_0003fa18`, `func_0003feb4`, `func_001A2C20`, `func_001A2CA0`, `func_001A2F38`, `func_001A3180`, `func_001A32CC`, `func_001A3358`, `func_001A3404`, `func_001A3490`, `func_001A3768`, and `func_001A4020`.
  - **`ovl_16` (`p2h4`, 13 zero-rodata ordinary targets -> `72.1%`):** `func_0027A0BC`, `func_0027A23C`, `func_0027A320`, `func_0027A488`, `func_0027ADD4`, `func_0027D68C`, `func_0027DF68`, `func_0027EC18`, `func_0027EEE0`, `func_0027F0EC`, `func_0027F234`, `func_0027F3EC`, and `func_0027F778` (with reconciled `func_00040FF4` `s32` return across callers).
  - **`ovl_06` (`p2h3`, 13 ordinary targets -> `81.2%`):** `func_000fa788` (`.ob64.r2205` 84 B switch table + `discardedTerminalAlignment: 4`), `func_000fb104`, `func_000fbb6c`, `func_000fcd70`, `func_000FD77C`, `func_000FDFA0`, `func_000FE370` (`.ob64.r2212` 20 B switch table + `discardedTerminalAlignment: 4`), `func_000fed00`, `func_000ff018` + `func_000ff894` (bound `func_00011170` at `0x80080D70`), `func_000ff6a4`, `func_000ffdfc`, and `func_00100080`.
  - **`scenario-loader-00177ed0` (`p2h11`, 4 ordinary targets -> `83.7%`, 12,024 B):** `func_00178A44`, `func_0017A504`, `func_0017A660`, and `func_0017B984` (`.ob64.r2970` complete 24 B switch table), with reconciled `func_0015F964` 5-arg ABI.
  - **Verified baseline (`60fcf4da`, `tools/verify.js --fresh` PASS in `411.7 s` under 3-worker load):** `3,991` `PURE_C` functions / `1,623,912` B (`6` `HYBRID_C` / `792` B; `0` definite C-interface findings; `0` reviewed exceptions; `66.5%` overall; `20/49` modules at 100%; exact US Rev 0 ROM).
- **Wave 9S — 100% `ovl_02` + 100% `scenario-loader-001a4c10` + 100% `scenario-loader-001a2c20` + 100% `scenario-loader-00177ed0` COMPLETE (`24/49` modules at 100%, `4,005` matched functions / `66.7%` overall) (+8 `PURE_C`, +4,160 B):**
  - **4 modules closed to 100% (`24/49` total):**
    - **`ovl_02`:** `func_000E5960` (row 1973, +4 B leading zero cut `registered-row1973-leading`).
    - **`scenario-loader-001a4c10`:** `func_001A59F0` (row 3155, via single left-to-right comment scanner fix in `tools/lib/logical_functions.js` + `# /* ... # */` interior-label regression test in `tests/logical_functions.js`).
    - **`scenario-loader-001a2c20`:** `func_001A4270` (row 3144, +12 B leading zero cut `registered-row3144-leading` + `known-entry-or-ownership` body).
    - **`scenario-loader-00177ed0`:** `func_001782C0` (row 2948, +4 B leading cut), `func_00178450` (row 2950, +12 B leading cut), and `func_0017A170` (row 2952, existing `retainedLiteralReferences` on row 2968 `float_0017F910.s`, 16 B).
  - **`boot-resource-loader-0003f1b0` (-> `63.3%`):** `func_0003fe70` (row 805, +8 B leading zero cut `registered-row0805-leading`) and `func_0003ff4c` (row 807, existing `compilerTextFunctions` `internal-call-only` `func_000400D0`, reconciled `func_000E6650.c` / `func_000E87F8.c` via `sound_loader_calls.h`).
  - **Structural tests updated:** `tests/logical_functions.js` (47 negative controls), `tests/boot_initialized_data.js` (+7 explicit `laterAcceptedCuts` fixtures), `tests/manual_load_mappings.js` (reviewed executable-slice total `882`), and `tests/physical_interface.js` (relocation self-containment filter for bounded 2-chunk `multiOwnerScenario`).
  - **Verified baseline (`21346e9a`, `tools/audit.js --profile` PASS in `726.5 s` under 3-worker load, Astra `xhigh` `APPROVE`):** `3,999` `PURE_C` functions / `1,628,072` B (`6` `HYBRID_C` / `792` B; `4,005` matched functions total; `0` definite C-interface findings; `0` reviewed exceptions; `66.7%` overall; `24/49` modules at 100%; exact US Rev 0 ROM).
- **Super-Wave 10 — 100% `scenario-loader-0017f9c0` + 100% `scenario-loader-0018f100` COMPLETE (`26/49` modules at 100%, `4,054` matched functions / `68.9%` overall) + `cold-boot-loader-002447a0` (94.1%) + `scenario-loader-00188b60` (91.9%) (+49 `PURE_C`, +53,764 B):**
  - **100% `scenario-loader-0017f9c0` (`p2h8`, 11 functions) + `scenario-loader-00188b60` (7/8 functions -> 91.9%):** multi-owner `func_0017FF4C` (rows 2975–2976, 4,556 B), `func_00181454` (+12 B `tail-admit` row 2978), `func_0017F9C0`, `func_0017FA04`, `func_0017FAD4`, `func_00181118`, `func_00181648`, `func_00181EB4`, `func_00181F5C`, `func_00181FF0`, `func_00182080`, `func_0018BA8C`, `func_0018C2E0`, `func_0018C4CC`, `func_0018CB54`, `func_0018DC84`, `func_0018E61C`, and `func_0018EBB8` (only `func_0018BAB4` 8 B switch-function terminal suffix deferred for structural review).
  - **100% `scenario-loader-0018f100` (`p2h13`, 12 logical functions / 13 rows, 19,964 B):** multi-owner `func_0018FB30` (rows 3038–3039, 5,700 B), `func_001911E8` (+12 B `tail-admit` row 3041), `func_00191E50` (`.ob64.r3061` 32 B switch table with 168 B prefix + 96 B tail), `func_0019173C`, `func_00192B50`, `func_001936F4`, `func_001942F0`, `func_00194624`, `func_00194AC0`, `func_00194BA8`, `func_00194C50`, and `func_0019510C`.
  - **`cold-boot-loader-002447a0` (`p2h12`, 19/20 functions -> 94.1%):** 100% C switch-table ownership of `.ob64.r4406` (`func_00244E70` + `func_00245208`), `func_0024AF04` (`.ob64.r4410` 64 B switch table + 28 B prefix), `func_00248088` (+12 B `tail-admit` row 4378), plus 15 zero-rodata functions (only `func_00248C20` 192 B cross-owner double pool deferred for structural review).
  - **Verified baseline (`892a28ff`, `tools/verify.js --profile --fresh` PASS):** `4,048` `PURE_C` functions / `1,681,836` B (`6` `HYBRID_C` / `792` B; `4,054` matched functions total; `0` definite C-interface findings; `0` reviewed exceptions; `68.9%` overall; `26/49` modules at 100%; exact US Rev 0 ROM).
- **Repo Polish Pass 1 (`ca89277b`):** removed 10 personal/one-off scripts from `tools/`, sanitized personal names and hardcoded local paths across tracked files (`tools/lib/local_paths.js`, `checkNoLocalUserPaths()` CI guardrail), and added the README architecture & layout note.
- **Super-Wave 11 — 100% `scenario-loader-0019c760` + 100% `scenario-loader-001a9290` COMPLETE (`28/49` modules at 100%, `4,102` matched functions / `71.5%` overall) + `ovl_18` (`98.9%`) (+48 `PURE_C`, +64,012 B):**
  - **100% `scenario-loader-0019c760` (`p2h14`, 13 logical functions / 14 rows, `22,916 B`):** multi-owner `func_001A0264` (rows `3109–3110`, `3,988 B`), `func_0019C760` (`.ob64.r3128` 64 B switch table), `func_0019D64C`, `func_0019E2E0`, `func_0019F830`, `func_0019FF9C`, `func_001A11F8`, `func_001A131C`, `func_001A1440`, `func_001A1B38`, `func_001A215C`, `func_001A2580`, and `func_001A2990`.
  - **100% `scenario-loader-001a9290` (`p2h15`, 14 logical functions / 15 rows, `18,268 B`):** multi-owner `func_001B0F78` (rows `3205–3206`, `248 B`), `func_001AC710` (`.ob64.r3218` 64 B switch table + 24 B `preservedInteriorBefore` on `func_001AD0E4`), `func_001AB7DC`, `func_001AB958`, `func_001ACB98`, `func_001AF188`, `func_001AF8F0`, `func_001AFB74`, `func_001B044C`, `func_001B0B0C`, `func_001B1070`, `func_001B1518`, `func_001B1C8C`, and `func_001B1F18`.
  - **`ovl_18` (`p2h16`, 21/22 ordinary functions -> `98.9%`, `22,828 B`):** 100% C switch-table ownership of row `3378` (`.ob64.r3378`: `func_001BF674`, `func_001BFF9C`, `func_001C0344`) + `compilerTextFunctions` (`fixed-address-call` `func_001C2B30`) on `func_001C2A6C` (row `3368`), plus 17 zero-rodata functions in `src/overlays/descriptor_18/` (only `func_001C216C` row `3361` deferred to structural review).
  - **Verified baseline (`f30da6bd`, `tools/verify.js --profile --fresh` PASS in `551.3 s`):** `4,096` `PURE_C` functions / `1,745,848` B (`6` `HYBRID_C` / `792` B; `4,102` matched functions total; `0` definite C-interface findings; `0` reviewed exceptions; `71.5%` overall; `28/49` modules at 100%; exact US Rev 0 ROM).
- **Repo Polish Pass 2 (`943cebd3`, `Astra-Reviewer` `xhigh` `APPROVE`, `tools/audit.js --profile` PASS, `tools/verify.js --profile --fresh` PASS):** shrunk `config/matching-c-linkage.json` by 87.3% (`16.87 MB -> 2.15 MB`, lossless compact `schemaVersion: 5` via `tools/lib/linkage_format.js`), pruned and pretty-printed `config/c-interface-baseline.json` (`-52.2%`), modularized `tools/lib/phase8_matching_c.js` into 11 strictly acyclic modules under `tools/lib/phase8/`, and tidied `tools/README.md`.
- **Super-Wave 12 — `ovl_08` (`89.6%`, 100% matched in scratch) + `resource-dispatcher-002ae3c0` (`90.7%`) (+69 `PURE_C`, +49,132 B -> `73.5%` / `4,171` matched functions):**
  - **`ovl_08` (`p2h17`, 29 ordinary functions in `src/overlays/descriptor_08/`, `26,204 B`):** 29 zero-rodata functions (+12 B `tail-admit` row `2687` `func_0014AA6C`, shared `ovl08_*.h` headers); the remaining 6 switch-table functions (`func_00145290`, `func_00145538`, `func_001459EC`, `func_00147074`, `func_0014750C`, `func_00149DB0`) are 100% privately matched in scratch pending two-slice row-2700 structural support.
  - **`resource-dispatcher-002ae3c0` (`p2h19`, 40 ordinary functions in `src/lib/`, `22,928 B`):** multi-owner `func_002B0E8C` (rows `5537–5538`), 3 `tail-admit`s (`5550`, `5579`, `5601`), reconciled `s32 func_00011170(float)` across callers and `void func_002B4104(void)` in `func_00284288.c`, shared `dispatch_*.h` headers (`func_002B3494` rows `5557–5558` privately matched for structural integration).
  - **Verified baseline (`0e92ff42`, `tools/verify.js --profile --fresh` PASS in `602.7 s`):** `4,165` `PURE_C` functions / `1,794,980` B (`6` `HYBRID_C` / `792` B; `4,171` matched functions total; `0` definite C-interface findings; `0` reviewed exceptions; `73.5%` overall; `28/49` modules at 100%; exact US Rev 0 ROM).
- **Super-Wave 13 — `scenario-loader-001b2670` (`99.0%`, 100% matched in scratch) + `ovl_03` (`75.4%`) (+36 `PURE_C`, +41,960 B -> `75.2%` / `4,207` matched functions!):**
  - **`scenario-loader-001b2670` (`p2h20`, 14 ordinary functions in `src/lib/`, `23,796 B`):** 14 functions + both switch tables in `.ob64.r3249` (`func_001B29CC` with 176 B `preservedPrefix`; `func_001B6538` with 224 B `preservedInteriorBefore`, 4 B `trailingPaddingBytes`, 8 B `preservedTail`), shared `scenario_1b_*.h` headers (only row `3236` `func_001B762C` 4 B leading zero pad remains for structural wave -> 100%).
  - **`ovl_03` (`p2h18`, 22 ordinary functions in `src/overlays/descriptor_03/`, `18,164 B`):** 22 functions including `func_000ec6d4` switch table on `.ob64.r2112` (16 B `preservedPrefix` + `sourceObjectPrefix` `discardedTerminalAlignment: true`), shared `ovl03_*.h` + `ovl03_blk58.h` headers (5 more matched functions on two-slice row `2113` and rows `2025–2026` banked for structural wave).
  - **Super-Wave 13 (`2b43604c`, `tools/verify.js --profile --fresh` PASS in `511.8 s`):** `4,201` `PURE_C` functions / `1,836,940` B (`6` `HYBRID_C` / `792` B; `4,207` matched functions total; `75.2%` overall; `28/49` modules at 100%; exact US Rev 0 ROM).
- **Structural Wave 14S — 100% `ovl_08` + 100% `scenario-loader-001b2670` + 100% `ovl_18` COMPLETE (`31/49` modules at 100%, `4,219` matched functions / `75.9%` overall) + `ovl_03` (`97.9%`) (+12 `PURE_C`):**
  - **Multi-slice non-executable overlay auxiliary owner support** (`tools/lib/active_targets.js`, `auxiliary_interior.js`, `status_accounting.js`, `phase8/layout_link.js`, `phase8/auxiliary.js`, `phase8/verify.js`): slice-aware owner symbol placement/emission (`ownerSymbolVram`, `ownerSymbolInSlice`, `ownerSymbolSection`, `ownerMultiSlice`), exact multi-slice ELF symbol-section index verification, and untouched sibling-slice linker map verification, covered by `tests/active_targets.js`, `tests/auxiliary_mixed_rodata.js`, and `tests/shared_auxiliary_overlay*.js`.
  - **100% `ovl_08` (`p2h17` final 6 switch-table functions on `.ob64.r2700.s1`):** `func_00145290`, `func_00145538`, `func_001459EC`, `func_00147074`, `func_0014750C`, and `func_00149DB0` (`discardedTerminalAlignment: true` preserving `00 02 05 01` tail).
  - **`ovl_03` -> `97.9%` (4 functions):** `func_000ee8d8`, `func_000F1354` (+ `static func_000F16FC` `fixed-address-call`), and `func_000f44b4` on `.ob64.r2113.s0`, plus `func_000ED530` (row `2025`, `structural-row2025-terminal` 8 B `original-asm-tail` cut).
  - **100% `scenario-loader-001b2670`:** `func_001B7630` (row `3236`, `registered-row3236-leading` 4 B leading zero cut).
  - **100% `ovl_18`:** `func_001C216C` + `LOCAL` `func_001C22CC` (`supplemental-reviewed-body` + `reviewed-local-body`, row `3361`).
  - **Verified baseline (`tools/audit.js --profile` PASS in `626.0 s`, `Astra-Reviewer` `xhigh` `APPROVE`):** `4,213` `PURE_C` functions (`6` `HYBRID_C` / `792` B; `4,219` matched functions total; `0` definite C-interface findings; `0` reviewed exceptions; `75.9%` overall; `31/49` modules at 100%; exact US Rev 0 ROM).
- **Active Phase 2 Queue:**
  - **Immediate local salvage (Super-Wave 15):** 64 ordinary `PURE_C` functions (`+37,604 B`) already privately matched in `build/matching/p2h21..24/ready/` (`loader-dma-0029a4c0`: 36, `ovl_09`: 16, `scenario-loader-00165fc0`: 11, `resource-dispatcher-00286bd0`: 1).
  - **Queued structural wave:** `func_00248C20` (`cold-boot-2447a0` -> **100%**), `func_0018BAB4` (`scenario-188b60` -> **100%**), `func_002A6E50` (`p2h21` row `5432` switch+12B tail), `func_0015DF70` (`p2h22` row `2781` 8B leading pad), `func_0016EC9C` + `func_0016F98C` (`p2h23` rows `2890–2891` 4B leading pads), `func_002B3494` (rows `5557–5558`), `func_000ee058` (row `2026`), `func_000F0F64` (cross-chunk HI16/LO16), and `p2h3`–`p2h6` leftovers.
- **Prior Editor priority queue (#1–#6) — 55/55 COMPLETE (100% accepted `PURE_C`).**
  - **#1 Mission suspend/restore — COMPLETE:** `func_0005b008` (2,140 B) and `func_0005b864` (2,040 B + 4 B `tail-admit`).
  - **#2 Battle damage/healing — COMPLETE (7/7):** `func_00235DC8`, `func_00235FE0`, `func_00234B54`, `func_00234E68`, `func_00239338`, `func_002351D4` (968 B), and `func_0023697C` (3,540 B). Wave 2 also completed the entire `0x2331AC..0x239EC0` battle damage/AI/targeting engine (`func_002331AC` [+12 B `tail-admit`], `func_002335E0` [4 Editor army-hook sites], `func_00233D0C`, `func_00233FF4`, `func_0023431C`, `func_00234544`, `func_002349D0`, `func_00234A88`, `func_002361EC`, `func_0023887C`) plus `func_00222E50` and `func_00227E64`, achieving 100% C switch-table ownership of `.ob64.r4248` (`table_00239ec0.s`) and 100% C ownership of `.ob64.r4164` (`table_0022a1d8.s`).
  - **#3 Story cutscene sound `0x6E` — COMPLETE:** `func_0028308C`.
  - **#4 Army record ownership — COMPLETE (all 41 entries in `config/matching-priorities.json`):** original 33-function program plus `func_0004196c`, `func_001526AC`, `func_00152930`, `func_0021D450` (and `func_002335E0`, closing all 4 remaining army-hook sites there).
  - **#5 Battle target selection — COMPLETE:** `func_00237E2C` (2,412 B) and `func_00238D94` (1,444 B).
  - **#6 Spell/Pedra impact timing — COMPLETE:** `func_002226D4` (1,492 B).
- **Editor `decomp-interest` Wave 3 — +23 `PURE_C` (+19 new ASM → `PURE_C` + 4 Editor `HYBRID_C` → `PURE_C`; 224/227 Editor targets now `PURE_C`):**
  - **New scene/actor/projection/UI/army-hook `PURE_C` (+19):** `func_0029DC0C`, `func_002A0EF0` (multi-owner rows 5366–5367), `func_0029D634`, `func_0029D4F0`, `func_0020FEEC`, `func_0029CBDC`, `func_002A1484`, `func_0029EAFC`, `func_002AE654`, `func_002AEB48`, `func_002B25DC`, `func_002B24F0`, `func_002B118C`, `func_000ea184`, `func_000ea930` (`.ob64.r2005` switch table), `func_000c3dac` (+12 B `tail-admit`), `func_000b86f8`, `func_000b7c7c`, and `func_00153898` (`.ob64.r2853` switch table), with shared projection header [scene_projection.h](../include/game/scene_projection.h).
  - **Editor `HYBRID_C` → `PURE_C` (+4):** `func_002A13EC`, `func_002A0680`, `func_000bf248`, and `func_000c91a0`.
  - **Remaining deferred items:** `func_002A0B14` (queued in Wave 4 hybrid conversion), `func_002B3300` (structural split boundary with `func_002B3494` in final 8 B of row 5557), and `func_0023B048` (16 B trailing zeros exceeds current 12 B `tail-admit` cap).
- **Wave 4 (`HYBRID_C` → `PURE_C` sweep) — COMPLETE (+24 `PURE_C`, 28/35 historical hybrids eliminated; 225/227 Editor `decomp-interest` targets `PURE_C`):**
  - **24 `HYBRID_C` → `PURE_C` conversions:** `func_000c6bec`, `func_002A08C0`, `func_002B0D30`, `func_000bec90`, `func_000bd154`, `func_0009ed1c` (1,184 B display list), `func_0006947c` (+8 B `tail-admit`), `func_002a3198` (+8 B `tail-admit`), `func_0004ed60` (+8 B `tail-admit`, true 2-arg ABI in [launch_config.h](../include/game/launch_config.h)), `func_00067fa8` (+4 B `tail-admit`), `func_000c37ec`, `func_000bfebc`, `func_00008564`, `func_00007688` (with `static func_00007714` via `compilerTextFunctions`), `func_00099b1c` (1,128 B display list), `func_000bc984`, `func_000bcee4`, `func_000bf9c8`, `func_000c4a40` (natural 11-entry switch table on `.ob64.r1931`), `func_000a00f0`, `func_000bf458`, `func_0015DF10`, `func_00007600`, and `func_002A0B14` (final non-structural Editor hybrid, 0 B `.rodata`).
- **Split-boundary structural fix (`original-asm-tail`, audited via `tools/audit.js`) — COMPLETE (+2 `PURE_C`, -1 `HYBRID_C`; 226/227 Editor `decomp-interest` targets now `PURE_C`):**
  - Added opt-in `retainedKind: "original-asm-tail"` on terminal `retainedPaddingCuts` (preserving all 7,242 Phase 5b primary rows with zero row reindexing, strict nonzero + SHA-256 tail authentication, and successor scratch-binding).
  - Converted `boot_bitstream_descriptor_encode` (row 35, 548 B `PURE_C` + 16 B unresolved original-ASM tail) from `HYBRID_C` → `PURE_C`, activated `func_002B3300` (row 5557, 404 B `PURE_C` + 8 B `func_002B3494` preamble), and decoupled `func_000d0150` (row 1877, 548 B `HYBRID_C` + 20 B alignment/`func_000D0380` preamble) from its trailing ASM tail.
  - **6 documented retained hybrids (`792` B total):** 5 hand-written/non-KMC retail ASM or private-ABI SDK routines (`__osPopThread`, `func_0002CB80`, `func_0002CBCC`, `func_0002CD70`, `func_0002DE10`) and 1 internal branch-likely loop hybrid (`func_000d0150`, 548 B).
  - **Remaining deferred Editor item (1/227):** `func_0023B048` (16 B trailing zeros exceeds current 12 B `tail-admit` cap).
  - Verified baseline: `3,524` `PURE_C` functions / `1,219,972` B (`6` `HYBRID_C` / `792` B; 0 definite C-interface findings; 0 reviewed exceptions; exact US Rev 0 ROM via `tools/audit.js`).
- **Boot display-list ownership — COMPLETE.** `emit_rdp_setup_displaylist` (row 148, `0x0000FF60..0x00010110`) is now active `PURE_C` via the `nativeTextTail` schema 2 contract (424-byte function + 8-byte native alignment zero tail, matching the `set_dl_cursor`/`memset` local-label pattern) with its interface reconciled against `func_000f82bc` in [rdp_setup_displaylist.h](../include/game/rdp_setup_displaylist.h). [PR #3 closeout and evidence](https://github.com/rempred/OB64-Decomp/pull/3#issuecomment-7068054145)
- **Open Editor requests.** See the [Editor family list](Plans/editor-function-families-20261120.md) and [workbench target list](../config/matching-priorities.json). Follow the [contributor guide](../CONTRIBUTING.md#find-or-request-a-target) to coordinate a claim.
- **Editor follow-up.** The Editor Director integrated Decomp `87530794` in local editor commit `5b46b47`, with an exact retail export and a corrected class-comparison declaration. The Editor Director previously received all 39 accepted PR #3 functions for integration and feature work and will flag issues with the accepted C. Existing work includes the two audio corrections in cutscene preview and ROM export, audible story playback with resident audio state, and the alternate directional-input mode for branch previews. [PR #3 merge](https://github.com/rempred/OB64-Decomp/commit/fa42b5e8465332ffd9731acbfd37c3fbdf3791cc) · [Prior Editor closeout](https://github.com/rempred/LordlyCaliber/pull/14#issuecomment-7031488087)

## Unresolved source and research scope

- The descriptor serialization program (closed Oct 26, in Git history)
  originally accepted a HYBRID_C encoder; `boot_bitstream_descriptor_encode`
  (548 B) is now accepted `PURE_C` via `original-asm-tail`, while its
  unknown sixteen-byte trailing stub (`.ob64.r0035.s1`) remains verbatim
  original ASM pending future semantic/boundary evidence.
- D450/D484 remain unconverted conditional DDB4 producer evidence. The
  [retained scope roster](Plans/remaining-program-scope-20261011.md) preserves
  their boundaries, explicit interface exclusions and separate semantic gates.
  Its historical worker states do not reopen the completed October program.
- The 2026-09-23 boot decompression trial (in Git history)
  preserves unfinished owners and source experiments outside its accepted wave.
  Licensed LHa reuse was authorized for that library; custom game routines remain
  independently ROM-derived. Unfinished code is not an accepted assembly exception.
- The [frozen-family restart index](RESUMING_FROZEN_FAMILIES.md) and
  [sequential program](Plans/sequential-main-program.md) retain donor provenance,
  source controls and earlier scope. Check later acceptance before selecting any
  historical remainder; their dated assignments and model instructions are superseded.
- Grouped research export remains an optional tooling limitation recorded by the
  completed standard-library program (Oct 17, in Git history).
  Preserve its source evidence; this limitation is not unfinished library matching.

## Tooling and research follow-ups

The five historical C-interface follow-ups (`func_00280398` task-pointer return, `D_801794C8` byte-pointer argument in `func_001F3714`, `func_00151318` signed third argument & `strcpy_0002c950` `s8 *` return, shared `include/common/bcopy.h` for `bcopy`/`memcpy`/`func_00023460`/`func_80093060`, and the four `D_801EF288` equipment selector caller typedefs), the five November 24 test fixture repairs (`c_interface_prospective`, `boot_initialized_data`, `owner_function_groups`, `late_jump_trace`, and `matching_knowledge` E04 drift handling), and `emit_rdp_setup_displaylist` boot display-list activation are completed and verified byte-identical.

The permanent caller check parses every current compiler input and enforces an empty exception list. The L4 DMA supplier remains a research question pending natural execution of its factory call. Use the current
[private diagnostic workflow](WORKFLOW.md#private-candidate-workers) for candidate
iteration; it now limits work to the target and consumed inputs. The October 2
throughput reports describe an older execution path, not a current bottleneck list.
Later October 29 acceptance (and the Dec 1 parallelized pipeline at `3c6f014b`, ~8.5 min full fresh verify) completed
fresh normal verification in under fifteen minutes, so the old timing goals are
not carried forward as unfinished queue items. Any further performance proposal
needs measurements of the current relevant command, without weakening acceptance.

Retained future directions, subject to concrete scope and evidence:

- Evidence-backed shared-type/header consolidation and knowledge reuse. The
  initial knowledge/declaration rollout
  is complete; cross-target lookup remains opt-in because usefulness thresholds
  were not met. Broader automatic retrieval remains follow-up work.
- Documentation/intake and archive curation preserving useful source pairs,
  counterexamples, complete producer context and resolvable references.
- A reviewed ready-batch acceptance proposal preserving coupled producers,
  structural dependencies and full-wave reporting; current wave rules still apply.
- Bounded permuter, duplicate-family and original-object-boundary experiments.
  The matching-methods studies
  retains completed studies and follow-ups; another allocator-family study needs
  a new causal or semantic lead.

Tooling changes retain Director approval, focused adversarial tests, independent
review and their applicable audit. Preserve content-based authentication and the
pinned production compiler. This queue authorizes neither cached acceptance
verdicts nor antivirus exclusions nor a new source-equivalence class.

## Matching priorities: LordlyCaliber leverage

Choose targets for the runtime-hook or workaround complexity they can remove, not
an easy-function percentage increase. `node tools/match.js rank --lane leverage`
is an inspectable starting point, not automatic source activation. Add priority
annotations only for supported subsystem relationships.

Each family plan must cover its complete supported related family, including
functions the Editor does not modify. A first wave limits execution order, not
completion scope. Preserve coupled producers and genuine discovery/structural gates.

| Priority | Scope |
| --- | --- |
| Runtime hooks and patches | Scenario deployment/enemy construction; mission resource loading/DMA and archive relocation; shop resource/inventory loading; High Attack battle-stream paths; Chaos Frame menu/render paths. |
| Current Editor limits | Multi-window mission archives; combat buffer capacity/ownership; deployment limits/group construction; stronghold/scincsv descriptors; map-sprite/class deployment and reserve/active character validation. |
| Broader subsystem leverage | Battle damage/actions, battle AI, event/script interpretation, world-map state, dialogue and audio/resource consumers. |

The High Attack family plan (in Git history)
retains original scope; reconcile its historical queue with accepted work before
assigning more conversions. A useful nonmatching research reconstruction remains
separate from the exact retail baseline. Matching does not establish runtime meaning.

Convert legacy hybrids opportunistically on valuable call graphs or when they
obscure source modification. PURE_C classification, sole ownership, exact target
bytes and the complete-wave exact-ROM proof remain required.

## Explicitly deferred

- Linux toolchain host/CI until the maintainer decides.
- Another Splat upgrade or compiler/Binutils replacement.
- Rev 1 support or a native-PC/static-recomp project.
- New segmentation or broad boundary reclassification without a structural task.

Completed-program chronology and past worker schedules remain in Git and their
retained plans/audits. They do not enlarge the current assignment.
