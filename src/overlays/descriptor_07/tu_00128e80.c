#include "common/types.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/map_unit.h"
#include "game/stage_map_overlay_load.h"
#include "game/stage_map_selection.h"
#include "game/unit_cleanup.h"
#include "game/unit_record_lookup.h"

typedef struct {
    u32 high : 24;
    u32 b7 : 1;
    u32 b6 : 1;
    u32 b5 : 1;
    u32 b4 : 1;
    u32 b3 : 1;
    u32 b2 : 1;
    u32 b1 : 1;
    u32 b0 : 1;
} UnitFlagBits;

/* Word-aligned copy extents observed in this body; no field meanings implied. */
typedef struct { MapUnit units[50]; } Q7Copy2580;

typedef struct { u32 words[184]; } Q7Copy2E0;

typedef struct { u32 words[22]; } Q7Copy58;

typedef struct {
    u8 reserved[0xA8];
    void *allocation;
    u8 tail[0x14];
} StageUnit;

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

extern u8 D_801F0BD8[];
extern u8 D_801F0C3C;
extern u8 D_8018F481;
extern u8 D_801971F1[][25];
extern u16 D_8019532C[];
extern u16 g_player_soldier_hp_table[];
extern Q7Copy2580 g_map_unit_pool;
extern Q7Copy2580 D_801910F0;
extern Q7Copy2E0 D_801F0D90;
extern Q7Copy2E0 D_801936E8;
extern Q7Copy58 D_80193B60;
extern Q7Copy58 *D_8018F58C;
extern s32 D_801951A8;
extern u8 D_801977F6[];
extern u8 D_801F1038;
extern u8 D_801F365D;
extern u16 D_801953F4[120];
extern u8 D_801974DE[];
extern u8 D_801969B9[];
extern u8 D_801969BA[];
extern u8 D_801969BC[];
extern u8 D_801969BD[];
extern u8 D_80195480[];
extern u8 g_item_inventory[];

extern int army_resolve_squad_movement_type(u8, u8, u8, u8, u8);
extern s32 func_80186210(s32);
extern void stage_update_day_night_class_forms(s32);
extern void *resource_free(void *resource);
extern void memset_00023780(void *destination, s32 bytes);
extern int D_8016B088(unsigned char, unsigned char, unsigned char, unsigned char, unsigned char);
extern void D_801B2D2C(u32 *o);
extern s32 map_unit_find_legion_slot(void *unit);
extern u32 func_0014F300(s32 source_word);

/* Rebuild character marks for empty, zero-HP and assigned rows. */
void func_00128E80(void)
{
    int character_index;
    int member_slot;
    int member_index;
    int source_index;

    func_80093380(D_801F0BD8, 200);
    D_801F0BD8[0] |= 1;
    D_801F0C3C |= 1;
    for (character_index = 1; character_index < 100; character_index++) {
        if (g_player_character_records[character_index].record.secondary_class_id == 0)
            D_801F0BD8[character_index] |= 1;
        if (g_player_character_records[character_index].record.hp == 0)
            D_801F0BD8[character_index] |= 1;
    }
    for (character_index = 1; character_index < 100; character_index++) {
        if (g_scenario_character_records[character_index].secondary_class_id == 0)
            /* This address form preserves the retail indexed symbol load. */
            (*(u8 *)((unsigned int)&D_801F0C3C + character_index)) |= 1;
        if (g_scenario_character_records[character_index].hp == 0)
            (*(u8 *)((unsigned int)&D_801F0C3C + character_index)) |= 1;
    }
    for (source_index = 0; source_index < 50; source_index++) {
        if (g_squad_records[source_index].flags & 1) {
            if (source_index < 30) {
                for (member_slot = 0; member_slot < 5; member_slot++) {
                    /* The pinned compiler needs the explicit second member read. */
                    member_index = g_squad_records[source_index].members[member_slot];
                    if (member_index != 0 && (member_index = g_squad_records[source_index].members[member_slot]) < 100)
                        D_801F0BD8[member_index] |= 1;
                }
            } else {
                for (member_slot = 0; member_slot < 5; member_slot++) {
                    member_index = g_squad_records[source_index].members[member_slot];
                    if (member_index != 0 && (member_index = g_squad_records[source_index].members[member_slot]) < 100)
                        (*(u8 *)((unsigned int)&D_801F0C3C + member_index)) |= 1;
                }
            }
        }
    }
}

