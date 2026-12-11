#include "game/army_org.h"
#include "game/army_org_menu_list.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"

extern u8 g_character_roster_order[];
s32 func_000c5c30(u8 squad_index, u8 key, u8 *member_count);

static inline s32 legion_total(u8 legion, s32 key, u8 *member_count)
{
    s32 slot, total = 0;
    s32 count = 0;
    u8 members;

    for (slot = 0; slot < ARMY_ORG_LEGION_SQUAD_SLOTS; slot++) {
        u8 squad = ARMY_ORG_WORKSPACE->legions[legion].squads[slot];
        if (squad != ARMY_ORG_EMPTY_SLOT) {
            total += func_000c5c30(squad, key, &members);
            count += members;
        }
    }
    *member_count = count;
    return total;
}

#define SORT_ORDER D_80193A51[g_army_org_workspace[0x9D]]
#define CHARACTER(id) g_player_character_records[id].record
#define SQUAD(id) ARMY_ORG_WORKSPACE->squads[id]
#define LEGION(id) ARMY_ORG_WORKSPACE->legions[id]

void func_000c5de4(u8 mode)
{
    s32 comparison = 0;
    s32 last;
    s32 left;
    s32 right;
    s32 first, second, key_index;
    s32 order;
    u8 reverse, count;
    s32 right_value, left_value;
    s32 initial_index = !mode;

    switch (mode) {
    case 0:
        last = ARMY_ORG_WORKSPACE->member_count - 1;
        break;
    case 1:
        last = ARMY_ORG_WORKSPACE->squad_count - 1;
        break;
    case 2:
    default:
        last = ARMY_ORG_WORKSPACE->legion_count - 1;
        break;
    }

    for (first = initial_index; first < last; first++) {
        s32 selected;
        switch (mode) {
        case 0:
            selected = g_character_roster_order[first];
            break;
        case 1:
            selected = g_army_squad_order[first];
            break;
        case 2:
        default:
            selected = g_army_legion_order[first];
            break;
        }
        left = selected;
        second = first;
        while (++second <= last) {
            {
                s32 selected;

                switch (mode) {
                case 0:
                    selected = g_character_roster_order[second];
                    break;
                case 1:
                    selected = g_army_squad_order[second];
                    break;
                case 2:
                default:
                    selected = g_army_legion_order[second];
                    break;
                }
                right = selected;
            }
            key_index = 0;
            do {
                order = SORT_ORDER.values[key_index];
                reverse = SORT_ORDER.flags[key_index];
                left_value = 0;
                right_value = 0;
                switch ((u8)order) {
                case 0:
                    switch (mode) {
                    case 0:
                        comparison = g_player_character_records[right].field_34 - g_player_character_records[left].field_34;
                        break;
                    case 1:
                        comparison = SQUAD(right).number - SQUAD(left).number;
                        break;
                    case 2:
                    default:
                        comparison = LEGION(right).number - LEGION(left).number;
                        break;
                    }
                    break;
                case 1:
                    switch (mode) {
                    case 0: {
                        u8 right_type = class_get_movement_type(CHARACTER(right).primary_class_id,
                                                               CHARACTER(right).secondary_class_id);
                        u8 left_type = class_get_movement_type(CHARACTER(left).primary_class_id,
                                                               CHARACTER(left).secondary_class_id);
                        comparison = (u8)right_type - (u8)left_type;
                        break;
                    }
                    case 1:
                        comparison = SQUAD(right).field_1D - SQUAD(left).field_1D;
                        break;
                    case 2:
                    default:
                        comparison = LEGION(right).field_0A - LEGION(left).field_0A;
                        break;
                    }
                    break;
                case 2:
                case 5:
                    switch (mode) {
                    case 1:
                        {
                            s32 right_sum = func_000c5c30(right, order, &count);
                            right_value = right_sum / count;
                        }
                        {
                            s32 left_sum = func_000c5c30(left, order, &count);
                            left_value = left_sum / count;
                        }
                        break;
                    case 2:
                        right_value = legion_total(right, order, &count);
                        right_value /= count;
                        left_value = legion_total((u8)left, order, &count);
                        left_value /= count;
                        break;
                    }
                    comparison = right_value - left_value;
                    break;
                case 3:
                case 4:
                    switch (mode) {
                    case 1:
                        right_value = func_000c5c30(right, order, &count);
                        left_value = func_000c5c30(left, order, &count);
                        break;
                    case 2:
                        right_value = legion_total(right, order, &count);
                        left_value = legion_total((u8)left, order, &count);
                        break;
                    }
                    comparison = right_value - left_value;
                    break;
                case 6:
                    comparison = CHARACTER(right).level - CHARACTER(left).level;
                    break;
                case 7:
                    comparison = CHARACTER(right).secondary_class_id - CHARACTER(left).secondary_class_id;
                    break;
                case 8:
                    comparison = CHARACTER(right).alignment - CHARACTER(left).alignment;
                    break;
                case 9:
                    comparison = CHARACTER(right).element - CHARACTER(left).element;
                    break;
                }
                key_index++;
            } while (!comparison && key_index <= SORT_ORDER.last);
            if (reverse) {
                comparison = -comparison;
            }
            if (comparison < 0) {
                u8 saved;
                u8 *first_slot, *second_slot;
                switch (mode) {
                case 0:
                    first_slot = first + g_character_roster_order;
                    second_slot = second + g_character_roster_order;
                    break;
                case 1:
                    first_slot = first + g_army_squad_order;
                    second_slot = second + g_army_squad_order;
                    break;
                case 2: default:
                    first_slot = first + g_army_legion_order;
                    second_slot = second + g_army_legion_order;
                    break;
                }
                saved = *first_slot;
                *first_slot = *second_slot;
                *second_slot = saved;
                left = right;
            }
        }
    }
}
