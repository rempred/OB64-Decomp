#include "common/bcopy.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"
#include "game/runtime_unit_source.h"
#include "game/stage_map_site.h"
#include "game/stage_site.h"
#include "game/unit_record_lookup.h"

typedef float f32;

extern u8 D_801971F2[][25];
extern u16 D_80193BD8[][28];
extern u16 D_80195578[][26];
extern CharacterRecord56 D_80193BC0_copy[];
extern CharacterRecord D_80195560_copy[];
extern unsigned char D_801969BA[][11];
extern double D_801EE898;
extern double D_801EE8A0;
extern double D_801EE8A8;
extern double D_801EE8B0;
extern s32 D_801F1070;
extern u8 D_800E7AC5;
extern u8 D_8018F481;
extern u8 D_800E7AB9;
extern float *D_801F0D28;
extern u8 g_scenario_resource_containers[];
extern f32 D_801F0D98;
extern f32 D_801F0D9C;
extern f32 D_801F0DA0;
extern f32 D_801F0DA4;
/* The original double remains in the shared retail data row at ROM 0x142FF8. */
extern const double D_801EE8B8;
extern u8 D_801974E0[];
extern u8 D_801971F1[][25];
extern u16 D_8019532C[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80195480[];
extern u8 D_80191010[];
extern u8 D_80195593[][52];
extern u8 D_80193BF3[][56];

extern void *resource_alloc(unsigned);
extern void *resource_free(void *);
extern float func_00020bf0(float);
extern float sinf(float);
extern float hypotf(float, float);
extern f32 D_801A63FC(s32 slot, f32 x, f32 z);

int func_0012E950(int index);
s32 map_unit_find_legion_slot(void *unit);

/* Check the first member's HP in the selected persistent table. */
s32 func_0012DA10(void *unit)
{
    u32 source_index = ((const RuntimeUnitSource *)unit)->source_index;
    s32 member_index = D_801971F2[source_index][0];
    s32 result;

    if ((member_index == 0) | (member_index >= 100)) {
        return 0;
    }
    if (source_index < 30) {
        result = D_80193BD8[member_index][0] != 0;
    } else {
        result = D_80195578[member_index][0] != 0;
    }
    return result;
}

/* Check status bit 2 on the source's first persistent character. */
inline s32 func_0012DA9C(void *unit) {
    u8 source_index = ((const RuntimeUnitSource *)unit)->source_index;
    s32 member_index = g_squad_records[source_index].members[0];
    u8 status_bit;
    if (member_index == 0 || member_index >= 100) {
        return 0;
    }
    if (source_index < 30) {
        status_bit = D_80193BC0_copy[member_index].record.status_flags & 4;
    } else {
        status_bit = D_80195560_copy[member_index].status_flags & 4;
    }
    return status_bit != 0;
}

s32 func_0012DB2C(void *unit)
{
    LegionRecord *row = &g_legion_records[func_0012E968(unit)];
    s32 slot;

    for (slot = 0; slot < 5; slot++) {
        u32 member = row->squads[slot];
        if (member != 0xFF) {
            if (g_map_unit_ptrs[member]->flags & MAP_UNIT_FLAG_CLASH_ALT) {
                return 1;
            }
        }
    }
    return 0;
}

void func_0012DBB4(s32 value, signed char *digits) {
    s32 tens = value / 10;
    s32 ones = value % 10;
    if (tens) {
        *digits = tens + '0';
    } else {
        *digits = ' ';
    }
    digits++;
    *digits = ones + '0';
    digits[1] = 0;
}

int *func_0012DC0C(int *list, int include_members)
{
    int expanded_count, length, index, other_index;
    int *cursor, *scan;
    int *ordered;
    int unit_index, group;
    int count, best, selected = 0;
    MapUnit *unit;

    if (list[0] == -1)
        return list;
restart:
    cursor = list;
    while (*cursor != -1) {
        unit = g_map_unit_ptrs[*cursor++];
        if (include_members) {
            if (unit->flags & 0x40) {
                for (count = 0; count < 5; count++) {
                    group = D_801969BA[func_0012E968(unit)][count];
                    if (group == 255)
                        continue;
                    for (length = 0, scan = list; *scan != -1; length++, scan++)
                        if (*scan == group)
                            break;
                    if (*scan == -1 && (g_map_unit_ptrs[group]->flags & 0x20)) {
                        ordered = resource_alloc((length + 2) * sizeof(int));
                        memcpy(list, ordered, (length + 1) * sizeof(int));
                        ordered[length] = group;
                        ordered[length + 1] = -1;
                        resource_free(list);
                        list = ordered;
                        goto restart;
                    }
                }
            }
        } else if ((unit->flags & 0xC0) == 0x40) {
            group = D_801969BA[func_0012E968(unit)][0];
            for (count = 0, scan = list; *scan != -1; count++, scan++)
                if (*scan == group)
                    break;
            if (*scan == -1) {
                ordered = resource_alloc((count + 2) * sizeof(int));
                memcpy(list, ordered, (count + 1) * sizeof(int));
                ordered[count] = group;
                ordered[count + 1] = -1;
                resource_free(list);
                list = ordered;
                goto restart;
            }
        }
    }
    for (expanded_count = 0; list[expanded_count] != -1; expanded_count++) {}
    ordered = resource_alloc((expanded_count + 1) * sizeof(int));
    for (count = 0; ; count++) {
        best = 30000;
        for (index = 0; (unit_index = list[index]) != -1; index++) {
            if (unit_index == -2)
                continue;
            unit = g_map_unit_ptrs[unit_index];
            if ((unit->flags & 0xC0) == 0x40) {
                for (other_index = 0; list[other_index] != -1; other_index++) {
                    MapUnit *other;
                    if (list[other_index] == -2)
                        continue;
                    other = g_map_unit_ptrs[list[other_index]];
                    if ((other->flags & 0x80) && func_0012E968(other) == func_0012E968(unit))
                        break;
                }
                if (list[other_index] != -1)
                    continue;
            }
            unit_index = g_army_squad_order[unit_index];
            if (unit_index < best) {
                best = unit_index;
                selected = index;
            }
        }
        if (best == 30000)
            break;
        ordered[count] = list[selected];
        list[selected] = -2;
        unit = g_map_unit_ptrs[ordered[count]];
        if (unit->flags & 0x80) {
            group = func_0012E968(unit);
            for (;;) {
                best = 30000;
                for (index = 0; (unit_index = list[index]) != -1; index++) {
                    if (unit_index == -2)
                        continue;
                    unit = g_map_unit_ptrs[unit_index];
                    if (!(unit->flags & 0x40) || func_0012E968(unit) != group)
                        continue;
                    unit_index = g_army_squad_order[unit_index];
                    if (unit_index < best) {
                        best = unit_index;
                        selected = index;
                    }
                }
                if (best == 30000)
                    break;
                ordered[++count] = list[selected];
                list[selected] = -2;
            }
        }
    }
    ordered[count] = -1;
    resource_free(list);
    return ordered;
}

static inline float unit_distance_xz(MapUnit *first, MapUnit *second)
{
    return hypotf(first->pos[0] - second->pos[0], first->pos[2] - second->pos[2]);
}

int stage_check_active_legion_support(MapUnit *unit, float *separation)
{
    float angle;
    float x;
    float z;
    float offset_z;
    MapUnit *members[5];
    int slot;
    int i;
    LegionRecord *legion;

    if (!(unit->flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)) {
        return 0;
    }
    legion = &g_legion_records[func_0012E968(unit)];
    slot = map_unit_find_legion_slot(unit);
    for (i = 0; i < 5; i++) {
        u8 squad = legion->squads[i];

        if (squad == 255) {
            members[i] = 0;
        } else {
            members[i] = g_map_unit_ptrs[func_0012E950(squad)];
        }
    }
    if (members[0]->flags & 0xC000) {
        return 0;
    }
    if (unit->flags & MAP_UNIT_FLAG_NO_DORMANT) {
        return 0;
    }
    if (!legion->formation) {
        return 0;
    }

    switch (slot) {
    case 0:
        return 0;
    case 1:
    case 2:
        if (unit_distance_xz(members[0], unit) > 1.04f) {
            return 0;
        }
        if (slot == 1) {
            int pattern = legion->formation;

            if (pattern == 1) angle = 0.000f;
            else if (pattern == 5) angle = 0.125f;
            else if (pattern == 7) angle = 0.875f;
            else if (pattern == 8) angle = 0.125f;
            else if (pattern == 2) angle = 0.625f;
            else if (pattern == 3) angle = 0.875f;
            else if (pattern == 4) angle = 0.750f;
            else if (pattern == 6) angle = 0.875f;
            else angle = 0.0f;

            angle -= 0.25f - unit->angle;
            angle = (angle + angle) * D_801EE898;
            x = unit->pos[0] + func_00020bf0(angle) * 0.8f;
            offset_z = -(sinf(angle) * 0.8f);
            z = unit->pos[2];
            z += offset_z;
            *separation = hypotf(members[0]->pos[0] - x, members[0]->pos[2] - z) / 0.8f;
        } else {
            int pattern = legion->formation;

            if (pattern == 1) angle = 0.500f;
            else if (pattern == 5) angle = 0.375f;
            else if (pattern == 7) angle = 0.625f;
            else if (pattern == 8) angle = 0.375f;
            else if (pattern == 2) angle = 0.125f;
            else if (pattern == 3) angle = 0.375f;
            else if (pattern == 4) angle = 0.250f;
            else if (pattern == 6) angle = 0.625f;
            else angle = 0.0f;

            angle -= 0.25f - unit->angle;
            angle = (angle + angle) * D_801EE8A0;
            x = unit->pos[0] + func_00020bf0(angle) * 0.8f;
            offset_z = -(sinf(angle) * 0.8f);
            z = unit->pos[2];
            z += offset_z;
            *separation = hypotf(members[0]->pos[0] - x, members[0]->pos[2] - z) / 0.8f;
        }
        break;
    case 3:
        if (members[1]->flags & MAP_UNIT_FLAG_NO_DORMANT) {
            return 0;
        }
        if (unit_distance_xz(members[0], members[1]) > 1.04f) {
            return 0;
        }
        if (unit_distance_xz(unit, members[1]) > 1.04f) {
            return 0;
        }
        {
            int pattern = legion->formation;

            if (pattern == 1) angle = 0.000f;
            else if (pattern == 5) angle = 0.125f;
            else if (pattern == 7) angle = 0.875f;
            else if (pattern == 8) angle = 0.875f;
            else if (pattern == 2) angle = 0.625f;
            else if (pattern == 3) angle = 0.875f;
            else if (pattern == 4) angle = 0.750f;
            else if (pattern == 6) angle = 0.125f;
            else angle = 0.0f;

            angle -= 0.25f - unit->angle;
            angle = (angle + angle) * D_801EE8A8;
            x = unit->pos[0] + func_00020bf0(angle) * 0.8f;
            offset_z = -(sinf(angle) * 0.8f);
            z = unit->pos[2];
            z += offset_z;
            *separation = hypotf(members[1]->pos[0] - x, members[1]->pos[2] - z) / 0.8f;
        }
        break;
    case 4:
        if (members[2]->flags & MAP_UNIT_FLAG_NO_DORMANT) {
            return 0;
        }
        if (unit_distance_xz(members[0], members[2]) > 1.04f) {
            return 0;
        }
        if (unit_distance_xz(unit, members[2]) > 1.04f) {
            return 0;
        }
        {
            int pattern = legion->formation;

            if (pattern == 1) angle = 0.500f;
            else if (pattern == 5) angle = 0.375f;
            else if (pattern == 7) angle = 0.625f;
            else if (pattern == 8) angle = 0.625f;
            else if (pattern == 2) angle = 0.125f;
            else if (pattern == 3) angle = 0.375f;
            else if (pattern == 4) angle = 0.250f;
            else if (pattern == 6) angle = 0.375f;
            else angle = 0.0f;

            angle -= 0.25f - unit->angle;
            angle = (angle + angle) * D_801EE8B0;
            x = unit->pos[0] + func_00020bf0(angle) * 0.8f;
            offset_z = -(sinf(angle) * 0.8f);
            z = unit->pos[2];
            z += offset_z;
            *separation = hypotf(members[2]->pos[0] - x, members[2]->pos[2] - z) / 0.8f;
        }
        break;
    }
    return 1;
}

/* Return the first member with status bit 1 set, falling back to member slot zero. */
void *func_0012E7E8(void *unitView)
{
    RuntimeUnitSource *unit = unitView;
    s32 slot;
    SquadRecord *source = &g_squad_records[unit->source_index];
    for (slot = 0; slot < 5; slot++) {
        u32 member_index = source->members[slot];
        CharacterRecord *character;
        if (member_index >= 100) {
            continue;
        }
        if (unit->source_index < 30) {
            character = &g_player_character_records[member_index].record;
        } else {
            character = &g_scenario_character_records[member_index];
        }
        if (character->status_flags & 2) {
            break;
        }
    }
    slot = slot < 5 ? slot : 0;
    if (unit->source_index >= 30) {
        return &g_scenario_character_records[source->members[slot]];
    }
    return &g_player_character_records[source->members[slot]];
}

s32 func_0012E8EC(void *unit)
{
    s32 row_index = func_0012E968(unit);
    s32 count = 0;
    const u8 *cursor = D_801969BA[row_index];
    const u8 *end = cursor + 5;
    /* Retail compares these five-byte row cursors as signed 32-bit addresses. */
    do {
        count += *cursor++ != 0xFF;
    } while ((s32)cursor < (s32)end);
    return count;
}

int func_0012E950(int index) {
    if (index >= 0x32) {
        return -1;
    }
    return index;
}

s32 func_0012E968(void *unit)
{
    const RuntimeUnitSource *record = unit;
    u32 source_index = record->source_index;
    s32 row_index;
    for (row_index = 0; row_index < 10; row_index++) {
        LegionRecord *row = &g_legion_records[row_index];
        u32 flags = row->flags;
        s32 slot;
        if (!(flags & 1)) {
            continue;
        }
        if (record->flags & MAP_UNIT_FLAG_PLAYER) {
            if (flags & 0x80) {
                continue;
            }
        } else if (!(flags & 0x80)) {
            continue;
        }
        for (slot = 0; slot < 5; slot++) {
            if (row->squads[slot] == source_index) {
                return row_index;
            }
        }
    }
    return -1;
}

s32 map_unit_find_legion_slot(void *unit)
{
    u32 source_index = ((const RuntimeUnitSource *)unit)->source_index;
    s32 row_index;
    for (row_index = 0; row_index < 10; row_index++) {
        LegionRecord *row = &g_legion_records[row_index];
        u32 flags = row->flags;
        s32 slot;
        if (!(flags & 1)) {
            continue;
        }
        if (((const RuntimeUnitSource *)unit)->flags & MAP_UNIT_FLAG_PLAYER) {
            if (flags & 0x80) {
                continue;
            }
        } else if (!(flags & 0x80)) {
            continue;
        }
        for (slot = 0; slot < 5; slot++) {
            if (row->squads[slot] == source_index) {
                return slot;
            }
        }
    }
    return -1;
}

void func_0012EA80(s32 site, float *out)
{
    s32 index;
    float *coordinates;
    float x, z;
    s32 stage;
    u8 *context;
    u32 displacement;
    if (site == -1) {
        for (index = 0; index < D_801F1070; ++index)
            if (g_stage_site_records[index].flags & 0x10)
                break;
    } else {
        index = site;
    }
    context = &D_800E7AC5;
    displacement = -((u32)*context << 2);
    context = (u8 *)((u32)context - displacement);
    coordinates = *(float **)((u32)context - 0x35) + 7;
    x = coordinates[index * 2];
    z = coordinates[index * 2 + 1];
    stage = D_8018F481;
    if (((stage & 0xFF) == 0x27 && site == 0) ||
        (((stage >= 0x2F && stage <= 0x30) || (stage >= 0x3C && stage <= 0x3D))
             ? site == 0 : ((stage & 0xFF) == 0x33 && site == 0))) {
        x = D_801F0D28[2];
        z = D_801F0D28[4];
    }
    *out++ = x;
    *out++ = func_000F315C(D_800E7AB9, x, z);
    *out = z;
}

void stage_map_grid_to_world_pos(s32 gx, s32 gz, f32 *out) {
    f32 position[3];
    position[0] = D_801F0D98 + (D_801F0DA0 - D_801F0D98) * gx / 256.0f;
    position[2] = D_801F0D9C + (D_801F0DA4 - D_801F0D9C) * gz / 256.0f;
    *out++ = position[0];
    *out = D_801A63FC(g_scenario_resource_containers[0x29], position[0], position[2]);
    out[1] = position[2];
}

/* Tests whether the unit is within the stored horizontal distance of site -1. */
s32 stage_site_is_unit_near_hq(MapUnit *unit) {
    f32 site_position[3];
    s32 within_radius;

    func_0012EA80(-1, site_position);
    within_radius = 0;
    if (hypotf(site_position[0] - unit->pos[0], site_position[2] - unit->pos[2]) < D_801EE8B8) {
        within_radius = 1;
    }
    return within_radius;
}

/* Check for nonzero member HP and clear status bit 2 on zero-HP entries. */
s32 stage_squad_has_living_member(s32 squad_source_index)
{
    s32 result;
    s32 uses_army_roster;
    /* Share the first-member temporary between the two special cases;
    keep their clear cursors separate from the later scan. */
    u32 first_member_index;
    u8 *cursor;
    u8 *start;
    u8 *end;

    /* Pointer limits below retain the retail signed 32-bit comparisons. */
    if ((u32)(D_8018F481 - 45) >= 2) {
        result = 0;
        if (squad_source_index == 30) {
            first_member_index = D_801974E0[0];
            if (D_80195578[first_member_index][0] == 0 || (D_80195593[first_member_index][0] & 4)) {
                u8 *clear_cursor;
                u8 *clear_end;
                u16 *special_member_hp = D_8019532C;
                u8 *base = D_801971F2[0];
                clear_cursor = base + 30 * 25;
                clear_end = base + 30 * 25 + 5;
                do {
                    s32 member_index = *clear_cursor;
                    if (member_index != 0) {
                        if (member_index >= 100) {
                            special_member_hp[member_index] = 0;
                        } else {
                            D_80195578[member_index][0] = 0;
                        }
                    }
                    clear_cursor++;
                } while ((s32)clear_cursor < (s32)clear_end);
                return 0;
            }
        }
    } else {
        if ((u32)(squad_source_index - 30) < 2) {
            s32 squad_byte_offset = squad_source_index * 25;
            first_member_index = *(u8 *)((u32)D_801971F2 + squad_byte_offset);
            if (D_80195578[first_member_index][0] == 0 || (D_80195593[first_member_index][0] & 4)) {
                u8 *clear_cursor;
                u8 *clear_end;
                u16 *special_member_hp = D_8019532C;
                clear_cursor = (u8 *)((u32)D_801971F2 + squad_byte_offset);
                clear_end = clear_cursor + 5;
                do {
                    s32 member_index = *clear_cursor;
                    if (member_index != 0) {
                        if (member_index >= 100) {
                            special_member_hp[member_index] = 0;
                        } else {
                            D_80195578[member_index][0] = 0;
                        }
                    }
                    clear_cursor++;
                } while ((s32)clear_cursor < (s32)clear_end);
                return 0;
            }
        }
        result = 0;
    }

    uses_army_roster = squad_source_index < 30;
    {
        u16 *army_special_member_hp = g_player_soldier_hp_table;
        u16 *scenario_special_member_hp = D_8019532C;
        s32 squad_byte_offset = squad_source_index * 25;
        cursor = (u8 *)((u32)D_801971F2 + squad_byte_offset);
        start = cursor;
        end = cursor + 5;
        do {
            s32 member_index = *cursor;
            if (member_index != 0) {
                if (member_index >= 100) {
                    if (uses_army_roster) {
                        if (army_special_member_hp[member_index] != 0) {
                            result = 1;
                        } else {
                            D_80191010[member_index] &= ~4;
                        }
                    } else {
                        if (scenario_special_member_hp[member_index] != 0) {
                            result = 1;
                        } else {
                            D_80195480[member_index] &= ~4;
                        }
                    }
                } else if (uses_army_roster) {
                    if (D_80193BD8[member_index][0] != 0) {
                        result = 1;
                    } else {
                        D_80193BF3[member_index][0] &= ~4;
                    }
                } else {
                    if (D_80195578[member_index][0] != 0) {
                        result = 1;
                    } else {
                        D_80195593[member_index][0] &= ~4;
                        if (cursor == start && !(*(u8 *)((u32)D_801971F1 + squad_byte_offset) & 0x80)) {
                            return 0;
                        }
                    }
                }
            }
            cursor++;
        } while ((s32)cursor < (s32)end);
        return result;
    }
}

/* Check status bit 2 for each occupied member with nonzero HP. */
s32 func_0012F010(s32 squad_source_index)
{
    s32 uses_army_roster = squad_source_index < 30;
    u8 *member_slots = g_squad_records[squad_source_index].members;
    s32 member_slot;
    for (member_slot = 0; member_slot < 5; member_slot++) {
        s32 member_index = member_slots[member_slot];
        s32 status_flags;
        if (member_index == 0) {
            continue;
        }
        if (member_index >= 100) {
            if (!uses_army_roster) {
                if (D_8019532C[member_index] == 0) {
                    continue;
                }
                status_flags = D_80195480[member_index];
            } else {
                if (g_player_soldier_hp_table[member_index] == 0) {
                    continue;
                }
                status_flags = D_80191010[member_index];
            }
        } else {
            if (!uses_army_roster) {
                if (D_80195578[member_index][0] == 0) {
                    continue;
                }
                status_flags = D_80195593[member_index][0];
            } else {
                if (D_80193BD8[member_index][0] == 0) {
                    continue;
                }
                status_flags = D_80193BF3[member_index][0];
            }
        }
        if (!(status_flags & 4)) {
            return 0;
        }
    }
    return 1;
}
