# ROM Data Territory Map (`0x00301000+`)

Consolidated overview of Rev 0 non-code data territory (`Section A`, `Section B`, `Section C`, and audio/asset pools) distilled from 11 data-ownership survey dossiers. Machine-readable inventories live under `docs/data-index/rev0/`.

## Data Territory Survey — frontier `0x00301000`

Survey-only (NOT an ownership claim). Canonical machine-readable inventory: `docs/data-index/rev0/data-territory-survey-00301000.json`. Past-data catalog: `docs/data-index/rev0/_data-index-catalog.json`. Review handoff: `docs/reviews/REVIEW_2026-06-23_data-territory-survey.md`.

## Section A slice 1 — `0x00301000..0x00341000` (chunks 48-51)

Data-territory ownership (first ownership run after the survey). Machine-readable inventory: `docs/data-index/rev0/section-a-00301000-00341000-data-inventory.json`. Survey context: `docs/data-index/rev0/data-territory-survey-00301000.json` + `docs/reviews/REVIEW_2026-06-23_data-territory-survey.md`.

**46 parts = 25 data + 21 zero_fill (0 code)** over `0x301000..0x341000` (262,144 B).

| chunk | range | parts (data + zf) |
|---|---|---|
| 48 | `0x301000..0x311000` | 9 (5 + 4) |
| 49 | `0x311000..0x321000` | 11 (6 + 5) |
| 50 | `0x321000..0x331000` | 13 (7 + 6) |
| 51 | `0x331000..0x341000` | 13 (7 + 6) |

Byte split: **raw-but-classified data 261,708 B** · **parsed zero_fill 436 B** · **undecoded 0 B**.

- Incoming continuation: chunk 47 `data_003002E8` → `data_00301000` (seamless, no zero gap at the
  `0x301000` seam — verified: 32 B before `0x301000` are non-zero high-entropy).
- Outgoing continuation: `data_0033FD78` runs to `0x341000` with no terminating zero-fill →
  continues into chunk 52 (Section A slice 2).

## Section A slice 2 — `0x00341000..0x003E1000` (chunks 52-61)

Data-territory ownership (second slice of survey Section A). Machine-readable inventory: `docs/data-index/rev0/section-a-00341000-003E1000-data-inventory.json`. Builds on slice 1 (`docs/dossiers/section-a-00301000-00341000-data-ownership.md`) and the survey (`docs/data-index/rev0/data-territory-survey-00301000.json`).

**64 parts = 37 data + 27 zero_fill (0 code)** over `0x341000..0x3E1000` (655,360 B = ten 64 KiB chunks).

| chunk | range | parts (data + zf) |
|---|---|---|
| 52 | `0x341000..0x351000` | 13 (7 + 6) |
| 53 | `0x351000..0x361000` | 9 (5 + 4) |
| 54 | `0x361000..0x371000` | 9 (5 + 4) |
| 55 | `0x371000..0x381000` | 9 (5 + 4) |
| 56 | `0x381000..0x391000` | 7 (4 + 3) |
| 57 | `0x391000..0x3A1000` | 1 (1 + 0) |
| 58 | `0x3A1000..0x3B1000` | 5 (3 + 2) |
| 59 | `0x3B1000..0x3C1000` | 3 (2 + 1) |
| 60 | `0x3C1000..0x3D1000` | 3 (2 + 1) |
| 61 | `0x3D1000..0x3E1000` | 5 (3 + 2) |

## Section A slice 3 — `0x003E1000..0x00421000` (chunks 62-65) — FALLBACK

Data-territory ownership (third slice of survey Section A). Machine-readable inventory: `docs/data-index/rev0/section-a-003E1000-00421000-data-inventory.json`. Builds on slice 2 (`docs/dossiers/section-a-00341000-003E1000-data-ownership.md`).

**32 parts = 18 data + 14 zero_fill (0 code)** over `0x3E1000..0x421000` (262,144 B = four 64 KiB chunks).

| chunk | range | parts (data + zf) | whole-chunk entropy |
|---|---|---|---|
| 62 | `0x3E1000..0x3F1000` | 5 (3 + 2) | 7.296 |
| 63 | `0x3F1000..0x401000` | 5 (3 + 2) | 7.252 |
| 64 | `0x401000..0x411000` | 7 (4 + 3) | 7.234 |
| 65 | `0x411000..0x421000` | 15 (8 + 7) | 7.144 |

Byte split: **raw-but-classified data 261,836 B** · **parsed zero_fill 308 B** · **undecoded 0 B**.
Min-2KB-window entropy across 62-65 = **6.49–6.97** (uniformly high; never structured-low).

- Incoming continuation: chunk 61 `data_003DE988` → `data_003E1000` (seamless; seam `0x3E1000` non-zero
  both sides — `0x62324433` / `0x054327F6`).
- Outgoing continuation: `data_00420438` runs to `0x421000` (no terminating zero-fill) → continues into

