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
    OVL16_GFX(0xDE000000, (u32)D_80213648);
    func_001520E0(D_802102B8, D_801F0B90 + 0x948, 0x40, 0x40, 2);
}

void func_00153A14(s32 x, s32 y, u16 first_value, u16 second_value) {
    func_00151F40(x, y, 2);
    D_802001A8(x + 0x14, y, first_value, -3);
    func_00151F40(x + 0x2A, y, 7);
    D_802001A8(x + 0x32, y, second_value, -3);
}

void func_00153A98(s32 x, s32 y) {
    func_00151F40(x, y, 2);
    func_00151F40(x + 0x2A, y, 7);
}

void func_00153ADC(s32 x, s32 y, s32 row) {
    OVL16_GFX(0xDE000000, (u32)D_80213648);
    func_001520E0(D_801F36C0 + ((row << 5) + 0x1E0), D_801F0B90 + 0x1868, 16, 80, 2);
    OVL16_GFX(0xE7000000, 0);
    OVL16_RECT(x, y, x + 15, y + 15, 0, row << 9, 1024, 1024);
    OVL16_GFX(0xE7000000, 0);
}

static inline void load_icon_palette(u8 *palette)
{
    OVL16_GFX(0xFD100000, (u32)palette);
    OVL16_GFX(0xE8000000, 0);
    OVL16_GFX(0xF5000100, 0x07000000);
    OVL16_GFX(0xE6000000, 0);
    OVL16_GFX(0xF0000000, 0x0703C000);
    OVL16_GFX(0xE7000000, 0);
}

void func_00153CE0(s32 x, s32 y, u8 index) {
    if (index == 0) {
        return;
    }
    OVL16_GFX(0xE3001001, 0x8000);
    if (index == 1) {
        load_icon_palette(D_801F36C0 + 0x40);
    } else {
        load_icon_palette(D_801F36C0 + 0x60);
    }
    OVL16_GFX(0xFD500000, (u32)(D_801F0B90 + ((index << 7) + 0x450)));
    OVL16_GFX(0xF5500000, 0x07000000);
    OVL16_GFX(0xE6000000, 0);
    OVL16_GFX(0xF3000000, 0x0703F800);
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xF5400200, 0);
    OVL16_GFX(0xF2000000, 0x0003C03C);
    func_00151F40(x, y, 0xD);
}

void func_00153F80(s32 x, s32 y, u8 value) {
    u16 index = value / 14.285714f;
    if (index > 6) {
        index = 6;
    }
    OVL16_GFX(0xDE000000, (u32)D_80213648);
    OVL16_GFX(0xE3000C00, 0);
    func_001520E0(D_80210AD0, D_80214E80 + (index << 8), 32, 16, 2);
    func_00151F40(x, y, 9);
    OVL16_GFX(0xD7000000, 0x80008000);
}

void func_001540C4(s32 x, s32 y, u8 percent) {
    u16 index = percent / 14.285714f;
    if (index > 6) {
        index = 6;
    }
    /* KMC preserves the centered offset with the two's complement expression. */
    switch (index) {
        case 0:
        case 1:
            func_00151F40(x + (~(index * 2 - 12) + 1), y + 8, 10);
            break;
        case 5:
        case 6:
            func_00151F40(x + (~(index * 2 - 12) + 1), y + 8, 12);
            break;
        default:
            func_00151F40(x + (~(index * 2 - 12) + 1), y + 8, 11);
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

void func_00154694(s32 x, s32 y, u8 mode) {
    if (mode == 3) {
        func_00151F40(x, y, 0x11);
    } else {
        func_00151F40(x, y, 0x10);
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

void func_00154F0C(s32 x, s32 y, s32 value) {
    s32 column = value % 9;
    if (column != 0) {
        column--;
    }
    func_00151F40(x, y + 3, 0x46);
    OVL16_GFX(0xE7000000, 0);
    OVL16_RECT(x + 7, y, x + 13, y + 9, column * 7 << 5, value == 0 ? 0x340 : 0x200, 1024, 1024);
    OVL16_GFX(0xE7000000, 0);
}

void func_00155114(s32 x, s32 y) {
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xD7000002, 0x80008000);
    func_001520E0(D_801F36C0 + 0x2E0, D_801F0B90 + 0x27A8, 16, 8, 2);
    func_00151F40(x, y, 0x47);
}

void func_001551C0(s32 alpha) {
    OVL16_GFX(0xFA000000, alpha | 0xFFFFFF00);
    OVL16_GFX(0xE3000C00, 0);
    OVL16_GFX(0xE3001201, 0);
    if (alpha == 0xFF) {
        OVL16_GFX(0xE200001C, 0x0F0A7008);
    } else {
        OVL16_GFX(0xE200001C, 0x00504240);
    }
    OVL16_GFX(0xFC119623, 0xFF2FFFFF);
}
