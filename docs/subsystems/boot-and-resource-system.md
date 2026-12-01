# Boot, Resource Loader, Decompression & Display-List System

Consolidated system reference distilled from 78 individual Rev 0 boot-region dossiers (`0x00001000..0x00011000`, permanent core RAM `0x80070C00..0x80080C00`, linear mapping `RAM = ROM + 0x8006FC00`).
Full per-function historical split notes remain recoverable via Git history.

## High-Level Architecture

1. **Core entry & memory primitives (`0x00001000..`)**: BSS clear, early loader state loop, aligned byte copy/fill leaves, vec3/libc helpers, and bit-mask table reconciliation.
2. **LZSS decompressor (`0x0000A510..0x0000AF7C`, RAM `0x8007A110..0x8007AB7C`)**: 4-byte BE decompressed-length header (`0xABE0`), short/extended/super back-references (`0x80..0xFF`, `0x10..0x1F`, `0x00`), literal runs (`0x40..0x7F`), zero-fill (`0x20..0x3F`, `0x02`), `0xFF` fill (`0x01`), NOP/skip (`0x03..0x0F`).
3. **Tagged resource-archive loader & Huffman/DEFLATE/LZHUF codec (`0x0000B030..0x0000F22C`)**:
   - Front-end (`0xB0B0`/`0xB29C`): archive descriptor table `0x800BE0A8`, pool begin/end (`0xB33C`, built on `0x1330`/`0x16C4` over `0x800B884C`), 85-way tagged record decoder (`0xB3E4`) into `0x12C`-byte records (stream cursor `0x800AF390`), sub-resource resolver (`0xBC8C` -> `0xBE98`).
   - Decode/verify core (`0xBE98..0xC310`): 9-way op dispatcher, buffered copy + CRC16/MODBUS (`0xA001`), pluggable decode driver (`0xC310`, vtable `0x800AF3B4`), canonical-Huffman builder (`0xC024`).
   - Entropy codecs (`0xC778..0xF22C`): DEFLATE-style canonical Huffman (`286`/`285`/16 levels) + adaptive LZHUF/FGK tree (628-entry arrays at `0x800AF418..0x800AF430`, renorm threshold `0x8000`). Shared state block at `0x800AF360..0x800AF4xx`.
4. **Display-list emitters (`boot_display_list_*`)**: F3DEX2 packet construction for color/flagged/clamped rects, transform records, vector-distance prefixes, sync modes, and frame finalize/flip.
5. **State-slot & command-stream dispatch (`boot_state_*`, `boot_command_*`)**: Global state reset, callback dispatch loop, peer-record flag marking, and resource-node command stream interpreters.

## Boot Entry, Loader & Core Helpers (8 modules)

| Module | ROM / RAM Range | Summary |
|---|---|---|
| `boot-byte-copy-fill-aligned-leaves` | `0x0000A370..0x0000A470, 0x80079F70..0x8007A070, 0x0000A470..0x0000A510` | This dossier records a static source-layout split of the two no-frame memory utility leaves immediately before the parent-labeled LZSS decompressor: |
| `boot-codec-libc-vec3-F22C-11000` | `0x0000F22C..0x00011000, 0x00001000..0x00011000, 0xF734..0xF8B0` | Static dossier for the Rev 0 split/naming tranche that finishes chunk 0 (`0x00001000..0x00011000`). Covers `0x0000F22C..0x00011000` = **47 functions**. Evidence: in-repo disassembly + parent DB (`scripts/ob64_functions.json`, `ob64_symbols_v2.json`, `ob64_callgraph_v2.json`, `ob64_xrefs.json`), a 6-agent analysis swarm |
| `boot-early-loader-state-loop` | `0x000022B0..0x00002798, 0x00002798..0x00002B38, 0x2798..0x27A0` | This dossier covers the Rev 0 original-MIPS source split that follows the boot resource allocator/tree helpers: |
| `boot-entry-clear-bss` | `0x00001000..0x00001060, 0x80070C00..0x80070C60, 0x0000103C..0x00001060` | Status: static/offline supported, byte-exact original MIPS source. |
| `boot-mode-flag-helpers` | `0x00002B38..0x00002BD8, 0x80072738..0x800727D8, 0x00002BD8..0x00002CBC` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the early boot state loop: |
| `boot-mode-message-accumulator-seed-wrapper` | `0x000065A4..0x000065E4, 0x800761A4..0x800761E4, 0x000065E4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot helper immediately after the state dispatch loop: |
| `boot-mode-message-accumulator-update` | `0x0000347C..0x0000368C, 0x8007307C..0x8007328C, 0x0000368C..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the table/mask reconcile routine: |
| `boot-table-mask-reconcile` | `0x00002D7C..0x0000347C, 0x8007297C..0x8007307C, 0x347C..0x368C` | This dossier records a static source-layout split of the Rev 0 permanent boot routine at: |

