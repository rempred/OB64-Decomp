# Permanent Hand-Written Assembly and Deferred Endgame Rows

After Wave 25 (`e1978104`), **100% of KMC game C** (48 of 49 modules), **100% of KMC `-O0` boot C**, and **24 of 25 SGI IDO 5.3 C/math library functions** compile as exact matching `PURE_C` (including all 320 bytes of IDO `.rodata` literal pools on `.ob64.r0789`).

US Rev 0 has **54 unmatched executable ASM units (9,124 B)**. Sections 1 and 2 list the 53 full rows (9,108 B). The remaining 16 B belong to the retained `original-asm-tail` of `boot_bitstream_descriptor_encode` on row 35, ROM `[0x004AB8, 0x004AC8)`. The C body matches. The tail keeps its original assembly owner under `structural-row35-terminal` in [the Phase 7 configuration](../config/phase7/conventional-build.json).

The 96 B `guNormalize` row is classified as non-executable data and excluded from this total. There are **0 remaining `HYBRID_C` targets (0 B)**.

## 1. Permanent Hand-Written MIPS Assembly (`46` Executable Rows, `7,324` B)

These routines are genuinely hand-written MIPS assembly (boot entry, COP0/cache/TLB/exception/interrupt primitives, hand-scheduled memory and `gu` matrix routines, single-instruction FPU rounding leaves, and 64-bit integer runtime helpers). They remain permanent `.s` owners.

### Boot Entry and Interrupt/Cache/Memory Primitives (`10` Rows, `2,160` B)

| Row | Symbol | ROM Start | Bytes | Category | Source |
|---:|---|---|---:|---|---|
| 1 | `boot_entry_clear_bss_and_jump` | `0x001000` | 96 | Boot BSS clear and entry jump (`__start`) | [boot_entry_clear_bss.s](../asm/original/rev0/boot/boot_entry_clear_bss.s) |
| 443 | `cpu_set_int_mask` | `0x01BC20` | 160 | COP0 `Status` / MI interrupt mask (`osSetIntMask`) | [cpu_set_int_mask.s](../asm/original/rev0/lib/cpu_set_int_mask.s) |
| 512 | `os_inval_dcache` | `0x020410` | 176 | `cache` instruction D-cache invalidate (`osInvalDCache`) | [os_inval_dcache.s](../asm/original/rev0/lib/os_inval_dcache.s) |
| 513 | `os_inval_icache` | `0x0204C0` | 128 | `cache` instruction I-cache invalidate (`osInvalICache`) | [os_inval_icache.s](../asm/original/rev0/lib/os_inval_icache.s) |
| 514 | `os_writeback_dcache` | `0x020540` | 128 | `cache` instruction D-cache writeback (`osWritebackDCache`) | [os_writeback_dcache.s](../asm/original/rev0/lib/os_writeback_dcache.s) |
| 515 | `os_writeback_dcache_all` | `0x0205C0` | 48 | `cache` instruction full D-cache writeback (`osWritebackDCacheAll`) | [os_writeback_dcache_all.s](../asm/original/rev0/lib/os_writeback_dcache_all.s) |
| 544 | `memcmp` | `0x023350` | 272 | Hand-written libultra `bcmp` / `memcmp` assembly | [memcmp.s](../asm/original/rev0/lib/memcmp.s) |
| 545 | `memcpy` | `0x023460` | 800 | Hand-written libultra `bcopy` / `memcpy` assembly (`lwl`/`lwr`/`swl`/`swr`) | [memcpy.s](../asm/original/rev0/lib/memcpy.s) |
| 546 | `memset_00023780` | `0x023780` | 160 | Hand-written libultra `bzero` assembly | [memset_00023780.s](../asm/original/rev0/lib/memset_00023780.s) |
| 594 | `os_virtual_to_physical_000254e0` | `0x0254E0` | 192 | KSEG0/KSEG1/TLB probe address translation (`osVirtualToPhysical`) | [os_virtual_to_physical_000254e0.s](../asm/original/rev0/lib/os_virtual_to_physical_000254e0.s) |

### Hand-Written `libultra` `gu` Matrix Routines (`9` Executable Rows, `1,312` B)

| Row | Symbol | ROM Start | Bytes | Source |
|---:|---|---|---:|---|
| 640 | `guMtxIdent` | `0x028BE0` | 96 | [guMtxIdent.s](../asm/original/rev0/lib/guMtxIdent.s) |
| 641 | `guMtxIdentF` | `0x028C40` | 96 | [guMtxIdentF.s](../asm/original/rev0/lib/guMtxIdentF.s) |
| 642 | `guMtxF2L` | `0x028CA0` | 128 | [guMtxF2L.s](../asm/original/rev0/lib/guMtxF2L.s) |
| 643 | `guMtxL2F` | `0x028D20` | 128 | [guMtxL2F.s](../asm/original/rev0/lib/guMtxL2F.s) |
| 644 | `guMtxCatF` | `0x028DA0` | 256 | [guMtxCatF.s](../asm/original/rev0/lib/guMtxCatF.s) |
| 645 | `guScale` | `0x028EA0` | 192 | [guScale.s](../asm/original/rev0/lib/guScale.s) |
| 646 | `guScaleF` | `0x028F60` | 96 | [guScaleF.s](../asm/original/rev0/lib/guScaleF.s) |
| 648 | `guTranslate` | `0x029020` | 224 | [guTranslate.s](../asm/original/rev0/lib/guTranslate.s) |
| 649 | `guTranslateF` | `0x029100` | 96 | [guTranslateF.s](../asm/original/rev0/lib/guTranslateF.s) |

