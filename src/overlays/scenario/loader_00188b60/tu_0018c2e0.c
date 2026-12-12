#include "game/scenario_188b60.h"
#include "game/unit_record_lookup.h"
#include "game/boot_command_stream.h"
/* Keep the alternate header declarations separate. The code uses the shared character records. */
#define g_player_character_records ovl14_character_names
#include "game/ovl14_names.h"
#undef g_player_character_records
#include "game/character_display_records.h"
#include "game/army_records.h"
#include "game/dialog134.h"
#include "game/stage_map_command_data.h"
#include "game/unit_cleanup.h"
#include "game/panel_constructor.h"
#include "game/cutscene_panels.h"
#include "game/character_record.h"
#include "game/combat_draw_commands.h"
#include "game/icon_coordinate.h"
#include "game/rect_0015f964.h"

struct ShopCategoryRow;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    u8 *first;
    u8 pad04[4];
    u8 *second;
    u8 pad0C[0x88];
    u8 *slot_texture;
} SlotTextures;

extern s32 D_801F3658;
extern u8 D_801969BA[][11];

static Panel *D_8021B590;
static void *D_8021B594;
static u8 D_8021B598[5];
static u8 D_8021B59D;
static u8 D_8021B59E;
static s32 D_8021B5A0;
static s32 D_8021B5A4;
static s32 D_8021B5A8;
static s32 D_8021B5AC;
static s32 D_8021B5B0;
static s32 D_8021B5B4;
static u8 D_8021B5B8;
static u8 D_8021B5B9;
static u8 *D_8021B5BC;
static u8 D_8021B5C0;
static u8 pad_8021B5C1[7];
static u8 D_8021B5C8[30];
static s16 D_8021B5E6;
static s16 D_8021B5E8;
static s16 D_8021B5EA[1];
static s16 D_8021B5EC;

u8 D_8021B580;

extern Panel *D_8021B588[2];
extern Panel *D_8021B58C;
extern s32 D_801F0B94;
extern s32 D_801ED5B0;
extern s32 D_801F0B98;
extern s32 D_801F3618;
extern u8 D_80210219;
extern u8 D_8021B4E0;
extern u8 D_8021B4E1;
extern SlotTextures *D_801ED5C0;
extern Gfx *gTitleCardDisplayListCursor;
extern s8 D_8018F480;
extern u8 *D_801F0B90;
extern u8 *D_801F0BCC;
extern u8 *D_801F36C0;
extern Gfx D_801EB1D0[];
extern u8 D_80210217[][5];
extern u8 D_80193BC0_copy[][0x38];
extern u8 D_8018ECE4[][6];
extern u8 D_80187C59[][0x48];
extern s32 D_8021B4B8[][2];
extern u8 D_80213648[];
extern u8 D_80212768[];
extern u8 D_801F39B0[];
extern u8 D_80212518[];
extern u8 D_80212410[];
extern u8 D_8021B4E2;
extern u8 D_8021B4E3;
extern s32 D_80214F4C;
extern u8 D_8021B4B0[];
extern u8 D_80211530[];
extern u8 D_80212920[];
extern u8 D_80212898[];
extern void *D_801ED3F4;
extern void *D_801ED3F8;
extern void *D_801ED3FC;
extern void *D_801ED400;
extern s32 D_801F0DE0;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;
extern u16 *D_800C4C4C;
extern u16 *D_800C4BDC;
extern u16 *D_801F0CA0;

void func_00052284(Panel *panel);
void func_0015DF10(u32 value);
u8 stage_legion_get_movement_type(u8 *record);
void D_8017C4B4(int);
void D_802027DC(void);
void D_80200DD0(s32 x, s32 y, s32 icon);
void D_802001A8(s32 x, s32 y, s32 n, s32 digits);
void D_80200A38(s32 x, s32 y);
void D_8020078C(u8 n, s32 x, s32 y);
void D_80200F70(void *pal, void *img, u16 w, u16 h, u16 mode);
void D_801D66D0(u8 *dst, u8 *legion, u8 formation);
void *D_8016B070(u8 strategy);
void D_80179034(void *s, s32 x, s32 y);
void D_802012D8(void *pal);
void D_80201384(s32 a, s32 b, s32 c, s32 d);
s32 func_00043e18(s32 primary, s32 secondary);
void func_0015239C(u32 palette);
void func_00152448(u32 palette);
void func_001520E0(void *palette, void *image, u16 width, u16 height, u16 mode);
void func_000523b4(s32 fade);
void func_0004ef34(void *text, s32 x, s32 y);
void func_001524F4(s32 x0, s32 y0, s32 x1, s32 y1);
void func_001551C0(s32 fade);
void func_00050604(void);
void func_00050614(void);
void func_000577a0(s32 x, s32 y);
s32 func_0012F530(void *unit);
void func_0015EF40(struct ShopCategoryRow *row);
void func_00054e24(s32 a, u16 kind, s16 x, s16 y, s16 w, s16 h,
                          s16 x2, s16 y2, s16 w2, s16 h2);