/* Combine movement types for the members of a source record. */
int stage_squad_get_movement_type(u8 *source_record)
{
    u8 movement_types[5];
    int member_slot;
    unsigned int member_or_class_id;

    if (source_record[0] == 0x1F && D_8018F481 != 8) {
        return 7;
    }
    switch (D_8018F481) {
    case 0x27:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x3C:
        if (source_record[0] == 0x20) {
            return 7;
        }
        break;
    }
    for (member_slot = 0; member_slot < 5; member_slot++) {
        /* This address form keeps the retail base/index order in addu. */
        member_or_class_id = *(u8 *)((u32)source_record + member_slot + 2);
        if (member_or_class_id == 0) {
            movement_types[member_slot] = 0;
        } else if (member_or_class_id >= 100) {
            movement_types[member_slot] = 2;
        } else {
            if (source_record[0] >= 0x1F) {
                member_or_class_id = g_scenario_character_records[member_or_class_id].secondary_class_id;
            } else {
                member_or_class_id = g_player_character_records[member_or_class_id].record.secondary_class_id;
            }
            movement_types[member_slot] = g_class_records[member_or_class_id].movement_type;
        }
    }
    return (u8)army_resolve_squad_movement_type(movement_types[0], movement_types[1], movement_types[2], movement_types[3], movement_types[4]);
}

u8 stage_legion_get_movement_type(u8 *record)
{
    u8 values[5];
    int i;
    unsigned int value;

    for (i = 0; i < 5; i++) {
        /* Preserve the retail base/index order in the address addition. */
        value = *(u8 *)((u32)record + i + 2);
        if (value == 0xFF)
            values[i] = 0;
        else
            values[i] = stage_squad_get_movement_type((u8 *)&g_squad_records[value]);
    }
    return army_resolve_squad_movement_type(values[0], values[1], values[2], values[3], values[4]);
}

static void func_00129268(void)
{
    s32 row_index;

    for (row_index = 0; row_index < g_map_unit_active_count; row_index++) {
        MapUnit *unit = g_map_unit_ptrs[row_index];
        UnitFlagBits *bits = (UnitFlagBits *)&unit->flags;
        if (bits->b4) {
            if (!bits->b0) {
                bits->b6 = 0;
                bits->b7 = 0;
                D_801971F1[unit->squad_index][0] &= ~2;
            }
        }
    }

    row_index = 0;
    do {
        LegionRecord *row = &g_legion_records[row_index];
        /* One real counter is reused by the mutually exclusive unit scans.
         * Sharing its scope preserves the pinned compiler's register allocation. */
        s32 unit_index;
        u8 values[5];
        s32 slot;

        if (row->flags & 1) {

            for (slot = 0; slot < 5; slot++) {
                u8 member_id = row->squads[slot];
                if (member_id == 0xFF) {
                    values[slot] = 0;
                } else {
                    values[slot] = stage_squad_get_movement_type((u8 *)&g_squad_records[member_id]);
                }
            }
            row->move_type = army_resolve_squad_movement_type(values[0], values[1], values[2],
                                           values[3], values[4]);

            if (!(row->flags & 0x80)) {
                register s32 scan_slot;
                for (scan_slot = 0; scan_slot < 5; scan_slot++) {
                    s32 member_id = row->squads[scan_slot];
                    if (member_id == 0xFF) {
                        continue;
                    }
                    for (unit_index = 0; unit_index < g_map_unit_active_count; unit_index++) {
                        MapUnit *unit = g_map_unit_ptrs[unit_index];
                        u32 flags = unit->flags;
                        if (!(flags & 8) || unit->squad_index != member_id) {
                            continue;
                        }
                        unit->flags = flags | 0x40;
                        if (scan_slot == 0) {
                            unit->flags = flags | 0xC0;
                            D_801971F1[unit->squad_index][0] |= 2;
                            if (D_801971F1[unit->squad_index][0] & 4) {
                                row->flags |= 4;
                            } else {
                                row->flags &= ~4;
                            }
                        } else {
                            D_801971F1[unit->squad_index][0] &= ~2;
                        }
                        break;
                    }
                }
            } else {
                register s32 scan_slot;
                for (scan_slot = 0; scan_slot < 5; scan_slot++) {
                    s32 member_id = row->squads[scan_slot];
                    if (member_id == 0xFF) {
                        continue;
                    }
                    for (unit_index = 0; unit_index < g_map_unit_active_count; unit_index++) {
                        MapUnit *unit = g_map_unit_ptrs[unit_index];
                        u32 flags = unit->flags;
                        if ((flags & 8) || unit->squad_index != member_id) {
                            continue;
                        }
                        unit->flags = flags | 0x40;
                        if (scan_slot == 0) {
                            unit->flags = flags | 0xC0;
                            D_801971F1[unit->squad_index][0] |= 2;
                            if (D_801971F1[unit->squad_index][0] & 4) {
                                row->flags |= 4;
                            } else {
                                row->flags &= ~4;
                            }
                        } else {
                            D_801971F1[unit->squad_index][0] &= ~2;
                        }
                        break;
                    }
                }
            }
        }
        row_index++;
    } while (row_index < 10);
}