## LZSS & Huffman / DEFLATE / LZHUF Decompression (5 modules)

| Module | ROM / RAM Range | Summary |
|---|---|---|
| `boot-bitstream-cursor-helpers` | `0x000043D4..0x000046F4, 0x80073FD4..0x800742F4, 0x000046F4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource-window cache helper: |
| `boot-bitstream-descriptor-decode` | `0x000046F4..0x00004894, 0x800742F4..0x80074494, 0x00004894..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the bitstream cursor helper cluster: |
| `boot-bitstream-descriptor-encode` | `0x00004894..0x00004AC8, 0x80074494..0x800746C8, 0x00004AC8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the bitstream descriptor decode helper: |
| `boot-lzss-decompress` | `0x0000A510..0x0000AF7C, 0x8007A110..0x8007AB7C, 0x0000AF7C..0x00011000` | This dossier records a static source-layout split of the parent-labeled LZSS decompressor: |
| `boot-resource-decode-subsystem-B030-F22C` | `0x0000B030..0x0000F22C, 0xB030..0xBE98, 0xBE98..0xC310` | Static dossier for the Rev 0 MIPS split/naming tranche covering ROM `0x0000B030..0x0000F22C` (29 functions, ~0x41FC bytes). Evidence comes from the in-repo disassembly (`asm/original/rev0/code_0000B030_00011000.s` before the split), the parent overlay-aware DB (`scripts/ob64_functions.json`, `ob64_symbols_v2.json`, `ob |

## Resource Arena, Allocator, Pools & Archive Loader (43 modules)