static void func_0018D06C(void);
static void func_0018D0E0(void);
void func_0018D164(Panel *w, s32 page);
static void func_0018DB64(void);

void func_0018C2E0(s32 *list)
{
    u8 frame_padding[16];
    u8 leader;
    s32 index = 0;

    while (*list >= 0) {
        D_8021B5C8[index] = *list;
        list++;
        index++;
    }
    while (index < 30) {
        D_8021B5C8[index] = 255;
        index++;
    }
    D_8021B5EC = -1;
    D_8021B5E8 = 0;
    D_8021B5E6 = 0;
    D_8021B5B4 = func_0012E968(*(MapUnit **)((u32)g_map_unit_ptrs + D_801F3658 * 4));
    memset_00023780(D_8021B598, 5);
    for (index = 0; index < 5; index++) {
        D_8021B598[index] = D_801969BA[D_8021B5B4][index];
    }
    /* KMC barrier: prevents D_8021B5B4 load and call args hoisting ahead of store. */
    do {
        D_8021B59E = 0;
    } while (0);
    D_8021B5A4 = -1;
    D_8021B5A8 = -1;
    D_8021B5B0 = -1;
    D_8021B5AC = -1;
    D_8021B588[0] = 0;
    D_8021B58C = 0;
    D_8021B590 = 0;
    D_8021B594 = 0;
    D_8021B5A0 = 0;
    D_8021B59D = 1;
    D_8021B5B8 = 0;
    D_8021B5B9 = 0;
    D_8021B5C0 = 0;
    leader = D_801969BA[D_8021B5B4][0];
    D_801ED5B0 = -1;
    D_801F0B94 = 178;
    D_801F0B98 = 122;
    D_801F3618 = leader;
    D_8021B5BC = boot_command_stream_dispatch(0x0218E9B4, 4, -3, 2);
    D_80210219 = 0x22;
}

static __inline__ void show_slot_message(u8 message)
{
    D_8021B580 = message;
    D_8021B5B9 = 1;
    func_0015DF10(9);
}

static __inline__ void open_slot_panel(void)
{
    func_0018DB64();
    D_8021B4E0 = 1;
    D_8021B5A0 = 0;
    D_8021B5A8 = D_8021B59E;
    func_0015DF10(6);
}

