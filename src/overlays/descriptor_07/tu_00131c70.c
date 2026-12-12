#include "common/bcopy.h"
#include "game/boot_command_stream.h"
#include "game/chapter_card.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/indexed_record_lookup.h"
#include "game/panel_constructor.h"
#include "game/stage_map_display.h"
#include "game/stage_map_draw.h"

extern u8 D_801EB2D4;
extern u8 D_801EB2D5;
extern u8 D_801F105A;
extern u8 D_801EB2D6;
extern u8 D_801EB2C4[];
extern u8 D_801F365D;
extern s32 D_801F3608;
extern s32 D_801F360C;
extern s32 D_801EB2D8;
extern s32 D_801F0DE0;
extern u8 *D_801F3670;
extern struct Panel *D_801EB280;
extern struct Panel *D_801EB284;
extern void *D_801F3614;
extern s16 D_801F0B50;
extern void *D_80214B48;
extern void *D_80214B60;

extern void func_00019e10(void);
extern void func_0015DF10(u32);
extern void D_8017C384(struct Panel *);
extern void func_000523b4(int value);
extern s8 *equipment_get_name(s32 selector);
extern void func_0004ef34(void *text, s32 x, s32 y);
extern void memset_00023780(void *buffer, s32 bytes);
extern void *D_8009DD38(u32 handle);
extern void *func_00001330(unsigned int);
extern void *func_000016C4(void *ptr);
extern void D_8020CDA0(s32 se);

void func_00131C70(void) {
    if (D_801F3670 != 0) {
        D_80079618(0x218E9B4, D_801EB2D4, -0x11);
        D_801F3670 = 0;
        D_801EB2D4 = 0xFF;
        D_801EB2D5 = 0;
    }
}

#define EMIT(slot, hi, lo) { \
    gTitleCardDisplayListCursor = packet + (slot) + 1; \
    packet[slot].first = (hi); \
    packet[slot].second = (lo); \
}
#define COORD(n) (((u32)(n) * 4) & 0xFFF)
/* Each 64-by-16 strip consumes thirteen commands and advances the drawing position. */
#define STRIP(slot, offset) { \
    EMIT((slot) + 0, 0xFD180000, (u32)(D_801F3670 + (offset))) \
    EMIT((slot) + 1, 0xF5180000, 0x07014160) \
    EMIT((slot) + 2, 0xE6000000, 0) \
    EMIT((slot) + 3, 0xF3000000, 0x073FF040) \
    EMIT((slot) + 4, 0xE7000000, 0) \
    EMIT((slot) + 5, 0xF5182000, 0x00014160) \
    EMIT((slot) + 6, 0xF2000000, 0x000FC03C) \
    EMIT((slot) + 7, 0xE7000000, 0) \
    EMIT((slot) + 8, 0xE4000000 | (COORD(x + 64) << 12) | COORD(y + 16), (COORD(x) << 12) | COORD(y)) \
    EMIT((slot) + 9, 0xE1000000, 0) \
    EMIT((slot) + 10, 0xF1000000, 0x04000400) \
    EMIT((slot) + 11, 0xE7000000, 0) \
    EMIT((slot) + 12, 0xE7000000, 0) \
    y += 16; \
}

void func_00131CC4(void)
{
    s32 x, y;
    CombatDrawCommand *packet;
    if (D_801F105A == 0) {
        if (D_801F3670 != 0) {
            boot_command_stream_resource_node_dispatch(0x0218E9B4, D_801EB2D4, -17);
            D_801F3670 = 0;
            D_801EB2D4 = 255;
            D_801EB2D5 = 0;
        }
        D_801EB2D6 = 30;
        D_801EB2D8 = 0;
        return;
    }
    x = D_801F3608;
    y = D_801F360C - 16;
    if (D_801EB2D4 != D_801EB2D5) {
        if (D_801F3670 != 0) {
            func_00019e10();
            boot_command_stream_resource_node_dispatch(0x0218E9B4, D_801EB2D4, -17);
        }
        D_801F3670 = boot_command_stream_dispatch(0x0218E9B4, D_801EB2C4[D_801EB2D5], -10);
        D_801EB2D4 = D_801EB2C4[D_801EB2D5];
    }

    packet = gTitleCardDisplayListCursor;
    EMIT(0, 0xE7000000, 0)
    EMIT(1, 0xE200001C, 0x5041C8)
    EMIT(2, 0xFCFF9BFF, 0xFF34FE7F)
    EMIT(3, 0xE3001201, 0x2000)
    EMIT(4, 0xE3001001, 0)
    if (D_801EB2D5 < 14) {
        EMIT(5, 0xFB000000, 0xFF)
        STRIP(6, 0)
        STRIP(19, 0x1000)
        STRIP(32, 0x2000)
        STRIP(45, 0x3000)
    }
    if (++D_801EB2D8 >= 2) {
        D_801EB2D8 = 0;
        if (++D_801EB2D5 >= 16) D_801EB2D5 = 0;
        if (D_801EB2D5 == 8 && ((D_801F0DE0 != 99) & (D_801F0DE0 != 27)) && D_801F0DE0 != 28)
            func_0015DF10(0x2D4);
    }
    if (D_801F0DE0 == 0 && !(D_801F365D & 2) && --D_801EB2D6 == 0) {
        D_801EB2D6 = 30;
        --D_801F105A;
    }
}

