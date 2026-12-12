#include "game/army_records.h"
#include "game/scenario_18f100_panels.h"
#include "game/panel_constructor.h"
#include "game/scenario_loader_draw.h"
#include "game/scenario_item_views.h"
#include "game/map_unit.h"
#include "game/unit_record_lookup.h"
#include "common/types.h"
#include "game/cutscene_panels.h"
#include "game/runtime_unit_source.h"
#include "game/dialog134.h"
#include "game/cold_boot_loader_panels.h"

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    u8 unk00[0x11];
    u8 b11;
    u8 b12;
    u8 rest[0x25];
} Unit18F;

typedef struct { u8 header[0x7C]; s32 left; } ClipBounds;

extern Gfx *gTitleCardDisplayListCursor;
extern Panel *D_8021B170;
extern u8 D_8021B299[];
extern Panel *D_8021B174;
extern s32 D_8021B2AC;
extern s32 D_8021B2A4;
extern u8 D_80210219;
extern s32 D_8021B2B4;
extern Unit18F D_80193BC0_copy[];
extern s32 D_801F3658;
extern s32 D_801ED5B0;
extern u8 D_8021B290[];
extern s32 D_8021B2A8;
extern s32 D_8021B2B0;
extern s32 D_8021B2B8;
extern s32 D_801F0B9C;
extern u8 D_8021B330[];
extern s32 D_801F3678;
extern u8 D_8021B178[];
extern u8 D_8021B180[];
extern u8 D_802113D8[];
extern u8 D_802110B0[];
extern u8 D_801EB1D0[];
extern u8 D_80193BD1[][56];
extern u8 D_80193BD2[][56];
extern u8 D_80193BD3[][56];
extern u16 D_80193BD6[][28];
extern u16 D_80193BD8[][28];
extern u8 D_80193BDA[][56];
extern u8 D_80193BF3[][56];
extern u16 D_80193BEA[][28];
extern u16 D_80193BEC[][28];
extern u16 D_80193BEE[][28];
extern u16 D_80193BF0[][28];
extern u16 g_player_soldier_hp_table[];
extern s8 D_8021B188[];
extern s32 D_801F0DE0;
extern s32 D_801F3618;
extern u8 D_801F0FE1;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u16 *D_800C4BDC;
extern u16 *D_800C4C4C;
extern u16 *D_801F0CA0;

unsigned char D_8016DE1C(int, int);
void bzero(void *p, s32 n);
void D_8017C384(struct Panel *);
void D_8020CDA0(s32 se);
u8 class_get_item_capacity(s32, s32);
s32 class_get_row_attack_id(s32, s32, s32);
s32 class_get_row_attack_count(s32, s32, s32);
char *attack_get_name(s32 attack);
s32 attack_get_category(s32 attack);
u8 attack_resolve_effective_category(u8 *attacks, s32 primary, s32 secondary, s32 attack, u8 element,
                         u16 stat0, u16 stat1, u16 stat2, u16 stat3);
void func_00153A14(s32 x, s32 y, u16 value, u16 maximum);
void func_00153ADC(s32 x, s32 y, s32 element);
void func_00154F0C(s32 x, s32 y, s32 value);
void func_00052284(Panel *panel);
void func_0015DF10(u32 value);

static void func_0018FA38(void);
void func_0018FAAC(void);
static s32 func_00191174(s32 i, s32 lvl);