*Note on Row 647 (`vec3_normalize.s`, `0x028FC0`, `96` B):* Currently classified as non-executable `data` in `config/segments/rev0.yaml` and Phase 7, though `func_00028900` (`0x2893C`) and `guRotate` (`0x28AA8`) invoke `guNormalize` (`0x80098BC0`). Forensic sweeps across 294 IDO 5.3 and KMC variants confirmed retail uses `lui t0, 0x3F80` (never emitted by IDO 5.3, which always uses `at`), matching hand-written `libultra` assembly (`84` B body + `12` B zeros). It remains an assembly owner; executable reclassification is deferred as separate optional structural work.

### Exceptions, Thread Dispatch, COP0/FPU Registers, and TLB (`18` Rows, `2,848` B)

| Row | Symbol | ROM Start | Bytes | Category | Source |
|---:|---|---|---:|---|---|
| 650 | `osException_vector` | `0x029160` | 16 | General exception trampoline (`__osExceptionPreamble`) | [osException_vector.s](../asm/original/rev0/lib/osException_vector.s) |
| 651 | `__osException` | `0x029170` | 1,404 | Full register save/dispatch handler (`exceptasm.s`) | [__osException.s](../asm/original/rev0/lib/__osException.s) |
| 652 | `func_000296ec` | `0x0296EC` | 188 | Exception continuation / message dispatch (`send_mesg`) | [func_000296ec.s](../asm/original/rev0/lib/func_000296ec.s) |
| 653 | `func_000297a8` | `0x0297A8` | 316 | Context save and thread yield (`__osEnqueueAndYield`) | [func_000297a8.s](../asm/original/rev0/lib/func_000297a8.s) |
| 654 | `__osEnqueueThread` | `0x0298E4` | 72 | Priority queue insertion (`threadasm.s`) | [__osEnqueueThread.s](../asm/original/rev0/lib/__osEnqueueThread.s) |
| 655 | `__osPopThread` | `0x02992C` | 16 | Priority queue pop (`threadasm.s`, explicit `$t9` scratch) | [__osPopThread.s](../asm/original/rev0/lib/__osPopThread.s) |
| 656 | `__osDispatchThread` | `0x02993C` | 404 | Full GPR/FPR/CP0 context restore and `eret` (`threadasm.s`) | [__osDispatchThread.s](../asm/original/rev0/lib/__osDispatchThread.s) |
| 657 | `__osDisableInt` | `0x029AD0` | 112 | COP0 `Status` IE-bit clear loop (`interrupt.s`) | [__osDisableInt.s](../asm/original/rev0/lib/__osDisableInt.s) |
| 658 | `__osRestoreInt` | `0x029B40` | 32 | COP0 `Status` IE-bit restore (`interrupt.s`) | [__osRestoreInt.s](../asm/original/rev0/lib/__osRestoreInt.s) |
| 669 | `osGetCause` | `0x02AAD0` | 16 | `mfc0 v0, $13` (`getcause.s`) | [osGetCause.s](../asm/original/rev0/lib/osGetCause.s) |
| 670 | `osGetCount` | `0x02AAE0` | 16 | `mfc0 v0, $9` (`getcount.s`) | [osGetCount.s](../asm/original/rev0/lib/osGetCount.s) |
| 671 | `__osGetSR` | `0x02AAF0` | 16 | `mfc0 v0, $12` (`getsr.s`) | [__osGetSR.s](../asm/original/rev0/lib/__osGetSR.s) |
| 672 | `__osSetCompare` | `0x02AB00` | 16 | `mtc0 a0, $11` (`setcompare.s`) | [__osSetCompare.s](../asm/original/rev0/lib/__osSetCompare.s) |
| 673 | `__osSetFpcCsr` | `0x02AB10` | 16 | `cfc1` / `ctc1` FPU status control (`setfpccsr.s`) | [__osSetFpcCsr.s](../asm/original/rev0/lib/__osSetFpcCsr.s) |
| 674 | `__osSetSR` | `0x02AB20` | 16 | `mtc0 a0, $12` (`setsr.s`) | [__osSetSR.s](../asm/original/rev0/lib/__osSetSR.s) |
| 675 | `__osSetWatchLo` | `0x02AB30` | 16 | `mtc0 a0, $18` (`setwatchlo.s`) | [__osSetWatchLo.s](../asm/original/rev0/lib/__osSetWatchLo.s) |
| 685 | `osMapTLBRdb` | `0x02AEA0` | 96 | TLB wired RDB mapping (`maptlbrdb.s`) | [osMapTLBRdb.s](../asm/original/rev0/lib/osMapTLBRdb.s) |
| 686 | `func_0002af00` | `0x02AF00` | 80 | TLB invalidate-all loop (`osUnmapTLBAll` / `unmaptlball.s`) | [func_0002af00.s](../asm/original/rev0/lib/func_0002af00.s) |