/* Seed a runtime unit from its source record and check its members' HP. */
void map_unit_init_from_squad(int squad_source_index)
{
    SquadRecord *source_record;
    MapUnit *object;
    u32 flags = 0;
    int has_member_with_hp;
    int first_member_unavailable;
    int uses_scenario_roster;
    int member_slot;
    int member_index;
    int member_hp;

    source_record = &g_squad_records[squad_source_index];
    source_record->flags &= 0xFB;
    object = &g_map_unit_pool.units[squad_source_index];
    func_80093380(object, sizeof(*object));
    has_member_with_hp = 0;
    first_member_unavailable = 0;
    uses_scenario_roster = squad_source_index >= 30;
    if (source_record->flags & 1) {
        for (member_slot = 0; member_slot < 5; member_slot++) {
            u8 *member_entry = (u8 *)source_record + member_slot;
            member_index = member_entry[2];
            if (member_index != 0) {
                if (member_index >= 100) {
                    if (uses_scenario_roster)
                        member_hp = D_8019532C[member_index];
                    else
                        member_hp = g_player_soldier_hp_table[member_index];
                    if (member_hp != 0)
                        has_member_with_hp = 1;
                    else
                        member_entry[2] = 0;
                } else {
                    if (uses_scenario_roster)
                        member_hp = g_scenario_character_records[member_index].hp;
                    else
                        member_hp = g_player_character_records[member_index].record.hp;
                    if (member_hp != 0)
                        has_member_with_hp = 1;
                }
                if ((member_slot == 0) && (has_member_with_hp == 0))
                    first_member_unavailable = 1;
            }
        }
    }
    if (has_member_with_hp)
        flags |= 0x10;
    if (!first_member_unavailable)
        flags |= 0x100;
    flags |= 0x40020;
    if (!(source_record->flags & 0x80))
        flags |= 8;
    else
        flags &= ~0x20;
    /* Retail performs these ordered field resets after clearing the full object. */
    object->flags = flags;
    object->squad_index = squad_source_index;
    object->pos[0] = 0;
    object->pos[1] = 0;
    object->pos[2] = 0;
    object->map_cell = 0;
    object->angle = 0;
    object->target_angle = 0;
    object->field_20 = 0;
    object->word_24 = 0;
    object->waypoint_pos[0] = 0;
    object->waypoint_pos[1] = 0;
    object->waypoint_pos[2] = 0;
    object->floats_34[0] = 0;
    object->floats_34[1] = 0;
    object->floats_34[2] = 0;
    object->floats_34[3] = 0;
    object->floats_34[4] = 0;
    object->floats_34[5] = 0;
    object->dest_pos[0] = 0;
    object->dest_pos[1] = 0;
    object->dest_pos[2] = 0;
    object->words_58[0] = 0;
    object->words_58[1] = 0;
    object->words_58[2] = 0;
    object->home_tile = 0;
    object->runtime_68 = 0;
    object->word_6c = 0;
    object->unit_kind = stage_squad_get_movement_type((u8 *)source_record);
    object->location = -1;
    object->word_78 = 0;
    object->words_7c[0] = -1;
    object->words_7c[1] = -1;
    object->words_7c[2] = -1;
    object->words_7c[3] = 0;
    object->words_7c[4] = 0;
    object->bytes_90[0] = 0;
    object->bytes_90[1] = 0;
    object->bytes_90[2] = 0;
    object->float_94 = 0;
    object->byte_98 = 0;
    object->float_9c = -1.0f;
    object->runtime_a0[0] = 0;
    object->runtime_a0[1] = 0;
    object->runtime_a0[2] = 0;
    object->floats_ac[0] = 0;
    object->floats_ac[1] = 0;
    object->bytes_b4[0] = 0;
    object->bytes_b4[1] = 0xFF;
    object->half_b6 = 0;
    object->bytes_b8[0] = 0;
    object->bytes_b8[1] = 0;
    object->eset_node_id = 0;
    object->bytes_bb[0] = 0;
    object->bytes_bb[1] = 0;
    object->bytes_bb[2] = 0;
    object->bytes_bb[3] = 0;
    object->bytes_bb[4] = 0;
}