void func_0018F100(s32 x0, s32 y0, s32 x1, s32 y1, s32 s, s32 t) {
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y1 << 2)) > (0) ? ((s16)(y1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x0 << 2)) > (0) ? ((s16)(x0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y0 << 2)) > (0) ? ((s16)(y0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(((s << 5) - (((s16)(x0 << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x0 << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((t << 5) - (((y0 << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y0 << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

void func_0018F27C(void) {
    s32 i;
    s32 m;
    u8 p;
    bzero(D_8021B290, 9);
    bzero(D_8021B299, 9);
    for (i = 0; i < 5; i++) {
        m = g_squad_records[D_801F3658].members[i];
        if (m != 0) {
            p = g_squad_records[D_801F3658].positions[i];
            D_8021B290[p] = m;
            if (m >= 100) {
                D_8021B299[p] = 1;
            } else {
                D_8021B299[p] = (unsigned char)D_8016DE1C((unsigned char)(D_80193BC0_copy[m].b11),(unsigned char)(D_80193BC0_copy[m].b12));
            }
        }
    }
    D_801ED5B0 = g_squad_records[D_801F3658].positions[0];
    D_8021B2A8 = -1;
    D_8021B2AC = -1;
    D_8021B2B4 = -1;
    D_8021B2B0 = -1;
    D_8021B170 = ((void *)0);
    D_8021B174 = ((void *)0);
    D_8021B2A4 = 0;
    D_8021B2B8 = 0;
    D_80210219 = (D_80210219 & 0xF) | 0x20;
}

void func_0018F418(void) {
    s32 pad[4];
    if (D_8021B170 != ((void *)0)) {
        D_8017C384(D_8021B170);
    }
    if (D_8021B2AC != -1) {
        D_8017C384(D_8021B174);
    }
    D_8021B2A4 = 0;
    D_80210219 = 0x11;
}

static void func_0018F474(void) {
    s32 i;
    bzero(D_8021B330, 9);
    for (i = 0; i < 9; i++) {
        if ((u8)func_00191174(i, 2)) {
            D_8021B330[i] |= 4;
        }
    }
    i = 0;
    if (D_8021B299[D_801F0B9C] == 2) {
        for (i = 0; i < 9; i++) {
            if ((u8)func_00191174(i, 1)) {
                D_8021B330[i] |= 4;
            }
        }
        i = 0;
    }
    do {
        if (D_8021B299[i] == 2 && (u8)func_00191174(D_801F0B9C, 1)) {
            D_8021B330[i] = 4;
        }
        i++;
    } while (i < 9);
    D_8021B330[D_801F0B9C] |= 0x10;
}

static void func_0018F5B8(void) {
    s32 i;
    s32 j;
    u8 t;
    u8 f;
    s32 cur;
    if (D_801F0B9C == -1) {
        D_8021B2B0 = D_8021B290[D_801ED5B0];
    }
    func_0018FA38();
    cur = D_801F0B9C;
    if (cur != -1) {
        D_8021B2B4 = D_8021B290[D_801ED5B0];
        func_0018FAAC();
    } else if (D_8021B2AC != cur) {
        D_8017C384(D_8021B174);
        D_8021B2AC = cur;
    }
    if (D_8021B2A4 == 0) {
        return;
    }
    if (D_8021B2A4 > 0) {
        if (D_801F3678 < 0x80) {
        done:
            D_8021B2A4 = 0;
            return;
        }
        {
            if (D_801F0B9C == -1) {
                if (D_8021B290[D_801ED5B0] == 0) {
                    D_8020CDA0(9);
                    goto done;
                } else {
                    D_801F0B9C = D_801ED5B0;
                    D_8021B2A4 = 0;
                    D_8020CDA0(6);
                    func_0018F474();
                    return;
                }
            } else if (D_8021B330[D_801ED5B0] == 0) {
                i = 0;
                if (D_8021B290[D_801ED5B0] != 0) {
                    for (; i < 5; i++) {
                        if (g_squad_records[D_801F3658].members[i] == D_8021B2B0) {
                            break;
                        }
                    }
                    for (j = 0; j < 5; j++) {
                        if (g_squad_records[D_801F3658].members[j] == D_8021B290[D_801ED5B0]) {
                            break;
                        }
                    }
                    t = g_squad_records[D_801F3658].positions[i];
                    g_squad_records[D_801F3658].positions[i] = g_squad_records[D_801F3658].positions[j];
                    g_squad_records[D_801F3658].positions[j] = t;
                    D_8021B290[D_801F0B9C] = g_squad_records[D_801F3658].members[j];
                    D_8021B290[D_801ED5B0] = g_squad_records[D_801F3658].members[i];
                    t = D_8021B299[D_801F0B9C];
                    D_8021B299[D_801F0B9C] = D_8021B299[D_801ED5B0];
                    D_8021B299[D_801ED5B0] = t;
                } else {
                    for (; i < 5; i++) {
                        if (g_squad_records[D_801F3658].members[i] == D_8021B2B0) {
                            break;
                        }
                    }
                    g_squad_records[D_801F3658].positions[i] = D_801ED5B0;
                    D_8021B290[D_801ED5B0] = D_8021B290[D_801F0B9C];
                    D_8021B290[D_801F0B9C] = 0;
                    D_8021B299[D_801ED5B0] = D_8021B299[D_801F0B9C];
                    D_8021B299[D_801F0B9C] = 0;
                }
                D_8020CDA0(0);
                D_801F0B9C = -1;
            } else {
                D_8020CDA0(9);
                f = D_8021B330[D_801ED5B0];
                for (i = 0; i < 8; i++) {
                    if (f & 1) {
                        break;
                    }
                    f >>= 1;
                }
                D_8021B2B8 = i + 0x36;
            }
        }
        goto done;
    }
    if (D_801F0B9C != -1) {
        D_801ED5B0 = D_801F0B9C;
        D_801F0B9C = -1;
        D_8021B2A4 = 0;
    } else {
        D_8021B2A4 = -100;
    }
    D_8020CDA0(1);
}

static void func_0018FA38(void) {
    if (D_8021B170 == ((void *)0)) {
        D_8021B170 =
            D_8017BFB0(0, 0, func_0018FB30, 0x18, 0x14, 0x20, 0x1C, 0x18, 0x14, 0x9A, 0x40);
    }
}

void func_0018FAAC(void) {
    if (D_8021B2AC == -1) {
        D_8021B2AC = D_8021B2B4;
        D_8021B174 = D_8017BFB0(0, 0, func_0018FB30, 0x120, 0x14, 0x128, 0x1C, 0xA6, 0x14, 0x128, 0x40);
    }
}

#define DRAW_FORMATION_TEXTURE() { \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000); \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_802113D8); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000); \
    COMBAT_DRAW_PAIR(0xFD500000, (u32)D_802110B0); \
    COMBAT_DRAW_PAIR(0xF5500000, 0x07018060); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF3000000, 0x0718F400); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xF5400400, 0x18060); \
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C0C4); \
}

static __inline__ void draw_attack_bar(Panel *panel, s32 page, s32 x, s32 y, s32 kind)
{
    u8 *palette_base, *palette;
    s32 alpha;
    s16 left, top;
    s32 ds, dt;
    CombatDrawCommand *sync = g_display_list_cursor;
    CombatDrawCommand *primitive, *color_command;
    s32 rgba;
    sync->first = 0xE7000000;
    g_display_list_cursor = sync + 1;
    sync->second = 0;
    primitive = g_display_list_cursor++;
    primitive->first = 0xFA000000;
    alpha = PANEL_ALPHA(panel, page);
    color_command = primitive;
    rgba = alpha < 129 ? alpha | ~255 : -128;
    palette_base = D_801F36C0;
    color_command->second = rgba;
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_801F0B90 + 0x5B48));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C03C);
    palette = palette_base + 0x880;
    if (kind == 3) palette = palette_base + 0x8A0;
    func_00152448((u32)palette);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLIP_PIXEL(x + 129), 12, 12)) | COMBAT_DRAW_FIELD(CLIP_PIXEL(y + 40), 0, 12), XY_WORD(CLIP_PIXEL(x + 25), CLIP_PIXEL(y + 26)));
    {
        CombatDrawCommand *origin = g_display_list_cursor++;
        u32 s_word;
        origin->first = 0xE1000000;
        left = (x + 25) * 4;
        if (left < 0) {
            ds = (left * 17) >> 4;
            s_word = (u32)(-(ds < 1 ? ds : 0)) << 16;
        } else s_word = 0;
        if ((s32)((u32)(y + 26) * 4) < 0) {
            top = (y + 26) * 4; dt = top * 8;
            origin->second = s_word | ((32 - (dt < 1 ? dt : 0)) & 65535);
        } else { origin->second = s_word | 32; }
    }
    COMBAT_DRAW_PAIR(0xF1000000, 0x00880400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

#define DRAW_EMPTY_CARD(panel, page, left, top) { \
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000); \
    COMBAT_DRAW_PAIR(0xE3001201, 0x2000); \
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000); \
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | ((PANEL_ALPHA(panel, page) > 80 ? 80 : PANEL_ALPHA(panel, page)) & 255)); \
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240); \
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF); \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(D_801F36C0 + 0x2C0)); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_801F0B90 + 0x20E8)); \
    COMBAT_DRAW_PAIR(0xF5500000, 0x07040100); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF3000000, 0x0735F156); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xF5400C00, 0x00040100); \
    COMBAT_DRAW_PAIR(0xF2000000, 0x0017C08C); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLIP_PIXEL((left) + 144), 12, 12)) | COMBAT_DRAW_FIELD(CLIP_PIXEL((top) + 54), 0, 12), \
                     XY_WORD(CLIP_PIXEL(left), CLIP_PIXEL(top))); \
    COMBAT_DRAW_PAIR(0xE1000000, COMBAT_DRAW_FIELD(TEXTURE_ORIGIN((s16)((left) * 4)), 16, 16) | \
                     COMBAT_DRAW_FIELD(((top) * 4 < 0 ? -(((s16)((top) * 4) * 6 < 0) ? (s16)((top) * 4) * 6 : 0) : 0), 0, 16)); \
    COMBAT_DRAW_PAIR(0xF1000000, 0x03000300); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}