### FPU Rounding Leaves and 64-Bit Integer Runtime (`9` Rows, `1,004` B)

| Row | Symbol | ROM Start | Bytes | Category | Source |
|---:|---|---|---:|---|---|
| 727 | `ceil_f32` | `0x02D7D0` | 16 | Single-instruction `ceil.w.s` + `mfc1` (`ceilf.s`) | [ceil_f32.s](../asm/original/rev0/lib/ceil_f32.s) |
| 728 | `floor_f32` | `0x02D7E0` | 16 | Single-instruction `floor.w.s` + `mfc1` (`floorf.s`) | [floor_f32.s](../asm/original/rev0/lib/floor_f32.s) |
| 730 | `mul_u64` | `0x02DA84` | 52 | 64-bit multiplication runtime (`__ll_mul`) | [mul_u64.s](../asm/original/rev0/lib/mul_u64.s) |
| 731 | `udivmod_u64` | `0x02DAB8` | 252 | 64-bit unsigned div/rem runtime (`__ull_divrem`) | [udivmod_u64.s](../asm/original/rev0/lib/udivmod_u64.s) |
| 732 | `udivmod_u64_by_u32` | `0x02DBB4` | 204 | 64-bit/32-bit unsigned div/rem helper | [udivmod_u64_by_u32.s](../asm/original/rev0/lib/udivmod_u64_by_u32.s) |
| 733 | `divmod_s64` | `0x02DC80` | 176 | 64-bit signed division (`__ll_div`) | [divmod_s64.s](../asm/original/rev0/lib/divmod_s64.s) |
| 734 | `mod_s64` | `0x02DD30` | 192 | 64-bit signed remainder (`__ll_rem`) | [mod_s64.s](../asm/original/rev0/lib/mod_s64.s) |
| 735 | `divmod_s64_tail` | `0x02DDF0` | 32 | 64-bit signed div/rem helper tail | [divmod_s64_tail.s](../asm/original/rev0/lib/divmod_s64_tail.s) |
| 736 | `mod_s64_tail` | `0x02DE10` | 64 | 64-bit unsigned remainder runtime (`__ull_rem`, custom `$t5`/`$t1` calling convention) | [mod_s64_tail.s](../asm/original/rev0/lib/mod_s64_tail.s) |

## 2. Deferred Non-Assembly Endgame Rows (`7` Executable Rows, `1,784` B)

These `7` rows have concrete compiler-version, ABI-evidence, or structural-padding blockers documented in Wave 25 and post-Wave-25 forensics:

| Row | Symbol | ROM Start | Bytes | Forensic Status |
|---:|---|---|---:|---|
| 439 | `func_0001b650` | `0x01B650` | 336 | JPEG decoder entry; 80/84 words under IDO 5.3 (`-Wb,-noglobal -Wo,-nordstore`). Likely compiled with IDO 7.1 (native Windows IDO 7.1 recomp fails on 64 KB page allocation without WSL). |
| 440 | `func_0001b7a0` | `0x01B7A0` | 416 | JPEG Huffman DC bit-reader (same TU as 439..442; 46/104 words under IDO 5.3 across 143 flag sweeps). |
| 441 | `func_0001b940` | `0x01B940` | 416 | JPEG Huffman AC bit-reader (same TU as 439..442; 42/104 words under IDO 5.3). |
| 442 | `func_0001bae0` | `0x01BAE0` | 320 | JPEG block decode loop (same TU as 439..442; 67/80 words under IDO 5.3). |
| 510 | `func_0002035c` | `0x02035C` | 20 | 8-byte callable body (`func_00020360`: `jr ra; sw zero, 0(a0)`) flanked by 4 leading and 8 trailing zero bytes. Isolated `PURE_C` body and caller forwarding match bytes, but wrapper caller provenance and dual-edge padding ownership remain unreviewed. |
| 707 | `strtol` | `0x02CA70` | 224 | IDO 5.3 reaches 54/56 words with the evidence-backed 1-parameter signature `int strtol(const unsigned char *)` (only `move a1, a0` vs `li v1, 1` swap). An exact match requires an unsubstantiated second parameter, so it is withheld per clean-room/interface policy. |
| 711 | `rand` (`func_0002CBCC`) | `0x02CBCC` | 52 | Shares a 64-byte 16-byte-aligned IDO TU with `srand` (`0x02CBC0`, 12 B). Paired IDO 5.3 reaches 11/13 words (`$t0` vs `$v0` in `srl`/`andi`, likely IDO 7.1). Reverted from legacy `HYBRID_C` to [rand.s](../asm/original/rev0/lib/rand.s). |

## 3. Remaining Legacy `HYBRID_C` Targets (`0` Functions, `0` B)

All active C files in `src/` are `PURE_C` (`0` inline-assembly or register-asm targets remain). The final 3 legacy `HYBRID_C` wrappers (`__osPopThread`, `mod_s64_tail`, and `rand`) were retired back to their original assembly owners above.
