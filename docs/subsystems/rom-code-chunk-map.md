# ROM Code Chunk Map (`0x00011000..0x00301000`)

Consolidated map of Rev 0 code chunks 1–47 distilled from 47 per-chunk split dossiers. Authoritative structural boundaries live in `config/phase7/` and `config/splat/`; this document preserves the semantic subsystem notes, key globals, and overlay clusters discovered across each 64 KiB chunk.

## Chunk 1 Library Split — `0x00011000..0x00021000`

Source-layout split of the second 64 KiB code chunk (RAM `0x80080C00..0x80090C00`, simple mapping `RAM = ROM + 0x8006FC00`). **350 tracked files** under `asm/original/rev0/lib/` (chunk 1 is fully split; chunk 0 stays in `asm/original/rev0/boot/`). Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM SHA `571E833

- `0x11000..0x11168` — `euler_to_matrix_full_tail`: the tail of the chunk-0
  straddler `euler_to_matrix_full` (`0x10FE0..0x11168`); head is the last chunk-0
  file. Float matrix build (mul.s/add.s/sub.s/neg.s → stack matrix), ends
  `jr $ra` `0x11160`.
- `0x11168..0x1237C` — **unit/character-record subsystem**. Globals:
  `0x800B1804` = record count, `0x800B180C` = record array base (stride `0x13C`),
  `0x800B1808/1810/1814/1818` related tables; `0x800B1828..183C` active-record
  pointers; `0x800B9890/9891/9894` = mode byte / counter / callback ptr;
  config block `0x800C4B60..`. Includes an indirect dispatch loop (`0x112E8`) and
  a tagged-byte script/command interpreter over unit records (`0x11920`, vtable
  `0x800B98B0`).
- `0x1237C..0x15098` — tiny accessor leaves (getters/setters of `0x800B18xx`),
  a 6-function cluster at `0x130B8`, a math cluster at `0x1353C` (incl.
  `sin_cos_approx` `0x13778`), an **opcode-handler table** (~40 handlers, jump
  table `0x800B98B0`) at `0x14338`/`0x145A8`, an allocator (`0x12530`), a command
  parser (`0x1299C`), and an LCG random (`0x13AA4`). Mostly `func_*` (identities
  unproven).
- `0x15098..0x1796C` — `memset`, `memmove`, plus dual-entry helpers and jump
  tables (targets in RAM `0x800BE6xx`, out of chunk).

## Chunk 2 — libultra / libc / runtime / gu library (`0x00021000..0x00031000`)

Source-layout split of the third 64 KiB code chunk (RAM `0x80090C00..0x800A0C00`, simple mapping `RAM = ROM + 0x8006FC00`, verified linear across the whole chunk — no overlay relocation here). **216 tracked files** under `asm/original/rev0/lib/`. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM SHA `571E8339

## Chunk 3 — RSP microcode bundle + text-VM tables + overlay code tail (`0x00031000..0x00041000`)