#define RECT_COORD(v) ((u32)(s32)((float)(v) * 4.0f) & 0xFFF)

static __inline__ void draw_pool_info(s32 x, s32 y, s32 member, s32 maximum)
{
    u16 value;
    s32 rank, threshold;
    value = D_80190F82.entries[member - 99];
    threshold = (u16)(maximum / 3u);
    rank = 1;
    if (value >= (u32)threshold) {
        threshold = ((s32)maximum * 2) / 3;
        rank = 2;
        if (value >= threshold) {
            threshold = maximum;
            rank = 3;
        }
    }
    func_00153A14(x + 54, y + 2, g_player_soldier_hp_table[member], threshold);
    func_00151318(x + 8, y + 2, rank, 1);
}

void func_0018FB30(Panel *panel, s32 page)
{
    s32 x, y, member, slot, formation_row;
    s32 formation_slot;
    u8 unit_bonus, action_id;
    s32 pool_x;
    MapUnit *unit;
    if (!PANEL_ALPHA(panel, page)) return;
    x = panel->field2C;
    y = panel->field30;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, page));
    unit = g_map_unit_ptrs[D_801F3658];
    member = func_0012DA10(unit);
    if (!member || func_0012DA9C(unit)) {
        unit_bonus = 0;
    } else {
        unit_bonus = g_player_character_records[D_801971F2[D_801F3658].members[0]].secondary_class_id == 0x21;
    }
    member = panel == D_8021B170 ? D_8021B2B0 : D_8021B2B4;
    for (slot = 0; slot < 9; ++slot) {
        if (D_8021B290[slot] == member) break;
    }
    formation_slot = slot;
    if (member != 0) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
        func_001520E0(D_801F36C0 + 0x2E0, D_801F0B90 + 0x27A8, 16, 8, 2);
        func_00151F40(x + 35, y + 1, 0x47);
        func_0015394C();
        if (member >= 100) {
            func_00151318(x + 45, y + 2, 1, 1);
            pool_x = x;
            draw_pool_info(pool_x, y, member, D_80190F82.pool.maximum);
            func_00151F40(pool_x + 16, y + 2, 7);
            func_00151318(pool_x + 24, y + 2, 3, 1);
            func_0004ef34(D_8021B178, pool_x + 26, y + 10);
            DRAW_FORMATION_TEXTURE();
            if (formation_slot < 3) {
                slot = 33;
            } else {
                if (formation_slot < 6) {
                    slot = 17;
                    func_0018F100(pool_x + 2, y + 26, pool_x + 25, y + 42, 0, slot);
                    goto attack_bar;
                }
                slot = 0;
            }
            func_0018F100(pool_x + 2, y + 26, pool_x + 25, y + 42, 0, slot);
attack_bar:
            draw_attack_bar(panel, page, pool_x, y, 0);
            func_000523b4(PANEL_ALPHA(panel, page));
            func_0004ef34(D_8021B180, pool_x + 26, y + 26);
            func_0015394C();
            func_00154F0C(pool_x + 115, y + 31, unit_bonus + 1);
        } else if (member) {
            s32 action_value;
            u8 extra_attacks;
            func_00151318(x + 45, y + 2, class_get_item_capacity(D_80193BD1[member][0], D_80193BD2[member][0]), 1);
            func_0018F100(x + 5, y + 2, x + 19, y + 9, 20, 8);
            func_00151318(x + 20, y + 2, D_80193BD3[member][0], 2);
            func_00153A14(x + 54, y + 2, D_80193BD8[member][0], D_80193BD6[member][0]);
            func_00153ADC(x + 4, y + 10, D_80193BDA[member][0]);
            func_0004ef34(g_player_character_records[member].name, x + 26, y + 10);
            DRAW_FORMATION_TEXTURE();
            if (slot < 3) { slot = 33; action_value = 2; }
            else if (slot < 6) { slot = 17; action_value = 1; }
            else { slot = 0; action_value = 0; }
            formation_row = action_value;
            func_0018F100(x + 2, y + 26, x + 25, y + 42, 0, slot);
            action_value = class_get_row_attack_id(D_80193BD1[member][0], D_80193BD2[member][0], formation_row);
            action_id = action_value;
            attack_resolve_effective_category(&action_id, D_80193BD1[member][0], D_80193BD2[member][0], action_id, D_80193BDA[member][0],
                          D_80193BEA[member][0], D_80193BEC[member][0],
                          D_80193BEE[member][0], D_80193BF0[member][0]);
            slot = (u8)attack_get_category(action_id);
            draw_attack_bar(panel, page, x, y, slot);
            extra_attacks = 0;
            func_000523b4(PANEL_ALPHA(panel, page));
            func_0004ef34(attack_get_name(action_id), x + 26, y + 26);
            func_0015394C();
            if (unit_bonus) {
                extra_attacks += !(D_80193BF3[member][0] & 2);
            }
            func_00154F0C(x + 115, y + 31, extra_attacks + (u8)class_get_row_attack_count(D_80193BD1[member][0], D_80193BD2[member][0], formation_row));
        }
    } else {
        DRAW_EMPTY_CARD(panel, page, x, y);
    }
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EB1D0);
    if (D_801F0B9C != -1 && D_8021B330[D_801ED5B0] == 0) {
        s32 left, edge;
        CombatDrawCommand *scissor;
        {
            CombatDrawCommand *sync = g_display_list_cursor;
            sync->first = 0xE7000000;
            sync->second = 0;
            g_display_list_cursor = sync + 1;
            edge = ((ClipBounds *)panel)->left;
            scissor = g_display_list_cursor++;
            left = edge - 32;
        }
        scissor->first = 0xED000000 | ((left >= 0 ? RECT_COORD(left) : 0) << 12)
                       | (PANEL_RECT(panel, 1) >= 0 ? RECT_COORD(PANEL_RECT(panel, 1)) : 0);
        scissor->second = ((PANEL_RECT(panel, 2) == 320 ? 319 * 4 : RECT_COORD(PANEL_RECT(panel, 2))) << 12)
                        | (PANEL_RECT(panel, 3) == 240 ? 239 * 4 : RECT_COORD(PANEL_RECT(panel, 3)));
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        if (!D_8021B290[D_801ED5B0]) {
            func_0018F100(154, y + 16, 166, y + 32, 3, 0);
        } else {
            func_0018F100(154, y + 7, 166, y + 23, 3, 0);
            func_0018F100(154, y + 25, 166, y + 41, 17, 0);
        }
    }
}

