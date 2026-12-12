#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"

s32 class_get_row_attack_id(s32, s32, s32);
extern s32 rand(void);

char *attack_get_name(s32 attack_id)
{
    return ATTACK_TABLE[(u8)attack_id].name;
}

s32 attack_get_category(s32 attack_id)
{
    return ATTACK_TABLE[(u8)attack_id].category;
}

u8 attack_get_effective_element(s32 attack_id, s32 slot0, s32 slot1, s32 slot2, u16 slot3)
{
    AttackRecord *attack;
    u16 equipment_id;
    u8 element;

    attack = &ATTACK_TABLE[(u8)attack_id];
    element = attack->element;
    if ((element != 0xFF) & (element != 0x0F)) {
        return element;
    }

    if (attack->category == 3) {
        equipment_id = equipment_find_spellbook((u16)slot0, (u16)slot1,
                                                (u16)slot2, slot3);
    } else {
        equipment_id = equipment_find_weapon((u16)slot0, (u16)slot1,
                                             (u16)slot2, slot3);
    }

    if (equipment_id == 0) {
        return 0;
    }

    return equipment_get_element(equipment_id);
}

u8 attack_resolve_effective_category(u8 *arg0, s32 arg1, s32 arg2, s32 arg3, u8 arg4, u16 arg5, u16 arg6, u16 arg7, u16 arg8)
{
    u8 attack_byte;
    s32 item_id_u16;
    s32 sec_class_0;
    s32 sec_class_2;
    s32 sec_class_3;
    s32 sec_class_1;
    s32 equip3;
    s32 equip2;
    s32 equip1;
    s32 equip0;
    s32 prim_off_2;
    s32 prim_off_3;
    s32 attack_id;
    s32 prim_off_0;
    s32 prim_off_1;
    s32 matched_item;
    s32 attack_delta;
    s32 loaded_0;
    s32 loaded_1;
    s32 loaded_2;
    s32 loaded_3;
    s32 saved_arg1;
    s32 saved_arg2;
    u32 category;
    u32 final_category;
    u8 local_result;
    u8 element;

    local_result = 0;
    saved_arg2 = arg2;
    saved_arg1 = arg1;
    element = arg4;
    if (arg0 != 0) {
        *arg0 = arg3;
    }
    arg1 = (*(u8 *)((s8 *)((((arg3 & 0xFF) * 0x10) + 0x80190000)) + (-0x5580)));
    category = arg1;
    if ((category >= 2U) && (((category == 2) | (category == 5)) == 0)) {
        if (!(arg5 & 0xFFFF)) {
            prim_off_0 = (saved_arg1 & 0xFF) * 0x48;
            sec_class_0 = saved_arg2 & 0xFF;
            if ((*(u8 *)((s8 *)((prim_off_0 + 0x80180000)) + (0x7C59))) == sec_class_0) {
                loaded_0 = (*(u16 *)((s8 *)((prim_off_0 + 0x80180000)) + (0x7C42)));
            } else {
                loaded_0 = (*(u16 *)((s8 *)(((sec_class_0 * 0x48) + 0x80180000)) + (0x7C42)));
            }
            arg5 = loaded_0;
        }
        if ((arg6 & 0xFFFF) == 0) {
            prim_off_1 = (saved_arg1 & 0xFF) * 0x48;
            sec_class_1 = saved_arg2 & 0xFF;
            if ((*(u8 *)((s8 *)((prim_off_1 + 0x80180000)) + (0x7C59))) == sec_class_1) {
                loaded_1 = (*(u16 *)((s8 *)((prim_off_1 + 0x80180000)) + (0x7C44)));
            } else {
                loaded_1 = (*(u16 *)((s8 *)(((sec_class_1 * 0x48) + 0x80180000)) + (0x7C44)));
            }
            arg6 = loaded_1;
        }
        if ((arg7 & 0xFFFF) == 0) {
            prim_off_2 = (saved_arg1 & 0xFF) * 0x48;
            sec_class_2 = saved_arg2 & 0xFF;
            if ((*(u8 *)((s8 *)((prim_off_2 + 0x80180000)) + (0x7C59))) == sec_class_2) {
                loaded_2 = (*(u16 *)((s8 *)((prim_off_2 + 0x80180000)) + (0x7C46)));
            } else {
                loaded_2 = (*(u16 *)((s8 *)(((sec_class_2 * 0x48) + 0x80180000)) + (0x7C46)));
            }
            arg7 = loaded_2;
        }
        if ((arg8 & 0xFFFF) == 0) {
            prim_off_3 = (saved_arg1 & 0xFF) * 0x48;
            sec_class_3 = saved_arg2 & 0xFF;
            if ((*(u8 *)((s8 *)((prim_off_3 + 0x80180000)) + (0x7C59))) == sec_class_3) {
                loaded_3 = (*(u16 *)((s8 *)((prim_off_3 + 0x80180000)) + (0x7C48)));
            } else {
                loaded_3 = (*(u16 *)((s8 *)(((sec_class_3 * 0x48) + 0x80180000)) + (0x7C48)));
            }
            arg8 = loaded_3;
        }
        if ((arg5 & 0xFFFF) == 0xF3) {
            arg5 += element;
        }
        if ((arg6 & 0xFFFF) == 0xF3) {
            arg6 += element;
        }
        if ((arg7 & 0xFFFF) == 0xF3) {
            arg7 += element;
        }
        if ((arg8 & 0xFFFF) == 0xF3) {
            arg8 += element;
        }
        equip0 = arg5 & 0xFFFF;
        equip1 = arg6 & 0xFFFF;
        equip2 = arg7 & 0xFFFF;
        equip3 = arg8 & 0xFFFF;
        matched_item = equipment_find_spellbook(equip0, equip1, equip2, equip3);
        if ((matched_item & 0xFFFF) || (matched_item = equipment_find_weapon(equip0, equip1, equip2, equip3), attack_delta = arg3 - 0x2D, ((matched_item & 0xFFFF) != 0))) {
            local_result = equipment_get_element(matched_item & 0xFFFF);
            attack_delta = arg3 - 0x2D;
        }
        if ((((((u8) attack_delta < 2U) | ((attack_byte = (u8) arg3), (attack_byte == 0x2F))) != 0) || (attack_byte == 0x30)) && (((matched_item & 0xFFFF) == 0) || (((local_result == 0) | ((u8) local_result >= 8U)) != 0))) {
            arg3 = class_get_row_attack_id(saved_arg1 & 0xFF, saved_arg2 & 0xFF, 0);
            if (arg0 != 0) {
                *arg0 = arg3;
            }
            goto compute_category;
        }
        attack_id = arg3 & 0xFF;
        if (local_result == 7) {
            item_id_u16 = matched_item & 0xFFFF;
            if (item_id_u16 == 0xF9) {
                if (arg0 != 0) {
                    *arg0 = 0x63;
                }
                goto block_108;
            }
            if (item_id_u16 == 0xFA) {
                if (arg0 != 0) {
                    *arg0 = 0x64;
                }
                goto block_108;
            }
            if (item_id_u16 == 0xFB) {
                if (arg0 != 0) {
                    *arg0 = 0x65;
                }
                goto block_108;
            }
            if (item_id_u16 == 0xFC) {
                if (arg0 != 0) {
                    *arg0 = 0x66;
                }
                goto block_108;
            }
            return 3U;
        } else {
            switch (attack_id) {
            case 0x2D:
                if (arg0 != 0) {
                    *arg0 = (*(u8 *)((s8 *)((local_result + 0x80190000)) + (-0x4B94)));
                }
                return 3U;
            case 0x2F:
                if (arg0 != 0) {
                    *arg0 = (*(u8 *)((s8 *)((local_result + 0x80190000)) + (-0x4B84)));
                }
                return 3U;
            case 0x2E:
                if (arg0 != 0) {
                    *arg0 = (*(u8 *)((s8 *)((local_result + 0x80190000)) + (-0x4B8C)));
                }
                return 3U;
            case 0x30:
                if (arg0 != 0) {
                    *arg0 = (*(u8 *)((s8 *)((local_result + 0x80190000)) + (-0x4B7C)));
                }
                return 3U;
            case 0x33:
                if (arg0 != 0) {
                    *arg0 = 0x37;
                }
                return 3U;
            case 0x34:
                if (arg0 != 0) {
                    *arg0 = 0x57;
                }
                return 3U;
            case 0x35:
                if (arg0 != 0) {
                    *arg0 = 0x59;
                }
                return 3U;
            case 0x36:
                if (arg0 != 0) {
                    *arg0 = 0x5F;
                }
                return 3U;
            case 0x91:
                goto case_91;
            default:
                goto compute_category;
            }
block_108:
            return 3U;
case_91:
            if (arg0 != 0) {
                *arg0 = (*(u8 *)((s8 *)((local_result + 0x80190000)) + (-0x4B74)));
            }
            return 4U;
        }
    } else {
        return category;
    }

compute_category:
    final_category = arg3 & 0xFF;
    final_category = (*(u8 *)((s8 *)(((final_category * 0x10) + 0x80190000)) + (-0x5580)));
    return final_category;
}

