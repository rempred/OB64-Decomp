#include "common/types.h"
/* Keep the volatile cursor view on its address alias beside the Ovl16Gfx view. */
#define gTitleCardDisplayListCursor D_800E9BA0
#include "game/chapter_card.h"
#undef gTitleCardDisplayListCursor
#include "game/character_record.h"
#include "game/icon_coordinate.h"
#include "game/ovl09_draw.h"
#include "game/ovl16_rectangle.h"
#include "game/scenario_loader_draw.h"

extern u8 D_802102B8[];
extern u8 D_80213648[];

static u32 D_80210AC8[2] = { 0xDF000000, 0 };
static u16 D_80210AD0[16] = {
    0x41CB, 0x6B5B, 0x6C1B, 0x759B, 0x86B7, 0x851B, 0x8DDB, 0x965B,
    0x9DA3, 0x9E9B, 0xA535, 0xB66B, 0xCEAD, 0xDEF7, 0xEE26, 0xFFFF,
};
static u32 D_80210AF0[2] = { 0xDF000000, 0 };

extern u8 *D_80214E80;
extern u8 D_80210258[];
extern s8 (*D_80213054[])(u16 equipment_id);

void D_802001A8(s32 a, s32 b, s32 c, s32 d);
void func_00152C6C(u8 record_pool, u8 member_index, u8 *primary_class, u8 *secondary_class);
u16 func_00152CD8(u8 record_pool, u8 member_index, u8 equipment_slot);

#define DRAW_EQUIPPED_STAT(field, bonus_index, y_offset) { \
    s16 adjusted_stat = EquipmentStatBonus(record_pool, bounded_index, bonus_index) + record->field; \
    if (adjusted_stat >= 1000) { \
        adjusted_stat = 999; \
    } \
    func_00151318(x + 0x18, y + (y_offset), adjusted_stat, -3); \
}
#define DRAW_EDGE(x, y, right, bottom, texture_s) { \
    OVL16_GFX(0xE7000000, 0); \
    OVL16_RECT(x, y, right, bottom, texture_s, 0, 1024, 1024); \
    OVL16_GFX(0xE7000000, 0); \
}

void func_001539B0(void) {
    Ovl16Gfx *g = gTitleCardDisplayListCursor++;
    g->command = 0xDE000000;
    g->argument = (u32)D_80213648;
    func_001520E0(D_802102B8, D_801F0B90 + 0x948, 0x40, 0x40, 2);
}

void func_00153A14(s32 p, s32 b, u16 c, u16 d) {
    func_00151F40(p, b, 2);
    D_802001A8(p + 0x14, b, c, -3);
    func_00151F40(p + 0x2A, b, 7);
    D_802001A8(p + 0x32, b, d, -3);
}

void func_00153A98(s32 p, s32 b) {
    func_00151F40(p, b, 2);
    func_00151F40(p + 0x2A, b, 7);
}

