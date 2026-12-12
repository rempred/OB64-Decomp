#include "common/types.h"
#include "game/combat_draw_commands.h"
#include "game/ovl09_draw.h"
#include "game/ovl16_rectangle.h"
#include "game/panel_constructor.h"
#include "game/rect_0015f964.h"
#include "game/scenario_item_views.h"
#include "game/scenario_loader_165fc0.h"

typedef struct {
    u8 pad0[0xC8];
    u8 *img;
    u8 *pal;
} Sheet15E;

typedef struct ShopCategoryRow {
    s16 first_index;
    u16 field_02;
    u16 field_04;
    s16 last_index;
    u16 field_08;
} ShopCategoryRow;

typedef float f32;

typedef double f64;

extern signed char D_80214A58[];
extern signed char D_80214A5C[];
extern s32 D_80214F4C;
extern u8 D_80214C30[];
extern s8 *D_80214AF8[];
extern u8 g_high_res_mode;
extern u16 *D_800C4C4C;
extern f32 *D_8018F58C;
extern u8 D_80214C7C;
extern u8 D_80212518[];
extern u8 D_80212410[];
extern u8 D_80213648[];
extern f64 D_80214E48;
extern s32 D_801F0DE0[];
extern s32 D_801F0DE8[];
extern s32 D_801F36C4[];
extern u8 D_80213780;
extern u8 D_80213781;
extern u8 D_80214C87;
extern s8 D_80214C80;
extern void *D_80214A6C;
extern void *D_80214EAC;
extern void *D_80214EA4;
extern void *D_80214EA8;
extern void *D_80214F54;
extern void *D_80214E88;
extern void *D_80214F58;
extern void *D_80214E8C;
extern u8 D_80214A68;

void D_8017C4B4(int);
void D_80179034(void *, int, int);
void D_801818A0(s32 x, s32 y);
void func_001524F4(s32 a, s32 b, s32 c, s32 d);
void func_00152448(u32 pal);
void func_0015DF10(u32 sound);
int __builtin_abs(int value);
s32 strlen(const s8 *);
void func_001520E0(void *pal, void *img, unsigned short w, unsigned short h, unsigned short mode);
void func_00151F40(s32 x, s32 y, s32 k);
void *D_8009DD38(u32 handle);
void *func_000016C4(void *ptr);
void D_8017C2FC(struct Panel *);

void func_0015E8F0(s32 x, s32 y);
void func_0015EC18(s32 x, s32 y);

void func_0015E670(struct Panel *panel, s32 k) {
    u8 *o = (u8 *)panel;
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        u8 b = o[0x22];
        CombatDrawCommand *g = g_display_list_cursor;
        s32 dy;
        s32 c;
        g->first = 0xE7000000;
        g->second = 0;
        g_display_list_cursor = g + 1;
        dy = (b & 1) * 14 + 4;
        D_8017C4B4(e[0xC]);
        D_80179034(D_80214A58, x + 0x15, y + 2);
        D_80179034(D_80214A5C, x + 0x15, y + 0xE);
        {
            s32 d = D_80214F4C;
            if (d < 4) {
                c = d;
            } else {
                c = 7 - d;
            }
        }
        D_801818A0(x + c - 2, y + dy);
    }
}

void func_0015E754(struct Panel *panel, s32 k) {
    u8 *o = (u8 *)panel;
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        CombatDrawCommand *g = g_display_list_cursor;
        s32 i;
        g->first = 0xE7000000;
        g->second = 0;
        g_display_list_cursor = g + 1;
        D_8017C4B4(e[0xC]);
        for (i = 0; i < D_80214C30[(s8)o[0x22]]; i++) {
            s32 dy = i * 16 + 5;
            D_80179034(D_80214AF8[(s8)o[0x22] + i], x + 4, y + dy);
        }
        if (((s8 *)o)[0x23] != 0) {
            func_001524F4((*(s32 *)((u8 *)(o) + (0x7C))), (*(s32 *)((u8 *)(o) + (0x80))) - 12, (*(s32 *)((u8 *)(o) + (0x84))), (*(s32 *)((u8 *)(o) + (0x88))));
            {
                CombatDrawCommand *_g = g_display_list_cursor++;
                _g->first = 0xE3001001;
                _g->second = 0x8000;
            }
            {
                CombatDrawCommand *_g = g_display_list_cursor++;
                _g->first = 0xD7000002;
                _g->second = 0x80008000;
            }
            if (((s8 *)o)[0x23] == 1) {
                func_0015E8F0(x + 6, y - 10);
            } else if (((s8 *)o)[0x23] == 2) {
                func_0015EC18(x + 6, y - 10);
            }
        }
    }
}