void func_0018C4CC(void)
{
    /* Unreferenced local space below the saved registers in the retail frame. */
    u8 frame_padding[16];
    MapUnit *unit;
    s32 index, previous;
    s8 remaining;
    LegionRecord *record;
    if (!D_8021B59D || !D_801ED5C0) return;
    switch (D_8021B59D) {
    case 1:
        if (D_8021B5B8 + 10 >= 256) {
            D_8021B5B8 = 255;
            D_8021B59D = 2;
        } else {
            D_8021B5B8 += 10;
        }
        break;
    case 2:
        break;
    case 3:
        if (D_8021B5B8 - 24 < 0) {
            D_8021B5B8 = 0;
            D_8021B59D = 0;
            D_8021B5A0 = -100;
            boot_command_stream_resource_node_dispatch(0x0218E9B4, 4, -20, 2);
        } else {
            D_8021B5B8 -= 24;
        }
        return;
    }
    unit = g_map_unit_ptrs[D_801F3658];
    D_8021B5B4 = func_0012E968(unit);
    if (D_8021B5A8 == -1) D_8021B5AC = D_8021B598[D_8021B59E];
    func_0018D06C();
    if (D_8021B5A8 != -1) {
        D_8021B5B0 = D_8021B5C8[D_8021B5E6];
        func_0018D0E0();
    } else if (D_8021B5A4 != -1) {
        func_00052284(D_8021B58C);
        D_8021B5A4 = -1;
    }
    if (D_8021B4E0) {
        if (D_8021B4E0 >= 9) {
            if (!D_8021B590) {
                if (D_8021B4E1 == 1) {
                    func_0018CB54();
                    record = &g_legion_records[func_0012E968(unit)];
                    record->move_type = stage_legion_get_movement_type((u8 *)record);
                    D_8021B5A8 = -1;
                    D_8021B4E1 = 0;
                }
                D_8021B5EC = -1;
                D_8021B5E8 = 0; D_8021B5E6 = 0;
            }
            D_8021B4E0 = 0;
        } else {
            D_8021B4E0++;
        }
        D_8021B5A0 = 0;
        return;
    }
    if (!D_8021B5A0) return;
    if (D_8021B5B9) {
        if (func_00134830(D_8021B580, 0, 0, 0, 1, 120) != 2) {
            D_8021B5B9 = 0;
            D_8021B5A0 = 0;
        }
        return;
    }
    if (D_8021B5A0 > 0) {
        if (D_8021B59E == 0) {
            show_slot_message(0x44);
            return;
        }
        if (D_8021B5A8 == -1) {
            if (D_8021B5AC == 255) {
                remaining = 0;
                for (index = 0; index < 5; index++) {
                    if (D_801971F2[D_801969BA[D_8021B5B4][0]].members[index] >= 100) remaining++;
                }
                {
                    u8 *members = D_801969BA[D_8021B5B4];
                    for (index = 1; index < 5; index++) {
                        if (members[index] != 255) remaining--;
                    }
                }
                if (remaining <= 0) {
                    show_slot_message(0x43);
                    return;
                }
                if (D_8021B5AC == 255 && D_8021B5C8[0] == 255) {
                    show_slot_message(0x47);
                    return;
                }
            }
            if (D_8021B59E >= 3) {
                if (D_8021B598[D_8021B59E - 2] != 255) {
                    open_slot_panel();
                    return;
                } else {
                    show_slot_message(0x45);
                    return;
                }
            } else {
                open_slot_panel();
                return;
            }
        } else if (D_8021B5AC == 255 && D_8021B5E6 == D_8021B5EC) {
            D_8021B5A0 = 0;
            func_0015DF10(9);
            return;
        } else if (D_8021B5AC != 255 && D_8021B5E6 == D_8021B5EC && D_8021B59E < 3 &&
                   D_8021B598[D_8021B59E + 2] != 255) {
            show_slot_message(0x46);
            return;
        } else {
            {
                Panel **open_panel = &D_8021B590;
                func_00052284(*open_panel);
                *open_panel = 0;
            }
            D_8021B4E0 = 1;
            D_8021B4E1 = 1;
            func_0015DF10(0);
            return;
        }
    } else {
        if (D_8021B5A8 != -1) {
            {
                Panel **open_panel = &D_8021B590;
                func_00052284(*open_panel);
                *open_panel = 0;
            }
            D_8021B4E0 = 1;
            D_8021B4E1 = 0;
            D_8021B5A8 = -1;
            D_8021B5A0 = 0;
        } else {
            if (D_8021B588[0]) func_00052284(D_8021B588[0]);
            if (D_8021B5A4 != -1) func_00052284(D_8021B58C);
            D_80210219 = 0x11;
            D_8021B5A0 = 0;
            D_801F3618 = -1;
            D_8021B59D = 3;
            D_8021B5B8 -= 24;
        }
        func_0015DF10(1);
        return;
    }
}

static __inline__ void reset_unit(MapUnit *unit, int set_group_flag)
{
    func_0010746C(unit);
    unit->bytes_90[2] = 0;
    unit->bytes_90[1] = 0;
    unit->words_7c[2] = -1;
    unit->words_7c[1] = -1;
    unit->flags &= ~0x80;
    if (set_group_flag) {
        unit->flags |= 0x40;
    } else {
        unit->flags &= ~0x40;
    }
    unit->flags &= ~0x4000;
    unit->flags &= ~0x8000;
    unit->flags &= ~0x10000;
    unit->flags &= ~0x800000;
}

