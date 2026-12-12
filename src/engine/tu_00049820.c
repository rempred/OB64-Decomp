#include "common/bcopy.h"
#include "common/types.h"
#include "game/boot_command_stream.h"
#include "game/boot_mode_message_fields.h"

typedef struct {
    u16 flags;
    u8 flags2;
    u8 flags3;
    u8 unk04[2];
    s16 x;
    s16 y;
    s16 x2;
    s16 y2;
    u16 unk0E;
    void *owner;
    u8 unk14[0x14];
    s16 unk28;
    s16 unk2A;
    u8 unk2C[0xC];
    void *slotsA[10];
    void *slotsB[10];
    u8 unk88;
    u8 unk89;
    u8 unk8A;
    u8 unk8B;
    u8 unk8C;
    u8 unk8D;
    u8 unk8E;
    u8 unk8F;
    u8 unk90[4];
    u8 unk94;
    u8 unk95;
    u8 unk96;
    u8 unk97;
    u8 unk98[0xA];
    s16 parent;
    u8 unkA4[4];
} Scene;

typedef struct {
    u8 bytes[0xA8];
} SceneSlot;

extern u8 D_8018F380[];
extern Scene g_state_slot_records[];
extern u8 D_801A07D0[];
extern s32 D_80190F20;
extern u8 *D_801977CC;
extern s32 D_801951A4;
extern void *D_800C4BB8;
extern u16 g_state_slot_status;
extern SceneSlot D_800E82CA[];

int func_0000735C(unsigned short, void *, short, short, unsigned short, unsigned short, unsigned short);
void *resource_alloc_mode1_wrapper(unsigned int size);
void func_00019fc0(void);
s32 func_00007714(unsigned int resource);

void *func_00049820(void) {
    return D_8018F380;
}

void func_0004982c(void) {
    func_00003564(0, 1, 1, 0x80, 1, 0x80, 0x2000);
    D_801977CC = resource_alloc_mode1_wrapper(0x25800);
    D_80190F20 = func_0000735C(0xC000, D_801A07D0, 0, 0, 0x13F, 0xEF, 0xF000);
    g_state_slot_records[D_80190F20].unk88 = D_801951A4;
    g_state_slot_records[D_80190F20].unk8B |= 1;
}

void func_00049918(void) {
    func_00019fc0();
    if (g_state_slot_records[D_80190F20].unk8B & 2) {
        bcopy(D_800C4BB8, D_801977CC, 0x25800);
        g_state_slot_records[D_80190F20].flags2 |= 2;
        g_state_slot_status = 0xFFFE;
    }
}

static void func_000499C4(void) {
}

void func_000499cc(void)
{
    s32 slot_index = func_00007714((unsigned int)D_801A07D0);

    if (slot_index >= 0) {
        D_800E82CA[slot_index].bytes[0] |= 2;
    }
    D_80079618(-0x11);
}