/* Resolve the historical class at the requested level. */
int class_resolve_history_at_level(u8 primary_class_id, u8 secondary_class_id, int level)
{
    int offset;
    u8 threshold;
    u8 selected_class;

    selected_class = primary_class_id;
    if (((CharacterClassRecord *)0x80187C14)[selected_class & 0xFF].related_class_id != (secondary_class_id & 0xFF)) {
        selected_class = secondary_class_id;
    }

    /* Keep the byte offset: direct array indexing makes KMC retain a table
     * base register and changes the retail branch/addressing sequence. */
    offset = (selected_class & 0xFF) * sizeof(CharacterClassRecord);
    threshold = ((CharacterClassRecord *)(offset + 0x80187C14))->first_history_level_cutoff;
    if (threshold != 0xFF && (unsigned int)(level & 0xFF) < threshold) {
        selected_class = ((CharacterClassRecord *)(offset + 0x80187C14))->first_history_class_id;
    } else {
        offset = (selected_class & 0xFF) * sizeof(CharacterClassRecord);
        threshold = ((CharacterClassRecord *)(offset + 0x80187C14))->second_history_level_cutoff;
        if (threshold != 0xFF && (unsigned int)(level & 0xFF) < threshold) {
            selected_class = ((CharacterClassRecord *)(offset + 0x80187C14))->second_history_class_id;
        }
    }

    return selected_class & 0xFF;
}

