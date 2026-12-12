#include "common/types.h"
#include "game/army_records.h"
#include "game/cold_boot_loader_panels.h"
#include "game/indexed_record_lookup.h"
#include "game/map_unit.h"
#include "game/panel_constructor.h"
#include "game/scenario_18f100_panels.h"
#include "game/scenario_18f100_slots.h"
#include "game/scenario_item_views.h"
#include "game/scenario_loader_draw.h"
#include "game/stage_site.h"
#include "game/texture_load_calls.h"
#include "game/unit_record_lookup.h"

struct ShopCategoryRow;

typedef struct {
    u8 pad[0xC8];
    u8 *image, *palette;
} CursorImages;

typedef float f32;

typedef struct {
    u8 b[33];
} Curve191;

static u8 D_8021B2D0;
static u8 D_8021B2D1;
static Panel *D_8021B2D4;
static Panel *D_8021B2D8;
static Panel *D_8021B2DC;
static u8 D_8021B2E0;
static s32 D_8021B2E4;
static s32 D_8021B2E8;
static u8 pad_8021B2EC[4];
static float D_8021B2F0;
static float D_8021B2F4;
static float D_8021B2F8;
static float D_8021B2FC;

u8 D_8021B308;
u8 D_8021B309;
u8 *D_8021B30C;
u8 *D_8021B310;
u8 *D_8021B314;
s32 *D_8021B324;

extern s32 D_8021B300[2];
extern s32 D_8021B304;
extern s16 D_8021B318[];
extern s16 D_8021B31A;
extern s16 D_8021B31C;
extern s16 D_8021B31E;
extern u8 D_801F365B;
extern u8 D_8021B1FC;
extern u8 D_80210219;
extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
extern u16 *D_801F0CA0;
extern u8 *D_80214F5C;
extern u8 *D_801F3614;
extern u8 D_80213648[];
extern u8 D_80210AA8[];
extern u8 D_80210A20[];
extern u8 D_8021B230[];
extern u8 D_80187C59[][72];
extern u8 D_8018ECE4[][6];
extern s32 D_80214F4C;
extern u8 g_high_res_mode;
extern u8 D_8021B1FD;
extern u8 D_8021B1FE;
extern u8 D_8021B1F0[];
extern u8 D_80211530[];
extern s32 D_801F3658;
extern Curve191 D_8021B244;
extern Curve191 D_8021B268;
extern s32 D_801F0DE0;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;
extern u8 D_801969BA[][11];
extern u8 D_801971F1[];

void *resource_alloc(u32 bytes);
void *resource_free(void *allocation);
void func_00052284(Panel *panel);
void func_0015DF10(u32 sound);
u32 func_0014F300(s32 source);
void func_0015EF40(struct ShopCategoryRow *row);
void func_0015239C(u32 palette);
s32 class_get_icon_index(s32 primary, s32 secondary);
void func_0004cb6c(s32, s32, s32, s32, s32, s32, s32);
void func_001551C0(s32 fade);
void panel_draw_selection_cursor(s32 x, s32 y);
void func_00050604(void);
void func_00050614(void);
void *D_8009DD38(u32 handle);
void *func_000016C4(void *ptr);
s32 D_801DADF0(void *unit);
s32 D_801DA228(void *unit);
s32 D_801DD244(void);
void D_801DCC48(u8 *squad);

static s32 func_00194858(s32 frame, u8 reverse);
static s32 func_0019498C(s32 frame, u8 reverse);
static void func_00194F1C(void);
static void func_00194F6C(void);

static __inline__ s32 bottom_slot(s32 slot, s32 count)
{
    s32 last = count - 1;
    s32 next;
    if (count >= 7) next = slot + ((last - 1) / 3) * 3;
    else next = slot + (last / 3) * 3;
    return next + (count >= 8);
}

