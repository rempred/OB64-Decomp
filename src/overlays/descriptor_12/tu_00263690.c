#include "common/types.h"

typedef struct ResourceEntry16 {
    s16 unknown00;
    u16 code02;
    s32 key04;
    void *data08;
    u16 next0C;
    u16 unknown0E;
} ResourceEntry16;

extern ResourceEntry16 *D_80220E14;
extern u16 D_80220E10;

extern void *func_80070F30(unsigned int size);
extern void func_80093380(void *destination, u32 bytes);
extern void *func_800712C4(void *data);
extern void func_00260C24(void *data);
extern void *func_00261608(u16 code, s32 key04);

void func_00263690(void)
{
    s32 i;

    D_80220E14 = func_80070F30(1024);
    func_80093380(D_80220E14, 1024);
    for (i = 0; i < 63; i++) {
        D_80220E14[i].next0C = i + 1;
    }
    D_80220E10 = 0;
    D_80220E14[i].next0C = 0xFFFF;
}

void func_00263708(void)
{
    func_800712C4(D_80220E14);
}

void func_0026372C(void)
{
    ResourceEntry16 *entry;

    for (entry = D_80220E14; entry < D_80220E14 + 64; entry++) {
        if (entry->unknown00 != 0 && --entry->unknown00 == 0) {
            func_00260C24(entry->data08);
            /* This store order preserves the retail field-relative addressing
             * in KMC; placing the link store after the clears changes it. */
            entry->next0C = D_80220E10;
            entry->code02 = 0;
            entry->key04 = 0;
            entry->data08 = 0;
            D_80220E10 = entry - D_80220E14;
        }
    }
}

/* Keeping the pop inline retains KMC's separate address and argument copies.
 * Writing the same operations directly in the caller removes both moves. */
static inline ResourceEntry16 *take_resource_entry(void)
{
    ResourceEntry16 *entry;

    if (D_80220E10 == 0xFFFF) {
        for (;;) {
        }
    }
    entry = &D_80220E14[D_80220E10];
    D_80220E10 = entry->next0C;
    return entry;
}

void *func_002637DC(u16 code, s32 key04)
{
    ResourceEntry16 *entry;

    for (entry = D_80220E14; entry < D_80220E14 + 64; entry++) {
        if (entry->unknown00 != 0 && entry->code02 == code &&
            entry->key04 == key04) {
            entry->unknown00 = 5;
            return entry->data08;
        }
    }
    entry = take_resource_entry();
    entry->unknown00 = 5;
    entry->code02 = code;
    entry->key04 = key04;
    entry->data08 = func_00261608(code, key04);
    if (entry->data08 == 0) {
        /* The resource-creation failure has its own retail spin. */
        for (;;) {
        }
    }
    return entry->data08;
}