void func_00129918(void *unit) {
    MapUnit *mapUnit = unit;
    SquadRecord *s = &g_squad_records[mapUnit->squad_index];
    s->flags &= ~4;
}

void map_unit_set_squad_deployed_flag(const void *unit) {
    const MapUnit *mapUnit = unit;
    SquadRecord *s = &g_squad_records[mapUnit->squad_index];
    s->flags |= 4;
}

static __inline__ void restore_first_blocks(void)
{
    g_map_unit_pool = D_801910F0;
    D_801F0D90 = D_801936E8;
}

static __inline__ void restore_last_block(void)
{
    g_map_unit_active_count = D_801951A8;
    *D_8018F58C = D_80193B60;
}

static __inline__ void select_records(void)
{
    s32 index = 0;
    u8 *unit = (u8 *)&g_map_unit_pool;
    SquadRecord *metadata = g_squad_records;
    for (; index < 50; ++index) {
        if (!(metadata->flags & 4)) {
            if (index < 30 || !(*(u32 *)unit & 0x11))
                map_unit_init_from_squad(index);
        }
        unit += 0xC0;
        metadata++;
    }
}

static __inline__ void update_flag(void)
{
    if (func_80186210(18))
        D_801F365D |= 2;
    else
        D_801F365D &= 0xFD;
}