u8 func_00191E50(void)
{
    s32 slot, previous, count, other_count;
    u8 side, previous_side;
    u8 transfer[2];
    /* The transfer results occupy the first two bytes of the retail local area. */
    u8 frame_space[12];
    if ((*D_800C4BDC & D_801F0CA0[3]) && !func_0005526c(0x300) && D_8021B1FC == 4) {
        u8 record, item;
        s32 selected;
        if (D_8021B2E4 < D_8021B309) {
            record = D_8021B2E0;
            selected = D_8021B2E4;
        } else {
            record = D_801F365B;
            selected = D_8021B2E4 - D_8021B309;
        }
        item = g_squad_records[record].items[selected];
        if (item) {
            func_00054e24(item | 0x33000, 0x200, 0x98, 0x70, 0xA8, 0x80, 0x18, 0x64, 0x128, 0x8C);
            func_0015DF10(0x10);
            return D_8021B1FC;
        }
    } else if (func_0005526c(0x300)) {
        return D_8021B1FC;
    }
    switch (D_8021B1FC) {
    case 0: {
        s32 *start, *cursor;
        s32 entry_count = 0;
        func_00194F1C();
        start = D_8021B324;
        for (cursor = start; *cursor >= 0; ++cursor) {
            ++entry_count;
        }
        D_8021B314 = resource_alloc(entry_count + 1);
        for (entry_count = 0; *D_8021B324 >= 0; ++entry_count) {
            D_8021B314[entry_count] = ((u8 *)D_8021B324)[3];
            ++D_8021B324;
        }
        resource_free(start);
        D_8021B314[entry_count] = 0xFF;
        D_8021B31E = entry_count - 1;
        D_8021B318[0] = D_8021B31A = 0;
        if (D_8021B31E >= 3) D_8021B31C = 3;
        else D_8021B31C = entry_count;
        *(Panel **)(u32)&D_8021B2D8 = func_00051eb0(0, 0, func_00192B50, 0x120, 0x16, 0x128, 0x1E, 0x52, 0x16, 0x128, 0x52);
        D_8021B2D8->field22 = 1;
        D_8021B2D8->flags |= 8;
        D_8021B2DC = 0;
        D_8021B2E0 = D_8021B314[0];
        D_8021B2D0 = 0;
        D_8021B1FC = 1;
        break;
    }
    case 1:
        if (D_8021B2D0 == 0) {
            D_8021B2D4 = func_00051eb0(0x400, 0, func_001942F0, 0x9C, 0xAB, 0xA4, 0xB3, 0x64, 0x5B, 0xDC, 0xB3);
            D_80210219 = 0x21;
            D_8021B2E8 = -1;
            D_8021B309 = 0xFF;
            D_8021B2D1 = 0;
            D_8021B2E4 = 0;
            D_8021B1FC = 2;
        } else if (D_8021B2D0 >= 9) {
            D_8021B1FC = 2;
        }
        ++D_8021B2D0;
        break;
    case 2:
        if (*D_800C4BDC & D_801F0CA0[0]) {
            func_00052284(D_8021B2D4);
            D_8021B2D0 = 0;
            D_8021B1FC = 3;
            D_80210219 = (D_80210219 & 0xF0) | 2;
            func_0015DF10(6);
        } else if (*D_800C4BDC & D_801F0CA0[1]) {
            D_8021B2D0 = 0;
            D_8021B1FC = 7;
            func_0015DF10(1);
        } else {
            func_0015EF40((struct ShopCategoryRow *)&D_8021B318[0]);
        }
        D_8021B2E0 = D_8021B314[D_8021B318[0]];
        break;
    case 3:
        *(Panel **)(u32)&D_8021B2D4 = func_00051eb0(0, 0, func_00192B50, 0x18, 0xD6, 0x20, 0xDE, 0x18, 0xA2, 0xEE, 0xDE);
        D_8021B2D4->field22 = 0;
        D_8021B2D4->flags |= 8;
        D_8021B2DC = panel_create(0, 0, func_001936F4, 0x14, 0xA, 0x12C, 0xE6);
        D_8021B2DC->flags |= 3;
        D_8021B309 = func_0014F300(D_8021B2E0);
        func_00194C50(0, 0);
        D_8021B308 = 0xFF;
        D_8021B300[0] = 0;
        D_8021B1FC = 6;
        D_8021B2F0 = 90.0f;
        D_8021B2F4 = (D_8021B318[0] - D_8021B31A) * 15 + 125;
        break;
    case 4:
        if (D_8021B2E4 < D_8021B309) {
            previous = slot = D_8021B2E4;
            side = 0;
            count = (u16)func_0014F300(D_8021B2E0);
            other_count = (u16)func_0014F300(D_801F365B);
            previous_side = 0;
        } else {
            previous = slot = D_8021B2E4 - D_8021B309;
            side = 1;
            count = (u16)func_0014F300(D_801F365B);
            other_count = (u16)func_0014F300(D_8021B2E0);
            previous_side = 1;
        }
        if (*D_800C4C4C & 0x800) {
            if (slot >= 6) slot -= 4;
            else if (slot >= 3) slot -= 3;
            else {
                if (side) {
                    side = 0;
                    slot = bottom_slot(slot, other_count);
                    if (other_count - 1 < slot) slot = other_count - 1;
                } else {
                    side = 1;
                    slot = bottom_slot(slot, other_count);
                    if (other_count - 1 < slot) slot = other_count - 1;
                }
            }
        } else if (*D_800C4C4C & 0x400) {
            if (slot < 3) {
                if (count >= 4) {
                    slot = slot + 3 < count ? slot + 3 : count - 1;
                } else {
                    side ^= 1;
                    if (other_count - 1 < slot) slot = other_count - 1;
                }
            } else if (slot < 7) {
                if (count >= 8) {
                    slot = slot + 4 < count ? slot + 4 : count - 1;
                } else {
                    side ^= 1;
                    slot = slot == 6 ? 2 : slot % 3;
                    if (other_count - 1 < slot) slot = other_count - 1;
                }
            } else {
                side ^= 1;
                slot = (slot - 1) % 3;
                if (other_count - 1 < slot) slot = other_count - 1;
            }
        } else if (*D_800C4C4C & 0x200) {
            if (slot < 3) slot -= slot > 0;
            else if (slot < 7) slot -= slot >= 4;
            else slot -= slot >= 8;
        } else if ((*D_800C4C4C & 0x100) && slot < count - 1) {
            if (slot < 3) slot += slot < 2;
            else if (slot < 7) slot += slot < 6;
            else slot += slot < 9;
        }
        if ((slot != previous) | (side != previous_side)) {
            if (side != previous_side) {
                func_00194C50(D_8021B2E4, slot + side * D_8021B309);
                D_8021B300[0] = 0;
                D_8021B1FC = 6;
                D_8021B2D1 = slot + side * D_8021B309;
                func_0015DF10(2);
            } else {
                func_00194C50(D_8021B2E4, slot + side * D_8021B309);
                D_8021B308 = 0;
                D_8021B2E4 = slot + side * D_8021B309;
                func_0015DF10(2);
            }
        } else {
            D_8021B308 = D_8021B308 < 3 ? D_8021B308 + 1 : 3;
            if (*D_800C4BDC & D_801F0CA0[0]) {
                if (D_8021B2E8 >= 0) {
                    func_00194624(&transfer[0], &transfer[1]);
                    if (!transfer[0] && !transfer[1]) {
                        func_00194C50(D_8021B2E4, D_8021B2E4);
                        func_0015DF10(9);
                        break;
                    }
                    if (D_8021B2E8 < D_8021B309 ? D_8021B2E4 < D_8021B309 : D_8021B2E4 >= D_8021B309) {
                        func_00194BA8();
                    } else {
                        if (transfer[0]) {
                            if (transfer[1]) D_8021B300[0] = D_8021B304 = 0;
                            else { D_8021B300[0] = 0; D_8021B304 = -1; }
                        } else { D_8021B300[0] = -1; D_8021B304 = 0; }
                        D_8021B1FC = 5;
                    }
                } else {
                    D_8021B2E8 = D_8021B2E4;
                    func_00194C50(D_8021B2E4, D_8021B2E4);
                    D_8021B308 = 0;
                }
                func_0015DF10(6);
            } else if (*D_800C4BDC & D_801F0CA0[1]) {
                if (D_8021B2E8 >= 0) {
                    D_8021B2E4 = D_8021B2E8;
                    D_8021B2E8 = -1;
                    func_00194C50(D_8021B2E4, D_8021B2E4);
                } else {
                    func_00052284(D_8021B2D4);
                    func_00052284(D_8021B2DC);
                    D_8021B2DC = 0;
                    D_8021B1FC = 1;
                    D_8021B2D0 = 0;
                    D_80210219 = (D_80210219 & 15) | 16;
                }
                func_0015DF10(1);
            }
        }
        break;
    case 5:
        if (D_8021B300[0] >= 0 && D_8021B304 >= 0) {
            if (D_8021B300[0] < 32) {
                ++D_8021B300[0];
                ++D_8021B304;
                break;
            }
        } else if (D_8021B300[0] >= 0) {
            if (D_8021B300[0] < 32) { ++D_8021B300[0]; break; }
        } else if (D_8021B304 < 32) { ++D_8021B304; break; }
        func_00194AC0();
        D_8021B1FC = 4;
        break;
    case 6:
        if (D_8021B300[0] < 8) ++D_8021B300[0];
        else {
            D_8021B308 = 3;
            D_8021B1FC = 4;
            D_8021B2E4 = D_8021B2D1;
        }
        break;
    case 7:
        if (!D_8021B2D0) {
            func_00052284(D_8021B2D4);
            func_00052284(D_8021B2D8);
            if (D_8021B2DC) panel_destroy(D_8021B2DC);
        } else if (D_8021B2D0 >= 9) {
            func_00194F6C();
            resource_free(D_8021B314);
            D_8021B1FC = 0;
        }
        ++D_8021B2D0;
        break;
    }
    return D_8021B1FC;
}