| Module | ROM / RAM Range | Summary |
|---|---|---|
| `boot-resource-alloc-free` | `0x000014DC..0x00001688, 0x800710DC..0x80071288, 0x00001688..0x000016C4` | Static/offline dossier for the third Rev 0 source-layout split. |
| `boot-resource-arena-and-alloc` | `0x00001060..0x00001120, 0x80070C60..0x80070D20, 0x00001120..0x00001330` | Static/offline dossier for the second Rev 0 source-layout split. |
| `boot-resource-buffer-reset-flags` | `0x0000368C..0x00003798, 0x8007328C..0x80073398, 0x00003798..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the boot mode/message accumulator update: |
| `boot-resource-display-list-update` | `0x000037F8..0x00003C2C, 0x800733F8..0x8007382C, 0x00003C2C..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource state reset wrapper: |
| `boot-resource-global-handle-release` | `0x00007200..0x0000722C, 0x80076E00..0x80076E2C, 0x0000722C..0x00011000` | This dossier records a static source-layout split of the compact Rev 0 permanent helper immediately after the boot state slot queue service gate: |
| `boot-resource-global-handle-slot-record-prepare` | `0x0000722C..0x00007560, 0x80076E2C..0x80077160, 0x00007560..0x00011000` | This dossier records a static source-layout split of the larger Rev 0 permanent helper family immediately after the boot resource global handle release helper: |
| `boot-resource-loader-callback-register` | `0x0000AFAC..0x0000B030, 0x8007ABAC..0x8007AC30, 0x0000B030..0x00011000` | This dossier records a static source-layout split of the compact no-name helper between the record mark-ready helper and the parent-labeled resource loader: |
| `boot-resource-node-context-materialize` | `0x00009D50..0x00009EFC, 0x80079950..0x80079AFC, 0x00009EFC..0x00011000` | This dossier records a static source-layout split of the larger resource-loader/context helper immediately after the recursive node insert/find helper: |
| `boot-resource-node-insert-find` | `0x00009CAC..0x00009D50, 0x800798AC..0x80079950, 0x00009D50..0x00011000` | This dossier records a static source-layout split of the recursive node/tree helper immediately after the payload materialize helper: |
| `boot-resource-node-lzss-context-materialize` | `0x00009EFC..0x00009FD8, 0x80079AFC..0x80079BD8, 0x00009FD8..0x00011000` | This dossier records a static source-layout split of the LZSS-backed resource-loader/context helper immediately after the broader context materialize helper: |
| `boot-resource-node-overlay-context-materialize` | `0x00009FD8..0x0000A0B4, 0x80079BD8..0x80079CB4, 0x0000A0B4..0x00011000` | This dossier records a static source-layout split of the overlay-helper-backed resource-loader/context helper immediately after the LZSS-backed context materialize helper: |
| `boot-resource-node-payload-materialize` | `0x00009C50..0x00009CAC, 0x80079850..0x800798AC, 0x00009CAC..0x00011000` | This dossier records a static source-layout split of the small resource-loader helper following the command-stream resource-node dispatch family: |
| `boot-resource-node-recursive-child-free` | `0x0000A29C..0x0000A2F4, 0x80079E9C..0x80079EF4, 0x0000A2F4..0x00011000` | This dossier records a static source-layout split of the recursive child/free helper immediately after the field-`+0x0C` rewrite helper: |
| `boot-resource-node-recursive-cleanup-free` | `0x0000A198..0x0000A1F8, 0x80079D98..0x80079DF8, 0x0000A1F8..0x00011000` | This dossier records a static source-layout split of the recursive cleanup helper immediately after the recursive insert/slot-search helper: |
| `boot-resource-node-recursive-field0c-rewrite` | `0x0000A250..0x0000A29C, 0x80079E50..0x80079E9C, 0x0000A29C..0x00011000` | This dossier records a static source-layout split of the recursive helper that rewrites node field `+0x0C` through the following `0xA29C` helper: |
| `boot-resource-node-recursive-insert-slot-search` | `0x0000A0B4..0x0000A198, 0x80079CB4..0x80079D98, 0x0000A198..0x00011000` | This dossier records a static source-layout split of the recursive node helper immediately after the overlay-context materialize helper: |
| `boot-resource-node-recursive-key-field-clear` | `0x0000A2F4..0x0000A370, 0x80079EF4..0x80079F70, 0x0000A370..0x00011000` | This dossier records a static source-layout split of the recursive key/field clear helper immediately after the recursive child/free helper: |
| `boot-resource-node-recursive-payload-clear` | `0x0000A1F8..0x0000A250, 0x80079DF8..0x80079E50, 0x0000A250..0x00011000` | This dossier records a static source-layout split of the recursive payload-clear helper immediately after the recursive cleanup/free helper: |
| `boot-resource-probe-chunk-callback-walk` | `0x00005058..0x000050F0, 0x80074C58..0x80074CF0, 0x000050F0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe global cleanup helper: |
| `boot-resource-probe-dispatch-apply` | `0x00004DC0..0x00004ED4, 0x800749C0..0x80074AD4, 0x00004ED4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource probe dispatch-prepare helper: |
| `boot-resource-probe-dispatch-prepare` | `0x00004C5C..0x00004DC0, 0x8007485C..0x800749C0, 0x00004DC0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the compact resource probe finalizer wrapper: |
| `boot-resource-probe-dispatch-result-build` | `0x00004ED4..0x00004FF0, 0x80074AD4..0x80074BF0, 0x00004FF0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource probe dispatch-apply helper: |
| `boot-resource-probe-dual-callback-materialize` | `0x0000553C..0x00005624, 0x8007513C..0x80075224, 0x00005624..0x00005760` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe ID materialize helper: |
| `boot-resource-probe-finalize` | `0x00004C34..0x00004C5C, 0x80074834..0x8007485C, 0x00004C5C..0x00011000` | This dossier records a static source-layout split of the compact Rev 0 permanent boot-code wrapper after the resource probe init helper: |
| `boot-resource-probe-global-buffer-copy` | `0x000050F0..0x000051A0, 0x80074CF0..0x80074DA0, 0x000051A0..0x00011000` | This dossier records a static source-layout split of the overlapping Rev 0 permanent boot-code helper immediately after the resource probe chunk callback-walk helper: |
| `boot-resource-probe-global-buffer-dual-callback-apply` | `0x00005624..0x00005760, 0x80075224..0x80075360, 0x00005760..0x0000581C` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe dual-callback materialize helper: |
| `boot-resource-probe-global-buffer-signature-check` | `0x000051A0..0x0000539C, 0x80074DA0..0x80074F9C, 0x0000539C..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe global buffer copy helper: |
| `boot-resource-probe-global-cleanup` | `0x00004FF0..0x00005058, 0x80074BF0..0x80074C58, 0x00005058..0x00011000` | This dossier records a static source-layout split of the overlapping Rev 0 permanent boot-code helper immediately after the resource probe dispatch result-builder: |
| `boot-resource-probe-id-check-materialize` | `0x00005760..0x0000581C, 0x80075360..0x8007541C, 0x0000581C..0x00005978` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe global-buffer dual-callback apply helper: |
| `boot-resource-probe-id-materialize` | `0x0000539C..0x0000553C, 0x80074F9C..0x8007513C, 0x0000553C..0x00005624` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe global buffer signature check helper: |
| `boot-resource-probe-indexed-record-check` | `0x0000581C..0x00005978, 0x8007541C..0x80075578, 0x00005978..0x00005A88` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe ID check/materialize wrapper: |
| `boot-resource-probe-indexed-record-copy-flag` | `0x00005B8C..0x00005C58, 0x8007578C..0x80075858, 0x00005C58..0x00005CFC` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the small-record check helper: |
| `boot-resource-probe-init` | `0x00004AC8..0x00004C34, 0x800746C8..0x80074834, 0x00004C34..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the bitstream descriptor encode helper: |
| `boot-resource-probe-large-record-check` | `0x00005978..0x00005A88, 0x80075578..0x80075688, 0x00005A88..0x00005B8C` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the indexed record check helper: |
| `boot-resource-probe-large-record-copy-flag` | `0x00005C58..0x00005CFC, 0x80075858..0x800758FC, 0x00005CFC..0x00005D9C` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the indexed-record copy/flag helper: |
| `boot-resource-probe-record-checksum-signature` | `0x00005D9C..0x00005FC0, 0x8007599C..0x80075BC0, 0x00005FC0..0x000065A4` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the small-record copy/flag helper: |
| `boot-resource-probe-small-record-check` | `0x00005A88..0x00005B8C, 0x80075688..0x8007578C, 0x00005B8C..0x00005C58` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the large-record check helper: |
| `boot-resource-probe-small-record-copy-flag` | `0x00005CFC..0x00005D9C, 0x800758FC..0x8007599C, 0x00005D9C..0x00005FC0` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the large-record copy/flag helper: |
| `boot-resource-record-mark-ready` | `0x0000AF7C..0x0000AFAC, 0x8007AB7C..0x8007ABAC, 0x0000AFAC..0x0000B030` | This dossier records a static source-layout split of the no-name helper after the parent-labeled LZSS decompressor: |
| `boot-resource-state-reset` | `0x00003798..0x000037F8, 0x80073398..0x800733F8, 0x000037F8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource-buffer reset/flag helper: |
| `boot-resource-table-mask-apply` | `0x000065E4..0x000068E0, 0x800761E4..0x800764E0, 0x000068E0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot helper cluster immediately after the accumulator seed wrapper: |
| `boot-resource-validation-realloc-trees` | `0x000018D4..0x00001A44, 0x800714D4..0x80071644, 0x00001A44..0x00001DE8` | Static/offline dossier for the fourth Rev 0 source-layout split. |
| `boot-resource-window-cache-update` | `0x000042D8..0x000043D4, 0x80073ED8..0x80073FD4, 0x000043D4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the display-list counter packet emitter: |

## Display List Packet Emitters & Transforms (11 modules)

| Module | ROM / RAM Range | Summary |
|---|---|---|
| `boot-display-list-color-rect-packet-emit` | `0x0000906C..0x00009428, 0x80078C6C..0x80079028, 0x9420..0x9424` | This dossier records a static source-layout split of the Rev 0 helper following the flagged rect packet emitter: |
| `boot-display-list-counter-packet-emit` | `0x000040B0..0x000042D8, 0x80073CB0..0x80073ED8, 0x000042D8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the display-list counter-step helper: |
| `boot-display-list-counter-step` | `0x00004048..0x000040B0, 0x80073C48..0x80073CB0, 0x000040B0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the display-list sync/modes helper: |
| `boot-display-list-finalize-flip` | `0x00003EE4..0x00003FD0, 0x80073AE4..0x80073BD0, 0x00003FD0..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the display-list state emit helper: |
| `boot-display-list-flagged-rect-packet-emit` | `0x00008D6C..0x0000906C, 0x8007896C..0x80078C6C, 0x9064..0x9068` | This dossier records a static source-layout split of the Rev 0 helper following the transform-wrapper/clamped-rect emitter: |
| `boot-display-list-state-emit` | `0x00003C2C..0x00003EE4, 0x8007382C..0x80073AE4, 0x00003EE4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the resource/display-list update cluster: |
| `boot-display-list-sync-modes` | `0x00003FD0..0x00004048, 0x80073BD0..0x80073C48, 0x00004048..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot code after the display-list finalize/flip helper: |
| `boot-display-list-transform-coefficients-sum-clear` | `0x0000954C..0x0000978C, 0x8007914C..0x8007938C, 0x0000978C..0x00011000` | This dossier records a static source-layout split of the Rev 0 helper following the vector distance / transform-prefix split: |
| `boot-display-list-transform-record-emit` | `0x0000874C..0x00008A58, 0x8007834C..0x80078658, 0x00008A58..0x00011000` | This dossier records a static source-layout split of the Rev 0 routine following the `0x58` record copy leaf: |
| `boot-display-list-transform-wrapper-clamped-rect-emit` | `0x00008A58..0x00008D6C, 0x80078658..0x8007896C, 0x8D64..0x8D68` | This dossier records a static source-layout split of the Rev 0 helper family after the transform-record emitter: |
| `boot-display-list-vector-distance-and-transform-prefix` | `0x00009428..0x0000954C, 0x80079028..0x8007914C, 0x0000954C..0x00011000` | This dossier records a static source-layout split of the Rev 0 helper following the color rect packet emitter: |

