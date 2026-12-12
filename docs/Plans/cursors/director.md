# Director handoff (December 12, 2026)

**Baseline (verified exact US Rev 0 ROM via fresh `tools/verify.js --profile --fresh`).** `4,792` `PURE_C` functions (`2,432,736` B), `3` `HYBRID_C` (`132` B), `4,795` matched functions total, `0` definite C-interface findings, `0` reviewed interface exceptions, `0` unparsed producers. Progress: **99.6%** (`2.32/2.33 MiB`, **48/49** modules at 100%).

**Phase 1 Matching Complete:**
- **100% of KMC `-O2` game C** closed at `eb81406e` (all 48 game modules at 100%).
- **Wave 25 (`e1978104`, Pro `APPROVE`):** added `compilerProfiles` (`kmc-o2`, `kmc-o0`, direct-object `ido-5.3-o2-mips2`) plus C-owned `rodata-literals` with mixed 8/16-byte `ownerGroupAlignment` and `compilerTextTrailingZeroBytes`, landing 2 KMC `-O0` boot functions, `__osSpSetStatus`, and 24 IDO 5.3 C/math library functions.
- **Permanent ASM Catalog ([PERMANENT_ASM.md](../../PERMANENT_ASM.md)):** documented all 50 remaining non-retained executable rows (44 hand-written MIPS assembly rows, 4 IDO-7.1 JPEG rows, `strtol`, `func_0002035c`), row 647 `guNormalize`, and the 3 remaining legacy `HYBRID_C` files (`rand.c`, `mod_s64_tail.c`, `__osPopThread.c`).

**Phase 2 Usability, TU Merging, Cleanup, and Shiftability Complete:**
- **Steps 6A and 6B (TUs + Tier 2 data/rodata/BSS, `a5548b2b`, `a30afc6f`, Pro `APPROVE`):** merged `4,134` functions (`2,027,024` B) into `343` multi-function TUs and migrated file-local `.rodata`, `.data`, static `.bss`, and `SHN_COMMON` ownership across `139` TUs (`706` retired linkage aliases).
- **Step 7A (`fa73f3e7`):** deep readability cleanup across the top `120` merged TUs (`2,034` functions / `1,229,548` B: `2,340` raw byte-offset casts removed, `758` `goto`s eliminated, `149` net local structs deduplicated).
- **Step 7B (`c5a2a591`, Pro `APPROVE`):** added cross-TU global `VarDecl` type compatibility checking in `tools/lib/c_interfaces.js` and `tools/wave_preflight.js`, reconciling `D_800AEE78` and `D_8022D0C0`.
- **Step 7C (`2005bfd1`, Pro `APPROVE`):** refreshed all 12 drifted routine test fixtures and registered `translation-units` and `check-shiftable` in `tools/test.js`.
- **Step 7D (`b331192e`, Pro `APPROVE`):** added `tools/check_shiftable.js` and `tests/check_shiftable.js`, proving non-matching `+0x10` `.text` shiftability and overlay budget compliance across all 49 scopes (`873` unprojected C objects, `4,949` shifted C functions, `730` shifted data/BSS objects).

**Next optional work:** incremental naming/struct cleanup on remaining smaller TUs and standalone files, or future investigation of the 6 non-permanent deferred library rows in [PERMANENT_ASM.md](../../PERMANENT_ASM.md).