void func_0018CB54(void)
{
    MapUnit *unit;
    s16 selection = D_8021B5E6;
    s32 slot = D_8021B5A8;
    u8 member;
    u8 replacement;
    s32 index;
    if (selection != D_8021B5EC) {
        member = D_801969BA[D_8021B5B4][slot];
        if (member != 0xFF) {
            unit = g_map_unit_ptrs[member];
            reset_unit(unit, 0);
            unit = g_map_unit_ptrs[D_8021B5C8[selection]];
            reset_unit(unit, 1);
            member = D_801969BA[D_8021B5B4][slot];
            D_801969BA[D_8021B5B4][slot] = D_8021B5C8[selection];
            replacement = D_801969BA[D_8021B5B4][slot];
            D_8021B5C8[selection] = member;
            D_8021B598[slot] = replacement;
        } else {
            unit = g_map_unit_ptrs[D_8021B5C8[selection]];
            reset_unit(unit, 1);
            D_801969BA[D_8021B5B4][slot] = D_8021B5C8[selection];
            D_8021B598[slot] = D_801969BA[D_8021B5B4][slot];
            for (index = selection; D_8021B5C8[index] != 0xFF; index++) {
                D_8021B5C8[index] = D_8021B5C8[index + 1];
            }
        }
    } else {
        s32 group_offset = D_8021B5B4 * sizeof(D_801969BA[0]);
        u8 *group = (u8 *)D_801969BA + group_offset;
        u8 chosen = group[slot];

        unit = g_map_unit_ptrs[chosen];
        reset_unit(unit, 0);
        index = 0;
        while (D_8021B5C8[index] != 0xFF) index++;
        D_8021B5C8[index] = D_801969BA[D_8021B5B4][slot];
        D_801969BA[D_8021B5B4][slot] = 0xFF;
        D_8021B598[slot] = D_801969BA[D_8021B5B4][slot];
    }
    g_legion_records[D_8021B5B4].move_type = stage_legion_get_movement_type((u8 *)&g_legion_records[D_8021B5B4]);
    g_legion_records[D_8021B5B4].field_0A = 11 - func_0012E8EC(g_map_unit_ptrs[D_801969BA[D_8021B5B4][0]]);
}

static void func_0018D06C(void) {
    Panel **p = &D_8021B588[0];
    if (*p == ((void *)0)) {
        *p = D_8017BFB0(0, 0, func_0018D164, 0x18, 0x18, 0x1C, 0x1C, 0x18, 0x18, 0x91, 0x4A);
    }
}

static void func_0018D0E0(void) {
    if (D_8021B5A4 == -1) {
        D_8021B5A4 = D_8021B5B0;
        D_8021B58C = D_8017BFB0(0, 0, func_0018D164, 0x124, 0x18, 0x128, 0x1C, 0xAF, 0x18, 0x128, 0x4A);
    }
}

#define WINDOW_FADE(w, i) (((s16 *)((u8 *)(w) + 0x18))[i])
#define WINDOW_RECT(w, i) (((s32 *)((u8 *)(w) + 0x7C))[i])

