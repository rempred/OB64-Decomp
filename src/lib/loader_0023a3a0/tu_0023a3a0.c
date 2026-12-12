#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/boot_archive_record.h"
#include "game/boot_memory_copy.h"
#include "game/character_record.h"
#include "game/class_entry.h"
#include "game/class_field_lookups.h"
#include "game/record_name_selection.h"

/* Points to &g_class_records[0].movement_type (+0x2C view used by the retail compiler). */
extern ClassEntry D_80187C40[];
extern ResourceArchiveTemplate D_801D16B0;
extern u8 D_80193670;
extern u8 D_80193671;
extern u8 D_80193672;
extern u8 D_801936A8;
extern u16 D_80197B60;
extern u8 D_80193BD3[][0x38];
extern u8 D_80195593[];
extern u16 D_80195576;
extern u16 D_801953F2;
extern u8 D_801955A5;
extern u8 D_801936AC;
extern u8 D_801936E0;
extern u8 D_801936A7;

u8 *lib_strcpy(u8 *destination, const u8 *source);
u8 equipment_get_category(s32 equipment_id);
u8 class_get_body_code(s32 primary_class_id, s32 secondary_class_id);
int rand(void);
void *resource_dma_read(void *destination, u32 key);
u32 resource_read_header_size(u32 key);
void *resource_free(void *resource);
void memset_00023780(void *destination, s32 count);
void func_00048294(void);
s32 func_0004813C(s32 value);
void func_000466f4(void);

/* Build a 0x34-byte character from class defaults and optional overrides. */
void character_build_from_class(CharacterRecord *character, u32 class_id, s32 target_level,
                                u32 first_equipment_override, u32 second_equipment_override)
{
    u32 secondary_class_id = D_80187C40[class_id].related_class_19;
    u8 equipment_category;
    u32 body_code;

    if (secondary_class_id == 0) {
        secondary_class_id = class_id;
    }
    lib_strcpy(character->name, class_get_name((u8)class_id, (u8)secondary_class_id));
    character->primary_class_id = class_id;
    character->secondary_class_id = secondary_class_id;
    character->level = target_level;
    character->equipment_slot_0 = class_get_default_equipment_slot_0((u8)class_id, (u8)secondary_class_id);
    character->equipment_slot_1 = class_get_default_equipment_slot_1((u8)class_id, (u8)secondary_class_id);
    character->equipment_slot_2 = class_get_default_equipment_slot_2((u8)class_id, (u8)secondary_class_id);
    character->equipment_slot_3 = class_get_default_equipment_slot_3((u8)class_id, (u8)secondary_class_id);

    if (first_equipment_override != 0) {
        equipment_category = equipment_get_category((u16)first_equipment_override);
        if (equipment_get_category(character->equipment_slot_0) == equipment_category) {
            character->equipment_slot_0 = first_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_1) == equipment_category) {
            character->equipment_slot_1 = first_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_2) == equipment_category) {
            character->equipment_slot_2 = first_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_3) == equipment_category) {
            character->equipment_slot_3 = first_equipment_override;
        }
    }
    if (second_equipment_override != 0) {
        equipment_category = equipment_get_category((u16)second_equipment_override);
        if (equipment_get_category(character->equipment_slot_0) == equipment_category) {
            character->equipment_slot_0 = second_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_1) == equipment_category) {
            character->equipment_slot_1 = second_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_2) == equipment_category) {
            character->equipment_slot_2 = second_equipment_override;
        }
        if (equipment_get_category(character->equipment_slot_3) == equipment_category) {
            character->equipment_slot_3 = second_equipment_override;
        }
    }
    character_init_stats_to_level(character, (u8)target_level);
    character_assign_name(1, character - g_scenario_character_records);
    body_code = class_get_body_code((u8)class_id, (u8)secondary_class_id);
    if (body_code == 3) {
        character->gender = 0;
    } else if (body_code == 4) {
        character->gender = rand() & 1;
    } else {
        character->gender = body_code;
    }
}

/* Every optional source count constructs another output index. */
#define RESOLVE_SOURCE(group, kind, base_level, result) {            \
    s32 target_level; \
    u32 first_equipment_override, second_equipment_override; \
    u32 high_b, low_a, low_b; \
    u32 shifted_a, shifted_b; \
    s32 kind_value; \
    high_a = (group)[2]; \
    level_offset = (s8)(group)[1]; \
    high_b = (group)[4]; \
    low_a = (group)[3]; \
    low_b = (group)[5]; \
    kind_value = (kind); \
    shifted_a = high_a << 8; \
    shifted_b = high_b << 8; \
    target_level = level_offset + (base_level); \
    second_equipment_override = shifted_b + low_b; \
    first_equipment_override = shifted_a + low_a; \
    if (kind_value == 1) {                                                      \
        u32 free_index = 0;                                                 \
        while (free_index < 0x78 && (g_scenario_soldier_pool.status_flags[free_index] & 1)) {         \
            free_index++;                                                   \
        }                                                                   \
        g_scenario_soldier_pool.hp[free_index] = D_801953F2;                               \
        g_scenario_soldier_pool.status_flags[free_index] = 1;                                        \
        (result) = (s32)free_index + 0x64;                                  \
    } else {                                                                \
        CharacterRecord *character = &g_scenario_character_records[1];                                   \
        if (D_801955A5 != 0) {                                              \
            do { character++; } while (character->primary_class_id != 0);                     \
        }                                                                   \
        character_build_from_class(character, kind_value, target_level,                 \
                      first_equipment_override, second_equipment_override);                                   \
        (result) = (s32)(character - g_scenario_character_records);                                  \
    }                                                                       \
}