void stage_init_or_restore_map_units(s32 mode)
{
    s32 index;
    s32 count;
    /* Preserve the eight unused bytes in the original 40-byte frame. */
    volatile u32 frame_pad[2];
    s32 metadata_offset;
    u8 *mapping;
    MapUnit **unit_slot;
    u8 *unit;

    if (mode == 0) {
        for (index = 0; index < 50; ++index)
            map_unit_init_from_squad(index);
        g_map_unit_active_count = index;
    } else if (mode == 1) {
        restore_first_blocks();
        restore_last_block();
        select_records();
    } else if ((mode == 2) | (mode == 5)) {
        restore_first_blocks();
        restore_last_block();
        select_records();
        func_00128E80();
        update_flag();
        goto finalize;
    } else if (mode == 3) {
        restore_first_blocks();
        restore_last_block();
        select_records();
        func_00128E80();
        update_flag();
        goto finalize;
    } else if (mode == -1) {
        restore_first_blocks();
        g_map_unit_active_count = D_801951A8;
        if (D_801F1038 == 0)
            *D_8018F58C = D_80193B60;
        select_records();
    } else {
        goto finalize;
    }
    func_00128E80();

finalize:
    count = g_map_unit_active_count;
    index = 0;
    if (count > 0) {
        unit_slot = g_map_unit_ptrs;
        unit = (u8 *)&g_map_unit_pool;
        do {
            *unit_slot++ = (MapUnit *)unit;
            unit += 0xC0;
            ++index;
        } while (index < count);
    }
    index = 30;
    count = 0;
    mapping = D_801977F6;
    metadata_offset = 30 * 25;
    do {
        u32 flags = ((u8 *)D_801971F1)[metadata_offset];
        /* Keep the two flag tests as separate guards. */
        if (flags & 1) {
            if (!(flags & 0x80)) {
                *mapping = count + 30;
                ++count;
            } else {
                *mapping = 0;
            }
        } else {
            *mapping = 0;
        }
        ++mapping;
        metadata_offset += 25;
        ++index;
    } while (index < 50);
    index = 30;
    {
        /* This scan has a separate pointer lifetime from the first map pass. */
        u8 *remaining = D_801977F6;
        for (; index < 50; ++index) {
            if (*remaining == 0)
                *remaining = index + count;
            ++remaining;
        }
    }
    func_00129268();
    stage_update_day_night_class_forms(2);
}

void stage_cleanup_runtime_units_and_enemies(void)
{
    s32 index;
    u8 *character_bytes;
    u8 *status_flags;
    s32 offset;
    u32 address;
    LegionRecord *last_record;

    for (index = 0; index < g_map_unit_active_count; index++) {
        MapUnit *unit = g_map_unit_ptrs[index];
        void *allocation;

        func_0010746C(unit);
        allocation = ((StageUnit *)unit)->allocation;
        if (allocation != 0) {
            resource_free(allocation);
        }
        memset_00023780(unit, sizeof(*unit));
    }

    index = 1;
    /* An integer base preserves the shared address before both byte offsets.
       Pointer CSE instead folds the base into a cursor and drops a retail instruction. */
    /* The character cursor starts at slot 1 and the flag cursor at its +0x33 status byte. */
    address = (u32)g_scenario_character_records;
    status_flags = (u8 *)(address + 0x67);
    character_bytes = (u8 *)(address + 0x34);
    for (; index < 99; index++) {
        memset_00023780(character_bytes, 0x34);
        character_bytes += 0x34;
        /* Keep the flag publication after the clear call, as in the ROM. */
        *status_flags &= 0x7F;
        status_flags += 0x34;
    }

    for (index = 119; index >= 0; index--) {
        D_801953F4[index] = 0;
    }

    index = 30;
    {
        u8 *rows25 = D_801974DE;
        for (; index < 50; index++) {
            memset_00023780(rows25, 25);
            rows25 += 25;
        }
    }

    index = 0;
    last_record = g_legion_records;
    offset = 0;
    for (; index < 10; index++, offset += 11) {
        if (D_801969B9[offset] & 0x80) {
            memset_00023780(last_record, 11);
        }
        last_record++;
    }
}

#define LEGIONS g_legion_records
#define SQUADS g_squad_records
#define CHARACTERS g_player_character_records

