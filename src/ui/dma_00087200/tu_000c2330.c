#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_selection_list.h"
#include "game/battle_clash.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"

typedef struct {
    u8 reserved[0x80];
    const u8 *requirements;
} ClassChangeMenu;

extern u8 D_801EF474[];
extern s8 D_801EF480[];
extern CharacterRecord56 D_80193BC0_copy[];
extern u8 D_801EF487[];
extern const u8 D_801EF3B8[];
extern u8 D_801EF3B0[];
extern u8 g_unlocked_class_flags[];
extern u16 g_class_change_table[];

unsigned char D_8016DE1C(int, int);
u8 class_get_unit_size(s32 primary, s32 secondary);
u8 class_get_leadership(s32 primary, s32 secondary);
u8 func_000bf728(u8 squad, u8 member, u8 slot);
s32 func_000bea34(u8 member);
s32 func_000bba9c(void *record);
s32 func_000ba8a8(s32 member);
s32 army_org_find_squad_legion(s32 squad);
s32 func_000beb18(u8 member);
u8 func_000bbb9c(u8 legion);
u8 func_000c1578(u16, u16);
s32 func_000bbd50(s32 class_id);
s32 func_000bbd80(s32 class_id);
s32 event_flag_test(s16 flag);

u8 army_org_validate_member_move(void);

typedef struct {
    u8 reserved_00[0x182];
    u16 list_mode;
    u8 reserved_184[0xC];
    u16 source_squad;
    u8 reserved_192;
    u8 field_193;
    u8 reserved_194;
    u8 field_195;
    u8 reserved_196;
    u8 moving_member;
    u8 reserved_198[4];
    u16 second_slot;
} MemberMoveMenu;

#define SELECTION ((ArmyOrgSelection *)g_army_org_workspace)
#define MOVE_MENU ((MemberMoveMenu *)g_army_org_workspace)
#define SELECTED_SQUAD (ARMY_ORG_WORKSPACE->squads[SELECTION->squad])