## State-Slot & Command-Stream Dispatch (14 modules)

| Module | ROM / RAM Range | Summary |
|---|---|---|
| `boot-command-stream-dispatch` | `0x0000978C..0x00009A18, 0x8007938C..0x80079618, 0x00009A18..0x00011000` | This dossier records a static source-layout split of the Rev 0 helper following the display-list transform coefficients / sum-clear split: |
| `boot-command-stream-resource-node-dispatch` | `0x00009A18..0x00009C50, 0x80079618..0x80079850, 0x00009C50..0x00011000` | This dossier records a static source-layout split of the Rev 0 helper following the boot command stream dispatch split: |
| `boot-state-dispatch-loop-init` | `0x00005FC0..0x000065A4, 0x80075BC0..0x800761A4, 0x000065A4..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot-code helper immediately after the resource probe record checksum/signature cluster: |
| `boot-state-global-reset` | `0x000068E0..0x000069D8, 0x800764E0..0x800765D8, 0x000069D8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot helper immediately after the resource table/mask apply cluster: |
| `boot-state-slot-callback-dispatch` | `0x000069D8..0x00006EE8, 0x800765D8..0x80076AE8, 0x00006EE8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent boot helper immediately after the boot state global reset helper: |
| `boot-state-slot-current-peer-record-flag-mark` | `0x00007560..0x00007600, 0x80077160..0x80077200, 0x00007600..0x00011000` | This dossier records a static source-layout split of the compact Rev 0 permanent helper immediately after the boot resource global handle slot record prepare helper: |
| `boot-state-slot-flagged-dispatch-lookup` | `0x00007688..0x00007768, 0x80077288..0x80077368, 0x00007768..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent helper immediately after the target peer-record dispatch helper: |
| `boot-state-slot-pool-table-helpers` | `0x00007768..0x000079EC, 0x80077368..0x800775EC, 0x000079EC..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent helper cluster immediately after the status-gated slot dispatch/lookup helper: |
| `boot-state-slot-queue-f000-record-step` | `0x00007FF8..0x00008380, 0x80077BF8..0x80077F80, 0x8370..0x837C` | This dossier records a static source-layout split of the Rev 0 permanent helper immediately after the queue record-step helper: |
| `boot-state-slot-queue-record-step` | `0x000079EC..0x00007FF8, 0x800775EC..0x80077BF8, 0x7FEC..0x7FF4` | This dossier records a static source-layout split of the Rev 0 permanent helper immediately after the slot pool/table helper cluster: |
| `boot-state-slot-queue-service-gate` | `0x000071C8..0x00007200, 0x80076DC8..0x80076E00, 0x00007200..0x00011000` | This dossier records a static source-layout split of the compact Rev 0 permanent helper immediately after the boot state slot render callback walk helper: |
| `boot-state-slot-record-release-cluster` | `0x00008388..0x000084D4, 0x80077F88..0x800780D4, 0x000084D4..0x00008564` | This dossier records a static source-layout split of the Rev 0 permanent helper cluster immediately after the queue F000 record-step helper: |
| `boot-state-slot-render-callback-walk` | `0x00006EE8..0x000071C8, 0x80076AE8..0x80076DC8, 0x000071C8..0x00011000` | This dossier records a static source-layout split of the Rev 0 permanent helper immediately after the boot state slot callback dispatch helper: |
| `boot-state-slot-target-peer-record-dispatch` | `0x00007600..0x00007688, 0x80077200..0x80077288, 0x00007688..0x00011000` | This dossier records a static source-layout split of the compact Rev 0 permanent helper immediately after the current peer-record flag mark helper: |