#define PORTRAIT_X(panel, base) ((base) + (1 - (s8)(panel)->field22) * 106)
#define NEGATIVE_PART(value) ((value) < 0 ? (value) : 0)
#define TEXTURE_TOP(y) ((s16)(((y) + 28) * 4) * 16)
#define SLOT_COORDS(i, left, top, x, y) { \
    if ((i) < 3) { x = (left) + (i) * 18 + 12; y = (top) + 4; } \
    else if ((i) < 7) { x = (left) + ((i) - 3) * 18 + 4; y = (top) + 22; } \
    else { x = (left) + ((i) - 7) * 18 + 12; y = (top) + 40; } \
}

static __inline__ s32 label_offset(s32 side) { return side * 21 + 10; }

static __inline__ s32 row_byte(s8 record) { return record; }

void func_00192B50(Panel *panel, s32 page)
{
    s32 grid_x, info_x, panel_y, x, y, slot, hidden, sprite;
    u8 primary, secondary;
    u8 record, count;
    s32 active;
    u8 *image_bank;
    u8 lookup_class, other_class;
    if (!PANEL_ALPHA(panel, page)) return;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    if ((s8)panel->field22 == 0) {
        grid_x = panel->field2C;
        info_x = grid_x + 74;
        panel_y = panel->field30;
        record = D_801F365B;
        if (D_8021B2E4 >= D_8021B309) active = D_8021B2E4 - D_8021B309;
        else if (D_8021B2E8 >= 0 && D_8021B2E8 >= D_8021B309) active = D_8021B2E8 - D_8021B309;
        else active = -1;
        hidden = -1;
        if (D_8021B1FC == 5) hidden = D_8021B2E4 < D_8021B309 ? D_8021B2E8 - D_8021B309 : D_8021B2E4 - D_8021B309;
    } else {
        grid_x = panel->field2C + 132;
        info_x = panel->field2C;
        panel_y = panel->field30;
        record = row_byte(D_8021B2E0);
        if (D_8021B2E4 < D_8021B309) active = D_8021B2E4;
        else if (D_8021B2E8 >= 0 && D_8021B2E8 < D_8021B309) active = D_8021B2E8;
        else active = -1;
        hidden = -1;
        if (D_8021B1FC == 5) hidden = D_8021B2E4 >= D_8021B309 ? D_8021B2E8 : D_8021B2E4;
    }
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80213648);
    func_001520E0(D_80210AA8, D_80210A20, 16, 16, 2);
    count = func_0014F300(record);
    for (slot = 0; slot < count; ++slot) {
        s32 slot_y;
        SLOT_COORDS(slot, grid_x, panel_y, x, slot_y);
        func_00151F40(x, slot_y, 0x13);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_0015239C((u32)D_801F3614);
    for (slot = 0; slot < count; ++slot) {
        if ((g_squad_records[record].items[slot] != 0) & (slot != hidden)) {
            s32 slot_y;
            SLOT_COORDS(slot, grid_x, panel_y, x, slot_y);
            COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_801F3614 +
                             (g_squad_records[record].items[slot] * 256 + 256)));
            COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5480400, 0);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            func_00151F40(x, slot_y, 0x1B);
        }
    }
    y = panel_y + 6;
    func_0015394C();
    func_00151F40(info_x + 6, y, 4);
    func_00151F40(info_x + 25, y, 0);
    func_00151F40(info_x + 6, panel_y + 19, 5);
    func_00151318(info_x + 42, y, g_squad_records[record].number, 2);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFC0);
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD180000, (u32)D_80214F5C);
    COMBAT_DRAW_PAIR(0xF5180000, 0x07054150);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0x54150);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C07C);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    {
        CombatDrawCommand *rect = g_display_list_cursor++;
        CombatDrawCommand *origin;
        s16 left;
        rect->first = (0xE4000000 | COMBAT_DRAW_FIELD(CLIP_PIXEL(PORTRAIT_X(panel, info_x) + 25), 12, 12))
                    | COMBAT_DRAW_FIELD(CLIP_PIXEL(panel_y + 60), 0, 12);
        rect->second = XY_WORD(CLIP_PIXEL(PORTRAIT_X(panel, info_x) + 5), CLIP_PIXEL(panel_y + 28));
        origin = g_display_list_cursor++;
        origin->first = 0xE1000000;
        left = (PORTRAIT_X(panel, info_x) + 5) * 4;
        origin->second = ((u32)(left < 0 ? -NEGATIVE_PART(left * 24) : 0) << 16)
                       | ((s32)((u32)(panel_y + 28) * 4) < 0
                          ? (-NEGATIVE_PART(TEXTURE_TOP(panel_y)) & 0xFFFF) : 0);
    }
    COMBAT_DRAW_PAIR(0xF1000000, 0x0C000800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_000523b4(PANEL_ALPHA(panel, page));
    primary = g_player_character_records[D_801971F2[record].members[0]].primary_class_id;
    secondary = g_player_character_records[D_801971F2[record].members[0]].secondary_class_id;
    lookup_class = (u8)primary;
    other_class = (u8)secondary;
    sprite = class_get_icon_index(lookup_class, other_class);
    lookup_class = D_80187C59[lookup_class][0] == other_class ? primary : secondary;
    image_bank = (D_8018ECE4[lookup_class][0] & 0x80) ? D_8021B310 : D_8021B30C;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0015239C((u32)(image_bank + 0x200));
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(image_bank + ((u8)sprite * 0x180 + 0x400)));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07080200);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x070BF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0x80200);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C05C);
    func_00151F40(PORTRAIT_X(panel, info_x) + 8, panel_y + 32, 0x5E);
    if (active >= 0) {
        func_0004ef34(item_get_name(g_squad_records[record].items[active]),
                      info_x + label_offset((s8)panel->field22), panel_y + 36);
    } else {
        func_0004ef34(D_8021B230, info_x + label_offset((s8)panel->field22), panel_y + 38);
    }
    func_0004ef34(g_player_character_records[D_801971F2[record].members[0]].name, info_x + 44, panel_y + 15);
}

