#include "game/army_org_draw_calls.h"
#include "game/scenario_panel_rect.h"
#include "game/army_org_icon_texture.h"
#include "game/combat_draw_commands.h"
#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_formation_rows.h"
#include "game/character_equipment_preview.h"
#include "game/equipment_data.h"
#include "game/army_org_highlight_strip.h"

typedef struct { s32 cms, cmt, mask_s, mask_t; } TileMode;

typedef struct {
    u32 c[4][4];
} Pal87;

typedef struct {
    u8 attack[8];
    u8 category[8];
    char *name[4];
    char *preview_name[4];
    u8 preview_attack[8];
    u16 equipment[4];
    s32 power[4];
    s32 preview_power[4];
} AttackPanel;

extern TileMode D_801EECD8[];
extern Pal87 D_801EF8A8;
extern u8 D_060000C0[];
extern u8 D_06000100[];
extern u8 D_06000120[];
extern u8 D_060000A0[];

extern int __builtin_abs(int number);
u16 func_000be27c(u8, u8);
u16 func_000be494(u8, u8);
u8 attack_resolve_effective_category(u8 *attack, s32 primary, s32 secondary, s32 id,
                                     u8 element, u16 first, u16 second, u16 third, u16 fourth);
u16 func_000bdb74(u8 table, u8 member, u8 row);
u16 func_000bddcc(u8 table, u8 member, u8 row);
u16 func_000be024(u8 table, u8 member, u8 row);
s32 func_000ba8a8(s32 member);

static void func_0008a3e0(s32 x, s32 y, u8 *modes, s32 alpha);

void func_00087200(s32 x, s32 y, s32 index)
{
    Icon151 *icon = &D_801EE888[(u16)index];
    PANEL_RECT(x, y, x + icon->w, y + icon->h, icon->s, icon->t);
}