## Section A audio sound-bank — `0x00421000..0x00431000` (chunk 66)

Focused decode + ownership of the chunk-66 N64 audio sound-bank (the structure that triggered the slice-3 fallback). Machine-readable inventory: `docs/data-index/rev0/section-a-audio-bank-00421000-00431000-data-inventory.json`.

**8 structural parts = 5 data + 3 zero_fill (0 code)** over `0x421000..0x431000` (65,536 B). Byte split:
**raw-but-classified data 64,864 B · parsed zero_fill 672 B.** Boundaries follow the decoded structure
(not zero-run tiling, which would shatter the codebook table).

| part | range | role |
|---|---|---|
| `data_00421000` | `0x421000..0x423FD4` | incoming raw VADPCM sample tail of the PREVIOUS bank (entropy 6.96) |
| `zero_fill_00423FD4` | `0x423FD4..0x423FF0` | 28 B pre-header pad |
| `data_00423FF0` | `0x423FF0..0x429820` | `N64 PtrTablesV2` magic + 133-record VADPCM codebook table |
| `data_00429820` | `0x429820..0x429A34` | 133-entry u32-BE offset table (directory) |
| `zero_fill_00429A34` | `0x429A34..0x429AB4` | 128 B inter-section pad |
| `data_00429AB4` | `0x429AB4..0x429AC4` | 16 B inter-pad field (`EE`/`0A`; field_0x00, unresolved) |
| `zero_fill_00429AC4` | `0x429AC4..0x429CC8` | 516 B silence pad (survey 519 B run) |
| `data_00429CC8` | `0x429CC8..0x431000` | `N64 WaveTables` magic + raw VADPCM sample payload (→ chunk 67) |

## Section A audio-bank WaveTables tail closure — `0x00431000..0x00441000` (chunk 67)

Focused schema-closure run: closes the chunk-66 N64 audio bank's WaveTables sample payload and owns the flat post-tail Section A audio data. Machine-readable inventory: `docs/data-index/rev0/section-a-audio-bank-tail-00431000-00441000-data-inventory.json`. Builds on the chunk-66 decode (`docs/dossiers/section-a-audio-b

**21 parts = 11 data + 10 zero_fill (0 code)** over `0x431000..0x441000` (65,536 B). Byte split:
**raw-but-classified data 65,324 B · parsed zero_fill 212 B.**

- `data_00431000` (`0x431000..0x431EF4`): the WaveTables 4-bit ADPCM sample payload **tail** (continuation
  of chunk-66 `data_00429CC8`), ending at `0x431EF0`.
- `zero_fill_00431EF4` (`0x431EF4..0x431F08`): the **WaveTables bank terminator** (byte-precise 24 B run
  `0x431EF1..0x431F09`; word-aligned 20 B here).
- `data_00431F08` … `data_0043F3D8` + interleaved `zero_fill_*`: flat post-tail Section A audio sample
  data.

- Incoming: chunk 66 `data_00429CC8` → `data_00431000` (seamless, no zero gap at `0x431000`).
- Outgoing: `data_0043F3D8` runs to `0x441000` (no terminating zero-fill) → continues into chunk 68.

## Section A flat audio — `0x00441000..0x004E1000` (chunks 68-77)

Data-territory ownership: the flat Section A audio sample payload after the chunk-66/67 audio bank. Back to the standard 10-chunk default. Machine-readable inventory: `docs/data-index/rev0/section-a-flat-audio-00441000-004E1000-data-inventory.json`.

**194 parts = 102 data + 92 zero_fill (0 code)** over `0x441000..0x4E1000` (655,360 B = ten 64 KiB
chunks). Byte split: **raw-but-classified data 653,276 B · parsed zero_fill 2,084 B.** Whole-range
entropy **7.309** (flat). Per-chunk parts: 68 = 33, 69 = 23, 70 = 19, 71 = 23, 72 = 21, 73 = 33,
74 = 13, 75 = 7, 76 = 7, 77 = 15.

- Incoming: chunk 67 `data_0043F3D8` → `data_00441000` (seamless, no zero gap at `0x441000`).
- Outgoing: `data_004E0CE8` runs to `0x4E1000` (no terminating zero-fill) → continues into chunk 78.

## Section A/B boundary + Section B index start — `0x004E1000..0x004F1000` (chunk 78)

Focused natural-boundary/schema run: chunk 78 crosses the **Section A/B boundary**. Machine-readable inventory: `docs/data-index/rev0/section-a-to-b-boundary-004E1000-004F1000-data-inventory.json`. Closes Section A (now fully owned + classified AUDIO) and opens Section B.

**4 structural data parts (0 zero_fill, 0 code)** over `0x4E1000..0x4F1000` (65,536 B).

