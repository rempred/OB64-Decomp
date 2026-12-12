#include "common/types.h"

static u16 D_80220D50;
static u32 D_80220D54;
static struct E03Pool80 *D_80220D58;

#include "game/effect_runtime_e03_internal.h"

void func_00261C90(void)
{
    E03Pool80 *slot;
    u32 last;
    u32 index;

    D_80220D54 = 0x100;
    slot = func_80070F30(0x8000);
    last = D_80220D54 - 1;
    D_80220D58 = slot;
    D_80220D50 = 0;

    for (index = 0; index < last; index++, slot++) {
        slot->next_00 = index + 1;
    }
    slot->next_00 = 0xFFFF;
}

void func_00261D00(void)
{
    func_800712C4(D_80220D58);
}

/* Includes the physical 00261D60 continuation in the same callable body. */
void *func_00261D24(void)
{
    E03Pool80 *record;

    if (D_80220D50 != 0xFFFF) {
        record = &D_80220D58[D_80220D50];
        D_80220D50 = record->next_00;
    } else {
        /* The original pool-exhaustion branch spins at ROM 00261D58. */
        for (;;) {
        }
    }
    record->field_18 = 1;
    record->field_10 = 0;
    record->field_0C = 0;
    record->field_08 = 0;
    record->field_14 = 0;
    return &record->field_04;
}

void func_00261D7C(void *payload)
{
    E03Pool80 *record;

    record = (E03Pool80 *)((u8 *)payload - 4);
    record->next_00 = D_80220D50;
    D_80220D50 = ((s32)record - (s32)D_80220D58) >> 7;
}

/* The inline helper preserves KMC allocation and return-value lifetimes. */
static inline void *e03AllocatePool80(void)
{
    E03Pool80 *record;

    if (D_80220D50 != 0xFFFF) {
        record = &D_80220D58[D_80220D50];
        D_80220D50 = record->next_00;
    } else {
        for (;;) {
        }
    }
    record->field_10 = 0;
    record->field_0C = 0;
    record->field_08 = 0;
    record->field_14 = 0;
    record->field_18 = 1;
    return &record->field_04;
}

void *func_00261DA8(void *value)
{
    void *payload;

    payload = e03AllocatePool80();
    if (payload != 0) {
        *(s32 *)payload = (s32)value;
        func_001F0F6C(payload);
    }
    return payload;
}

void func_00261E30(void *payload)
{
    E03Pool80 *record;

    if (payload != 0) {
        func_001F0F90(payload);
        record = (E03Pool80 *)((u8 *)payload - 4);
        record->next_00 = D_80220D50;
        D_80220D50 = ((s32)record - (s32)D_80220D58) >> 7;
    }
}
