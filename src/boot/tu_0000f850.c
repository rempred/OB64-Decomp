#include "game/boot_archive_stream.h"
#include "game/ovl04_window_records.h"

extern ArcFile D_800AF340;
extern ArcFile D_800AF358;
extern s32 D_800E79A0;

s32 func_80076F5C(u16 flags, void *callback, s16 x, s16 y, s16 x2, s16 y2, u16 layer);

u8 *strcpy(u8 *d, const u8 *s) {
    u8 *p = d;
    while (*s != 0) {
        *p++ = *s++;
    }
    *p = 0;
    return d;
}

s32 strcmp(const u8 *a, const u8 *b) {
    u8 c1 = *a++;
    u8 c2 = *b++;
    if (c1 != c2) {
        return c1 - c2;
    }
    if (c1 == 0) {
        return 0;
    }
    return strcmp(a, b);
}

void *memset(void *d, s32 c, u32 n) {
    u8 *p = d;
    while (n-- != 0) {
        *p++ = c;
    }
    return d;
}

ArcFile *boot_io_open_stream(void *name, const u8 *mode, u8 *buf, s32 size) {
    if (mode[0] == 'r') {
        if (D_800AF340.open) {
            return ((void *)0);
        }
        D_800AF340.name = name;
        D_800AF340.extent.buf = buf;
        D_800AF340.extent.size = size;
        D_800AF340.pos = 0;
        return &D_800AF340;
    }
    if (D_800AF358.open) {
        return ((void *)0);
    }
    D_800AF358.name = name;
    D_800AF358.extent.buf = buf;
    D_800AF358.extent.size = size;
    D_800AF358.pos = 0;
    return &D_800AF358;
}

s32 boot_io_fread(u8 *dst, s32 size, s32 n, ArcFile *f) {
    s32 i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < size; j++) {
            if (f->pos >= f->extent.size) {
                return i;
            }
            *dst++ = f->extent.buf[f->pos++];
        }
    }
    return i;
}

s32 boot_io_fwrite(const u8 *src, s32 size, s32 n, ArcFile *f) {
    /* The cursor only reads bytes. Its type keeps KMC's retail load and store order. */
    u8 *cursor = (u8 *)src;
    s32 i, j;
    for (i = 0; i < n; i++) {
        for (j = 0; j < size; j++) {
            if (f->pos >= f->extent.size) {
                return i;
            }
            f->extent.buf[f->pos++] = *cursor++;
        }
    }
    return i;
}

static void func_0000FA40(void) {
}

s32 ui_set_scroll_window(s32 callback, s16 x, s16 y, s16 height, u16 flags)
{
    s32 slot = func_80076F5C(0xC800, (void *)callback, x, y, x, y, 0xF000);

    g_state_slot_records[slot].x2 = g_state_slot_records[slot].x + D_800E79A0 - 1;
    if (g_state_slot_records[slot].x2 >= 320) {
        g_state_slot_records[slot].x2 = 319;
        g_state_slot_records[slot].x = 320 - D_800E79A0;
    }
    if (g_state_slot_records[slot].x < 0) {
        g_state_slot_records[slot].x = 0;
    }
    g_state_slot_records[slot].y2 = g_state_slot_records[slot].y + D_800E79A0 - 1;
    if (g_state_slot_records[slot].y2 >= 240) {
        g_state_slot_records[slot].y2 = 239;
        g_state_slot_records[slot].y = 240 - D_800E79A0;
    }
    if (g_state_slot_records[slot].y < 0) {
        g_state_slot_records[slot].y = 0;
    }
    if (g_state_slot_records[slot].y >= 128) {
        g_state_slot_records[slot].flags2 |= 0x10;
        g_state_slot_records[slot].y -= 28;
        g_state_slot_records[slot].y2 -= 28;
    }
    g_state_slot_records[slot].unk28 = height;
    g_state_slot_records[slot].unk2A = flags;
    return slot;
}

static s32 func_0000FC44(const u8 *text)
{
    s32 count = 0;
    u8 code;

    while ((code = *text++) != 0) {
        text += code >> 7;
        count++;
    }
    return count;
}