/* Return the selected slot's equipment, falling back to the class default. */
s32 character_get_slot_equipment(CharacterRecord *character, s32 equipment_slot)
{
    s32 slot;
    s32 equipment_id;
    u16 equipped_id;

    slot = equipment_slot & 0xFF;
    equipment_id = 0;
    switch (slot) {
    case 0:
        equipment_id = character->equipment_slot_0;
        break;
    case 1:
        equipment_id = character->equipment_slot_1;
        break;
    case 2:
        equipment_id = character->equipment_slot_2;
        break;
    case 3:
        equipment_id = character->equipment_slot_3;
        break;
    }

    equipped_id = equipment_id & 0xFFFF;
    if (equipped_id == 0) {
        equipment_id = g_class_default_equipment_getters[equipment_slot & 0xFF](
            character->primary_class_id, character->secondary_class_id);
    }
    return equipment_id & 0xFFFF;
}

static inline s32 roll_two_parity_bonuses(void)
{
    s32 first_roll = rand();
    s32 second_roll = rand();

    return (first_roll % 2) + (second_roll % 2);
}

static inline s32 roll_stat_growth_bonus(u8 class_id)
{
    return (class_id == 1) ? 1 : roll_two_parity_bonuses();
}

static inline u16 add_stat_capped(u16 current, u16 gain, s32 exclusive_limit)
{
    u16 result;

    if (current + gain < exclusive_limit) {
        result = current + gain;
    } else {
        result = exclusive_limit - 1;
    }
    return result;
}

