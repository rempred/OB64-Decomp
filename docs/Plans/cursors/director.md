# Director handoff (December 12, 2026)

**Baseline (verified exact US Rev 0 ROM at `e1978104` via fresh `tools/verify.js --profile --fresh`).** `4,792` `PURE_C` functions (`2,432,736` B), `3` `HYBRID_C` (`132` B), `4,795` matched functions total, `0` definite C-interface findings, `0` reviewed interface exceptions, `0` unparsed producers. Progress: **99.6%** (`2.32/2.33 MiB`, **48/49** modules at 100%).

**Phase 1 Matching Complete:**
- **100% of KMC `-O2` game C** closed at `eb81406e` (all 48 game modules at 100%).
- **Wave 25 (`e1978104`, Pro `APPROVE`):** added `compilerProfiles` (`kmc-o2`, `kmc-o0`, direct-object `ido-5.3-o2-mips2`) plus C-owned `rodata-literals` with mixed 8/16-byte `ownerGroupAlignment` and `compilerTextTrailingZeroBytes`. Landed 2 KMC `-O0` boot functions, `__osSpSetStatus`, and 24 IDO 5.3 C/math library functions (migrating `hypotf.c` and `memset_0002cd70.c` from `HYBRID_C` to `PURE_C`, owning all 320 B of IDO `.rodata` on `.ob64.r0789`, and admitting row 729's 4 B zero tail `registered-row729-terminal`).
- **Permanent ASM Catalog ([PERMANENT_ASM.md](../../PERMANENT_ASM.md)):** documented all 50 remaining non-retained executable rows (44 genuine hand-written MIPS assembly rows, 4 IDO-7.1 JPEG rows `439..442`, `strtol` row 707, `func_0002035c` row 510), row 647 `guNormalize`, and the 3 remaining legacy `HYBRID_C` files (`rand.c`, `mod_s64_tail.c`, `__osPopThread.c`).

**Phase 2 Active Queue (Post-100% Usability and Polish):**
1. **Step 6A (TU Boundary Mapping):** 4 parallel read-only Astra `xhigh` lanes mapping exact original Translation Unit boundaries across all 49 modules.
2. **Step 6B (TU Merging):** extend/verify TU compilation tooling (with Pro review), then merge loose per-function `.c` files into real multi-function TUs module by module with private Astra `xhigh` drafting and sequential verified integration on `main`.
3. **Step 7 (Deep Cleanup and Shiftability):** per-TU semantic naming, struct typing, expression simplification, shared `include/game/*.h` unification, pre-existing `tools/test.js` fixture drift cleanup, and a shiftable/non-matching build check.
