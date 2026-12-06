# Director handoff — December 6, 2026

**Baseline (verified exact US Rev 0 ROM via `tools/verify.js --profile --fresh`).** `4,277` `PURE_C` functions (`1,890,588` B), `6` `HYBRID_C` (`792` B), `4,283` matched functions total, `0` definite C-interface findings, `0` reviewed interface exceptions. Progress: **77.4%** (`1.80/2.33 MiB`, **31/49** modules at 100%).

**Completed milestones:**
- **Super-Wave 15 (`tools/verify.js --profile --fresh` PASS in `490.6 s`; +64 `PURE_C`, +37,576 B -> `77.4%` — local salvage after Codex quota exhaustion):**
  - **`loader-dma-0029a4c0` (`p2h21`, 36 ordinary functions -> `89.2%`):** 36 functions in `src/lib/`, 5 routine `tail-admit`s (`5325`, `5381`, `5407`, `5441`, `5443`), 2 switch tables (`func_0029E7E0` on `.ob64.r5452` taking over `func_0029E218`'s tail -> 144 B `preservedTail`; `func_002A6150` 100% C ownership of `.ob64.r5454` with `discardedTerminalAlignment: 4`), and `func_002a3bc0` `retainedLiteralReferences` (16 B double `0.01` + 8 B pad in `.ob64.r5452.tail`).
  - **`ovl_09` (`p2h22`, 16 ordinary functions -> `69.5%`):** 16 functions in `src/overlays/descriptor_09/`, including `func_0015550C` switch table closing 100% C ownership of `.ob64.r2853` (`trailingPaddingBytes: 4`), plus shared `ovl09_draw.h` / `ovl09_menu.h`.
  - **`scenario-loader-00165fc0` (`p2h23`, 11 ordinary functions -> `28.2%`):** 11 functions in `src/lib/` (including `func_0016E790` matched right before quota hit), switch tables `func_0016BC80` (`.ob64.r2906`, `discardedTerminalAlignment: 4`) and `func_0016DB68` (`.ob64.r2908`, 32 B `preservedPrefix`), plus shared `scenario_loader_165fc0.h`.
  - **`resource-dispatcher-00286bd0` (`p2h24`, 1 ordinary function -> `43.9%`):** `func_00286BD0` (`2,396 B`, reconciled caller `func_0028752C.c`).
- **Structural Wave 14S (`a6bf83b4`, `tools/audit.js --profile` PASS, `Astra-Reviewer` `xhigh` `APPROVE`; +12 `PURE_C` -> `75.9%`, 100% `ovl_08` / `Scenario 1B2670` / `ovl_18`, `ovl_03` `97.9%`), Super-Wave 13 (`2b43604c`), Super-Wave 12 (`0e92ff42`), Repo Polish Pass 2 (`943cebd3`), Super-Wave 11 (`f30da6bd`), Repo Polish Pass 1 (`ca89277b`), Super-Waves 2–10.**

**Status & preserved scratch for next Codex reset:**
- Codex quota exhausted at `08:19Z` (zero active workers). All 64 ordinary ready functions from `p2h21`–`p2h24` are verified on `origin/main`.
- **Preserved exact structural functions in scratch (`build/matching/`):** `func_00248C20` (`cold-boot-2447a0` -> **100%**), `func_0018BAB4` (`scenario-188b60` -> **100%**), `func_002A6E50` (`p2h21` row `5432` switch+12B tail), `func_0015DF70` (`p2h22` row `2781` 8B leading pad), `func_0016EC9C` (3,308 B) + `func_0016F98C` (`p2h23` rows `2890–2891` 4B leading pads), `func_0028DDEC` + `func_0028E000` (`p2h24` switch tables), `func_002B3494` (rows `5557–5558`), `func_000ee058` (row `2026`).
- **Near-match candidates in scratch:** `p2h21` (7 remaining: `func_0029D1B8`/`0029D2B4` at 2 diffs, `func_0029BEF4`/`0029C624` at 4 diffs), `p2h22` (`func_00158024`/`001581D8` at 1 diff, `func_001518FC` at 4 diffs), `p2h23` (`func_0016DCE4` at 4 diffs).