Source-ownership pass for the fourth 64 KiB chunk. **DATA-DOMINANT**, not a function chunk: ~91% is data (a bundle of N64 RSP microcodes, zero-fill, the text-VM jump table, glyph/rodata tables), and only the tail `0x3F1B0..0x41000` is executable code (overlay-relocated). **67 tracked parts** under `asm/original/rev0/li

## Chunk 4 — overlay-relocated code, frameless-leaf-dense (`0x00041000..0x00051000`)

Source-ownership pass for the fifth 64 KiB chunk. **CODE-DOMINANT and OVERLAY-RELOCATED**: every function lives in the `0x8016xxxx..0x8017xxxx` overlay slot (`0x41098`→RAM `0x8016B198`, `0x50F98`→RAM `0x8017B098`), NOT at the linear `ROM + 0x8006FC00` address the decode comments show. Because RAM/callee/global identity

## Chunk 5 — overlay code + game-data tail (`0x00051000..0x00061000`)

Source-ownership pass for the sixth 64 KiB chunk. **MIXED**: an overlay-relocated code region `0x5148C..0x5C208` (frameless-leaf-dense) followed by a ~20 KB **game-data tail** `0x5C208..0x61000` (display-list image, name string pools, record/pointer tables). **88 tracked parts** under `asm/original/rev0/lib/`: **76 cod

## Chunk 6 — game data + PARENT-UNDETECTED code + data tail (`0x00061000..0x00071000`)

Source-ownership pass for the seventh 64 KiB chunk. **MIXED and three-part**: DATA `0x61000..0x66E10` (item/equipment data) → **parent-undetected CODE** `0x66E10..0x70E70` → DATA `0x70E70..0x71000` (straddles into chunk 7). **78 tracked parts**: **60 code `func_*` + 18 data** (11 in DATA1, 6 inline islands inside the c

The parent function DB and the overlay map both have **0 entries** in chunks 6–7:
the last detected function before here is `0x5C1A8` (chunk 5) and the next is
`0x79730` (chunk 8). So the code in `0x66E10..0x70E70` is **parent-undetected** —
function boundaries were found from the disassembly, not the parent DB, using the
new `tools/scan_functions.js` (prologue-based seed: a `addiu $sp,$sp,-N` only
appears at a function entry) + the analysis swarm for frameless-leaf recovery.

## Chunk 7 — data blob + 2 code regions + Controller-Pak menu data (`0x00071000..0x00081000`)

Source-ownership pass for the eighth 64 KiB chunk. **MIXED, FOUR-region**: data-blob continuation → parent-undetected code → game-data block → parent-detected code. **103 tracked parts**: **80 code `func_*` + 1 straddler-head + 22 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM SHA `571E8339…CC67A`)

## Chunk 8 — straddler tail + code + game-data + code (`0x00081000..0x00091000`)

Source-ownership pass for the ninth 64 KiB chunk. **MIXED, three ROM-ordered regions**: an incoming function-straddler tail + parent-detected code, then a game-data block, then more code. **87 tracked parts**: **61 code `func_*` + 2 straddler markers + 24 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, 

## Chunk 9 — all-code: army-mgmt / display-list builders (`0x00091000..0x000A1000`)

Source-ownership pass for the tenth 64 KiB chunk. **ALL CODE — the first single-class chunk since chunk 2**: an incoming function-straddler tail + 32 parent-detected framed functions + an outgoing function-straddler head. **34 tracked parts**: **32 code `func_*` + 2 straddler markers (1 tail + 1 head)**, **0 data**. By

## Chunk 10 — all-code: army-mgmt / display-list builders (`0x000A1000..0x000B1000`)

Source-ownership pass for the eleventh 64 KiB chunk. **ALL CODE** (no interior data), like chunk 9 — but with substantially more parent-DB boundary defects to correct. **35 tracked parts**: **33 code `func_*` + 2 straddler markers (1 tail + 1 head)**, **0 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, 

## Chunk 11 — all-code: FP-math + frameless-leaf-dense char-data code (`0x000B1000..0x000C1000`)

Source-ownership pass for the twelfth 64 KiB chunk. **ALL CODE** (no interior data), but by far the most boundary-recovery work in the run: the parent DB detects only **112 of 189** functions — the other **77 are frameless leaves** it missed. **191 tracked parts**: **189 code `func_*` (112 framed + 77 frameless) + 2 st

## Chunk 12 — all-code: FP-math + dispatcher-heavy char-data code (`0x000C1000..0x000D1000`)

Source-ownership pass for the thirteenth 64 KiB chunk. **ALL CODE** (no interior data). **74 tracked parts**: **72 code `func_*` + 2 straddler markers (1 tail + 1 head)**, **0 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM SHA `571E8339…CC67A`). Coverage `0x1000..0xD1000` = 851,968 B = **29.9020 %*

## Chunk 13 — MIXED: char-data code + unit-management UI data (`0x000D1000..0x000E1000`)

Source-ownership pass for the fourteenth 64 KiB chunk. **MIXED** — the first chunk with interior data since chunk 8. **67 tracked parts**: **27 code (26 `func_*` + 1 straddler-tail) + 40 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM SHA `571E8339…CC67A`). Coverage `0x1000..0xE1000` = 917,504 B = *

## Chunk 14 — MIXED: graphics data + display-list-builder code (`0x000E1000..0x000F1000`)

Source-ownership pass for the fifteenth 64 KiB chunk. **MIXED, heavily interleaved**: leading graphics/display-list DATA, then CODE (display-list builders) with an embedded pointer-table data island, then more CODE ending in an outgoing FUNCTION straddler. **94 tracked parts**: **74 code (73 `func_*` + 1 straddler-head

## Chunk 15 — MIXED: overlay code + graphics/float data + opening-narration rodata (`0x000F1000..0x00101000`)

Source-ownership pass for the sixteenth 64 KiB chunk. **MIXED** but **code-heavier** than chunk 14: an incoming FUNCTION straddler-tail, a large code region, a floats/pointers/display-list DATA region, a second large code region, then a tail DATA region (packed records + the OB64 opening-prologue narration ASCII + a po

## Chunk 16 — MIXED: leading scenario data + neutral-encounter code (`0x00101000..0x00111000`)

Source-ownership pass for the seventeenth 64 KiB chunk. **MIXED**: a leading DATA region (record-table tail + 0x801A RAM-pointer/jump tables + a float64 const pool) then a large CODE region ending in an outgoing FUNCTION straddler. **95 tracked parts**: **72 code (incl. 1 outgoing straddler-head) + 23 data**. Byte-exac

## Chunk 17 — ALL CODE: char-data / encounter code (`0x00111000..0x00121000`)

Source-ownership pass for the eighteenth 64 KiB chunk. **ALL CODE** — an incoming FUNCTION straddler-tail, ~64 functions, and an outgoing FUNCTION straddler-head; **0 data**. **66 tracked parts**: 1 incoming straddler-tail + 37 framed prologues + 23 preamble-orphans + 4 frameless leaves + 1 outgoing straddler-head. Byt

## Chunk 18 — ALL CODE: FP-heavy scenario/combat code (`0x00121000..0x00131000`)

Source-ownership pass for the nineteenth 64 KiB chunk. **ALL CODE** — an incoming FUNCTION straddler-tail, ~93 functions, and an outgoing FUNCTION straddler-head; **0 data**. **95 tracked parts**: 1 incoming straddler-tail + 62 framed prologues + 8 preamble-orphans + 23 frameless leaves + 1 outgoing straddler-head. Byt

## Chunk 19 — MIXED: encounter/dispatcher code + trailing scenario data (`0x00131000..0x00141000`)

Source-ownership pass for the twentieth 64 KiB chunk. **MIXED**: an incoming FUNCTION straddler-tail, a large CODE region (encounter/dispatcher code, including the `neutralEncounterDispatcher`), then a large trailing DATA region ending in an outgoing DATA straddler. **80 tracked parts**: **64 code (incl. 1 incoming str

## Chunk 20 — MIXED: scenario data tables + encounter/dispatcher code (`0x00141000..0x00151000`)

Source-ownership pass for the twenty-first 64 KiB chunk. **MIXED, data-heavy at the start**: a large leading DATA region (incoming packed-byte straddler + graphics/float pools + two documented scenario tables + RAM-pointer tables + a 125-string game-text pool) then a CODE region (encounter/dispatcher readers, continuin

## Chunk 21 — MIXED: class/character-lookup code + trailing high-entropy data (`0x00151000..0x00161000`)

Source-ownership pass for the twenty-second 64 KiB chunk. **MIXED**: an incoming FUNCTION straddler-tail, a large CODE region (class/character lookup, including the `classLookup_full` lead), then a trailing high-entropy DATA region (possibly compressed) ending in an outgoing DATA straddler. **99 tracked parts**: **94 c

## Chunk 22 — MIXED: UI/text + type-name/terrain resource data wrapping FP-heavy menu code (`0x00161000..0x00171000`)

Source-ownership pass for the twenty-third 64 KiB chunk. **MIXED**: a large leading DATA region (incoming DATA straddler-tail, packed/bitmap blobs, `0x801F/0x8021` pointer & float pools, and decoded ASCII string pools), a CODE region in the middle (FP-heavy menu/item/legion routines), then a trailing DATA region (packe

## Chunk 23 — MIXED, 6 regions: scenario/camera + char-data code interleaved with two large data islands (`0x00171000..0x00181000`)

Source-ownership pass for the twenty-fourth 64 KiB chunk. **MIXED with 6 ROM-ordered regions**: leading DATA → CODE1 → DATA island1 → CODE2 → DATA island2 → CODE3, ending in an outgoing **FUNCTION** straddler-head. **73 tracked parts**: **40 code + 33 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, ROM 

## Chunk 24 — MIXED: FP/menu/display code wrapping a large ~26.7 KB interior data region (`0x00181000..0x00191000`)

Source-ownership pass for the twenty-fifth 64 KiB chunk. **MIXED, 3 ROM-ordered regions**: CODE1 → a large interior DATA region → CODE2, with an incoming FUNCTION straddler-tail and an outgoing FUNCTION straddler-head. **63 tracked parts**: **40 code + 23 data**. Byte-exact rebuild preserved (code SHA `40D4E787…B409`, 

## Chunk 25 — CODE-dominant MIXED: char/class/scenario code + a shop-dialogue string pool + inline data islands (`0x00191000..0x001A1000`)

Source-ownership pass for the twenty-sixth 64 KiB chunk. **CODE-dominant MIXED**: an incoming FUNCTION straddler-tail, two large code regions split by a dialogue STRING-POOL data island, two small inline data islands inside the code, and an outgoing FUNCTION straddler-head. **71 tracked parts**: **59 code + 12 data**. 

## Chunk 26 — CODE-dominant MIXED: FP-heavy char/class/scenario/encounter code + 3 inline data islands (`0x001A1000..0x001B1000`)

Source-ownership pass for the twenty-seventh 64 KiB chunk. **CODE-dominant MIXED**: an incoming FUNCTION straddler-tail, FP-heavy character/class/scenario/encounter code, three inline DATA islands, and an outgoing FUNCTION straddler-head. **96 tracked parts**: **81 code + 15 data**. Byte-exact rebuild preserved (code S

## Chunk 27 — CODE-DOMINANT MIXED: FP-heavy class/char/encounter/resource code + 2 data islands (`0x001B1000..0x001C1000`)

Source-ownership pass for the twenty-eighth 64 KiB chunk. **CODE-DOMINANT MIXED** (even more code-dense than chunk 26): an incoming FUNCTION straddler-tail, FP-heavy class/char/encounter/ resource code, two notable inline DATA islands + two small zero-fill islands, and an outgoing FUNCTION straddler-head. **142 tracked

## Rev 0 Lib Chunk 28 Source Ownership

Range: `0x001C1000..0x001D1000`

## Rev 0 Lib Chunk 29 Source Ownership

Range: `0x001D1000..0x001E1000`

## Rev 0 Lib Chunk 30 Source Ownership

Range: `0x001E1000..0x001F1000`

## Rev 0 Lib Chunk 31 Source Ownership

Range: `0x001F1000..0x00201000`

## Rev 0 Lib Chunk 32 Source Ownership

Range: `0x00201000..0x00211000`

## Rev 0 Lib Chunk 33 Source Ownership

Range: `0x00211000..0x00221000`

## lib chunk 34 — `0x00221000..0x00231000`

Classification: **MIXED** (code → interior combat-overlay DATA island → code → outgoing function straddler-head).

## lib chunk 35 — `0x00231000..0x00241000`

Classification: **MIXED** (code → interior float/record DATA island → code → outgoing function straddler-head). Frameless-leaf / preamble-orphan dense.

## lib chunk 36 — `0x00241000..0x00251000`

Classification: **MIXED** (code → DATA island A → code → DATA island C → code → outgoing function straddler-head). Mission-briefing / combat display-list module.

## lib chunk 37 — `0x00251000..0x00261000`

Classification: **MIXED** (code → interior pointer/struct/float DATA island → code → outgoing function straddler-head). Command-dispatcher / mission-briefing-combat heavy.

## lib chunk 38 — `0x00261000..0x00271000`

Classification: **ALL CODE** (incoming function straddler-tail → dense FP/GBI display-list + mission-briefing/combat dispatcher code, frameless-leaf dense → outgoing function straddler-head). No data island (deterministic content scan found no pointer-word runs, no ASCII pools, no zero-fill islands; the two large paren

## lib chunk 39 — `0x00271000..0x00281000`

Classification: **MIXED** (the most interleaved chunk so far — 3 code regions + 3 interior data islands). Incoming function straddler-tail → code → DATA territory → code → GBI-blob DATA → code → tail DATA (chunk ends in data; **no outgoing straddler**).

## lib chunk 40 — `0x00281000..0x00291000`

Classification: **MIXED** (leading DATA → CODE → interior DATA island → CODE → outgoing function straddler-head). Mission-briefing/combat display-list + UI/results code. No incoming straddler — chunk starts with data continuing chunk 39's DATA C.

## lib chunk 41 — `0x00291000..0x002A1000`

Classification: **MIXED** (incoming function straddler-tail → CODE → interior DATA island → CODE → outgoing function straddler-head). FP-heavy mission-briefing/combat + UI code with one data island.

## lib chunk 42 — `0x002A1000..0x002B1000`

Classification: **MIXED** (incoming function straddler-tail → CODE → big interior DATA island → CODE → float64 DATA pool → CODE → outgoing function straddler-head). FP-heavy mission-briefing/ combat + UI code with two data islands. This is the final chunk of the chunks 40-42 run; it approaches but stays within the evid

## lib chunk 43 — `0x002B1000..0x002C1000`

Classification: **MIXED — source-owned as code/data parts** (incoming function straddler-tail → one contiguous CODE region → the evidenced code→data transition at `0x002B89B8` → a non-code DATA tail). This is the chunk that crosses the audited executable-MIPS extent end `0x002B89B4`. It is **not** "fully split into fun

## lib chunk 44 — `0x002C1000..0x002D1000`

Classification: **DATA TERRITORY — source-owned as data parts** (no code). The entire 64 KiB chunk is non-code data, lying PAST the evidenced executable-MIPS extent end `0x002B89B4`. It continues the chunk-43 data tail (the `data_002BF118` high-entropy texture region) across the `0x2C1000` boundary. This chunk is **not

## lib chunk 45 — `0x002D1000..0x002E1000`

Classification: **DATA TERRITORY — source-owned as data parts** (no code). The entire 64 KiB chunk is non-code data, PAST the evidenced executable-MIPS extent end `0x002B89B4`. It continues the chunk-44 data tail (`data_002CBA58` high-entropy texture region) seamlessly across `0x2D1000` (no zero gap at the seam). Owned

## lib chunk 46 — `0x002E1000..0x002F1000`

Classification: **DATA TERRITORY — source-owned as data parts** (no code). The entire 64 KiB chunk is non-code data, PAST the evidenced executable-MIPS extent end `0x002B89B4`. It continues the chunk-45 data tail (`data_002E0D68`) across `0x2E1000`. Owned as honest data parts; **not** code.

## lib chunk 47 — `0x002F1000..0x00301000`

Classification: **DATA TERRITORY — source-owned as data parts** (no code). The entire 64 KiB chunk is non-code data, PAST the evidenced executable-MIPS extent end `0x002B89B4`. It continues the chunk-46 data tail (`data_002EF7F8`) across `0x2F1000`. Owned as honest data parts; **not** code.