#undef PORTRAIT_X
#undef NEGATIVE_PART
#undef TEXTURE_TOP
#undef SLOT_COORDS

static __inline__ float frame_offset(float start, float end, s32 progress, float count)
{
    return ((end - start) * progress) / count;
}

static __inline__ void draw_corners(s32 x, s32 y, s32 cursor_inset)
{
    s32 left, right, top, bottom;
    s32 span, outer, inner;
    span = cursor_inset - 15;
    outer = cursor_inset - 20;
    inner = cursor_inset - 5;
    left = x - cursor_inset;
    right = x - span;
    top = y + outer;
    bottom = y + inner;
    func_0004cb6c(left, top, right, bottom, 16, 0, 0);
    top = y - cursor_inset;
    bottom = y - span;
    func_0004cb6c(left, top, right, bottom, 16, 16, 0);
    left = x + outer;
    right = x + inner;
    func_0004cb6c(left, top, right, bottom, 0, 16, 0);
    top = y + outer;
    bottom = y + inner;
    func_0004cb6c(left, top, right, bottom, 0, 0, 0);
}

#define SCREEN_PIXEL(n) ((s16)((u32)(n) << screen_shift) > 0 ? (s16)((u32)(n) << screen_shift) : 0)
#define CURSOR_PRODUCT(pos, step) (((s16)(pos) * (s16)(step)) >> 7)
#define POSITIVE_PART(v) ((v) > 0 ? (v) : 0)
#define NEGATIVE_PART(v) ((v) < 0 ? (v) : 0)
#define CURSOR_CLIP(pos, step) \
    ((s16)(step) < 0 ? POSITIVE_PART(CURSOR_PRODUCT(pos, step)) : NEGATIVE_PART(CURSOR_PRODUCT(pos, step)))