void stage_cleanup_post_stage_player_army(void)
{
    int empty;
    int index;
    u8 *squads;
    u8 *commander;
    int row_offset;
    int offset_plus_one, offset_plus_two, offset_plus_three;
    u8 *squad_slot_zero;
    u8 *squad_slot_one;

    for (index = 0; index < D_801951A8; index++) {
        StageUnit *unit = (StageUnit *)&D_801910F0.units[index];
        func_0010746C(unit);
        if (unit->allocation) resource_free(unit->allocation);
        func_80093380(unit, sizeof(*unit));
    }

    index = 0;
    empty = 255;
    squad_slot_zero = D_801969BA;
    squad_slot_one = squad_slot_zero + 1;
    squads = squad_slot_zero;
    row_offset = 0;
    offset_plus_three = 3;
    offset_plus_two = 2;
    offset_plus_one = 1;
    /* This equivalent stride update keeps the independent row counters in retail order. */
    for (; index < 10;
         squads += 11, row_offset = sizeof(LegionRecord) - (u32)-row_offset, offset_plus_three += 11,
         offset_plus_two += 11, index++, offset_plus_one += 11) {
        int slot;
        if (!(((LegionRecord *)((u8 *)LEGIONS + row_offset))->flags & 1)) continue;
        ((LegionRecord *)((u8 *)LEGIONS + row_offset))->flags &= ~4;
        if (((LegionRecord *)((u8 *)LEGIONS + row_offset))->flags & 0x80) continue;
        slot = 0;
        {
            u8 *legion_base;
            u8 *squad_slot_two = D_801969BC;
            int legion_offset = row_offset;
            u8 *members = squads;
            u8 *next1 = (u8 *)((u32)offset_plus_one + (u32)squad_slot_one);
            u8 *next2 = (u8 *)((u32)offset_plus_one + (u32)squad_slot_two);
            u8 *next3 = (u8 *)((u32)offset_plus_one + (u32)D_801969BD);
            u8 *third = (u8 *)((u32)offset_plus_two + (u32)squad_slot_one);
            u8 *fourth = (u8 *)((u32)offset_plus_three + (u32)squad_slot_one);
            for (; slot < 5; slot++) {
                u8 member = members[slot];
                if (member != empty && !CHARACTERS[SQUADS[member].members[0]].record.hp) {
                    if (slot == 0) {
                        SQUADS[member].flags &= ~2;
                        legion_base = squad_slot_zero - 2;
                        func_80093380((u8 *)((u32)legion_offset + (u32)legion_base), sizeof(LegionRecord));
                        break;
                    }
                    switch (slot) {
                    case 1:
                        members[slot] = *next1;
                        *next1 = *next2;
                        *next2 = *next3;
                        *next3 = empty;
                        slot--;
                        break;
                    case 2:
                        members[slot] = *third;
                        *third = empty;
                        slot--;
                        break;
                    case 3:
                        members[slot] = *fourth;
                        *fourth = empty;
                        slot--;
                        break;
                    case 4:
                        members[slot] = empty;
                        slot--;
                        break;
                    }
                }
            }
        }
        if (((LegionRecord *)((u8 *)LEGIONS + row_offset))->squads[0] != empty) {
            u8 *cursor, *end, *followers_cursor, *member_end;
            int capacity = 0, followers;
            u16 *counts = g_player_soldier_hp_table;
            commander = SQUADS[((LegionRecord *)((u8 *)LEGIONS + row_offset))->squads[0]].members;
            member_end = commander + 5;
            do {
                int id = *commander++;
                if (id >= 100) capacity += counts[id] != 0;
            } while ((s32)commander < (s32)member_end);
            followers_cursor = squads + 1;
            followers = 0;
            end = squads + 5;
            do {
                followers += *followers_cursor++ != 255;
            } while ((s32)followers_cursor < (s32)end);
            if (capacity < followers) {
                slot = 4;
                cursor = squads + 4;
                do {
                    if (*cursor != empty) {
                        *cursor = empty;
                        followers--;
                    }
                    slot--;
                    cursor--;
                } while (capacity < followers && slot >= 0);
            }
        }
    }
    for (index = 0; index < 50; index++) SQUADS[index].flags &= ~4;
    {
        u16 *hp;
        u8 *status;
        index = 0;
        hp = &CHARACTERS[0].record.hp;
        status = &CHARACTERS[0].record.status_flags;
        for (; index < 99; index++) {
            *status &= ~4;
            CHARACTERS[index].record.fatigue = 0;
            if (*hp) *hp = CHARACTERS[index].record.max_hp;
            hp += 28;
            status += 56;
        }
    }
}