/* Apply one level of class and equipment growth to a character below level 99. */
void character_apply_level_up(CharacterRecord *character)
{
    s16 luck_delta;
    s32 growth_class_id;
    s32 current_level;
    u8 growth_class_byte;
    CharacterClassRecord *growth_class;
    s32 growth_roll;
    u16 max_hp_gain;
    u16 strength_gain;
    u16 vitality_gain;
    u16 intelligence_gain;
    u16 mentality_gain;
    u16 agility_gain;
    u16 dexterity_gain;
    u16 new_luck;
    s32 slot_index;

    growth_class_id = character->secondary_class_id;
    current_level = character->level;
    if (current_level < 99U) {
        character->level = current_level + 1;
        growth_class_byte = growth_class_id;
        growth_class = &g_class_records[growth_class_byte];

        /* Soldiers get a fixed +1. Other classes roll twice for each of the seven gains. */
        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        max_hp_gain = growth_class->max_hp_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        strength_gain = growth_class->strength_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        vitality_gain = growth_class->vitality_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        intelligence_gain = growth_class->intelligence_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        mentality_gain = growth_class->mentality_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        agility_gain = growth_class->agility_growth + growth_roll;

        growth_roll = roll_stat_growth_bonus(growth_class_byte);
        dexterity_gain = growth_class->dexterity_growth + growth_roll;

        luck_delta = 0;

        /* An empty equipment slot uses its class default when one is available. */
        for (slot_index = 0; slot_index < 4; slot_index++) {
            u8 slot = slot_index;
            s32 equipped_item_id = 0;
            s32 item_id;

            switch (slot) {
            case 0:
                equipped_item_id = character->equipment_slot_0;
                break;
            case 1:
                equipped_item_id = character->equipment_slot_1;
                break;
            case 2:
                equipped_item_id = character->equipment_slot_2;
                break;
            case 3:
                equipped_item_id = character->equipment_slot_3;
                break;
            }

            if ((u16)equipped_item_id == 0) {
                equipped_item_id = g_class_default_equipment_getters[slot](
                    character->primary_class_id, character->secondary_class_id);
            }
            item_id = (u16)equipped_item_id;
            if (item_id == 0) {
                continue;
            }

            max_hp_gain += (s8)equipment_get_hp_growth_bonus(item_id);
            strength_gain += (s8)equipment_get_hp_growth_bonus(item_id);
            intelligence_gain += (s8)equipment_get_intelligence_growth_bonus(item_id);
            agility_gain += (s8)equipment_get_agility_growth_bonus(item_id);
            dexterity_gain += (s8)equipment_get_dexterity_growth_bonus(item_id);
            vitality_gain += (s8)equipment_get_vitality_growth_bonus(item_id);
            mentality_gain += (s8)equipment_get_mentality_growth_bonus(item_id);
            luck_delta += (s8)equipment_get_luck_growth_bonus(item_id);
        }

        /* Apply the gains after equipment bonuses, capping each stat at 999. */
        character->max_hp = add_stat_capped(character->max_hp, max_hp_gain, 1000);
        character->strength = add_stat_capped(character->strength, strength_gain, 1000);
        character->vitality = add_stat_capped(character->vitality, vitality_gain, 1000);
        character->intelligence = add_stat_capped(character->intelligence, intelligence_gain, 1000);
        character->mentality = add_stat_capped(character->mentality, mentality_gain, 1000);
        character->agility = add_stat_capped(character->agility, agility_gain, 1000);
        character->dexterity = add_stat_capped(character->dexterity, dexterity_gain, 1000);

        /* Only equipment contributes to the luck gain. Clamp the result to 0 through 100. */
        if (character->luck + luck_delta < 0) {
            character->luck = 0;
            return;
        }
        if (character->luck + luck_delta < 101) {
            new_luck = character->luck + luck_delta;
        } else {
            new_luck = 100;
        }
        character->luck = new_luck;
    }
}