#define SCREEN_BITS(pixel, shift) ((u32)(pixel) << (shift))
#define CLIPPED_S(left, shift, step) \
    ((s16)SCREEN_BITS(left, shift) < 0 ? CURSOR_CLIP(SCREEN_BITS(left, shift), step) : 0)
#define CLIPPED_T(top, shift, step) \
    ((s32)SCREEN_BITS(top, shift) < 0 ? CURSOR_CLIP(SCREEN_BITS(top, shift), step) : 0)

static __inline__ void draw_cursor(s32 x, s32 y, s32 bounce, u8 facing, s32 screen_shift)
{
    s32 step_shift, offset;
    CursorImages *images;

    step_shift = 10;
    if (g_high_res_mode) step_shift = 9;
    offset = bounce + 3;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    images = (CursorImages *)g_panel_list;
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(images->palette + 0x80));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(images->image + 0xAC0));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000140);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0702F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x140);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C02C);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    {
        CombatDrawCommand *rect = g_display_list_cursor++;
        CombatDrawCommand *origin;
        u32 high, low;
        high = (0xE4000000 | COMBAT_DRAW_FIELD(SCREEN_PIXEL(x + offset + 16), 12, 12))
             | COMBAT_DRAW_FIELD(SCREEN_PIXEL(y + 12), 0, 12);
        low = XY_WORD(SCREEN_PIXEL(x + offset), SCREEN_PIXEL(y));
        rect->first = high;
        rect->second = low;
        origin = g_display_list_cursor++;
        origin->first = 0xE1000000;
        origin->second = COMBAT_DRAW_FIELD(((16 - facing * 16) << 5)
                            - CLIPPED_S(x + offset, screen_shift, 1u << step_shift), 16, 16)
                       | COMBAT_DRAW_FIELD(0 - CLIPPED_T(y, screen_shift, 1u << step_shift), 0, 16);
    }
    COMBAT_DRAW_PAIR(0xF1000000, ((u32)(u16)(1u << step_shift) << 16) | (u16)(1u << step_shift));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static __inline__ s32 adjust_x(s32 x, s32 y, float start, float end)
{
    if (start >= 120.0f) {
        float factor = (y - start) / (end - start);
        return x - (s32)(factor * 26.0f);
    } else {
        float factor = (y - end) / (start - end);
        return x - (s32)(factor * 26.0f);
    }
}