void func_000873a0(s32 x, s32 y, s32 x1, s32 k) {
    Icon151 *e = &D_801EE888[(u16)k];
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->h) << 2)) > (0) ? ((s16)((y + e->h) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_0008754c(s32 x, s32 y, s32 x1, s32 k) {
    Icon151 *e = &D_801EE888[(u16)k];
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->h) << 2)) > (0) ? ((s16)((y + e->h) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_000876e4(s32 x0, s32 y0, s32 x1, s32 y1) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y1 << 2)) > (0) ? ((s16)(y1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x0 << 2)) > (0) ? ((s16)(x0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y0 << 2)) > (0) ? ((s16)(y0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x0 << 2) < 0) ? (((s16)(0x400 / ((x1 - x0) / 16)) < 0) ? ((((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) > (0) ? ((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) : (0))) : ((((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) < (0) ? ((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y0 << 2) < 0) ? (((s16)(0x400) < 0) ? ((((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) > (0) ? ((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) : (0))) : ((((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) < (0) ? ((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((0x400 / ((x1 - x0) / 16))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x400)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_00087908(s32 x0, s32 y0, s32 x1, s32 y1) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x1 << 2)) > (0) ? ((s16)(x1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y1 << 2)) > (0) ? ((s16)(y1 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x0 << 2)) > (0) ? ((s16)(x0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y0 << 2)) > (0) ? ((s16)(y0 << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x0 << 2) < 0) ? (((s16)(0x400 / ((x1 - x0) / 16)) < 0) ? ((((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) > (0) ? ((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) : (0))) : ((((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) < (0) ? ((((s16)(x0 << 2) * (s16)(0x400 / ((x1 - x0) / 16))) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((1 << 5) - (((y0 << 2) < 0) ? (((s16)(0x400) < 0) ? ((((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) > (0) ? ((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) : (0))) : ((((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) < (0) ? ((((s16)(y0 << 2) * (s16)(0x400)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((0x400 / ((x1 - x0) / 16))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x400)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

#define FIELD COMBAT_DRAW_FIELD

#define FLAGS(tile, mode) (FIELD(tile, 24, 3) | FIELD((mode)->cmt, 18, 2) | \
                           FIELD((mode)->mask_t, 14, 4) | FIELD((mode)->cms, 8, 2) | \
                           FIELD((mode)->mask_s, 4, 4))
#define MAX_ONE(v) ((v) < 1 ? 1 : (v))
#define LOAD_COUNT(w, h) ((((w) * (h) + 3) >> 2) - 1)
#define DXT(w) ((2048 + MAX_ONE((w) / 16) - 1) / MAX_ONE((w) / 16))

void func_00087b30(void *palette, void *image, u16 width, u16 height, u16 index)
{
    TileMode *mode = &D_801EECD8[index];
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, FLAGS(7, mode));
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07000000 |
        FIELD(LOAD_COUNT(width, height) < 2047 ? LOAD_COUNT(width, height) : 2047, 12, 12) |
        FIELD(DXT(width), 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400000 | FIELD(((width >> 1) + 7) >> 3, 9, 9), FLAGS(0, mode));
    COMBAT_DRAW_PAIR(0xF2000000, FIELD((width - 1) * 4, 12, 12) | FIELD((height - 1) * 4, 0, 12));
}

void func_00087dec(void *pal, void *img, u16 w, u16 h) {
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(pal); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(256) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((255)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(img); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->second = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((w) * (h) + 1) >> 1) - 1) < (2047) ? ((((w) * (h) + 1) >> 1) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((w) * (1) / 8)) ? (1) : (((w) * (1) / 8))) - 1) / ((1) > (((w) * (1) / 8)) ? (1) : (((w) * (1) / 8))))) & ((0x01 << (12)) - 1)) << (0)))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((w) * 1) + 7) >> 3) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((w) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((h) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
}

void func_00088024(u8 k) {
    Pal87 t = D_801EF8A8;
    if (k < 3) {
        CombatDrawCommand *g = g_display_list_cursor++;
        u8 v;
        g->first = 0xFA000000;
        v = g_army_org_workspace[k * 32 + 0x147];
        g->second = (v << 24) | (v << 16) | (v << 8) | 0xFF;
    } else if (g_army_org_workspace[0x5E6] != 0) {
        CombatDrawCommand *g = g_display_list_cursor++;
        u8 v;
        g->first = 0xFA000000;
        v = g_army_org_workspace[0x5E6];
        g->second = (v << 24) | (v << 16) | (v << 8) | 0xFF;
    } else {
        CombatDrawCommand *g = g_display_list_cursor++;
        g->first = 0xFA000000;
        g->second = ((u8)t.c[k - 3][0] << 24) | ((u8)t.c[k - 3][1] << 16) | ((u8)t.c[k - 3][2] << 8) | (u8)t.c[k - 3][3];
    }
}

s32 func_00088160(u8 *o, s32 k) {
    return ((s32 *)((*(u8 * *)((u8 *)(o) + (0xF4))) + 0x500))[k];
}

void func_00088174(void) {
    CombatDrawCommand *g = g_display_list_cursor;
    u8 *s = g_army_org_workspace;
    u8 *img;
    u8 *pal;
    g->first = 0xE3001001;
    g->second = 0x8000;
    img = (*(u8 * *)((u8 *)(s) + (8))) + 0x340;
    pal = (*(u8 * *)((u8 *)(s) + (4))) + 0x2B28;
    g_display_list_cursor = g + 1;
    func_00087b30(img, pal, 0x20, 0x32, 2);
}

void func_000881dc(s32 k) {
    if (k > 0) {
        { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(D_06000100); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    } else if (k < 0) {
        { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(D_06000120); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    } else {
        { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(D_060000C0); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    }
}

#define COORD(v) ((short)((v) * 4))
#define CLAMPED(v) (COORD(v) > 0 ? COORD(v) : 0)
#define CLAMPED_CORNER(x, y) (COMBAT_DRAW_FIELD(CLAMPED(x), 12, 12) | COMBAT_DRAW_FIELD(CLAMPED(y), 0, 12))
#define MIN_ZERO(v) ((v) < 0 ? (v) : 0)
#define CLIP_OFFSET(v) MIN_ZERO(((int)COORD(v) * 1024) >> 7)

void func_00088304(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; index++) {
        digit = number % 10;
        if ((suppress && number == 0) && index != 0) goto advance;
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CLAMPED_CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((digit * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD(0 -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
advance:
        number /= 10;
        x -= 7;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_000885a8(s32 left, s32 y, s32 value, s32 digits)
{
    s32 suppress = 0;
    s32 magnitude = __builtin_abs(value);
    s32 number, x, column;

    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (column = 0; column < digits; column++) {
        s32 digit = number % 10;
        if (((suppress != 0) & (number == 0)) && column != 0) {
            goto advance_digit;
        }
        PANEL_RECT(x, y, x + 6, y + 7, digit * 6, 0);
advance_digit:
        number /= 10;
        x -= 7;
        if ((number == 0) && (value < 0) && suppress) {
            PANEL_RECT(x, y, x + 6, y + 7, 0, 8);
            break;
        }
    }
    if ((value < 0) & (suppress == 0)) {
        PANEL_RECT(x, y, x + 6, y + 7, 0, 8);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00088b10(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, column, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; index++) {
        digit = number % 10;
        column = digit;
        if (digit != 0) --column;
        if ((suppress && number == 0) && index != 0) goto advance;
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CLAMPED_CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((column * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD((digit ? 0x200 : 0x340) -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
advance:
        number /= 10;
        x -= 7;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00088dd8(s32 x, s32 y, s32 k) {
    s32 r = k % 9;
    s32 z = r != 0;
    r -= z;
    func_00087200(x, y + 3, 0x4C);
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 12) << 2)) > (0) ? ((s16)((x + 12) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 9) << 2)) > (0) ? ((s16)((y + 9) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 6) << 2)) > (0) ? ((s16)((x + 6) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((((r * 7) << 5) - (((s16)((x + 6) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((((-(k == 0) & 0x340) | 0x200) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

#define CORNER(x, y) (COMBAT_DRAW_FIELD((x) * 4, 12, 12) | COMBAT_DRAW_FIELD((y) * 4, 0, 12))

void func_00088fe0(s32 left, s32 top, s32 right, s32 bottom, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
    COMBAT_DRAW_PAIR(0xFA000000, 0x1236FF90);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(right * 4, 12, 12)) | COMBAT_DRAW_FIELD(bottom * 4, 0, 12), CORNER(left, top));
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (alpha == 255) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
}

void func_000891d8(s32 left, s32 top, s32 right, s32 bottom, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFF361290);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(right * 4, 12, 12)) | COMBAT_DRAW_FIELD(bottom * 4, 0, 12), CORNER(left, top));
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (alpha == 255) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
}

void func_000893d0(s32 x, s32 y, s32 item, s32 alpha) {
    s32 v[4];
    v[0] = v[1] = func_000be27c(0, item);
    v[2] = v[3] = func_000be494(0, item);
    if ((*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) & 0x10) {
        (*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) |= 0x20;
        v[1] = func_000be27c(0, item);
        v[3] = func_000be494(0, item);
        (*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) &= ~0x20;
    } else if ((*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) & 0x40) {
        (*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) |= 0x80;
        v[1] = func_000be27c(0, item);
        v[3] = func_000be494(0, item);
        (*(u16 *)((u8 *)(g_army_org_workspace) + (0xA4))) &= ~0x80;
    }
    func_000881dc(v[1] - v[0]);
    func_000885a8(x, y, (v[1] >= 1000) ? 999 : v[1], -3);
    func_000881dc(v[3] - v[2]);
    func_000885a8(x, y + 0x15, (v[3] >= 1000) ? 999 : v[3], -3);
}

static inline void resolve_attack(u8 *attack, u8 primary, u8 secondary, u8 id, u8 element, u16 *equipment)
{
    attack_resolve_effective_category(attack, primary, secondary, id, element,
                                      equipment[0], equipment[1], equipment[2], equipment[3]);
}

static inline void draw_attack_icon(s32 x, s32 y, u8 category)
{
    if (category == 3) {
        func_00087200(x, y, 17);
    } else {
        func_00087200(x, y, 16);
    }
}

static inline s32 row_y(s32 base_y, s32 offset)
{
    return base_y + offset;
}

static inline void attack_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00089544(s32 x, s32 y, s32 character, s32 alpha)
{
    AttackPanel panel;
    u8 attack;
    u8 preview;
    CharacterRecord *record;
    u32 ch = (u8)character;
    s32 member;
    u8 primary;
    u8 secondary;
    u8 element;
    u8 slot;
    u8 unequip;
    s32 bonus;
    s32 i;
    s32 row;
    u8 *state;

    member = (ch == 255 || ch < 100) ? ch : 0;
    bonus = 0;
    slot = 0;
    unequip = 0;
    if (member == 255) {
        return;
    }

    record = &g_player_character_records[member].record;
    primary = record->primary_class_id;
    secondary = record->secondary_class_id;
    element = record->element;
    state = g_army_org_workspace;
    if (*(u16 *)(state + PREVIEW_FLAGS_OFFSET) & 0x10) {
        slot = *(u16 *)(state + PREVIEW_EQUIPMENT_SLOT_OFFSET);
    }
    if (*(u16 *)(state + PREVIEW_FLAGS_OFFSET) & 0x40) {
        unequip = 1;
    }
    if (*(u8 *)((u32)state + (ch << 1) + 0x1872) & 8) {
        u8 squad_index = (u8)func_000ba8a8(ch);
        if (squad_index != 255) {
            u8 *ws = g_army_org_workspace;
            u8 *squad_base = ws + squad_index * 0x36;
            u8 leader = *(squad_base + squad_base[0x117F] + 0x1180);
            CharacterRecord *other = &g_player_character_records[leader].record;
            if (other->secondary_class_id == 0x21) {
                if (leader != member && other->hp && !(other->status_flags & CHARACTER_STATUS_PETRIFIED)) {
                    bonus = 1;
                }
            }
        }
    }

    for (row = 0; row < 3; row++) {
        ArmyOrgRowAttackSelector *row_attacks = (ArmyOrgRowAttackSelector *)data_000dbdd8.attack_for_row;

        panel.equipment[0] = record->equipment_slot_0;
        panel.equipment[1] = record->equipment_slot_1;
        panel.equipment[2] = record->equipment_slot_2;
        panel.equipment[3] = record->equipment_slot_3;
        panel.attack[row] = row_attacks[row](primary, secondary);
        attack = panel.attack[row];
        resolve_attack(&attack, primary, secondary, panel.attack[row], element, panel.equipment);
        panel.category[row] = attack_get_category(attack);
        panel.name[row] = attack_get_name(attack);
        if ((u32)(g_attack_table[attack].field_06[1] - 1) < 2) {
            switch (panel.category[row]) {
            case 3:
                panel.power[row] = func_000be024(0, member, row);
                break;
            case 4:
            case 5:
                panel.power[row] = func_000bdb74(0, member, row);
                break;
            default:
                panel.power[row] = func_000bddcc(0, member, row);
                break;
            }
        } else {
            panel.power[row] = 0;
        }
        panel.preview_power[row] = panel.power[row];
        panel.preview_attack[row] = panel.attack[row];
        panel.preview_name[row] = panel.name[row];
        if ((u8)(slot | unequip) != 0) {
            if (slot != 0) {
                u8 *menu = g_army_org_workspace;
                u16 index = ((u16 *)(menu + PREVIEW_INVENTORY_INDICES_OFFSET))[*(s16 *)(menu + PREVIEW_SELECTION_INDEX_OFFSET)];
                u16 item = g_equipment_inventory[index].equipment_id;
                u16 equipped = g_army_org_default_equipment_getters[slot - 1](primary, secondary);
                if (equipped != item) {
                    panel.equipment[slot - 1] = item;
                    *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_INVENTORY;
                } else if ((u16)g_army_org_default_equipment_getters[slot - 1](primary, secondary) == equipped) {
                    panel.equipment[slot - 1] = 0;
                    *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_INVENTORY;
                }
            } else if (unequip != 0) {
                panel.equipment[3] = 0;
                panel.equipment[2] = 0;
                panel.equipment[1] = 0;
                panel.equipment[0] = 0;
                *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) |= PREVIEW_FLAG_CLASS_EQUIPMENT;
            }
            panel.preview_attack[row] = row_attacks[row](primary, secondary);
            preview = panel.preview_attack[row];
            resolve_attack(&preview, primary, secondary, panel.preview_attack[row], element, panel.equipment);
            panel.category[row] = attack_get_category(preview);
            panel.preview_name[row] = attack_get_name(preview);
            if ((u32)(g_attack_table[preview].field_06[1] - 1) < 2) {
                switch (panel.category[row]) {
                case 3:
                    panel.preview_power[row] = func_000be024(0, member, row);
                    break;
                case 4:
                case 5:
                    panel.preview_power[row] = func_000bdb74(0, member, row);
                    break;
                default:
                    panel.preview_power[row] = func_000bddcc(0, member, row);
                    break;
                }
            } else {
                panel.preview_power[row] = 0;
            }
            *(u16 *)(g_army_org_workspace + PREVIEW_FLAGS_OFFSET) &= ~(PREVIEW_FLAG_CLASS_EQUIPMENT | PREVIEW_FLAG_INVENTORY);
        }
    }

    func_0008a3e0(x + 74, y - 3, panel.category, alpha);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x380, ARMY_ORG_PANEL_ASSETS->image + 0x2E48, 32, 48, 2);
    draw_attack_icon(x + 162, y - 4, panel.category[0]);
    draw_attack_icon(x + 162, y + 12, panel.category[1]);
    draw_attack_icon(x + 162, y + 28, panel.category[2]);
    load_panel_numbers();
    for (i = 0; i < 3; i++) {
        attack_palette((u32)D_060000C0);
        func_00088dd8(x + 182, row_y(y, i * 16 + 3), (u8)class_get_row_attack_count(primary, secondary, (u8)i) + bonus);
        if (panel.power[i] != panel.preview_power[i]) {
            func_000881dc(panel.preview_power[i] - panel.power[i]);
            panel.power[i] = panel.preview_power[i];
        }
        func_000885a8(x + 161, row_y(y, i * 16 + 5), panel.power[i] > 999 ? 999 : panel.power[i], -3);
    }
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x340, ARMY_ORG_PANEL_ASSETS->image + 0x2B28, 32, 50, 2);
    func_00087200(x + 52, y - 5, 15);
    for (i = 0; i < 3; i++) {
        char *label;

        if (panel.name[i] != panel.preview_name[i]) {
            panel.name[i] = panel.preview_name[i];
            func_00050604();
            attack_palette((u32)D_060000A0);
        } else {
            func_00050614();
        }
        label = panel.name[i];
        func_0004ef34(label, x + 74, row_y(y, i * 16 - 2));
        func_00050614();
    }
}

void func_00089f34(s32 x, s32 y, u8 mode, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha <= 128 ? alpha | 0xFFFFFF00 : 0xFFFFFF80);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x00000240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 2, x + 102, y + 15, mode);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
}

static void func_0008a3e0(s32 x, s32 y, u8 *modes, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha <= 128 ? alpha | 0xFFFFFF00 : 0xFFFFFF80);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x00000240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 2, x + 120, y + 15, modes[0]);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 18, x + 120, y + 30, modes[1]);
    ARMY_ORG_DRAW_HIGHLIGHT_STRIP(x, y + 34, x + 120, y + 46, modes[2]);
    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}