#undef DRAW_FORMATION_TEXTURE
#undef DRAW_EMPTY_CARD
#undef RECT_COORD

static s32 func_00191174(s32 i, s32 lvl) {
    s8 *l = &D_8021B188[i * 9];
    s32 k;
    if (l[0] != -1) {
        k = 0;
        do {
            if (l[k] != D_801F0B9C && D_8021B299[l[k]] >= lvl) {
                return 1;
            }
            k++;
        } while (l[k] != -1);
    }
    return 0;
}

void func_001911E8(void)
{
    /* KMC retains 16 bytes of local space below the saved registers. */
    u8 frame_space[16];
    s32 index;
    void *unit;
    s32 cursor, previous;
    if (D_8021B2A4 == -100) {
        if (D_8021B170) {
            func_00052284(D_8021B170);
        }
        if (D_8021B2AC != -1) {
            func_00052284(D_8021B174);
        }
        index = D_801F3658;
        D_801F0DE0 = 4;
        /* KMC barrier: prevents constant load hoisting ahead of store schedule. */
        do {
            unit = *(void **)((u32)&D_801F0DE0 - 0x130 + index * 4);
            D_8021B2A4 = 0;
        } while (0);
        D_801F3618 = -1;
        D_80210219 = 17;
        D_801F0FE1 = func_0012F530(unit);
        D_801F0FDF = 2;
        D_801F0FE0 = 1;
        return;
    }
    if ((*D_800C4BDC & D_801F0CA0[3]) && !func_0005526c(0x300)) {
        func_00054e24(0x3100B, 0x200, 0x98, 0x70, 0xA8, 0x80, 0x18, 0x64, 0x128, 0x8C);
        func_0015DF10(0x10);
        return;
    }
    if (func_0005526c(0x300)) {
        return;
    }
    if (D_8021B2B8 == 0) {
        cursor = D_801ED5B0;
        previous = cursor;
        if (*D_800C4C4C & 0x800) {
            if (cursor >= 3) {
                cursor -= 3;
            }
        } else if (*D_800C4C4C & 0x400) {
            if (cursor < 6) {
                cursor += 3;
            }
        }
        if (*D_800C4C4C & 0x200) {
            if (cursor < 3) {
                cursor += cursor < 2;
            } else if (cursor < 6) {
                cursor += cursor < 5;
            } else {
                cursor += cursor < 8;
            }
        } else if (*D_800C4C4C & 0x100) {
            if (cursor < 3) {
                cursor -= cursor > 0;
            } else if (cursor < 6) {
                cursor -= cursor >= 4;
            } else {
                cursor -= cursor >= 7;
            }
        }
        if (cursor != previous) {
            func_0015DF10(2);
        }
        D_801ED5B0 = cursor;
        if (*D_800C4BDC & D_801F0CA0[0]) {
            D_8021B2A4 = 1;
        } else if (*D_800C4BDC & D_801F0CA0[1]) {
            D_8021B2A4 = -1;
        }
    } else {
        s32 result = func_00134830(D_8021B2B8, 0, 0, 0, 1, -1);
        if ((result == 1) | (result == 3)) {
            D_8021B2B8 = 0;
        }
    }
    func_0018F5B8();
}