static __inline__ s32 visible_facing(s32 lower_half, u8 state)
{
    return lower_half & -(state != 6);
}

void func_001936F4(Panel *panel, s32 page)
{
    s32 side, trail, frame, x, y, screen_shift;
    s32 cursor_inset;
    u8 facing, record, slot;

    if (!PANEL_ALPHA(panel, page)) return;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    ++D_80214F4C;
    D_80214F4C %= 8;
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);

    if (D_8021B1FC == 5) {
        for (side = 0; side < 2; ++side) {
            if (!side) {
                record = D_8021B2E0;
                slot = D_8021B2E8 < D_8021B309 ? D_8021B2E8 : D_8021B2E4;
            } else {
                record = D_801F365B;
                slot = (D_8021B2E8 >= D_8021B309 ? D_8021B2E8 : D_8021B2E4) - D_8021B309;
            }
            if (!g_squad_records[record].items[slot]) continue;
            for (trail = 2; trail >= 0; --trail) {
                frame = D_8021B300[side] - trail;
                if (frame < 0 || ((frame >= 32 - trail) & (trail != 0))) continue;
                x = func_00194858(frame, side);
                y = func_0019498C(frame, side);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | ((255 - (trail << 6)) & 255));
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                func_0015239C((u32)D_801F3614);
                COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_801F3614
                    + (g_squad_records[record].items[slot] * 256 + 256)));
                COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5480400, 0);
                COMBAT_DRAW_PAIR(0xF2000000, 0x3C03C);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                func_00151F40(x, y, 0x1B);
            }
        }
    }
    for (side = 1; side >= 0; --side) {
        if (side) {
            if (D_8021B2E8 < 0) continue;
            if (D_8021B2E8 < D_8021B309) {
                x = 214; y = 22; slot = D_8021B2E8;
            } else {
                x = 24; y = 162; slot = D_8021B2E8 - D_8021B309;
            }
            cursor_inset = 6;
            if (slot < 3) { x = (x + slot * 18) + 22; y += 14; }
            else if (slot < 7) { x = (x + (slot - 3) * 18) + 14; y += 32; }
            else { x = (x + (slot - 7) * 18) + 22; y += 50; }
            func_000E4DC8(0x0218E9B4, 0, 0x1A);
            draw_corners(x, y, cursor_inset);
        } else {
            if (D_8021B1FC == 6) {
                x = D_8021B2F0 + 8.0f + ((D_8021B2F8 - D_8021B2F0) * D_8021B300[0]) / 8.0f;
                y = D_8021B2F4 + 4.0f + ((D_8021B2FC - D_8021B2F4) * D_8021B300[0]) / 8.0f;
                x = adjust_x(x, y, D_8021B2F4, D_8021B2FC);
                slot = 255;
            } else if (D_8021B1FC == 5) {
                if (D_8021B2E4 < D_8021B309) { x = 188; y = 22; slot = D_8021B2E4; }
                else { x = 24; y = 162; slot = D_8021B2E4 - D_8021B309; }
            } else {
                s32 interpolation_frames = side ? 8 : 3;
                y = D_8021B2F4 + 4.0f + frame_offset(D_8021B2F4, D_8021B2FC, D_8021B308, (float)interpolation_frames);
                x = D_8021B2F0 + 8.0f - (y < 120 ? 26.0f : 0.0f)
                    + frame_offset(D_8021B2F0, D_8021B2F8, D_8021B308, (float)interpolation_frames);
                slot = 255;
            }
            cursor_inset = D_80214F4C < 4 ? D_80214F4C : 7 - D_80214F4C;
            if (slot != 255) {
                if (slot < 3) { x = (x + slot * 18) + 20; y += 8; }
                else if (slot < 7) { x = (x + (slot - 3) * 18) + 12; y += 26; }
                else { x = (x + (slot - 7) * 18) + 20; y += 44; }
            }
            {
                s32 lower_half = y >= 120;
                facing = lower_half;
                if (D_8021B308 == 255) facing = visible_facing(lower_half, D_8021B1FC);
            }
            screen_shift = (g_high_res_mode ? 3 : 0) | 2;
            draw_cursor(x, y, cursor_inset, facing, screen_shift);
        }
    }
}