void func_001324E8(void) {
    struct Panel **p = &D_801EB280;
    if (*p != 0) {
        D_8017C384(*p);
        *p = 0;
    }
    D_8017C384(D_801EB284);
    D_801EB284 = 0;
}

#define PAIR COMBAT_DRAW_PAIR
#define RECT(x, y) { \
    PAIR(0xE4000000 | (COORD((x) + 16) << 12) | COORD((y) + 16), (COORD(x) << 12) | COORD(y)); \
    PAIR(0xE1000000, 0); \
    PAIR(0xF1000000, 0x04000400); \
}
#define LOAD_ICON(tex, pal) { \
    PAIR(0xFD500000, (u32)(tex)); \
    PAIR(0xF5500000, 0x07000000); \
    PAIR(0xE6000000, 0); \
    PAIR(0xF3000000, 0x0707F400); \
    PAIR(0xE7000000, 0); \
    PAIR(0xF5480400, 0); \
    PAIR(0xF2000000, 0x0003C03C); \
    PAIR(0xFD100000, (u32)(pal)); \
    PAIR(0xE8000000, 0); \
    PAIR(0xF5000100, 0x07000000); \
    PAIR(0xE6000000, 0); \
    PAIR(0xF0000000, 0x073FC000); \
    PAIR(0xE7000000, 0); \
}

void func_00132538(Panel *panel, s32 slot) {
    u8 buffer[128];
    s32 x, y, panel_x, panel_y;
    u16 selector;
    u16 label_id;

    if (!((Panel *)((u32)panel + slot * 2))->field18)
        return;
    panel_x = panel->field2C;
    panel_y = panel->field30;
    g_display_list_cursor->first = 0xE7000000;
    g_display_list_cursor->second = 0;
    g_display_list_cursor++;
    func_000523b4(((Panel *)((u32)panel + slot * 2))->field18);
    x = panel_x + 6;
    y = panel_y + 11;
    PAIR(0xE3001001, 0);
    PAIR(0xFD180000, (u32)((PanelImages *)&D_801EB288)->frame);
    PAIR(0xF5180000, 0x07094150);
    PAIR(0xE6000000, 0);
    PAIR(0xF3000000, 0x070FF100);
    PAIR(0xE7000000, 0);
    PAIR(0xF5180800, 0x00094150);
    PAIR(0xF2000000, 0x0003C03C);
    PAIR(0xE7000000, 0);
    RECT(x, y);
    PAIR(0xE7000000, 0);

    y = panel_y + 7;
    PAIR(0xE7000000, 0);
    PAIR(0xE3001001, 0x8000);
    selector = D_801F0B50;
    if (selector & 0x8000) {
        LOAD_ICON((u8 *)((PaletteSlot *)&D_801EB28C)->palette + 0x200, ((PanelImages *)&D_801EB288)->palette);
    } else {
        LOAD_ICON((u8 *)D_801F3614 + ((selector << 8) + 0x100), D_801F3614);
    }
    PAIR(0xE7000000, 0);
    RECT(x, y);
    PAIR(0xE7000000, 0);
    PAIR(0xE7000000, 0);
    memset_00023780(buffer, 0x20);
    label_id = D_801F0B50;
    if (label_id) {
        void *text = label_id & 0x8000 ? equipment_get_name(label_id & 0x7FFF) : item_get_name(label_id);
        func_0004ef34(text, x + 24, y - 5);
        func_0004ef34(D_80214B60, x + 46, y + 10);
    } else {
        func_0004ef34(D_80214B48, x + 5, y + 2);
    }
}

void func_00132B80(s32 k) {
    s16 saved_k = k;
    void **p = &D_801EB288;
    *p = 0;
    D_801EB28C = ((void *)0);
    if (k & 0x8000) {
        u8 *src = D_8009DD38(0x01DEE82C);
        u8 *pal = func_00001330(0x300);
        bcopy(src, pal, 0x200);
        bcopy(src + (((k & 0x7FFF) << 8) + 0x100), pal + 0x200, 0x100);
        func_000016C4(src);
        D_801EB28C = pal;
    }
    *p = func_0000978C(0x0218E9B4, 0x15, -3, 6);
    D_801EB284 = D_8017BFB0(0, 0, func_00132538, 0x9E, 0xA4, 0xA2, 0xA8, 0x5A, 0x95, 0xE6, 0xB7);
    D_8020CDA0(0x2D3);
    D_801F0B50 = saved_k;
}

void func_00132CBC(void)
{
    void **resource = &D_801EB288;

    if (*resource) {
        func_80079618(0x0218E9B4, 0x15, -0x14, 6);
        *resource = 0;
    }
    if (D_801EB28C) {
        func_000016C4(D_801EB28C);
        D_801EB28C = 0;
    }
}