void func_0015E8F0(s32 x, s32 y) {
    s32 step = 10;
    s32 shift = (g_high_res_mode ? 3 : 0) | 2;
    if (g_high_res_mode) {
        step = 9;
    }
    func_00152448((u32)(((Sheet15E *)g_panel_list)->pal + 0x100));
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFD500000); _g->second = ((u32)(((Sheet15E *)g_panel_list)->img + 0xF20)); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5500000); _g->second = (0x7000000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE6000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF3000000); _g->second = (0x70FF200); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5400800); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF2000000); _g->second = (0xFC03C); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 0x3F) << shift)) > (0) ? ((s16)((x + 0x3F) << shift)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 0x10) << shift)) > (0) ? ((s16)((y + 0x10) << shift)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << shift)) > (0) ? ((s16)(x << shift)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << shift)) > (0) ? ((s16)(y << shift)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x << shift) < 0) ? (((s16)(1 << step) < 0) ? ((((((s16)(x << shift) * (s16)(1 << step)) >> 7)) > (0) ? ((((s16)(x << shift) * (s16)(1 << step)) >> 7)) : (0))) : ((((((s16)(x << shift) * (s16)(1 << step)) >> 7)) < (0) ? ((((s16)(x << shift) * (s16)(1 << step)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y << shift) < 0) ? (((s16)(1 << step) < 0) ? ((((((s16)(y << shift) * (s16)(1 << step)) >> 7)) > (0) ? ((((s16)(y << shift) * (s16)(1 << step)) >> 7)) : (0))) : ((((((s16)(y << shift) * (s16)(1 << step)) >> 7)) < (0) ? ((((s16)(y << shift) * (s16)(1 << step)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << step)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << step)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_0015EC18(s32 x, s32 y) {
    s32 step = 10;
    s32 shift = (g_high_res_mode ? 3 : 0) | 2;
    if (g_high_res_mode) {
        step = 9;
    }
    func_00152448((u32)(((Sheet15E *)g_panel_list)->pal + 0x120));
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFD500000); _g->second = ((u32)(((Sheet15E *)g_panel_list)->img + 0x1120)); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5500000); _g->second = (0x7000000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE6000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF3000000); _g->second = (0x70BF2AB); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5400600); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF2000000); _g->second = (0xBC03C); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 0x2F) << shift)) > (0) ? ((s16)((x + 0x2F) << shift)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 0x10) << shift)) > (0) ? ((s16)((y + 0x10) << shift)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << shift)) > (0) ? ((s16)(x << shift)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << shift)) > (0) ? ((s16)(y << shift)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x << shift) < 0) ? (((s16)(1 << step) < 0) ? ((((((s16)(x << shift) * (s16)(1 << step)) >> 7)) > (0) ? ((((s16)(x << shift) * (s16)(1 << step)) >> 7)) : (0))) : ((((((s16)(x << shift) * (s16)(1 << step)) >> 7)) < (0) ? ((((s16)(x << shift) * (s16)(1 << step)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y << shift) < 0) ? (((s16)(1 << step) < 0) ? ((((((s16)(y << shift) * (s16)(1 << step)) >> 7)) > (0) ? ((((s16)(y << shift) * (s16)(1 << step)) >> 7)) : (0))) : ((((((s16)(y << shift) * (s16)(1 << step)) >> 7)) < (0) ? ((((s16)(y << shift) * (s16)(1 << step)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << step)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << step)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_0015EF40(ShopCategoryRow *row_arg) {
    ScenarioCursor *row = (ScenarioCursor *)row_arg;
    s16 selected = row->field00;
    s16 first = row->field02;
    u16 keys = *D_800C4C4C;

    if (keys & 0x800) {
        if (selected == first) {
            if (selected != 0) {
                row->field02 = first - 1;
            }
        }
        row->field00 = (row->field00 > 0) ? (row->field00 - 1) : 0;
        if (selected != row->field00) {
            func_0015DF10(2);
        }
    } else if (keys & 0x400) {
        if (selected == (row->field04 - 1) + first) {
            if (first < row->field06 - (row->field04 - 1)) {
                row->field02 = first + 1;
            }
        }
        row->field00 = (row->field00 < row->field06) ? (row->field00 + 1) : row->field06;
        if (selected != row->field00) {
            func_0015DF10(2);
        }
    } else if (keys & 0x2) {
        row->field02 = (first - row->field04 >= 0) ? (first - row->field04) : 0;
        row->field00 = (row->field00 - (row->field04 - 1) > 0)
            ? ((row->field04 - 1) + row->field02)
            : row->field00;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x1) {
        row->field02 = (first + row->field04 < row->field06 - (row->field04 - 1))
            ? (first + row->field04)
            : ((row->field06 - (row->field04 - 1) < 0) ? 0 : row->field06 - (row->field04 - 1));
        row->field00 = (row->field00 + (row->field04 - 1) < row->field06)
            ? row->field02
            : row->field00;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x8) {
        if (selected == (row->field04 - 1) + first) {
            if (row->field02 != 0) {
                row->field00 = selected - 1;
            }
        }
        row->field02 = (row->field02 > 0) ? (row->field02 - 1) : 0;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x4) {
        if (selected == first) {
            if (selected < row->field06 - (row->field04 - 1)) {
                row->field00 = selected + 1;
            }
        }
        row->field02 = (row->field02 < row->field06 - (row->field04 - 1))
            ? (row->field02 + 1)
            : ((row->field06 - (row->field04 - 1) < 0) ? 0 : row->field06 - (row->field04 - 1));
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    }
}

void func_0015F260(s32 x, s32 y, u32 value, s32 digits)
{
    s32 skipLeading = 0;
    s32 magnitude;
    s32 number = (s32)value;
    s32 digitX;
    s32 column;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) {
            digits = 1;
        } else {
            digits = magnitude < 100 ? 2 : 3;
        }
    } else if (digits < 0) {
        digits = -digits;
        skipLeading = 1;
    }
    number = magnitude;
    digitX = x + (digits - 1) * 7;
    for (column = 0; column < digits; column++) {
        s32 digit = number % 10;
        if (((skipLeading != 0) & (number == 0)) && column != 0) {
            goto advance_column;
        }
        OVL16_GFX(0xE7000000, 0);
        OVL16_RECT(digitX, y, digitX + 7, y + 9, digit * 7 * 32, 0, 1024, 1024);
        OVL16_GFX(0xE7000000, 0);
advance_column:
        number /= 10;
        digitX -= 7;
    }
    OVL16_GFX(0xE7000000, 0);
}

void func_0015F504(s32 top, u8 first, u8 style)
{
    s32 i = 0;
    s32 count = D_80214C30[(u8)first];
    s32 max_width = 0;
    s32 center, left, width, bytes;
    s32 anchor;
    Panel *panel;
    for (; i < count; i++) {
        bytes = strlen(D_80214AF8[(u8)first + i]);
        bytes = bytes / 2 + (bytes & 1);
        if (max_width < bytes) max_width = bytes;
    }
    bytes = max_width;
    anchor = top + 4;
    center = anchor + count * 8;
    width = bytes * 11;
    left = (311 - width) / 2;
    panel = func_00051eb0(0x100, 0, func_0015E754, 156, center - 4, 164, center + 4,
                         left, top, left + width + 9, top + count * 16 + 8);
    panel->field22 = first;
    panel->field23 = style;
}

void func_0015F694(s32 x, s32 y) {
    u8 c;
    s32 b;
    f32 h = *D_8018F58C;
    D_80214C7C = (D_80214C7C + 1) & 7;
    if (h < D_80214E48) {
        y -= 6;
    }
    c = D_80214C7C;
    if (c < 4) {
        b = c;
    } else {
        b = 7 - c;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xE7000000;
        g->second = 0;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xFA000000;
        g->second = -1;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xDE000000;
        g->second = (u32)D_80213648;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xE3000C00;
        g->second = 0;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xE200001C;
        g->second = 0x504240;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xFC119623;
        g->second = 0xFF2FFFFF;
    }
    func_001520E0(D_80212518, D_80212410, 16, 32, 2);
    func_00151F40(x, y + b + 8, 0x3F);
    {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xE7000000;
        g->second = 0;
    }
}

s32 func_0015F838(void *buffer)
{
    u8 *markers = buffer;
    s32 i;
    s32 result;
    if ((D_801F0DE0[0] == 1) | (D_801F0DE0[0] == 8)) {
        u8 state = D_80213780;
        if (state != D_80214C87) {
            D_80214C87 = state;
            if (state && D_80213781 != 255) {
                for (i = 0; i < 3; i++) {
                    if (D_801F36C4[i] == -1) {
                        if (D_801F0DE0[0] == 1) markers[i] = 1; else markers[i] = 2;
                        break;
                    }
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        if (D_801F36C4[i] != -1) break;
        if (D_801F0DE8[0] == 2) markers[i] = 0;
    }
    result = 1;
    if (D_801F36C4[0] == -1 && D_80214C80 == -1)
        result = D_801F0DE0[0] == 42;
    return result;
}

void func_0015F964(s32 x0, s32 x1, s32 y0, s32 y1, u32 arg4) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE2001E01); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x504240); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = (0x1236FF90); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFCFFFFFF); _g->second = (0xFFFDF6FB); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE4000000 | (((x1 << 2) & 0xFFF) << 12) | ((y1 << 2) & 0xFFF)); _g->second = ((((x0 << 2) & 0xFFF) << 12) | ((y0 << 2) & 0xFFF)); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE1000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF1000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFCFFFFFF); _g->second = (0xFFFCF279); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0xF0A4000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE2001E01); _g->second = (1); };
}

void func_0015FB14(void) {
    D_80214A6C = D_8009DD38(0x1DE9BC0);
    D_80214EAC = D_8009DD38(0x1DE9FA4);
}

void func_0015FB50(void) {
    func_000016C4(D_80214A6C);
    func_000016C4(D_80214EAC);
    D_80214A6C = ((void *)0);
}

void func_0015FB88(void) {
    D_8017C2FC(D_80214EA4);
    D_8017C2FC(D_80214EA8);
    func_000016C4(D_80214F54);
    func_000016C4(D_80214E88);
    func_000016C4(D_80214F58);
    func_000016C4(D_80214E8C);
    D_80214A68 = 0;
}