void func_0012A574(u32 *u) {
    u8 cls[5];
    s32 lg;
    s32 pos;
    s32 i;
    LegionRecord *l;
    if (!(*u & 0x40)) {
        return;
    }
    lg = func_0012E968(u);
    pos = map_unit_find_legion_slot(u);
    l = &g_legion_records[lg];
    if (*u & 0x80) {
        l->flags &= ~5;
        g_squad_records[((u8 *)u)[4]].flags &= ~2;
        for (i = 0; i < 5; i++) {
            if (((u8 *)l + i)[2] != 0xFF) {
                MapUnit *m = g_map_unit_ptrs[((u8 *)l + i)[2]];
                D_801B2D2C((u32 *)m);
                m->flags &= ~0x80;
                m->flags &= ~0x40;
                m->flags &= ~0x4000;
                m->flags &= ~0x8000;
                m->flags &= ~0x10000;
            }
        }
    } else {
        u8 t;
        switch (pos) {
            case 1:
                t = l->squads[3];
                l->squads[3] = 0xFF;
                l->squads[1] = t;
                break;
            case 2:
                t = l->squads[4];
                l->squads[4] = 0xFF;
                l->squads[2] = t;
                break;
            case 3:
                l->squads[3] = 0xFF;
                break;
            case 4:
                l->squads[4] = 0xFF;
                break;
        }
        D_801B2D2C(u);
        *u &= ~0x40;
        *u &= ~0x4000;
        *u &= ~0x8000;
        *u &= ~0x10000;
        for (i = 0; i < 5; i++) {
            if (((u8 *)l + i)[2] == 0xFF) {
                cls[i] = 0;
            } else {
                cls[i] = stage_squad_get_movement_type((u8 *)&g_squad_records[((u8 *)l + i)[2]]);
            }
        }
        l->move_type = (unsigned char)D_8016B088((unsigned char)(cls[0]),(unsigned char)(cls[1]),(unsigned char)(cls[2]),(unsigned char)(cls[3]),(unsigned char)(cls[4]));
    }
    l->field_0A = 11 - func_0012E8EC(g_map_unit_ptrs[l->squads[0]]);
}

/* Clear a source's 0x34-byte characters and reset its runtime unit. */
void stage_clear_scenario_squad(s32 source_index)
{
    SquadRecord *source_record = &g_squad_records[source_index];
    MapUnit *unit = g_map_unit_ptrs[source_index];
    s32 slot;

    if (source_record->flags & 1) {
        for (slot = 0; slot < 5; slot++) {
            s32 member_index = source_record->members[slot];
            if (member_index != 0) {
                if (member_index >= 100) {
                    D_8019532C[member_index] = 0;
                    D_80195480[member_index] = 0;
                } else {
                    func_80093380(&g_scenario_character_records[member_index], 52);
                }
            }
        }
        func_80093380(source_record, sizeof(*source_record));
    }
    source_record->flags = 0x80;
    func_0010746C(unit);
    unit->flags &= ~1;
    unit->flags &= ~0x10;
    unit->flags &= ~8;
}