void func_0018D164(Panel *w, s32 page) {
    s32 x;
    s32 y;
    s32 sq;
    s32 i;
    u8 slots[5];
    s32 p;
    s32 col;
    s32 row;
    if (WINDOW_FADE(w, page) == 0) {
        return;
    }
    x = w->field2C;
    y = w->field30;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    D_8017C4B4(WINDOW_FADE(w, page));
    if (w == D_8021B588[0]) {
        sq = D_8021B5AC;
    } else {
        sq = D_8021B5B0;
    }
    D_802027DC();
    if (sq != 0xFF) {
        D_80200DD0(x + 4, y + 4, 4);
        D_80200DD0(x + 0x17, y + 4, 0);
        D_802001A8(x + 0x28, y + 4, g_squad_records[sq].number, 2);
        D_80200A38(x + 6, y + 0x20);
        if (D_8021B59E == 0 && w == D_8021B588[0]) {
            D_8018F480 = 1;
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)((0 << 14)); };
            { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(D_801F0BCC); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((24) * (9) + 0) >> 0) - 1) < (2047) ? ((((24) * (9) + 0) >> 0) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((24) * (2) / 8)) ? (1) : (((24) * (2) / 8))) - 1) / ((1) > (((24) * (2) / 8)) ? (1) : (((24) * (2) / 8))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((24) * 2) + 7) >> 3) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((24) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((9) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((x + 19) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((y + 28) << 2) & ((0x01 << (12)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((x + 9) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((y + 19) << 2) & ((0x01 << (12)) - 1)) << (0)))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(8 << 5) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(1 << 10) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(1 << 10) & ((0x01 << (16)) - 1)) << (0))))); }; };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
            D_8018F480 = 2;
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)((2 << 14)); };
        }
        if (w == D_8021B588[0]) {
            D_8020078C(g_legion_records[D_8021B5B4].move_type - 1, x + 0x58, y + 4);
            D_80200F70(D_801F36C0 + 0x360, D_801F0B90 + ((g_legion_records[D_8021B5B4].formation << 7) + 0x11C8), 16, 16, 2);
            D_80200DD0(x + 0x44, y + 2, 0x21);
            D_80200F70(D_801F36C0 + 0x1A0, D_801F0B90 + 0x1648, 16, 4, 2);
            D_801D66D0(slots, (u8 *)&g_legion_records[D_8021B5B4], g_legion_records[D_8021B5B4].formation);
            for (i = 0; i < 5; i++) {
                if (slots[i] == sq) {
                    break;
                }
            }
            p = D_80210217[g_legion_records[D_8021B5B4].formation][i];
            col = (p >> 4) * 3 + 0x44;
            row = (p & 0xF) + 2;
            D_80200DD0(x + col, y + row, 0x36);
        } else {
            D_8020078C(g_squad_records[sq].field_18 - 1, x + 0x58, y + 4);
        }
        D_80179034(D_8016B070(g_squad_records[sq].field_17), x + 0x1C, y + 0x20);
        D_80179034(D_80193BC0_copy[g_squad_records[sq].members[0]], x + 0x1C, y + 0x10);
    } else {
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)((2 << 14)); };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (12) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)(0x2000); };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xD7) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (11))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((1)) & ((0x01 << (7)) - 1)) << (1)))); _g->w1 = (((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (0)))); };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xFA) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(WINDOW_FADE(w, page) > 0x50 ? 0x50 : WINDOW_FADE(w, page)) & ((0x01 << (8)) - 1)) << (0)))); };
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = 0xE200001C;
            _g->w1 = 0x00504240;
        }
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = 0xFC119623;
            _g->w1 = 0xFF2FFFFF;
        }
        D_802012D8(D_801F36C0 + 0x2C0);
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(D_801F0B90 + 0x20E8); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((96) * (36) + 3) >> 2) - 1) < (2047) ? ((((96) * (36) + 3) >> 2) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((96) / 16)) ? (1) : (((96) / 16))) - 1) / ((1) > (((96) / 16)) ? (1) : (((96) / 16))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(((((96) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((96) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((36) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 0x90) << 2)) > (0) ? ((s16)((x + 0x90) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 0x36) << 2)) > (0) ? ((s16)((y + 0x36) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x << 2) < 0) ? (((s16)(0x300) < 0) ? ((((((s16)(x << 2) * (s16)(0x300)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(0x300)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(0x300)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(0x300)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y << 2) < 0) ? (((s16)(0x300) < 0) ? ((((((s16)(y << 2) * (s16)(0x300)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(0x300)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(0x300)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(0x300)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)((0x300)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x300)) & ((0x01 << (16)) - 1)) << (0))))); }; };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    }
    gTitleCardDisplayListCursor->w0 = 0xDE000000;
    gTitleCardDisplayListCursor->w1 = (u32)D_801EB1D0;
    gTitleCardDisplayListCursor++;
    if (w == D_8021B588[1] && D_8021B5A8 != -1 && D_8021B59E != 0) {
        if (D_8021B5E6 == D_8021B5EC) {
            D_80201384(WINDOW_RECT(w, 0) - 0x20, WINDOW_RECT(w, 1), WINDOW_RECT(w, 2), WINDOW_RECT(w, 3));
            D_80200DD0(x - 0x15, y + 0x10, 0x25);
        } else if (D_8021B5AC == 0xFF) {
            D_80201384(WINDOW_RECT(w, 0) - 0x20, WINDOW_RECT(w, 1), WINDOW_RECT(w, 2), WINDOW_RECT(w, 3));
            D_80200DD0(x - 0x15, y + 0x10, 0x24);
        } else {
            D_80201384(WINDOW_RECT(w, 0) - 0x20, WINDOW_RECT(w, 1), WINDOW_RECT(w, 2), WINDOW_RECT(w, 3));
            D_80200DD0(x - 0x15, y + 0x19, 0x24);
            D_80200DD0(x - 0x15, y + 7, 0x25);
        }
    }
}

#undef WINDOW_FADE
#undef WINDOW_RECT

static void func_0018DB64(void) {
    s32 n = 0;
    while (D_8021B5C8[n] != 0xFF) {
        n++;
    }
    D_8021B5EC = n;
    if (D_8021B5EC >= 4) {
        D_8021B5EA[0] = 4;
    } else {
        D_8021B5EA[0] = n + 1;
    }
    D_8021B590 = D_8017BFB0(0x400, 0, func_0018E61C, 0x30, 0xE8, 0x9C, 0xF0, 0x30,
                                          (s16)((4 - D_8021B5EA[0]) * 15 / 2 + 99), 0x9C,
                                          (s16)((4 - D_8021B5EA[0]) * 15 / 2 + (s16)(D_8021B5EA[0] * 15 + 141)));
}

#define XY(x, y) (((((u32)(x) * 4) & 0xFFF) << 12) | (((u32)(y) * 4) & 0xFFF))

void func_0018DC84(void)
{
    s32 origin_x, origin_y;
    s32 index, x, y, selected_slot;
    u8 member, sprite;
    u8 *bank, *palette;
    SlotTextures *textures;
    if (!D_8021B59D || !D_801ED5C0) return;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80213648);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | D_8021B5B8);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_0015239C((u32)D_8021B5BC);
    for (index = 0; index < 56; index++) {
        COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_8021B5BC + 0x200 + index * 0x1E0));
        COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x070EF045);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5483C00, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0x3BC004);
        func_00151F40(40, 94 + index * 2, 93);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)D_801ED5C0->slot_texture);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C1FC);
    origin_x = 58;
    origin_y = 114;
    for (index = 0; index < 5; index++) {
        if (index == D_8021B59E) palette = D_80212768;
        else if (index == D_8021B5A8) palette = D_801F39B0 + 96;
        else palette = D_801F39B0;
        func_00152448((u32)palette);
        func_00151F40(origin_x + D_8021B4B8[index][0] + 1, origin_y + D_8021B4B8[index][1] + 1, 92);
    }
    textures = D_801ED5C0;
    for (index = 0; index < 5; index++) {
        {
            s32 offset = D_8021B5B4 * 11;
            u8 *members = (u8 *)D_801969BA + offset;
            member = members[index];
        }
        if (member != 255) {
            s32 primary, secondary;
            s32 display_class;
            s32 input_class, fallback_class;
            u8 leader;
            leader = D_801971F2[member].members[0];
            x = origin_x + D_8021B4B8[index][0] + 8;
            y = origin_y + D_8021B4B8[index][1] + 14;
            primary = g_player_character_records[leader].record.primary_class_id;
            secondary = g_player_character_records[leader].record.secondary_class_id;
            display_class = primary;
            input_class = (u8)primary;
            fallback_class = (u8)secondary;
            sprite = func_00043e18(input_class, fallback_class);
            if (D_80187C59[input_class][0] != fallback_class) {
                primary = secondary;
            } else {
                primary = display_class;
            }
            display_class = primary;
            bank = (D_8018ECE4[display_class][0] & 0x80) ? textures->second : textures->first;
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            func_0015239C((u32)(bank + 0x200));
            COMBAT_DRAW_PAIR(0xFD500000, (u32)(bank + 0x400 + sprite * 0x180));
            COMBAT_DRAW_PAIR(0xF5500000, 0x07080200);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x070BF400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5480400, 0x00080200);
            COMBAT_DRAW_PAIR(0xF2000000, 0x3C05C);
            func_00151F40(x, y - 24, 94);
            if (index == 0) {
                u32 right_bits, bottom_bits;
                right_bits = (((u32)(x + 22) * 4) & 0xFFF) << 12;
                D_8018F480 = 1;
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE3001001, 0);
                COMBAT_DRAW_PAIR(0xFD100000, (u32)D_801F0BCC);
                COMBAT_DRAW_PAIR(0xF5100000, 0x07080200);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x070D7156);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5100C00, 0x00080200);
                COMBAT_DRAW_PAIR(0xF2000000, 0x5C020);
                bottom_bits = (((u32)(y - 13) * 4) & 0xFFF) | 0xE4000000;
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(right_bits | (bottom_bits & 0xFF000FFF), XY(x + 12, y - 22));
                COMBAT_DRAW_PAIR(0xE1000000, 0x01000000);
                COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                D_8018F480 = 2;
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            }
        }
    }
    selected_slot = D_8021B59E;
    x = origin_x + D_8021B4B8[selected_slot][0] + 11;
    y = origin_y + D_8021B4B8[selected_slot][1] - 30;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80213648);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    {
        s32 offset = D_8021B5C0 & 15;
        func_001520E0(D_80212518, D_80212410, 16, 32, 2);
        func_00151F40(x, y + offset, 63);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    if (D_8021B5A8 == -1) {
        if (D_8021B5C0 & 0x80) {
            D_8021B5C0--;
            if (!(D_8021B5C0 & 15)) D_8021B5C0 &= 0x7F;
        } else {
            D_8021B5C0++;
            if ((D_8021B5C0 & 15) >= 5) D_8021B5C0 |= 0x80;
        }
    }
}