#define EMIT_OPTION(group, kind, field, base_level, output_count) {           \
    if ((group)[field] != 0) {                                               \
        s32 selected_index;                                                 \
        RESOLVE_SOURCE((group), (kind), (base_level), selected_index);         \
        *(output + (output_count) + 2) = (u8)selected_index;               \
        *(output + (output_count) + 7) = (u8)((group)[field] - 1);          \
        (output_count)++;                                                   \
    }                                                                       \
}

/* Load a scenario record and construct its selected character entries. */
void func_0023A5EC(void)
{
    u8 record[0x23];
    ResourceArchiveInput first;
    ResourceArchiveRequest second;
    u32 *link;
    u32 inner_key;
    s32 record_index;
    s32 base_level;
    s32 highest_member_level;
    s32 selected_index;
    u32 i;
    u8 *group;
    u8 *scan_row;
    u8 selector = D_80193672;
    BattleSideSource *state;
    u8 *output = (u8 *)&g_squad_records[30];
    /* Share these actual byte values across constructor sites. GCC 2.7.2
     * otherwise swaps the adjustment and low-byte temporaries. Keep each
     * site's kind, shifts and sums single-set to preserve the schedule. */
    s32 level_offset;
    u32 high_a;

    record_index = (D_80193670 << 8) | D_80193671;
    base_level = 0x63;
    if (D_80197B60 != 0) {
        record_index = D_80197B60 & 0x7FFF;
    }
    state = &g_battle_side1_source;
    if (state->squad_index == 0x1E) {
        return;
    }

    first = D_801D16B0.input;
    second = D_801D16B0.request;
    link = (u32 *)resource_dma_read(0, 0x021AE74C);
    inner_key = *link;
    resource_free(link);
    first.size = resource_read_header_size(inner_key);
    first.buffer = (u8 *)resource_dma_read(0, inner_key);
    second.record_index = 0;
    boot_resource_archive_load_many(&first, &second, 1);
    resource_free(first.buffer);
    memcpy_aligned(record, second.buffer + record_index * 0x23, 0x23);
    resource_free(second.buffer);
    group = record;

    state->squad_index = 0x1E;
    highest_member_level = 0;
    scan_row = (u8 *)&g_squad_records[g_battle_side0_source.squad_index];
    for (i = 0; i < 5; i++) {
        u8 value = *(scan_row + i + 2);
        if (value != 0 && value < 0x64) {
            u8 candidate = D_80193BD3[value][0];
            if (highest_member_level < candidate) {
                highest_member_level = candidate;
            }
        }
    }
    if ((u32)highest_member_level < (u32)base_level) {
        base_level = highest_member_level;
    }

    i = 0;
    memset_00023780(g_scenario_character_records, 0x141C);
    memset_00023780(&g_scenario_soldier_pool, 0x16C);
    g_scenario_soldier_pool.total_count = 0x78;
    g_scenario_soldier_pool.reserve_count = 0x78;
    character_build_from_class(&g_scenario_character_records[0], 1, base_level, 0, 0);
    D_801953F2 = D_80195576;
    memset_00023780(output, 0x19);

    RESOLVE_SOURCE(group, group[0], base_level, selected_index);
    *(output + i + 2) = (u8)selected_index;
    D_80195593[(u8)selected_index * 0x34] = 2;
    output[1] = 0x81;
    output[0xC] = selector;
    *(output + i + 7) = (u8)(group[6] - 1);

    i++;
    group += 7;
    if (group[0] != 0 && (group[6] != 0 || group[7] != 0 || group[8] != 0)) {
        EMIT_OPTION(group, group[0], 6, base_level, i);
        EMIT_OPTION(group, group[0], 7, base_level, i);
        EMIT_OPTION(group, group[0], 8, base_level, i);
    }
    group += 9;
    if (group[0] != 0 && (group[6] != 0 || group[7] != 0 || group[8] != 0)) {
        EMIT_OPTION(group, group[0], 6, base_level, i);
        EMIT_OPTION(group, group[0], 7, base_level, i);
        EMIT_OPTION(group, group[0], 8, base_level, i);
    }

    if (g_battle_clash_descriptor.flags & 8) {
        D_801936A8 = 0x44;
        func_00048294();
        func_0004813C(8);
        func_000466f4();
    }
}

#undef EMIT_OPTION
#undef RESOLVE_SOURCE

void func_0023B048(void)
{
    int previous_group = g_battle_side1_source.squad_index;
    int level = D_801936AC;
    unsigned group;
    int offset;
    unsigned index;
    int member_index;
    SquadRecord *squad;
    CharacterRecord *character;

    for (group = 49, offset = 49 * 25; group >= 30; group--, offset -= 25) {
        if (!(*(u8 *)(0x80190000 + offset + 0x71F1) & 1))
            break;
    }
    if (D_801936E0 && D_801936A7 == 63)
        level += 15;
    g_battle_side1_source.squad_index = group;
    squad = &g_squad_records[(u8)group];
    memset_00023780(squad, 25);
    squad->flags = 0x81;
    if (previous_group == 1) {
        for (index = 0; index < 120; index++)
            if (!(((u8 *)0x801954E4)[index] & 1))
                break;
        ((u16 *)0x801953F4)[index] = D_801953F2;
        ((u8 *)0x801954E4)[index] = 1;
        member_index = index + 100;
    } else {
        for (character = g_scenario_character_records + 1; character->primary_class_id; character++)
            ;
        character_build_from_class(character, previous_group, level, 0, 0);
        member_index = character - g_scenario_character_records;
    }
    squad->members[1] = member_index;
    if (D_801936E0) {
        if (D_801936A7 == 63)
            squad->positions[1] = 7;
        else
            squad->positions[1] = 4;
    } else {
        squad->positions[1] = 4;
    }
}