void map_unit_defeat_and_cleanup(RuntimeUnit *unit)
{
    u8 values[5];
    SquadRecord *source_record;
    s32 slot;
    /* The member cleanup and item comparison reuse a word in disjoint phases.
     * Separate locals rotate the pinned compiler's first-loop temporaries. */
    s32 value;

    if ((((MapUnit *)unit)->flags & MAP_UNIT_FLAG_CLASH_ALT) != 0)
        ((MapUnit *)unit)->flags &= ~MAP_UNIT_FLAG_CLASH_ALT;
    source_record = &g_squad_records[((MapUnit *)unit)->squad_index];
    source_record->flags &= ~4;
    for (slot = 0; slot < 5; ++slot) {
        value = source_record->members[slot];
        if (value == 0)
            continue;
        if (value >= 100) {
            source_record->members[slot] = 0;
            if (((MapUnit *)unit)->squad_index >= 30)
                D_8019532C[value] = 0;
            else
                g_player_soldier_hp_table[value] = 0;
        } else {
            if (((MapUnit *)unit)->squad_index >= 30) {
                u8 *class_row = (u8 *)0x80190000 + value * 52;
                *(u16 *)(class_row + 0x5578) = 0;
            } else {
                u8 *class_row = (u8 *)0x80190000 + value * 56;
                *(u16 *)(class_row + 0x3BD8) = 0;
            }
        }
    }
    if (((MapUnit *)unit)->squad_index < 30) {
        s32 count = (u16)func_0014F300(((MapUnit *)unit)->squad_index);
        for (slot = 0; slot < count; ++slot) {
            s32 item = source_record->items[slot];
            if (item != 0) {
                u8 *inventory, *end;
                s32 offset;
                /* Keep the copied byte value before the pointer setup, then
                 * the offset before the end: this preserves the retail schedule. */
                value = item;
                inventory = g_item_inventory + 2;
                offset = 0;
                end = inventory + 160;
                do {
                    if (*(u16 *)((u8 *)0x80190000 + offset + 0x3AC0) == value) {
                        if (*inventory != 0)
                            --*inventory;
                        break;
                    }
                    inventory += 4;
                    offset += 4;
                } while ((s32)inventory < (s32)end);
                source_record->items[slot] = 0;
            }
        }
    }
    if ((((MapUnit *)unit)->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER) != 0) {
        s32 row_index = func_0012E968(unit);
        s32 selector = map_unit_find_legion_slot(unit);
        LegionRecord *row = &g_legion_records[row_index];
        if ((((MapUnit *)unit)->flags & MAP_UNIT_FLAG_LEGION_ANCHOR) != 0) {
            row->flags &= ~5;
            g_squad_records[((MapUnit *)unit)->squad_index].flags &= ~2;
            for (slot = 0; slot < 5; ++slot) {
                s32 source = row->squads[slot];
                MapUnit *other;
                if (source == 0xFF)
                    continue;
                other = g_map_unit_ptrs[source];
                other->flags &= ~0x80U;
                other->flags &= ~0x40U;
                other->flags &= ~0x4000U;
                other->flags &= ~0x8000U;
                other->flags &= ~0x10000U;
                if ((other->flags & 8) == 0) {
                    if (slot != 0)
                        other->flags |= 0x20000000;
                } else {
                    func_0010746C(other);
                    other->flags |= 0x00800000;
                    other->dest_pos[0] = other->pos[0];
                    other->dest_pos[1] = other->pos[1];
                    other->dest_pos[2] = other->pos[2];
                    other->home_tile = other->map_cell;
                }
            }
        } else {
            switch (selector) {
            case 1:
                row->squads[1] = row->squads[3];
                row->squads[3] = 0xFF;
                break;
            case 2:
                row->squads[2] = row->squads[4];
                row->squads[4] = 0xFF;
                break;
            case 3:
                row->squads[3] = 0xFF;
                break;
            case 4:
                row->squads[4] = 0xFF;
                break;
            }
            ((MapUnit *)unit)->flags &= ~0x40U;
            ((MapUnit *)unit)->flags &= ~0x4000U;
            ((MapUnit *)unit)->flags &= ~0x8000U;
            ((MapUnit *)unit)->flags &= ~0x10000U;
            /* The classifier consumes five scratch bytes, not rewritten row IDs. */
            for (slot = 0; slot < 5; ++slot) {
                s32 source = row->squads[slot];
                if (source == 0xFF)
                    values[slot] = 0;
                else
                    values[slot] = stage_squad_get_movement_type((u8 *)&g_squad_records[source]);
            }
            row->move_type = army_resolve_squad_movement_type(values[0], values[1], values[2], values[3], values[4]);
            row->field_0A = 11 - func_0012E8EC(g_map_unit_ptrs[row->squads[0]]);
        }
    } else {
        ((MapUnit *)unit)->bytes_90[1] = 0;
        ((MapUnit *)unit)->bytes_90[2] = 0;
        ((MapUnit *)unit)->bytes_90[0] = 0;
        ((MapUnit *)unit)->byte_98 = 0;
        ((MapUnit *)unit)->float_9c = -1.0f;
    }
    func_00128E80();
}
