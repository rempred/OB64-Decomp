#include "game/character_record.h"
#include "game/equipment_data.h"
#include "game/indexed_record_lookup.h"

#define PLAYER_CHARACTER_RECORDS ((CharacterRecord56 *)0x80193BC0U)

/* g_player_character_records[1].record.strength */
extern u16 D_80193C14;
/* g_player_character_records[1].record.vitality */
extern u16 D_80193C16;
/* g_player_character_records[1].record.intelligence */
extern u16 D_80193C18;
/* g_player_character_records[1].record.mentality */
extern u16 D_80193C1A;
/* g_player_character_records[1].record.agility */
extern u16 D_80193C1C;
/* g_player_character_records[1].record.dexterity */
extern u16 D_80193C1E;
/* This established symbol avoids the extra frame produced for a numeric base. */
extern unsigned char D_8018C410[][32];

s8 *item_get_name(s32 item_id)
{
    return ITEM_TABLE[(u16)item_id].name;
}

unsigned char func_00045400(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) * 0xC) + 0x80190000)) + (-0x1930)));
}

unsigned char func_00045420(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) * 0xC) + 0x80190000)) + (-0x192F)));
}

unsigned char func_00045440(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) * 0xC) + 0x80190000)) + (-0x192C)));
}

unsigned char func_00045460(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) * 0xC) + 0x80190000)) + (-0x192B)));
}

int equipment_get_inflict_flags(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BD9)));
}

unsigned char equipment_get_protect_flags(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BD8)));
}

s8 *equipment_get_name(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].name;
}

u8 equipment_get_category(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].category;
}

s32 equipment_get_element(s32 equipment_id)
{
    u8 element;

    element = EQUIPMENT_TABLE[(u16)equipment_id].element;
    if (element == 0x10) {
        element = PLAYER_CHARACTER_RECORDS[1].record.element;
    }
    return element;
}

unsigned char equipment_get_rank(int arg0)
{
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BEE)));
}

u16 equipment_get_price(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].price;
}

s8 equipment_get_luck_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].luck;
}

s8 equipment_get_strength_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C14 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].strength;
    }
    return bonus;
}

s8 equipment_get_vitality_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C16 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].vitality;
    }
    return bonus;
}

s8 equipment_get_intelligence_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C18 / 20;
    } else {
        bonus = g_equipment_table[equipment_id].intelligence;
    }
    return bonus;
}

s8 equipment_get_mentality_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1A / 20;
    } else {
        bonus = g_equipment_table[equipment_id].mentality;
    }
    return bonus;
}

s8 equipment_get_agility_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1C / 20;
    } else {
        bonus = g_equipment_table[equipment_id].agility;
    }
    return bonus;
}

s8 equipment_get_dexterity_bonus(u16 equipment_id)
{
    u8 bonus;

    if (equipment_id == 132) {
        bonus = D_80193C1E / 20;
    } else {
        bonus = g_equipment_table[equipment_id].dexterity;
    }
    return bonus;
}

s8 equipment_get_physical_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].physical_resist;
}

s8 equipment_get_air_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].air_resist;
}

s8 equipment_get_fire_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].fire_resist;
}

s8 equipment_get_earth_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].earth_resist;
}

s8 equipment_get_water_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].water_resist;
}

s8 equipment_get_virtue_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].virtue_resist;
}

s8 equipment_get_bane_resistance_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].bane_resist;
}

/* Extract the equipped item's max HP and strength growth bonus. */
u32 equipment_get_hp_growth_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].growth[0] >> 6;
}

int func_00045800(int arg0)
{
    return ((unsigned char) (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BDC))) >> 4) & 3;
}

/* Extract the equipped item's intelligence growth bonus. */
s32 equipment_get_intelligence_growth_bonus(s32 equipment_id)
{
    return (EQUIPMENT_TABLE[(u16)equipment_id].growth[0] >> 2) & 3;
}

/* Extract the equipped item's agility growth bonus. */
s32 equipment_get_agility_growth_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].growth[0] & 3;
}

/* Extract the equipped item's dexterity growth bonus. */
u32 equipment_get_dexterity_growth_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].growth[1] >> 6;
}

/* Extract the equipped item's vitality growth bonus. */
s32 equipment_get_vitality_growth_bonus(s32 equipment_id)
{
    return (EQUIPMENT_TABLE[(u16)equipment_id].growth[1] >> 4) & 3;
}

/* Extract the equipped item's mentality growth bonus. */
s32 equipment_get_mentality_growth_bonus(s32 equipment_id)
{
    return (EQUIPMENT_TABLE[(u16)equipment_id].growth[1] >> 2) & 3;
}

/* Extract the equipped item's luck growth bonus. */
s32 equipment_get_luck_growth_bonus(s32 equipment_id)
{
    return EQUIPMENT_TABLE[(u16)equipment_id].growth[1] & 3;
}

unsigned int func_000458d4(int arg0)
{
    return (unsigned char) (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BDA))) >> 7;
}

int equipment_is_weapon(int itemId)
{
    int type = ((unsigned char *)0x8018C410)[(itemId & 0xFFFF) * 32];

    /* Separate returns retain KMC's branch chain; a combined boolean is shorter. */
    if (type != 0) {
        if (type < 14) {
            return 1;
        }
        if (type == 24) {
            return 1;
        }
    }
    return 0;
}

/* Retail repeats this test in each slot and makes no classification calls. */
static __inline__ int hasWeaponType(int itemId)
{
    int type = ((unsigned char *)0x8018C410)[(itemId & 0xFFFF) * 32];

    if (type != 0) {
        if (type < 14) {
            return 1;
        }
        if (type == 24) {
            return 1;
        }
    }
    return 0;
}

int equipment_find_weapon(int item0, int item1, int item2, int item3)
{
    if (hasWeaponType(item0)) {
        return item0 & 0xFFFF;
    }
    if (hasWeaponType(item1)) {
        return item1 & 0xFFFF;
    }
    if (hasWeaponType(item2)) {
        return item2 & 0xFFFF;
    }
    if (hasWeaponType(item3)) {
        return item3 & 0xFFFF;
    }
    return 0;
}

int equipment_find_spellbook(unsigned short item0, unsigned short item1,
                  unsigned short item2, unsigned short item3)
{
    if (D_8018C410[item0][0] == 23) {
        return item0;
    }

    if (D_8018C410[item1][0] == 23) {
        return item1;
    }

    if (D_8018C410[item2][0] == 23) {
        return item2;
    }

    return D_8018C410[item3][0] == 23 ? item3 : 0;
}
