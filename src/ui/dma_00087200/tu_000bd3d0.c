#include "game/character_equipment.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"

enum {
    EQUIPMENT_STRENGTH_ADJUSTMENT = 0,
    EQUIPMENT_VITALITY_ADJUSTMENT = 1,
    EQUIPMENT_INTELLIGENCE_ADJUSTMENT = 2,
    EQUIPMENT_MENTALITY_ADJUSTMENT = 3,
    EQUIPMENT_DEXTERITY_ADJUSTMENT = 5,
    EQUIPMENT_CLASS_ADJUSTMENT = 0
};

typedef float f32;

typedef struct PreviewStatMultipliers {
    f32 values[3];
} PreviewStatMultipliers;

/* The first two entries of this data owner are three-float preview multiplier sets. */
extern PreviewStatMultipliers data_000dc600[];

u8 D_8016D2FC(s32 primary_class_id, s32 secondary_class_id);
u8 D_8016D350(s32 primary_class_id, s32 secondary_class_id);
u8 D_8016D3A4(s32 primary_class_id, s32 secondary_class_id);
u8 D_8016D3F8(s32 primary_class_id, s32 secondary_class_id);

/* Write the primary and secondary class IDs from a character table. */
void func_000bd3d0(s32 table_mode, s32 character_index, u8 *primary_class_id,
                   u8 *secondary_class_id)
{
    /* A writable record preserves the load order if an output aliases it. */
    CharacterRecord *character;
    s32 index_mask;
    s32 checked_index;

    index_mask = -((u8)character_index < CHARACTER_TABLE_CAPACITY);
    table_mode &= 0xFF;
    checked_index = character_index & index_mask;
    if (table_mode == 0) {
        character = &g_player_character_records[(u8)checked_index].record;
    } else {
        character = &g_scenario_character_records[(u8)checked_index];
    }

    *primary_class_id = character->primary_class_id;
    *secondary_class_id = character->secondary_class_id;
}

/* Read one of the character's six core stats. */
u16 func_000bd43c(s32 table_mode, s32 character_index, s32 stat_index)
{
    u16 stat = 0;
    const CharacterRecord *character;
    s32 index_mask;
    s32 checked_index;

    index_mask = -((u8)character_index < CHARACTER_TABLE_CAPACITY);
    table_mode &= 0xFF;
    checked_index = character_index & index_mask;
    if (table_mode == 0) {
        character = &g_player_character_records[(u8)checked_index].record;
    } else {
        character = &g_scenario_character_records[(u8)checked_index];
    }

    switch ((u8)stat_index) {
    case 0:
        stat = character->strength;
        break;
    case 1:
        stat = character->vitality;
        break;
    case 2:
        stat = character->intelligence;
        break;
    case 3:
        stat = character->mentality;
        break;
    case 4:
        stat = character->agility;
        break;
    case 5:
        stat = character->dexterity;
        break;
    }
    return stat;
}

/* Sum the selected stat adjustment from a character's four class equipment slots. */
s16 army_org_sum_class_equipment_stat_bonus(s32 table_mode, s32 character_index, s32 stat_index)
{
    s32 total = 0;
    s32 slot = 1;
    s32 army_offset;
    s32 scenario_offset;
    EquipmentStatAdjustment stat_adjustment;
    const EquipmentStatAdjustment *adjustment_base;
    const EquipmentStatAdjustment *adjustment_table;
    s32 selected_mode;
    u32 equipment_selector_base;

    selected_mode = table_mode & 0xFF;
    character_index &= 0xFF;
    army_offset = character_index * sizeof(CharacterRecord56);
    scenario_offset = character_index * sizeof(CharacterRecord);
    equipment_selector_base = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);
    stat_index &= 0xFF;
    adjustment_base = table_000dbcd0.stat;
    adjustment_table = &adjustment_base[stat_index];

    do {
        const CharacterRecord *character;
        /* Reuse the table-base temporary for the equipment lookup result. */
        u32 lookup_word;
        u8 callback_slot = slot;

        if (selected_mode == 0) {
            lookup_word = (u32)g_player_character_records;
            character = (const CharacterRecord *)(army_offset + lookup_word);
        } else {
            lookup_word = (u32)g_scenario_character_records;
            character = (const CharacterRecord *)(scenario_offset + lookup_word);
        }

        if (callback_slot == 0) {
            lookup_word = 0;
        } else {
            lookup_word = (*(EquipmentSelector *)(equipment_selector_base
                + callback_slot * sizeof(EquipmentSelector)))(
                character->primary_class_id, character->secondary_class_id);
        }
        slot++;
        if ((u16)lookup_word != 0) {
            stat_adjustment = *adjustment_table;
            total += stat_adjustment((u16)lookup_word);
        }
    } while (slot < 5);

    return (s16)total;
}