#undef SCREEN_PIXEL
#undef CURSOR_PRODUCT
#undef POSITIVE_PART
#undef NEGATIVE_PART
#undef CURSOR_CLIP
#undef SCREEN_BITS
#undef CLIPPED_S
#undef CLIPPED_T

#define D_8021B31A D_8021B318[1]
#define D_8021B31C D_8021B318[2]
#define D_8021B31E D_8021B318[3]

static __inline__ s32 row_top(s32 y, s32 start, s32 row) { return y + (start + row * 15); }

void func_001942F0(Panel *panel, s32 page)
{
    s32 x, y, row, entry, offset;
    u8 count;
    if (!PANEL_ALPHA(panel, page)) return;
    x = panel->field2C;
    y = panel->field30;
    if ((s8)(D_8021B1FD & 127) >= 31)
        D_8021B1FD = (D_8021B1FD & 128) ^ 128;
    ++D_8021B1FD;
    if (D_8021B1FD & 128) D_8021B1FE += 2;
    else D_8021B1FE -= 2;
    ++D_80214F4C;
    D_80214F4C %= 8;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    count = D_8021B31E + 1 >= 4 ? 3 : D_8021B31E + 1;
    func_0004ef34(D_8021B1F0, x + 8, y + 14);
    for (row = 0; row < count; ++row) {
        entry = row + D_8021B31A;
        if (D_8021B318[0] == entry) {
            func_0015F964(panel->field2C, panel->field34,
                          row_top(y, 34, row) + 4, row_top(y, 34, row) + 19, D_8021B1FE);
            func_001551C0(PANEL_ALPHA(panel, page));
            func_00050604();
            func_00152448((u32)D_80211530);
        }
        func_0004ef34(g_player_character_records[D_801971F2[D_8021B314[entry]].members[0]].name,
                      x + 14, row_top(y, 34, row) + 4);
        func_00050614();
        if (D_8021B318[0] == entry) {
            offset = D_80214F4C < 4 ? D_80214F4C : 7 - D_80214F4C;
            func_001524F4(panel->field2C - 16, PANEL_RECT(panel, 1), panel->field34, PANEL_RECT(panel, 3));
            panel_draw_selection_cursor(x + offset - 12, row_top(y, 37, row) + 4);
        }
    }
    func_001524F4(0, 0, 320, 240);
    if (D_8021B31C <= D_8021B31E)
        func_000535d0(panel, D_8021B31A, D_8021B31C, D_8021B31E,
                      panel->field34 - 4, panel->field30 + 34, panel->field38 - 12);
}

#undef D_8021B31A
#undef D_8021B31C
#undef D_8021B31E

void func_00194624(u8 *first, u8 *second)
{
    if (D_8021B2E8 < D_8021B309) {
        if (D_8021B2E4 < D_8021B309) {
            *first = g_squad_records[D_8021B2E0].items[D_8021B2E8];
            *second = g_squad_records[D_8021B2E0].items[D_8021B2E4];
        } else {
            *first = g_squad_records[D_8021B2E0].items[D_8021B2E8];
            *second = g_squad_records[D_801F3658].items[D_8021B2E4 - D_8021B309];
            func_00194C50(D_8021B2E8, D_8021B2E4);
        }
    } else if (D_8021B2E4 < D_8021B309) {
        *first = g_squad_records[D_8021B2E0].items[D_8021B2E4];
        *second = g_squad_records[D_801F3658].items[D_8021B2E8 - D_8021B309];
        func_00194C50(D_8021B2E4, D_8021B2E8);
    } else {
        *first = g_squad_records[D_801F3658].items[D_8021B2E8 - D_8021B309];
        *second = g_squad_records[D_801F3658].items[D_8021B2E4 - D_8021B309];
    }
}

static s32 func_00194858(s32 frame, u8 reverse)
{
    Curve191 curve = D_8021B244;
    u8 percent = curve.b[frame];
    f32 start = D_8021B2F0;
    f32 end = D_8021B2F8;
    f32 position;
    if (reverse == 0) {
        position = start + (end - start) * percent / 100.0f;
    } else {
        position = end - (end - start) * percent / 100.0f;
    }
    return position;
}

static s32 func_0019498C(s32 frame, u8 reverse)
{
    Curve191 curve = D_8021B268;
    u8 percent = curve.b[frame];
    f32 start = D_8021B2F4;
    f32 end = D_8021B2FC;
    f32 position;
    if (reverse == 0) {
        position = start + (end - start) * percent / 100.0f;
    } else {
        position = end - (end - start) * percent / 100.0f;
    }
    return position;
}

