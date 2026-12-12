#include "game/effect_runtime_e03_internal.h"

typedef struct E03CommandPair {
    u16 mask_00;
    u16 command_02;
} E03CommandPair;

extern E03CommandPair D_80220240[3];

void *D_80220D60;
u16 D_80220D64;
s32 D_80220D68;
E03Pool94 *D_80220D6C;
E03Pool94 **D_80220D70;

void func_00261E90(void)
{
    E03Pool94 *record;
    s32 index;

    D_80220D68 = 32;
    D_80220D60 = func_80070F30(0x1300);
    D_80220D6C = D_80220D60;
    D_80220D70 = (E03Pool94 **)&D_80220D6C[D_80220D68];
    for (index = 0; index < D_80220D68; index++) {
        D_80220D6C[index].callback_04 = 0;
    }

    record = D_80220D6C;
    D_80220D64 = 0;
    for (index = 0; index < D_80220D68 - 1; index++, record++) {
        record->next_00 = index + 1;
    }
    record->next_00 = 0xFFFF;
}

void func_00261F60(void)
{
    func_800712C4(D_80220D60);
}

void func_00261F84(void)
{
    E03Pool94 *record;
    E03Pool94 *other;
    s32 count;
    s32 used;
    s32 index;
    s32 other_index;
    s32 pair_offset;
    u32 flags;

    count = D_80220D68;
    record = D_80220D6C;
    for (index = 0; index < count; index++, record++) {
        record->flags_0A &= 0xFFFE;
    }

    used = 0;
    record = D_80220D6C;
    /* Advancing the record first retains the original branch-delay scheduling. */
    for (index = 0; index < D_80220D68; record++, index++) {
        if (record->callback_04 != 0 && !(record->flags_0A & 1)) {
            D_80220D70[used] = record;
            used++;
            record->flags_0A |= 1;
            for (other_index = index + 1, other = record + 1;
                 other_index < D_80220D68; other_index++, other++) {
                if (other->callback_04 == record->callback_04) {
                    D_80220D70[used] = other;
                    used++;
                    other->flags_0A |= 1;
                }
            }
        }
    }
    if (used < D_80220D68) {
        D_80220D70[used] = 0;
    }

    for (index = 0; index < D_80220D68; index++) {
        record = D_80220D70[index];
        if (record == 0) {
            break;
        }
        flags = record->flags_08;
        if (flags & 0x8000) {
            if (flags & 0x4000) {
                record->callback_04(2, record);
                record->callback_04 = 0;
                func_002622B4(record);
            } else {
                record->callback_04(1, record);
                record->flags_08 |= 0x4000;
            }
        } else {
            for (pair_offset = 0; pair_offset < 3; pair_offset++) {
                if (D_80220240[pair_offset].mask_00 & flags) {
                    record->callback_04(D_80220240[pair_offset].command_02,
                                        record);
                }
            }
            if (!(record->flags_0A & 0x2000)) {
                record->field_10++;
                if (record->flags_0A & 0x0200) {
                    if (record->field_18 < record->field_10) {
                        record->field_10 = record->field_14;
                    }
                } else if (func_002623E0(record)) {
                    if (record->flags_0A & 0x8000) {
                        func_002623C4(record);
                    } else if (record->flags_0A & 0x4000) {
                        record->field_10 = 0;
                    } else {
                        record->field_10 = record->callback_04(6, record);
                    }
                }
            }
        }
    }
}

void *func_00262264(void)
{
    E03Pool94 *record;

    if (D_80220D64 != 0xFFFF) {
        record = &D_80220D6C[D_80220D64];
        D_80220D64 = record->next_00;
    } else {
        for (;;) {
        }
    }
    return record;
}

void func_002622B4(void *recordView)
{
    E03Pool94 *record = recordView;
    record->callback_04 = 0;
    record->next_00 = D_80220D64;
    D_80220D64 = record - D_80220D6C;
}

void func_00262308(void *arg0)
{
    (*(signed short *)((signed char *)(arg0) + (8))) = 7;
    (*(int *)((signed char *)(arg0) + (4))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0xA))) = 0;
    (*(int *)((signed char *)(arg0) + (0xC))) = 0x708;
    (*(int *)((signed char *)(arg0) + (0x10))) = 0;
}

void *func_00262328(void *callback)
{
    E03Pool94 *record;

    if (D_80220D64 != 0xFFFF) {
        record = &D_80220D6C[D_80220D64];
        D_80220D64 = record->next_00;
    } else {
        for (;;) {
        }
    }
    if (record != 0) {
        record->flags_08 = 7;
        record->callback_04 = 0;
        record->flags_0A = 0;
        record->field_0C = 0x708;
        record->field_10 = 0;
        record->callback_04 = (E03Callback94)callback;
        ((E03Callback94)callback)(0, record);
    }
    return record;
}

void func_002623C4(void *arg0)
{
    (*(unsigned short *)((signed char *)(arg0) + (0xA))) = (unsigned short) ((*(unsigned short *)((signed char *)(arg0) + (0xA))) & 0x3FFF);
    (*(unsigned short *)((signed char *)(arg0) + (8))) = (unsigned short) ((*(unsigned short *)((signed char *)(arg0) + (8))) | 0x8000);
}

int func_002623E0(void *arg0)
{
    return (*(int *)((signed char *)(arg0) + (0x10))) >= (*(int (**)(int, void *))((signed char *)(arg0) + (4)))(6, arg0);
}

void func_0026241C(void *arg0, int arg1, int arg2)
{
    (*(int *)((signed char *)(arg0) + (0x14))) = arg1;
    (*(int *)((signed char *)(arg0) + (0x18))) = arg2;
    (*(unsigned short *)((signed char *)(arg0) + (0xA))) = (unsigned short) ((*(unsigned short *)((signed char *)(arg0) + (0xA))) | 0x200);
}

void func_00262434(void *recordView)
{
    E03Pool94 *record = recordView;
    record->flags_0A &= 0xFDFF;
}