/* Sum equipment stat adjustments for the current equipment preview. */
s16 army_org_sum_preview_stat_bonus(s32 table_mode, s32 character_index, s32 stat_index)
{
    s32 total = 0;
    s32 slot;
    u8 original_index = character_index;
    CharacterRecord *checked_character;
    u8 primary_value;
    volatile u8 class_ids[2];
    volatile u8 *primary_class_out;
    s32 selected_mode;
    s32 adjustment_index;
    s32 army_offset;
    s32 scenario_offset;
    u32 army_base;
    u32 equipment_selector_base;
    const EquipmentStatAdjustment *adjustment_base;
    const EquipmentStatAdjustment *adjustment_table;

    /* Keep the checked index and then its record address in the same temporary for KMC. */
    character_index &= -(original_index < CHARACTER_TABLE_CAPACITY);
    /* Retail writes both class bytes to the stack, even though this sum does not read them. */
    primary_class_out = &class_ids[0];
    if ((u8)table_mode == 0) {
        character_index = (s32)&g_player_character_records[(u8)character_index].record;
    } else {
        character_index = (s32)&g_scenario_character_records[(u8)character_index];
    }

    checked_character = (CharacterRecord *)character_index;
    slot = 1;
    selected_mode = table_mode & 0xFF;
    army_offset = original_index * sizeof(CharacterRecord56);
    army_base = (u32)g_player_character_records;
    primary_value = checked_character->primary_class_id;
    scenario_offset = original_index * sizeof(CharacterRecord);
    equipment_selector_base = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);
    adjustment_index = stat_index & 0xFF;
    adjustment_base = table_000dbcd0.stat;
    adjustment_table = &adjustment_base[adjustment_index];
    *primary_class_out = primary_value;
    class_ids[1] = checked_character->secondary_class_id;

    do {
        u32 equipment_id;
        s32 slot_word = slot;
        u8 *preview_state;
        u16 preview_flags;
        u32 adjustment_argument;
        u32 class_equipment;
        s16 stored_equipment;

        equipment_id = get_slot_equipment(selected_mode, army_offset, scenario_offset,
            army_base, equipment_selector_base, slot_word);

        /* Keep the stored halfword separate from the word passed through preview selection. */
        stored_equipment = (s16)equipment_id;
        preview_state = g_army_org_workspace;
        preview_flags = *(u16 *)(preview_state + PREVIEW_FLAGS_OFFSET);
        adjustment_argument = (u16)stored_equipment;
        if (preview_flags & PREVIEW_FLAG_INVENTORY) {
            if (stored_equipment == 0) {
                goto empty_preview_slot;
            }
            if (slot == *(u16 *)(preview_state + PREVIEW_EQUIPMENT_SLOT_OFFSET)) {
                s16 selection_index = *(s16 *)(preview_state + PREVIEW_SELECTION_INDEX_OFFSET);
                u16 inventory_index = ((u16 *)(preview_state + PREVIEW_INVENTORY_INDICES_OFFSET))[selection_index];

                adjustment_argument = g_equipment_inventory[inventory_index].equipment_id;
            }
        } else {
            if (preview_flags & PREVIEW_FLAG_CLASS_EQUIPMENT) {
                /* Preserve the full callback result until the final halfword conversion. */
                class_equipment = get_default_equipment(selected_mode, army_offset,
                    scenario_offset, army_base, equipment_selector_base, slot);
                adjustment_argument = class_equipment;
            }
        }

        slot++;
        if ((u16)adjustment_argument != 0) {
            total += (*adjustment_table)((u16)adjustment_argument);
        }
        goto check_next_slot;

    /* Keep this increment on the taken edge of the empty-slot branch. */
    empty_preview_slot:
        slot++;
    check_next_slot:
        ;
    } while (slot < 5);

    return (s16)total;
}