void func_00194AC0(void)
{
    u8 left, right, saved;

    if (D_8021B2E8 < D_8021B309) {
        left = D_8021B2E8;
        right = D_8021B2E4 - D_8021B309;
    } else {
        left = (u8)D_8021B2E4;
        right = D_8021B2E8 - D_8021B309;
    }
    saved = g_squad_records[D_8021B2E0].items[left];
    g_squad_records[D_8021B2E0].items[left] = g_squad_records[D_801F3658].items[right];
    g_squad_records[D_801F3658].items[right] = saved;
    func_00194C50(D_8021B2E4, D_8021B2E4);
    D_8021B2E8 = -1;
}

void func_00194BA8(void)
{
    u8 record;
    u8 first = D_8021B309;
    u8 saved;

    if (D_8021B2E8 < first) {
        record = D_8021B2E0;
        first = 0;
    } else {
        record = D_801F365B;
    }
    saved = g_squad_records[record].items[D_8021B2E8 - first];
    g_squad_records[record].items[D_8021B2E8 - first] = g_squad_records[record].items[D_8021B2E4 - first];
    g_squad_records[record].items[D_8021B2E4 - first] = saved;
    D_8021B2E8 = -1;
}

static __inline__ void slot_position(u8 input_slot, float *x, float *y)
{
    float left, top;
    u8 original_slot = input_slot;
    u8 slot;
    if (original_slot >= D_8021B309) {
        left = 24.0f;
        top = 162.0f;
        slot = input_slot - D_8021B309;
    } else {
        left = 214.0f;
        top = 22.0f;
        slot = original_slot;
    }
    if (slot < 3) {
        *x = left + slot * 18 + 12.0f;
        *y = top + 4.0f;
    } else if (slot < 7) {
        *x = left + (slot - 3) * 18 + 4.0f;
        *y = top + 18.0f + 4.0f;
    } else {
        *x = left + (slot - 7) * 18 + 12.0f;
        *y = top + 36.0f + 4.0f;
    }
}

static __inline__ void place_slot(s32 value, float *x, float *y)
{
    u8 position = value;
    slot_position(position, x, y);
}

void func_00194C50(s32 first, s32 second)
{
    place_slot(first, &D_8021B2F0, &D_8021B2F4);
    place_slot(second, &D_8021B2F8, &D_8021B2FC);
}

static void func_00194F1C(void) {
    D_8021B30C = D_8009DD38(0x1DBB2AC);
    D_8021B310 = D_8009DD38(0x1DC3320);
    D_80214F5C = D_8009DD38(0x1DF98EA);
}

static void func_00194F6C(void) {
    func_000016C4(D_8021B30C);
    func_000016C4(D_8021B310);
    func_000016C4(D_80214F5C);
}

void func_00194FA8(void)
{
    MapUnit *unit;
    s32 mode;
    s32 bit;
    s32 location;
    s32 index;
    SquadRecord *squad;

    if (func_00191E50() != 0) {
        return;
    }
    unit = g_map_unit_ptrs[D_801F3658];
    D_801F0DE0 = 4;
    D_801F0FE1 = D_801DADF0(unit);
    D_801F0FDF = 5;
    mode = 3;
    if (!(*(u32 *)unit & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        location = unit->location;
    } else {
        location = g_map_unit_ptrs[D_801969BA[D_801DA228(unit)][0]]->location;
    }
    bit = 0x200;
    {
        u16 flags = g_stage_site_records[location].flags;
        if (flags & 0x100) {
            mode++;
        } else {
            mode += (flags & 0x200) == bit;
        }
    }
    if (D_801DD244() != 0) {
        mode = 2;
    }
    D_801F0FE0 = mode;
    {
        s32 byte_offset;
        for (index = 0, squad = g_squad_records, byte_offset = 0;
             index < SQUAD_RECORD_COUNT; index++, byte_offset += sizeof(*squad)) {
            if (D_801971F1[byte_offset] & 1) {
                D_801DCC48((u8 *)squad);
            }
            squad++;
        }
    }
}

static __inline__ s32 unit_location(MapUnit *unit)
{
    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        return unit->location;
    }
    return g_map_unit_ptrs[D_801969BA[func_0012E968(unit)][0]]->location;
}

void func_0019510C(s32 location)
{
    s32 index, count;
    MapUnit *unit;

    for (index = 0, count = 0; index < 30; ++index) {
        unit = g_map_unit_ptrs[index];
        if ((unit->flags & 0x13) == 0x11 && unit->squad_index != D_801F3658) {
            count += unit_location(unit) == location;
        }
    }
    D_8021B324 = resource_alloc((count + 1) * sizeof(*D_8021B324));
    for (index = 0, count = 0; index < 30; ++index) {
        unit = g_map_unit_ptrs[index];
        if ((unit->flags & 0x13) == 0x11 && unit->squad_index != D_801F3658
            && unit_location(unit) == location) {
            D_8021B324[count++] = unit->squad_index;
        }
    }
    D_8021B324[count] = -1;
}
