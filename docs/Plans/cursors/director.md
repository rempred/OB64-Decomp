# Director handoff — December 3, 2026

**Baseline (verified exact US Rev 0 ROM).** `3,498` `PURE_C` functions (`1,208,328` B), `31` `HYBRID_C` (`12,088` B), `0` definite C-interface findings, `0` reviewed interface exceptions.

**Recently completed:**
- **Wave 3 — Editor `decomp-interest` & 4 Editor Hybrids (+23 `PURE_C`, +15,888 B `PURE_C`; 224/227 Editor targets now `PURE_C`):**
  - **19 new `PURE_C` functions:** `func_0029DC0C`, `func_002A0EF0` (multi-owner rows 5366–5367, 1,132 B), `func_0029D634`, `func_0029D4F0`, `func_0020FEEC`, `func_0029CBDC`, `func_002A1484`, `func_0029EAFC`, `func_002AE654`, `func_002AEB48`, `func_002B25DC`, `func_002B24F0`, `func_002B118C`, `func_000ea184`, `func_000ea930` (`.ob64.r2005` switch table, 86 entries), `func_000c3dac` (408 B + 12 B `tail-admit`), `func_000b86f8`, `func_000b7c7c`, and `func_00153898` (`.ob64.r2853` switch table, 6 entries).
  - **4 Editor `HYBRID_C` → `PURE_C` conversions:** `func_002A13EC`, `func_002A0680`, `func_000bf248`, and `func_000c91a0`.
  - Shared projection types/prototypes in [scene_projection.h](../../../include/game/scene_projection.h); reconciled all 10 companion/caller files (`func_0029D4CC`, `func_002A17E0`, `func_002A9364`, `func_002AB810`, `func_0029D790`, `func_002B151C`, `func_000ba918`, `func_002A0390`, `func_002A08C0`, `func_002B6E30`).
  - **Deferred from Wave 3:** `func_002A0B14` (queued in Wave 4), `func_002B3300` (structural split boundary: final 8 B of row 5557 start `func_002B3494`), and `func_0023B048` (16 B trailing zeros > 12 B `tail-admit` limit).
- **Wave 2 (`73590409`, +14 `PURE_C`) & Wave 1 (`71b94cbf`, +12 `PURE_C`):** completed 55/55 `config/matching-priorities.json`, the entire `0x2331AC..0x239EC0` battle engine, and mixed-`.rodata` tooling (`fc2382e7`).

**Active / Next:**
- **Wave 4 (`HYBRID_C` → `PURE_C` sweep):** 3 Astra workers (`wb-hybrids-a`, `wb-hybrids-b`, `wb-hybrids-c`) converting remaining repository hybrids to `PURE_C` and documenting genuine hand-written ASM / split-owner blockers; integrate, tail-admit, verify, commit, and push once complete.
- Follow up on structural split-owner boundaries (`func_002B3300`/`func_002B3494`, `boot_bitstream_descriptor_encode`, `func_000d0150`) and 16 B trailing-zero admission (`func_0023B048`) as dedicated structural tasks per [NEXT_STEPS.md](../../NEXT_STEPS.md).