/* Sum the alternate equipment stat adjustment for every preview slot. */
s16 army_org_sum_preview_resistance_bonus(s32 table_mode, s32 character_index, s32 stat_index)
{
    s32 total = 0;
    s32 updated_total;
    s32 slot;
    u8 original_index = character_index;
    CharacterRecord *checked_character;
    u8 primary_value;
    volatile u8 class_ids[2];
    volatile u8 *primary_class_out;
    s32 selected_mode;
    s32 adjustment_index;
    s32 army_offset;
    s32 scenario_offset;
    u32 army_base;
    u32 equipment_selector_base;
    const AlternateEquipmentStatAdjustment *adjustment_base;
    const AlternateEquipmentStatAdjustment *adjustment_table;

    /* Keep the checked index and then its record address in the same temporary for KMC. */
    character_index &= -(original_index < CHARACTER_TABLE_CAPACITY);
    /* Retail writes both class bytes to the stack, even though this sum does not read them. */
    primary_class_out = &class_ids[0];
    if ((u8)table_mode == 0) {
        character_index = (s32)&g_player_character_records[(u8)character_index].record;
    } else {
        character_index = (s32)&g_scenario_character_records[(u8)character_index];
    }

    checked_character = (CharacterRecord *)character_index;
    slot = 1;
    selected_mode = table_mode & 0xFF;
    army_offset = original_index * sizeof(CharacterRecord56);
    army_base = (u32)g_player_character_records;
    primary_value = checked_character->primary_class_id;
    scenario_offset = original_index * sizeof(CharacterRecord);
    equipment_selector_base = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);
    adjustment_index = stat_index & 0xFF;
    adjustment_base = table_000dbcd0.alternate;
    adjustment_table = &adjustment_base[adjustment_index];
    *primary_class_out = primary_value;
    class_ids[1] = checked_character->secondary_class_id;

    do {
        u32 equipment_id;
        s32 slot_word = slot;
        u8 *preview_state;
        u16 preview_flags;
        u32 adjustment_argument;
        u32 class_equipment;
        s16 stored_equipment;

        equipment_id = get_slot_equipment(selected_mode, army_offset, scenario_offset,
            army_base, equipment_selector_base, slot_word);

        /* Keep the stored halfword separate from the word passed through preview selection. */
        stored_equipment = (s16)equipment_id;
        preview_state = g_army_org_workspace;
        preview_flags = *(u16 *)(preview_state + PREVIEW_FLAGS_OFFSET);
        adjustment_argument = (u16)stored_equipment;
        if (preview_flags & PREVIEW_FLAG_INVENTORY) {
            if (stored_equipment != 0 && slot == *(u16 *)(preview_state + PREVIEW_EQUIPMENT_SLOT_OFFSET)) {
                s16 selection_index = *(s16 *)(preview_state + PREVIEW_SELECTION_INDEX_OFFSET);
                u16 inventory_index = ((u16 *)(preview_state + PREVIEW_INVENTORY_INDICES_OFFSET))[selection_index];

                adjustment_argument = g_equipment_inventory[inventory_index].equipment_id;
            }
        } else {
            if (preview_flags & PREVIEW_FLAG_CLASS_EQUIPMENT) {
                /* Preserve the full callback result until the final halfword conversion. */
                class_equipment = get_default_equipment(selected_mode, army_offset,
                    scenario_offset, army_base, equipment_selector_base, slot);
                adjustment_argument = class_equipment;
            }
        }

        /* Keep the new sum available to the return path while the latch updates total. */
        updated_total = total
            + (*adjustment_table)((u16)adjustment_argument);
        slot++;
        total = updated_total;
    } while (slot < 5);

    return (s16)updated_total;
}