void func_00153ADC(s32 x, s32 y, s32 k) {
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)(D_80213648); };
    func_001520E0(D_801F36C0 + ((k << 5) + 0x1E0), D_801F0B90 + 0x1868, 16, 80, 2);
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 15) << 2)) > (0) ? ((s16)((x + 15) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 15) << 2)) > (0) ? ((s16)((y + 15) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((k << 9) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
}

void func_00153CE0(s32 a, s32 b, u8 k) {
    if (k == 0) {
        return;
    }
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->argument = (unsigned int)((2 << 14)); };
    if (k == 1) {
        { { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(D_801F36C0 + 0x40); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->argument = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; } };
    } else {
        { { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(D_801F36C0 + 0x60); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->argument = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; } };
    }
    { { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(D_801F0B90 + ((k << 7) + 0x450)); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->argument = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((16) * (16) + 3) >> 2) - 1) < (2047) ? ((((16) * (16) + 3) >> 2) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((16) / 16)) ? (1) : (((16) / 16))) - 1) / ((1) > (((16) / 16)) ? (1) : (((16) / 16))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(((((16) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((16) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((16) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
    func_00151F40(a, b, 0xD);
}

void func_00153F80(s32 x, s32 y, u8 v) {
    u16 k = v / 14.285714f;
    if (k > 6) {
        k = 6;
    }
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)(D_80213648); };
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xE3000C00;
        _g->argument = 0;
    }
    func_001520E0(D_80210AD0, D_80214E80 + (k << 8), 32, 16, 2);
    func_00151F40(x, y, 9);
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xD7000000;
        _g->argument = 0x80008000;
    }
}

void func_001540C4(s32 p, s32 b, u8 pct) {
    u16 v = pct / 14.285714f;
    if (v > 6) {
        v = 6;
    }
    /* Centering x offset is 12 - 2*v. KMC reassociates subtraction;
       its equivalent two-complement form preserves the original code. */
    switch (v) {
        case 0:
        case 1:
            func_00151F40(p + (~(v * 2 - 12) + 1), b + 8, 10);
            break;
        case 5:
        case 6:
            func_00151F40(p + (~(v * 2 - 12) + 1), b + 8, 12);
            break;
        default:
            func_00151F40(p + (~(v * 2 - 12) + 1), b + 8, 11);
            break;
    }
}

static __inline__ s16 EquipmentStatBonus(u8 record_pool, s32 member_index, u8 bonus_index)
{
    u8 primary_class;
    u8 secondary_class;
    s16 equipment_bonus = 0;
    s32 equipment_slot;

    func_00152C6C(record_pool, member_index, &primary_class, &secondary_class);
    for (equipment_slot = 1; equipment_slot < 5; equipment_slot++) {
        equipment_bonus += (s8)D_80213054[bonus_index](func_00152CD8(record_pool, member_index, equipment_slot));
    }
    return equipment_bonus;
}

/* Draw the equipment-adjusted character stats in the detail panel. */
void func_001541C0(s32 x, s32 y, u8 record_pool, s32 member_index)
{
    s32 image_mode = 2;
    CombatDrawCommand *setup_command;
    u8 raw_index = member_index;

    func_001520E0(D_801F36C0 + 0x3A0, D_801F0B90 + 0x2F48, 0x20, 0x30, image_mode);
    func_00151F40(x, y - 1, 0xE);
    setup_command = D_800E9BA0++;
    setup_command->first = 0xDE000000;
    setup_command->second = (u32)D_80213648;
    func_001520E0(D_80210258, D_801F0B90 + 0x948, 0x40, 0x40, image_mode);

    if (raw_index != 0xFF) {
        s32 bounded_index = member_index & -(raw_index < 100U);
        CharacterRecord *record;

        if (record_pool == 0) {
            record = &g_player_character_records[(u8)bounded_index].record;
        } else {
            record = &g_scenario_character_records[(u8)bounded_index];
        }
        DRAW_EQUIPPED_STAT(strength, 0, 0)
        DRAW_EQUIPPED_STAT(vitality, 1, 8)
        DRAW_EQUIPPED_STAT(intelligence, 2, 0x10)
        DRAW_EQUIPPED_STAT(mentality, 3, 0x18)
        DRAW_EQUIPPED_STAT(agility, 4, 0x20)
        DRAW_EQUIPPED_STAT(dexterity, 5, 0x28)
    }
}

void func_00154694(s32 a, s32 b, u8 c) {
    if (c == 3) {
        func_00151F40(a, b, 0x11);
    } else {
        func_00151F40(a, b, 0x10);
    }
}

void func_001546C8(s32 left, s32 top, s32 right, s32 bottom)
{
    OVL16_GFX(0xE7000000, 0);
    func_001520E0(D_801F36C0, D_801F0B90, 16, 8, 7);
    DRAW_EDGE(left, top, right - 8, top + 8, 256);
    DRAW_EDGE(left, top, left + 8, bottom, 256);
    DRAW_EDGE(right - 8, top, right, bottom, 0);
    OVL16_GFX(0xFD500000, (u32)(D_801F0B90 + 64));
    OVL16_GFX(0xF5500000, 0x0708C240);
    OVL16_GFX(0xE6000000, 0);
    OVL16_GFX(0xF3000000, 0x0701F800);
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xF5400200, 0x8C240);
    OVL16_GFX(0xF2000000, 0x3C01C);
    DRAW_EDGE(left, bottom - 8, right, bottom, 256);
    DRAW_EDGE(right - 8, bottom - 8, right, bottom, 0);
}

void func_00154F0C(s32 x, s32 y, s32 n) {
    s32 d = n % 9;
    if (d != 0) {
        d--;
    }
    func_00151F40(x, y + 3, 0x46);
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 13) << 2)) > (0) ? ((s16)((x + 13) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 9) << 2)) > (0) ? ((s16)((y + 9) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 7) << 2)) > (0) ? ((s16)((x + 7) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)(((d * 7 << 5) - (((s16)((x + 7) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((x + 7) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((x + 7) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((x + 7) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((x + 7) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((((n == 0 ? 0x340 : 0) | 0x200) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Ovl16Gfx *_g = gTitleCardDisplayListCursor++; _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
}

void func_00155114(s32 a, s32 b) {
    Ovl16Gfx *g;
    g = gTitleCardDisplayListCursor++;
    g->command = 0xE7000000;
    g->argument = 0;
    g = gTitleCardDisplayListCursor++;
    g->command = 0xD7000002;
    g->argument = 0x80008000;
    func_001520E0(D_801F36C0 + 0x2E0, D_801F0B90 + 0x27A8, 16, 8, 2);
    func_00151F40(a, b, 0x47);
}

void func_001551C0(s32 a) {
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xFA000000;
        _g->argument = a | 0xFFFFFF00;
    }
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xE3000C00;
        _g->argument = 0;
    }
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xE3001201;
        _g->argument = 0;
    }
    if (a == 0xFF) {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xE200001C;
        _g->argument = 0x0F0A7008;
    } else {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xE200001C;
        _g->argument = 0x00504240;
    }
    {
        Ovl16Gfx *_g = gTitleCardDisplayListCursor++;
        _g->command = 0xFC119623;
        _g->argument = 0xFF2FFFFF;
    }
}