u8 func_000c2330(u16 squad_index, u8 member, u8 slot)
{
    s32 found = 0;
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS) {
        s32 direction;
        u8 mask = D_801EF474[slot];
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
        for (direction = 0; direction < 8; direction++) {
            if ((mask >> direction) & 1) {
                u8 neighbor = squad->members[slot + D_801EF480[direction]];
                if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != member)) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

u8 func_000c23dc(u8 member)
{
    u8 *workspace = g_army_org_workspace;
    s32 found = 0;
    u8 slot = (u8)((ArmyOrgSelection *)workspace)->formation_slot;
    u16 squad_index = ((ArmyOrgSelection *)workspace)->squad;
    if (slot < ARMY_ORG_SQUAD_FORMATION_SLOTS) {
        s32 direction;
        ArmyOrgSquad *squad = &((ArmyOrgWorkspace *)workspace)->squads[squad_index];
        u8 mask = D_801EF474[slot];
        for (direction = 0; direction < 8; direction++) {
            if ((mask >> direction) & 1) {
                u8 neighbor = squad->members[slot + D_801EF480[direction]];
                if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != member)) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

u8 func_000c248c(u8 member)
{
    u8 *workspace = g_army_org_workspace;
    s32 found = 0;
    s32 direction;
    ArmyOrgSquad *squad;
    s32 slot;
    u8 mask;
    u8 neighbor;
    squad = &((ArmyOrgWorkspace *)workspace)->squads[((ArmyOrgSelection *)workspace)->squad];
    slot = ((MemberMoveMenu *)workspace)->second_slot;
    mask = D_801EF474[slot];
    for (direction = 0; direction < 8; direction++) {
        if ((mask >> direction) & 1) {
            neighbor = squad->members[slot + D_801EF480[direction]];
            if (neighbor != ARMY_ORG_EMPTY_SLOT && neighbor != member) {
                found++;
                break;
            }
        }
    }
    return found;
}

u8 func_000c2530(u16 squad_index, u8 member, u8 slot)
{
    s32 found = 0;
    s32 direction;
    ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
    for (direction = 0; direction < 8; direction++) {
        if ((D_801EF474[slot] >> direction) & 1) {
            u8 neighbor = squad->members[slot + D_801EF480[direction]];
            if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != member)) {
                CharacterRecord *character = &D_80193BC0_copy[0].record;
                if (neighbor < 100) {
                    character = &D_80193BC0_copy[neighbor].record;
                }
                if ((unsigned char)D_8016DE1C(character->primary_class_id, character->secondary_class_id) == 2) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

u8 func_000c2650(u8 member)
{
    s32 found = 0;
    s32 direction;
    u8 slot = (u8)SELECTION->formation_slot;
    ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[SELECTION->squad];
    for (direction = 0; direction < 8; direction++) {
        if ((D_801EF474[slot] >> direction) & 1) {
            u8 neighbor = squad->members[slot + D_801EF480[direction]];
            if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != member)) {
                CharacterRecord *character = &D_80193BC0_copy[0].record;
                if (neighbor < 100) {
                    character = &D_80193BC0_copy[neighbor].record;
                }
                if ((unsigned char)D_8016DE1C(character->primary_class_id, character->secondary_class_id) == 2) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

s32 func_000c2770(u8 *out)
{
    u8 r;
    u8 none;
    *out = 0;
    r = army_org_validate_member_move();
    none = r == 0;
    if (!none) {
        *out = D_801EF487[r];
    }
    return none;
}

static inline u8 has_formation_neighbor(u8 member)
{
    u8 *menu = g_army_org_workspace;
    s32 found = 0;
    s32 slot = (u8)((ArmyOrgSelection *)menu)->formation_slot;
    u16 squad_index = ((ArmyOrgSelection *)menu)->squad;

    if ((u8)slot < 9) {
        s32 direction;
        ArmyOrgSquad *squad = &((ArmyOrgWorkspace *)menu)->squads[squad_index];
        u8 mask = D_801EF474[slot];

        for (direction = 0; direction < 8; direction++) {
            if ((mask >> direction) & 1) {
                u8 neighbor = squad->members[slot + D_801EF480[direction]];

                if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != member)) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

static inline s32 has_second_slot_neighbor(s32 member)
{
    u8 *menu = g_army_org_workspace;
    s32 found = 0;
    s32 direction;
    ArmyOrgSquad *squad;
    s32 slot;
    u8 mask;
    u8 neighbor;

    squad = &((ArmyOrgWorkspace *)menu)->squads[((ArmyOrgSelection *)menu)->squad];
    slot = ((MemberMoveMenu *)menu)->second_slot;
    mask = D_801EF474[slot];
    for (direction = 0; direction < 8; direction++) {
        if ((mask >> direction) & 1) {
            neighbor = squad->members[slot + D_801EF480[direction]];
            if ((neighbor != ARMY_ORG_EMPTY_SLOT) & (neighbor != (u8)member)) {
                found++;
                break;
            }
        }
    }
    return found;
}

u8 func_000c27bc(u8 *message)
{
    u8 member;
    s32 other_member;
    s32 mode;
    u8 primary, secondary;
    u8 size;
    u8 result = 0;

    *message = 0;
    g_army_org_workspace[0xA2] = 0;
    member = SELECTED_SQUAD.members[SELECTION->formation_slot];
    mode = MOVE_MENU->list_mode;
    other_member = SELECTED_SQUAD.members[MOVE_MENU->second_slot];

    if ((u32)(mode - 1) < 2) {
        s16 selected = (s16)SELECTION->member;
        CharacterRecord *record = &g_player_character_records[0].record;
        if (selected < PLAYER_CHARACTER_TABLE_COUNT) {
            record = &g_player_character_records[selected].record;
        }
        primary = record->primary_class_id;
        secondary = record->secondary_class_id;
        size = class_get_unit_size(primary, secondary);
        result = 1;
        if (func_000bf728((u8)SELECTION->squad, (u8)SELECTION->member, (u8)SELECTION->formation_slot)
            && MOVE_MENU->list_mode == 2) {
            *message = 0x52;
            result = 0;
            goto done;
        }
        if ((s16)SELECTION->member == 0 && !g_player_soldier_pool.reserve_count && MOVE_MENU->list_mode == 2) {
            *message = 0x73;
            result = 0;
            goto done;
        }
        if (size == 2 && has_formation_neighbor((u8)SELECTION->member)) {
            *message = 0x22;
            result = 0;
            goto done;
        }
        if (func_000c2650((u8)SELECTION->member)) {
            *message = 0x21;
            result = 0;
            goto done;
        }
        if (member != ARMY_ORG_EMPTY_SLOT) {
            if (MOVE_MENU->list_mode == 1 && ((g_army_org_workspace[0x9A] == 1) & (member < PLAYER_CHARACTER_TABLE_COUNT))) {
                if (class_get_unit_size(g_player_character_records[(u8)member].record.primary_class_id,
                                        g_player_character_records[(u8)member].record.secondary_class_id) == 2
                    && (u8)has_second_slot_neighbor(other_member)) {
                    *message = 0x22;
                    result = 0;
                    goto done;
                }
            }
        }
        if (member != ARMY_ORG_EMPTY_SLOT) {
            if (MOVE_MENU->list_mode == 2 && (u8)func_000bea34(member)) {
                *message = 0x25;
                result = 0;
                goto done;
            }
        }
        if (member != ARMY_ORG_EMPTY_SLOT) {
            if (MOVE_MENU->list_mode == 2 && SELECTED_SQUAD.leader == SELECTION->formation_slot
                && !class_get_leadership(primary, secondary)) {
                *message = 0x24;
                result = 0;
                goto done;
            }
        }
        if (member < PLAYER_CHARACTER_TABLE_COUNT && MOVE_MENU->list_mode == 2
            && SELECTED_SQUAD.leader == SELECTION->formation_slot && !(u8)func_000bba9c(record)) {
            *message = 0x78;
            result = 0;
            goto done;
        }
        if (member != ARMY_ORG_EMPTY_SLOT && MOVE_MENU->list_mode == 2) {
            u8 leads_legion = 0;
            u8 old_squad = func_000ba8a8(member);
            if (old_squad != ARMY_ORG_EMPTY_SLOT && (u8)army_org_find_squad_legion(old_squad) != ARMY_ORG_EMPTY_SLOT) {
                ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[old_squad];
                if (squad->members[squad->leader] == member) {
                    u8 legion = army_org_find_squad_legion(old_squad);
                    if (ARMY_ORG_WORKSPACE->legions[legion].squads[0] == old_squad) {
                        leads_legion++;
                    }
                }
            }
            if (leads_legion && class_get_leadership(primary, secondary) != 2) {
                *message = 0x81;
                result++;
                goto done;
            }
        }
        if (MOVE_MENU->list_mode != 1) {
            u8 cost = army_org_get_squad_slot_cost(SELECTION->squad) + (size == 2 ? 2 : 1);
            if (member != ARMY_ORG_EMPTY_SLOT) {
                cost -= class_get_unit_size(g_player_character_records[(u8)member].record.primary_class_id,
                                        g_player_character_records[(u8)member].record.secondary_class_id) == 2 ? 2 : 1;
            }
            if (cost >= 6) {
                *message = size == 2 ? 0x55 : 0x23;
                result = 0;
            }
            if (((*message == 0) & (member != ARMY_ORG_EMPTY_SLOT)) && (s16)SELECTION->member != 0
                && (u8)func_000beb18(member)) {
                u8 old_squad = func_000ba8a8(member);
                u8 legion_index = army_org_find_squad_legion(old_squad);
                ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[legion_index];
                if (legion->capacity == legion->count) {
                    *message = 0x80;
                    result++;
                    goto done;
                }
            }
        }
    } else if ((u16)mode == 0) {
        if (member == ARMY_ORG_EMPTY_SLOT) {
            *message = 0;
        } else if ((u8)func_000bea34(member)) {
            *message = 0x25;
        } else {
            if (member >= PLAYER_CHARACTER_TABLE_COUNT && (u8)func_000beb18(member)) {
                u8 old_squad = func_000ba8a8(member);
                u8 legion = army_org_find_squad_legion(old_squad);
                s32 slots = func_000bbb9c(legion) - 1;
                if (slots == army_org_count_squad_soldier_slots(SELECTION->squad)) {
                    *message = 0x80;
                }
                result = 1;
            } else {
                result++;
            }
        }
    } else if ((u16)mode == 6) {
        if (!(ARMY_ORG_WORKSPACE->members[member].flags & 0x80)) {
            result++;
        }
    } else if ((u16)mode == 1) {
        if (member != ARMY_ORG_EMPTY_SLOT) {
            result++;
        }
    } else {
        result = 1;
    }
done:
    return (u8)result;
}

static inline int member_size(u8 id)
{
    u8 primary_class, secondary_class;
    if (id >= 100) {
        secondary_class = 1;
        primary_class = 1;
    } else {
        primary_class = g_player_character_records[id].record.primary_class_id;
        secondary_class = g_player_character_records[id].record.secondary_class_id;
    }
    return class_get_unit_size(primary_class, secondary_class);
}

static inline u8 nonzero_size(u8 value)
{
    if (!value) value = 1;
    return value;
}

static inline u8 neighbor_occupied(u8 moving, u16 squad, u8 slot)
{
    int direction;
    u8 found = 0;
    if (slot < 9) {
        ArmyOrgSquad *row = &ARMY_ORG_WORKSPACE->squads[squad];
        for (direction = 0; direction < 8; direction++) {
            if ((D_801EF474[slot] >> direction) & 1) {
                u8 id = row->members[slot + D_801EF480[direction]];
                if ((id != 255) & (id != moving)) {
                    found++;
                    break;
                }
            }
        }
    }
    return found;
}

static inline u8 has_large_neighbor(u8 moving_id)
{
    u8 found = 0;
    int direction;
    ArmyOrgSquad *row;
    u32 slot, moving;
    u32 squad;
    /* KMC barrier: preserves register allocation for slot in the neighbor scan. */
    do { slot = (u8)SELECTION->formation_slot; } while (0);
    squad = SELECTION->squad;
    direction = 0;
    moving = moving_id;
    /* KMC barrier: preserves register allocation for row in the neighbor scan. */
    do { row = &ARMY_ORG_WORKSPACE->squads[squad]; } while (0);
    for (; direction < 8; direction++) {
        if ((D_801EF474[slot] >> direction) & 1) {
            u8 id = row->members[slot + D_801EF480[direction]];
            if ((id != 255) & (id != moving)) {
                CharacterRecord *character = &g_player_character_records[id < 100 ? id : 0].record;
                if (class_get_unit_size(character->primary_class_id, character->secondary_class_id) == 2) {
                    found++;
                    break;
                }
            }
        }
    }
    /* KMC barrier: preserves nested loop-depth register weighting for found. */
    do { do { return found; } while (0); } while (0);
}

u8 army_org_validate_member_move(void)
{
    int result = 0;
    u8 source_squad, destination_squad, moving, displaced, moving_size, displaced_size;
    ArmyOrgLegion *legion_row;
    u32 first_count, second_count;
    if ((u32)(SELECTION->formation_slot - 9) < 4 && (u32)(MOVE_MENU->second_slot - 9) < 4) return 0;
    {
        u8 *menu = g_army_org_workspace;
        menu[0xA2] = 0;
        moving = MOVE_MENU->moving_member;
        displaced = func_000c1578(SELECTION->squad, ((ArmyOrgSelection *)menu)->formation_slot);
    }
    moving_size = member_size(moving);
    moving_size = nonzero_size(moving_size);
    source_squad = MOVE_MENU->source_squad == 30 ? MOVE_MENU->field_193 : MOVE_MENU->field_195;
    displaced_size = member_size(displaced);
    displaced_size = nonzero_size(displaced_size);
    destination_squad = SELECTION->squad == 30 ? MOVE_MENU->field_193 : MOVE_MENU->field_195;
    if (moving_size == 2 && neighbor_occupied((u8)SELECTION->member, SELECTION->squad, (u8)SELECTION->formation_slot)) result = 1;
    else if (displaced_size == 2 && neighbor_occupied(moving, MOVE_MENU->source_squad, (u8)MOVE_MENU->second_slot)) result = 2;
    else if (SELECTION->formation_slot < 9 && has_large_neighbor(moving)) result = 3;
    else if (MOVE_MENU->second_slot < 9 && (u8)func_000bea34(moving) &&
             (SELECTION->formation_slot >= 9 || SELECTION->squad != MOVE_MENU->source_squad)) result = 4;
    else if (MOVE_MENU->second_slot < 9 && (u8)army_org_is_squad_leader((u8)SELECTION->member) &&
             (SELECTION->formation_slot >= 9 || SELECTION->squad != MOVE_MENU->source_squad)) result = 5;
    else if (((SELECTION->formation_slot < 9) & (displaced != 255)) && (u8)army_org_is_squad_leader(displaced) &&
             (MOVE_MENU->second_slot >= 9 || SELECTION->squad != MOVE_MENU->source_squad)) result = 6;
    if (result) return result;
    if (MOVE_MENU->second_slot < 9 && (u8)army_org_is_legion_commander_squad(source_squad) && moving >= 100 &&
        (displaced < 100 || displaced == 255) && (SELECTION->formation_slot >= 9 || SELECTION->squad != MOVE_MENU->source_squad)) {
        u8 legion = army_org_find_squad_legion(source_squad);
        legion_row = &ARMY_ORG_WORKSPACE->legions[legion];
        if (army_org_count_squad_soldier_slots(MOVE_MENU->source_squad) + 1 == legion_row->count) result = 7;
    }
    if (result) return result;
    if (SELECTION->formation_slot < 9 && (u8)army_org_is_legion_commander_squad(destination_squad) && (displaced >= 100 && displaced != 255) &&
        moving < 100 && (MOVE_MENU->second_slot >= 9 || SELECTION->squad != MOVE_MENU->source_squad)) {
        u8 legion = army_org_find_squad_legion(destination_squad);
        legion_row = &ARMY_ORG_WORKSPACE->legions[legion];
        if (army_org_count_squad_soldier_slots(SELECTION->squad) + 1 == legion_row->count) result = 8;
    }
    if (result) return result;
    first_count = second_count = 0;
    if (SELECTION->formation_slot >= 9) {
        first_count = army_org_get_squad_slot_cost(MOVE_MENU->source_squad);
        if (moving != 255) first_count -= moving_size == 2 ? 2 : 1;
        if (displaced != 255) first_count += displaced_size == 2 ? 2 : 1;
    } else if (MOVE_MENU->second_slot >= 9) {
        int prior = army_org_get_squad_slot_cost(SELECTION->squad);
        if (moving_size == 2) first_count = prior + 2;
        else first_count = prior + 1;
        if (displaced != 255) first_count -= displaced_size == 2 ? 2 : 1;
    } else if (SELECTION->squad != MOVE_MENU->source_squad) {
        first_count = army_org_get_squad_slot_cost(MOVE_MENU->source_squad);
        if (displaced != 255) first_count += displaced_size == 2 ? 2 : 1;
        if (moving != 255) first_count -= moving_size == 2 ? 2 : 1;
        second_count = army_org_get_squad_slot_cost(SELECTION->squad);
        second_count += moving_size == 2 ? 2 : 1;
        if (displaced != 255) second_count -= displaced_size == 2 ? 2 : 1;
    }
    if (first_count >= 6 || second_count >= 6) result = 9;
    return result;
}

s32 func_000c37ec(s32 first_class, s32 second_class)
{
    s32 result;
    u8 class_a;
    u8 class_b;
    s32 saved_second_class;
    s32 mask_a;
    s32 mask_b;
    s32 kind;
    s32 intersection;
    s32 class_group;

    saved_second_class = second_class;
    result = 0;
    class_a = first_class;
    mask_a = func_000bbd80(class_a);
    class_b = saved_second_class;
    mask_b = func_000bbd80(class_b);
    kind = mask_a & 0xFFFF;

    if (kind < 5) {
        goto small_kind;
    }
    if (kind == 0x20) {
        goto done;
    }
    if (kind >= 0x21) {
        goto done;
    }
    if (kind == 8) {
        goto kind_eight;
    }
    goto done;

small_kind:
    if (kind >= 3) {
        goto done;
    }
    if (kind == 0) {
        goto done;
    }
    if (kind < 0) {
        goto done;
    }
    if (class_a == class_b) {
        intersection = mask_a & mask_b;
    } else if ((func_000bbd50(class_a) & 0xFFFF) != 0) {
        intersection = mask_a & mask_b;
    } else {
        goto done;
    }
    if (((mask_a & intersection) & 0xFFFF) != 0) {
        result++;
        goto done;
    }
    return result & 0xFF;

kind_eight:
    class_group = func_000bbd50(class_a) & 0xFFFF;
    if (class_group != 5) {
        goto done;
    }
    if ((func_000bbd50(class_b) & 0xFFFF) == class_group) {
        result = 1;
    }

done:
    return result & 0xFF;
}

static inline s32 class_masks_compatible(s32 first_class, s32 second_class)
{
    s32 result;
    s32 class_a;
    u32 class_b;
    s32 saved_second_class;
    s32 mask_a;
    s32 mask_b;
    s32 kind;
    s32 intersection;
    s32 class_group;

    saved_second_class = second_class;
    result = 0;
    class_a = first_class;
    mask_a = func_000bbd80(class_a);
    class_b = saved_second_class;
    mask_b = func_000bbd80(class_b);
    kind = mask_a & 0xFFFF;

    if (kind < 5) {
        goto small_kind;
    }
    if (kind == 0x20) {
        goto done;
    }
    if (kind >= 0x21) {
        goto done;
    }
    if (kind == 8) {
        goto kind_eight;
    }
    goto done;

small_kind:
    if (kind >= 3) {
        goto done;
    }
    if (kind == 0) {
        goto done;
    }
    if (kind < 0) {
        goto done;
    }
    if (class_a == class_b) {
        intersection = mask_a & mask_b;
    } else if ((func_000bbd50(class_a) & 0xFFFF) != 0) {
        intersection = mask_a & mask_b;
    } else {
        goto done;
    }
    if (((mask_a & intersection) & 0xFFFF) != 0) {
        result++;
        goto done;
    }
    return result & 0xFF;

kind_eight:
    class_group = func_000bbd50(class_a) & 0xFFFF;
    if (class_group != 5) {
        goto done;
    }
    if ((func_000bbd50(class_b) & 0xFFFF) == class_group) {
        result = 1;
    }

done:
    return result & 0xFF;
}

#define CHECK_STAT_MINIMUM(index, field)                                                           \
    {                                                                                              \
        limit = requirements[index];                                                               \
        if ((u8)limit != 255 && (u32)entry->record.field < (u32)limit)                             \
            valid = 0;                                                                             \
    }
#define CHECK_ALIGNMENT_LIMIT(index, outside)                                                      \
    do {                                                                                           \
        limit = requirements[index];                                                               \
        if (limit != 255 && (u32)entry->record.alignment outside(u32) limit) {                     \
            valid = 0;                                                                             \
        }                                                                                          \
    } while (0)

static u8 func_000c3900(u8 member, u8 new_class)
{
    CharacterRecord56 *entry;
    u32 primary;
    u16 current;
    u8 valid;
    u8 mapped, related;
    u16 limit;
    s32 slot;
    const u8 *requirements;
    u32 offset;
    const ClassChangeMenu *menu;
    const u8 *table;
    menu = (const ClassChangeMenu *)g_army_org_workspace;
    table = menu->requirements;
    entry = &g_player_character_records[member];
    current = entry->record.secondary_class_id;
    offset = new_class * 8;
    primary = entry->record.primary_class_id;
    mapped = D_801EF3B8[primary];
    requirements = &table[offset];
    valid = primary != 0;
    if (!mapped) {
        related = g_class_records[primary].related_class_id;
    } else {
        related = mapped;
        if (g_class_records[primary].related_class_id == current) {
            current = (u16)related;
        }
    }
    if (valid) {
        valid = (u8)class_masks_compatible((u8)current, new_class) ? valid : 0;
        if (valid && (u8)current >= 0x2A && (!related || ((related != 0) & (related >= 0x2A)))) {
            valid = 0;
        }
    }
    if (((valid != 0) & (new_class != 0x26)) &&
        g_class_records[new_class].body_code != entry->record.gender) {
        valid = 0;
    }
    if (valid) {
        CHECK_STAT_MINIMUM(0, strength);
    }
    if (valid) {
        CHECK_STAT_MINIMUM(1, vitality);
    }
    if (valid) {
        CHECK_STAT_MINIMUM(2, intelligence);
    }
    if (valid) {
        CHECK_STAT_MINIMUM(3, mentality);
    }
    if (valid) {
        CHECK_STAT_MINIMUM(4, agility);
    }
    if (valid) {
        CHECK_STAT_MINIMUM(5, dexterity);
    }
    if (valid) {
        CHECK_ALIGNMENT_LIMIT(6, <);
    }
    if (valid) {
        CHECK_ALIGNMENT_LIMIT(7, >);
    }
    if ((u8)valid && (u8)(new_class - 0x22) <= 1) {
        if (!event_flag_test(3))
            valid = 0;
        if (entry->field_36 != 99)
            valid = 0;
    }
    if ((((u8)valid != 0) & (new_class >= 2)) && new_class < 0x51) {
        for (slot = 0; slot < 4; slot++) {
            u16 id = g_army_org_default_equipment_getters[slot](new_class, new_class);
            if (id) {
                u16 stock = inventory_find_equipment_index(id);
                if (stock == EQUIPMENT_INVENTORY_NOT_FOUND ||
                    !g_equipment_inventory[stock].total_count) {
                    valid = 0;
                }
            }
        }
    }
    return valid;
}

#undef CHECK_STAT_MINIMUM
#undef CHECK_ALIGNMENT_LIMIT

void func_000c3dac(void)
{
    s32 character, class_id;
    u16 *entry;
    for (character = 1; character < 100; character++) {
        CharacterRecord *row = &g_player_character_records[character].record;
        s32 primary = row->primary_class_id;
        s32 mapped = D_801EF3B8[primary];
        u8 selected = mapped;
        if (!mapped)
            selected = row->secondary_class_id;
        if ((primary != 0) & (selected < 81U)) {
            class_id = selected;
            if (!(g_unlocked_class_flags[class_id / 8] & D_801EF3B0[class_id % 8]))
                g_unlocked_class_flags[class_id / 8] |= D_801EF3B0[class_id % 8];
        }
    }

    entry = g_class_change_table;
    class_id = 0;
    do {
        if (!(g_unlocked_class_flags[class_id / 8] & D_801EF3B0[class_id % 8])) {
            for (character = 1; character < 99; character++) {
                if (func_000c3900(character, class_id))
                    g_unlocked_class_flags[class_id / 8] |= D_801EF3B0[class_id % 8];
            }
        }
        class_id++;
    } while (*entry++ != 0xFFFF);
}