/* Calculate the preview value from dexterity, vitality and equipment adjustments. */
u16 func_000bdb74(u8 table_mode, u8 character_index, u8 multiplier_index)
{
    PreviewStatMultipliers multipliers = data_000dc600[0];
    CharacterRecord *character;
    u8 selected_mode;
    u8 selected_index;
    u8 primary_class_id;
    u8 secondary_class_id;
    f32 dexterity;
    f32 vitality;
    f32 equipment_adjustment;
    u16 unscaled;

    character_index = character_index < CHARACTER_TABLE_CAPACITY ? character_index : 0;
    if ((u8)table_mode == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    selected_mode = table_mode;
    selected_index = character_index;
    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    dexterity = character->dexterity;
    vitality = character->vitality + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_DEXTERITY_ADJUSTMENT);
    equipment_adjustment = army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_STRENGTH_ADJUSTMENT);
    unscaled = (D_8016D2FC(primary_class_id, secondary_class_id) + equipment_adjustment)
        / 20.0f * (dexterity + 50.0f) / 50.0f * (vitality + 100.0f) / 100.0f;
    return unscaled * multipliers.values[(u8)multiplier_index];
}

/* Calculate the preview value from strength, dexterity and equipment adjustments. */
u16 func_000bddcc(u8 table_mode, u8 character_index, u8 multiplier_index)
{
    PreviewStatMultipliers multipliers = data_000dc600[0];
    CharacterRecord *character;
    u8 selected_mode;
    u8 selected_index;
    u8 primary_class_id;
    u8 secondary_class_id;
    f32 strength;
    f32 dexterity;
    f32 equipment_adjustment;
    u16 unscaled;

    character_index = character_index < CHARACTER_TABLE_CAPACITY ? character_index : 0;
    if ((u8)table_mode == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    selected_mode = table_mode;
    selected_index = character_index;
    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    strength = character->strength;
    dexterity = character->dexterity + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_DEXTERITY_ADJUSTMENT);
    equipment_adjustment = army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_STRENGTH_ADJUSTMENT);
    unscaled = (D_8016D2FC(primary_class_id, secondary_class_id) + equipment_adjustment)
        / 20.0f * (strength + 50.0f) / 50.0f * (dexterity + 100.0f) / 100.0f;
    return unscaled * multipliers.values[(u8)multiplier_index];
}

/* Calculate the preview value from intelligence, mentality and equipment adjustments. */
u16 func_000be024(u8 table_mode, u8 character_index, u8 multiplier_index)
{
    PreviewStatMultipliers multipliers = data_000dc600[1];
    CharacterRecord *character;
    u8 selected_mode;
    u8 selected_index;
    u8 primary_class_id;
    u8 secondary_class_id;
    f32 intelligence;
    f32 mentality;
    f32 equipment_adjustment;
    u16 unscaled;

    character_index = character_index < CHARACTER_TABLE_CAPACITY ? character_index : 0;
    if ((u8)table_mode == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    selected_mode = table_mode;
    selected_index = character_index;
    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    intelligence = character->intelligence;
    mentality = character->mentality + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_MENTALITY_ADJUSTMENT);
    equipment_adjustment = army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_INTELLIGENCE_ADJUSTMENT);
    unscaled = (D_8016D350(primary_class_id, secondary_class_id) + equipment_adjustment)
        / 20.0f * (intelligence + 50.0f) / 50.0f * (mentality + 100.0f) / 100.0f;
    return unscaled * multipliers.values[(u8)multiplier_index];
}

