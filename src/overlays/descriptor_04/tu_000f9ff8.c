#include "game/ovl04_window_records.h"

extern u8 D_8019EE48;

int ui_set_scroll_window(int callback, s16 x, s16 y, s16 height, u16 flags);

int func_000f9ff8(u8 windowId, u16 value96, u16 value88, u8 value8B, u8 flag)
{
    int slot = ui_set_scroll_window((int)func_000E5968, 0, 0, 0, 0);

    g_state_slot_records[slot].unk88 = value88 >> 8;
    g_state_slot_records[slot].unk89 = value88;
    g_state_slot_records[slot].unk8A = 0;
    if (flag) {
        g_state_slot_records[slot].unk8A = 4;
    }
    g_state_slot_records[slot].unk8B = value8B;
    g_state_slot_records[slot].unk8F = windowId;
    g_state_slot_records[slot].unk96 = value96 >> 8;
    g_state_slot_records[slot].unk97 = value96;
    g_state_slot_records[slot].unk8C = 0;
    g_state_slot_records[slot].unk8D = 0;
    g_state_slot_records[slot].unk94 = 0;
    g_state_slot_records[slot].unk95 = 0;
    return slot;
}

s32 func_000fa120(u16 a, s16 b, u16 c) {
    s32 i = ui_set_scroll_window((s32)D_80198BE8, 0, 0, 0, 0);
    g_state_slot_records[i].unk88 = (a >> 8) | 0x80;
    g_state_slot_records[i].unk89 = a;
    if (b >= 0) {
        g_state_slot_records[i].unk8A = 0x40;
        g_state_slot_records[i].unk8C = b >> 8;
        g_state_slot_records[i].unk8D = b;
    } else {
        g_state_slot_records[i].unk8A = 0xC0;
        g_state_slot_records[i].unk8C = 0;
        g_state_slot_records[i].unk8D = 0;
    }
    g_state_slot_records[i].unk94 = c >> 8;
    g_state_slot_records[i].unk8B = 0;
    g_state_slot_records[i].unk95 = c;
    g_state_slot_records[i].unk8F = 0xFF;
    g_state_slot_records[i].unk96 = 0;
    g_state_slot_records[i].unk97 = 0;
    return i;
}

s32 func_000fa280(s32 id, s32 a, s32 b, s32 c, u8 flag, s32 d, s32 e) {
    s32 i = D_8019EE58(id, a, b, c, flag);
    g_state_slot_records[i].unk8C = (u16)d >> 8;
    g_state_slot_records[i].unk8D = d;
    g_state_slot_records[i].unk94 = (u16)e >> 8;
    g_state_slot_records[i].unk95 = e;
    return i;
}

int func_000fa314(u8 windowId)
{
    int slot;

    for (slot = 0; slot < 6; slot++) {
        if ((g_state_slot_records[slot].flags & 0x8000) &&
            g_state_slot_records[slot].owner == func_000E5968 &&
            g_state_slot_records[slot].unk8F == windowId) {
            return (g_state_slot_records[slot].unk8A & 1) * 2;
        }
    }
    return (D_8019EE48 & 2) ? 3 : 1;
}

s32 func_000fa3b0(void) {
    s32 i;
    for (i = 0; i < 6; i++) {
        if ((g_state_slot_records[i].flags & 0x8000) && g_state_slot_records[i].owner == D_80198BE8 && g_state_slot_records[i].unk8F == 0xFF) {
            if (g_state_slot_records[i].unk8A & 1) {
                goto two;
            }
            return 0;
        }
    }
    if (!(D_8019EE48 & 2)) {
        goto one;
    }
    return 3;
two:
    return 2;
one:
    return 1;
}

void func_000fa460(u8 windowId)
{
    int slot;

    for (slot = 0; slot < 6; slot++) {
        if ((g_state_slot_records[slot].flags & 0x8000) &&
            g_state_slot_records[slot].owner == func_000E5968 &&
            g_state_slot_records[slot].unk8F == windowId) {
            g_state_slot_records[slot].unk8A |= 2;
            g_state_slot_records[slot].unk0E = 0xF000;
            return;
        }
    }
}

void func_000fa4f4(u8 windowId)
{
    int slot;

    for (slot = 0; slot < 6; slot++) {
        if ((g_state_slot_records[slot].flags & 0x8000) &&
            g_state_slot_records[slot].owner == func_000E5968 &&
            g_state_slot_records[slot].unk8F == windowId) {
            g_state_slot_records[slot].flags |= 0x1000;
            return;
        }
    }
}

void func_000fa56c(void)
{
    int slot;

    for (slot = 0; slot < 6; slot++) {
        if ((g_state_slot_records[slot].flags & 0x8000) &&
            g_state_slot_records[slot].owner == func_000E5968) {
            g_state_slot_records[slot].flags |= 0x1000;
        }
    }
}
