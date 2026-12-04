# Director handoff — December 3, 2026

**Baseline (verified exact US Rev 0 ROM).** `3,522` `PURE_C` functions (`1,219,020` B), `7` `HYBRID_C` (`1,376` B), `0` definite C-interface findings, `0` reviewed interface exceptions.

**Recently completed:**
- **Wave 4 — Full `HYBRID_C` → `PURE_C` Sweep (+24 `PURE_C`, +10,692 B `PURE_C`; 89.8% reduction in hybrid bytes across Waves 3–4; 225/227 Editor `decomp-interest` targets now `PURE_C`):**
  - Converted all 24 compilable C hybrids to exact `PURE_C`: `func_000c6bec`, `func_002A08C0`, `func_002B0D30`, `func_000bec90`, `func_000bd154`, `func_0009ed1c` (1,184 B display list), `func_0006947c` (+8 B `tail-admit`), `func_002a3198` (+8 B `tail-admit`), `func_0004ed60` (+8 B `tail-admit`, true 2-arg ABI), `func_00067fa8` (+4 B `tail-admit`), `func_000c37ec`, `func_000bfebc`, `func_00008564`, `func_00007688` (`compilerTextFunctions` with `static func_00007714`), `func_00099b1c` (1,128 B display list), `func_000bc984`, `func_000bcee4`, `func_000bf9c8`, `func_000c4a40` (natural 11-entry switch table on `.ob64.r1931`), `func_000a00f0`, `func_000bf458`, `func_0015DF10`, `func_00007600`, and `func_002A0B14` (0 B `.rodata`).
  - Added shared [launch_config.h](../../../include/game/launch_config.h) (`func_0004ed60`/`func_00067fa8`), reconciled `func_000496d0.c` (`func_00007714` `unsigned int`) and removed stale unused `func_0008b5e4` declaration in `func_002B6E30.c`.
  - **7 documented retained hybrids (`1,376` B total):** 5 hand-written/non-KMC SDK/libultra ASM or private-ABI routines (`__osPopThread`, `func_0002CB80`, `func_0002CBCC`, `func_0002CD70`, `func_0002DE10`) and 2 structural split-boundary owners (`boot_bitstream_descriptor_encode`, `func_000d0150`).
- **Wave 3 (`e34dcbe3`, +23 `PURE_C`), Wave 2 (`73590409`, +14 `PURE_C`), & Wave 1 (`71b94cbf`, +12 `PURE_C`):** completed 55/55 `config/matching-priorities.json`, 225/227 Editor `decomp-interest.json` targets, the entire `0x2331AC..0x239EC0` battle engine, and mixed-`.rodata` tooling (`fc2382e7`).

**Next:**
- Hand off the `3,522 PURE_C` / `7 HYBRID_C` baseline (225/227 Editor targets) to the Editor Director.
- Optional structural follow-ups (separate structural tasks with `tools/audit.js`): split-owner boundaries (`func_002B3300`/`func_002B3494`, `boot_bitstream_descriptor_encode`, `func_000d0150`) and 16 B trailing-zero admission (`func_0023B048`), or next LordlyCaliber leverage wave via `node tools/match.js rank --lane leverage` per [NEXT_STEPS.md](../../NEXT_STEPS.md).