/* Calculate the strength and vitality preview with the class and equipment modifier. */
u16 func_000be27c(u8 table_mode, u8 character_index)
{
    CharacterRecord *character;
    u8 selected_mode;
    u8 selected_index;
    u8 primary_class_id;
    u8 secondary_class_id;
    f32 vitality;
    f32 strength;
    f32 class_coefficient;
    s16 equipment_adjustment;
    f32 preview_value;
    f32 class_adjustment;

    character_index = character_index < CHARACTER_TABLE_CAPACITY ? character_index : 0;
    if ((u8)table_mode == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    selected_mode = table_mode;
    selected_index = character_index;
    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    vitality = character->vitality + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_VITALITY_ADJUSTMENT);
    strength = character->strength + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_STRENGTH_ADJUSTMENT);
    class_coefficient = D_8016D3A4(primary_class_id, secondary_class_id);
    equipment_adjustment = army_org_sum_preview_resistance_bonus(
        selected_mode, selected_index, EQUIPMENT_CLASS_ADJUSTMENT);

    preview_value = class_coefficient / 20.0f
        * (vitality + 25.0f) / 25.0f * (strength + 100.0f) / 100.0f;
    class_adjustment = g_class_records[character->secondary_class_id].physical_resistance
        + equipment_adjustment;
    return preview_value * (class_adjustment + 50.0f) / 75.0f;
}

/* Calculate the intelligence and mentality preview with the class and equipment modifier. */
u16 func_000be494(u8 table_mode, u8 character_index)
{
    CharacterRecord *character;
    u8 selected_mode;
    u8 selected_index;
    u8 primary_class_id;
    u8 secondary_class_id;
    f32 mentality;
    f32 intelligence;
    f32 class_coefficient;
    s16 equipment_adjustment;
    f32 preview_value;
    f32 class_adjustment;

    character_index = character_index < CHARACTER_TABLE_CAPACITY ? character_index : 0;
    if ((u8)table_mode == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    selected_mode = table_mode;
    selected_index = character_index;
    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;
    mentality = character->mentality + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_MENTALITY_ADJUSTMENT);
    intelligence = character->intelligence + army_org_sum_preview_stat_bonus(
        selected_mode, selected_index, EQUIPMENT_INTELLIGENCE_ADJUSTMENT);
    class_coefficient = D_8016D3F8(primary_class_id, secondary_class_id);
    equipment_adjustment = army_org_sum_preview_resistance_bonus(
        selected_mode, selected_index, EQUIPMENT_CLASS_ADJUSTMENT);

    preview_value = class_coefficient / 20.0f
        * (mentality + 25.0f) / 25.0f * (intelligence + 100.0f) / 100.0f;
    class_adjustment = g_class_records[character->secondary_class_id].physical_resistance
        + equipment_adjustment;
    return preview_value * (class_adjustment + 50.0f) / 75.0f;
}

static inline s32 count_roster_equipment(u16 equipment, u16 count, s32 member_index, u32 address)
{
    CharacterRecord56 *record;
    u32 held;
    s32 slot;
    u32 players;

    /* Reuse the incoming address for the selector table after saving the roster base. */
    players = address;
    address = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);
    record = (CharacterRecord56 *)players + member_index;
    while (member_index < PLAYER_CHARACTER_TABLE_COUNT) {
        if (record->record.secondary_class_id) {
            for (slot = 1; slot <= 4; slot++) {
                u8 slot_number = slot;
                const CharacterRecord *character =
                    (const CharacterRecord *)((u8)member_index * sizeof(CharacterRecord56) + players);
                s32 primary = character->primary_class_id,
                    secondary = character->secondary_class_id;
                u32 equipment_id, lookup;
                switch (slot_number) {
                case 1:
                    equipment_id = character->equipment_slot_0;
                    break;
                case 2:
                    equipment_id = character->equipment_slot_1;
                    break;
                case 3:
                    equipment_id = character->equipment_slot_2;
                    break;
                default:
                    equipment_id = character->equipment_slot_3;
                    break;
                }
                if ((u16)equipment_id == 0) {
                    lookup = slot_number;
                    if ((lookup != 0) & (lookup < 5)) {
                        equipment_id = (*(EquipmentSelector *)(address +
                                                               lookup * sizeof(EquipmentSelector)))(
                            (u8)primary, (u8)secondary);
                    }
                }
                held = (u16)equipment_id;
                if (held == equipment) {
                    count++;
                }
            }
        }
        member_index++;
        record++;
    }
    return count;
}

s32 func_000be6ac(u16 equipment)
{
    return count_roster_equipment(equipment, 0, 1, (u32)g_player_character_records);
}