| part | range | bytes | role |
|---|---|---|---|
| `data_004E1000` | `0x4E1000..0x4E3140` | 8,512 | Section A AUDIO tail (continuation of chunk-77 `data_004E0CE8`) |
| `data_004E3140` | `0x4E3140..0x4E6988` | 14,408 | Section B INDEX TABLE (shape decoded) |
| `data_004E6988` | `0x4E6988..0x4F0FB0` | 42,536 | Section B PAYLOAD (undecoded) |
| `data_004F0FB0` | `0x4F0FB0..0x4F1000` | 80 | first cutscene block HEAD (parser-backed; outgoing) |

Byte split: raw-but-classified 23,000 B · undecoded 42,536 B. All boundaries word-aligned.

## Section B cutscene audio-sequence blocks — `0x004F1000..0x00591000` (chunks 79-88) — FALLBACK

Parser-backed natural-block ownership of the Section B cutscene audio-sequence block family. Machine- readable inventory: `docs/data-index/rev0/section-b-audio-sequence-blocks-004F1000-00595000-data-inventory.json`.

**71 parser-backed parts (all data, 0 zero_fill, 0 code)** over `0x4F1000..0x591000` (655,360 B = ten
64 KiB chunks). Parts are cut at the **catalog block boundaries** (+ chunk seams for cross-chunk blocks).

- Owned: **block 0 body** (`0x4F1000..0x4F4070`; head was chunk 78) + **blocks 1–60 whole**
  (`0x4F4070..0x5908D0`) + **block 61 head** (`0x5908D0..0x591000`).
- Incoming: chunk 78 `data_004F0FB0` (block 0 head) → `data_004F1000` (block 0 body); seamless mid-block.
- Outgoing: block 61 head → block 61 tail (`0x591000..0x592490`) in chunk 89.

## Section B tail + Section C start — `0x00591000..0x005A1000` (chunk 89) — RUN-COMPLETE

Combined-boundary ownership of the **whole** chunk 89: it closes the Section B cutscene audio-sequence block family **and** starts the Section C HUFFMAN-compressed resource pool. Machine-readable inventory: `docs/data-index/rev0/section-b-tail-section-c-start-00591000-005A1000-data-inventory.json`.

| Part | ROM range | Bytes | Class | What |
|---|---|---|---|---|
| `data_00591000` | `0x591000..0x592490` | 5,264 | raw-but-classified | Section B **block 61 tail** (completes block 61 `0x5908D0..0x592490`, tag 0x215; head owned chunk 88) |
| `data_00592490` | `0x592490..0x594280` | 7,664 | raw-but-classified | Section B **block 62** = the FINAL (63rd) family block (tag 0x215, no following header); **family end 0x594280** |
| `data_00594280` | `0x594280..0x594384` | 260 | raw-but-classified | **Section C directory**: 65-entry u32-BE offset table (TOC for the HUFF pool) |
| `zero_fill_00594384` | `0x594384..0x5943C8` | 68 | parsed (all-zero) | Post-directory zero pad (17 words) |
| `data_005943C8` | `0x5943C8..0x5A1000` | 52,280 | raw-but-classified | **Section C HUFFMAN-compressed pool START** (N64 JPEG/NJPG-style HUFF entropy; OUTGOING into chunk 90) |

- **Incoming:** chunk 88 block 61 head (`0x5908D0..0x591000`) → `data_00591000` (block 61 tail); seamless
  mid-block across the `0x591000` seam.
- **Outgoing:** `data_005943C8` (Section C HUFF pool) runs to `0x5A1000` and continues into chunk 90
  (the pool spans Section C to ~`0x63676C`; 29 HUFF blocks, last @`0x630BC4`).

## Section C HUFF pool — `0x005A1000..0x0063676C` (chunks 90-99) — LOOP-COMPLETE

Parser-backed data-territory ownership of the **tail of the Section C custom "HUFF" Huffman-compressed resource pool**, continuing from the chunk-89 pool start to the configured data-ownership stop. Machine- readable inventory: `docs/data-index/rev0/section-c-huff-pool-005A1000-0063676C-data-inventory.json`.

Parts cut at **word-aligned HUFF block starts (magic−12) + chunk seams**. Per-chunk counts: 90:3, 91:4,
92:4, 93:4, 94:4, 95:3, 96:4, 97:4, 98:5, 99:1. Blocks straddling a chunk seam are owned as HEAD (ends at
seam) + TAIL (next chunk). 0 zero_fill parts (no zero-runs ≥16 B; max zero-run 6 B).

- **Chunks 90-98 full** (`0x5A1000..0x631000`) = 35 parts.
- **Terminal partial chunk 99** (`0x631000..0x0063676C`) = 1 part (`data_00631000`), the tail of the final
  block 28. Fully promotable: `assemble` tiles against the source-report chunk's `romEndExclusive`
  (`0x63676C`), not a forced `0x_1000` boundary; `codeRegion.endExclusive = 0x63676C`.
- **Incoming:** chunk 89 `data_005943C8` (HUFF pool start, blocks 0-2 head) → `data_005A1000` (tail of
  block 2 across the `0x5A1000` seam).