/* These inline lookups use the same class fields as the standalone accessors. */
static inline u8 get_class_body_code(u8 primary_class_id, u8 secondary_class_id)
{
    if (g_class_records[primary_class_id].related_class_id == secondary_class_id) {
        return g_class_records[primary_class_id].body_code;
    }
    return g_class_records[secondary_class_id].body_code;
}

static inline u8 get_class_element(u8 primary_class_id, u8 secondary_class_id)
{
    if (g_class_records[primary_class_id].related_class_id == secondary_class_id) {
        return g_class_records[primary_class_id].element;
    }
    return g_class_records[secondary_class_id].element;
}

static inline u8 get_class_base_alignment(u8 primary_class_id, u8 secondary_class_id)
{
    if (g_class_records[primary_class_id].related_class_id == secondary_class_id) {
        return g_class_records[primary_class_id].base_alignment;
    }
    return g_class_records[secondary_class_id].base_alignment;
}

static inline u8 get_class_base_luck(u8 primary_class_id, u8 secondary_class_id)
{
    if (g_class_records[primary_class_id].related_class_id == secondary_class_id) {
        return g_class_records[primary_class_id].base_luck;
    }
    return g_class_records[secondary_class_id].base_luck;
}

static inline u8 get_growth_class(u8 primary_class_id, u8 secondary_class_id, u8 level)
{
    u8 class_id;

    if (g_class_records[primary_class_id].related_class_id != secondary_class_id) {
        class_id = secondary_class_id;
    } else {
        class_id = primary_class_id;
    }

    if (g_class_records[class_id].first_history_level_cutoff != 0xFF &&
        level < g_class_records[class_id].first_history_level_cutoff) {
        class_id = g_class_records[class_id].first_history_class_id;
    } else if (g_class_records[class_id].second_history_level_cutoff != 0xFF &&
               level < g_class_records[class_id].second_history_level_cutoff) {
        class_id = g_class_records[class_id].second_history_class_id;
    }

    return class_id;
}

/* Initialize character stats at level one and replay class growth to the requested level. */
void character_init_stats_to_level(CharacterRecord *character, int target_level)
{
    u8 primary_class_id;
    u8 secondary_class_id;
    u8 starting_class_id;
    u8 body_code;
    u8 class_element;
    int level;
    CharacterClassRecord *starting_class;

    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;

    starting_class_id = get_growth_class(primary_class_id, secondary_class_id, 1);

    body_code = get_class_body_code(starting_class_id, starting_class_id);
    if (body_code == 3) {
        character->gender = 0;
    } else if (body_code == 4) {
        character->gender = rand() & 1;
    } else {
        character->gender = body_code;
    }

    /* Seed the level-one stats from the starting class in the character's history. */
    starting_class = &g_class_records[starting_class_id];
    character->max_hp = starting_class->base_max_hp;
    character->strength = starting_class->base_strength;
    character->vitality = starting_class->base_vitality;
    character->intelligence = starting_class->base_intelligence;
    character->mentality = starting_class->base_mentality;
    character->agility = starting_class->base_agility;
    character->dexterity = starting_class->base_dexterity;

    class_element = get_class_element(primary_class_id, secondary_class_id);
    if (class_element == 0xFF) {
        character->element = (rand() % 4) + 1;
    } else {
        character->element = class_element;
    }

    character->alignment = get_class_base_alignment(primary_class_id, secondary_class_id);
    character->level = 1;

    /* Replay each level-up under the historical growth class, then restore the original class IDs. */
    for (level = 1; level < (u8)target_level; level++) {
        u8 growth_class_id = get_growth_class(primary_class_id, secondary_class_id, level);

        character->secondary_class_id = growth_class_id;
        character->primary_class_id = growth_class_id;
        character_apply_level_up(character);
    }

    character->hp = character->max_hp;
    character->primary_class_id = primary_class_id;
    character->secondary_class_id = secondary_class_id;
    character->luck = get_class_base_luck(primary_class_id, secondary_class_id);
}