#undef XY

void func_0018E61C(Panel *panel, s32 slot)
{
    s16 *scroll;
    s32 pulse;
    s32 x, y, row, selected, step;
    u8 count;
    s32 row_y, cursor_y;
    if (((Panel *)((u32)(slot * 2) + (u32)panel))->field18 == 0) return;
    x = panel->field2C;
    y = panel->field30;
    pulse = D_8021B4E2;
    if ((pulse & 0x7F) >= 31) {
        D_8021B4E2 = (D_8021B4E2 & 0x80) ^ 0x80;
    }
    D_8021B4E2++;
    if (D_8021B4E2 & 0x80) D_8021B4E3 += 2;
    else D_8021B4E3 -= 2;
    D_80214F4C++;
    D_80214F4C %= 8;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(((Panel *)((u32)(slot * 2) + (u32)panel))->field18);
    count = D_8021B5EC + 1 >= 5 ? 4 : D_8021B5EC + 1;
    {
        Panel *active_panel;

        if (D_8021B5E6 == D_8021B5EC) {
            func_0004ef34(D_801ED3FC, x + 8, y + 6);
            func_0004ef34(D_801ED400, x + 8, y + 21);
        } else {
            func_0004ef34(D_801ED3F4, x + 8, y + 6);
            func_0004ef34(D_801ED3F8, x + 8, y + 21);
        }
        row = 0;
        if (row < count) {
            active_panel = ((Panel *)((u32)(slot * 2) + (u32)panel));
            /* KMC barrier: preserves callee-saved allocation for scroll and count. */
            do { scroll = &D_8021B5E8; } while (0);
            cursor_y = 37;
            for (; row < count; row++) {
                row_y = row * 15 + 34;
                selected = row + scroll[0];
                if (scroll[-1] == selected) {
                    func_0015F964(panel->field2C, panel->field34,
                                  (s32)((u32)y + row_y) + 4, (s32)((u32)y + row_y) + 19,
                                  D_8021B4E3);
                    func_001551C0(active_panel->field18);
                    func_00050604();
                    func_00152448((u32)D_80211530);
                }
                if (selected == scroll[2]) {
                    func_0004ef34(D_8021B4B0, x + 38, (s32)((u32)y + row_y) + 4);
                } else {
                    func_0004ef34(g_player_character_records[D_801971F2[D_8021B5C8[selected]].members[0]].record.name,
                                  x + 14, (s32)((u32)y + row_y) + 4);
                }
                func_00050614();
                if (selected == D_8021B5EC) {
                    COMBAT_DRAW_PAIR(0xE7000000, 0x0);
                    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80212920);
                    COMBAT_DRAW_PAIR(0xE8000000, 0x0);
                    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
                    COMBAT_DRAW_PAIR(0xE6000000, 0x0);
                    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
                    COMBAT_DRAW_PAIR(0xE7000000, 0x0);
                    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                    COMBAT_DRAW_PAIR(0xFD500000, (u32)D_80212898);
                    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
                    COMBAT_DRAW_PAIR(0xE6000000, 0x0);
                    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
                    COMBAT_DRAW_PAIR(0xE7000000, 0x0);
                    COMBAT_DRAW_PAIR(0xF5400200, 0x0);
                    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
                    func_00151F40(x + 14, (s32)((u32)y + row_y) + 4, 19);
                }
                if (D_8021B5E6 == selected) {
                    s32 phase = D_80214F4C;
                    step = phase >= 4 ? 7 - phase : phase;
                    func_001524F4(panel->field2C - 16, *(s32 *)((u8 *)panel + 0x80),
                                  panel->field34, *(s32 *)((u8 *)panel + 0x88));
                    func_000577a0(x + step - 12, y + cursor_y + 4);
                }
                cursor_y += 15;
            }
        }
    }
    func_001524F4(0, 0, 320, 240);
    if (D_8021B5EA[0] <= D_8021B5EC) {
        func_000535d0(panel, D_8021B5E8, D_8021B5EA[0], D_8021B5EC,
                      panel->field34 - 4, panel->field30 + 34, panel->field38 - 12);
    }
}

static __inline__ s32 unit_location(MapUnit *unit)
{
    if (!(unit->flags & 0x40)) return unit->location;
    return g_map_unit_ptrs[D_801969BA[func_0012E968(unit)][0]]->location;
}

void func_0018EBB8(void)
{
    s32 flags, index, location;
    u16 buttons;
    MapUnit *unit, *other;
    s32 slot, previous;
    if (D_8021B5A0 == -100) {
        D_801F0DE0 = 4;
        D_801F0FE1 = func_0012F530(*(MapUnit **)((u32)g_map_unit_ptrs + D_801F3658 * 4));
        D_801F0FDF = 5;
        D_801F0FE0 = 4;
        unit = *(MapUnit **)((u32)g_map_unit_ptrs + D_801F3658 * 4);
        location = unit_location(unit);
        if ((D_801951B0[location].flags & 0x100) || (D_801951B0[location].flags & 0x200)) {
            u8 *count = &D_801F0FE0;
            (*count)++;
        }
        /* KMC barrier: preserves saved-register allocation between flags and index. */
        do {
            flags = 0;
        } while (0);
        for (index = 0; index < 30; index++) {
            other = g_map_unit_ptrs[index];
            if (unit->squad_index != index && (other->flags & 1) && (other->flags & 0x12) == 0x10 &&
                unit_location(other) == location) {
                u8 found = flags | 1;
                flags = found;
                if ((unit->flags & 0x80) &&
                    (!(other->flags & 0x40) || func_0012E968(other) == func_0012E968(unit))) {
                    /* KMC barrier: preserves saved-register allocation between flags and index. */
                    do {
                        flags = found | 4;
                    } while (0);
                }
            }
        }
        if (!(flags & 4)) {
            D_801F0FDF = 0;
            D_801F0FE0 = 4;
        }
        return;
    }
    if ((*D_800C4BDC & D_801F0CA0[3]) && !func_0005526c(0x300) && D_8021B5B8 == 255) {
        func_00054e24(0x31059, 0x200, 152, 112, 168, 128, 24, 100, 296, 140);
        func_0015DF10(16);
        return;
    }
    if (!func_0005526c(0x300)) {
        previous = slot = D_8021B59E;
        if (D_8021B5B8 == 255) {
            if (!D_8021B5B9) {
                s32 member;
                s16 *last_row = &D_8021B5EC;
                if (*last_row >= 0) {
                    func_0015EF40((struct ShopCategoryRow *)(last_row - 3));
                    member = D_8021B5C8[last_row[-3]];
                } else {
                    buttons = *D_800C4C4C;
                    if (buttons & 0x800) {
                        slot = slot - 2 < 0 ? 0 : slot - 2;
                    } else if (buttons & 0x400) {
                        if (slot) {
                            s32 before = slot;
                            s32 next = before + 2;
                            if (next < 5) before = next;
                            slot = before;
                        } else {
                            slot = 1;
                        }
                    } else if (buttons & 0x200) {
                        if (slot == 0) slot = 1;
                        else if ((slot & 1) == 0) slot--;
                    } else if (buttons & 0x100) {
                        if (slot == 0) slot = 2;
                        else slot += slot & 1;
                    }
                    D_8021B59E = slot;
                    if (slot != previous) func_0015DF10(2);
                    {
                        s32 offset = D_8021B5B4 * 11;
                        u8 *members = (u8 *)D_801969BA + offset;
                        member = members[slot];
                    }
                }
                D_801F3618 = member;
            }
            {
                u16 *actions = D_801F0CA0;
                u16 mask = *D_800C4BDC;
                if (mask & actions[0]) D_8021B5A0 = 1;
                else if (mask & actions[1]) D_8021B5A0 = -1;
            }
        }
        func_0018C4CC();
    }
}
