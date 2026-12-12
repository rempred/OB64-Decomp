#include "common/types.h"
#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"
#include "game/member_sprite_count.h"

/* Keep the scenario views on their address aliases while using the shared army records. */
#define g_player_character_records D_80193BC0
#define ScenarioInventory ScenarioItemInventory
#define g_item_inventory D_80193AC0
#include "game/scenario_item_views.h"
#undef g_item_inventory
#undef ScenarioInventory
#undef g_player_character_records

enum {
    SELECTED_CLASS = 0x5E8,
    CLASS_IDS = 0x1BEE,
    CLASS_ID_LOW_BYTE = CLASS_IDS + 1,
    CURRENT_COUNTS = 0x1C2E,
    ELIGIBLE_COUNTS = 0x1C6E,
    COUNT_ARRAY_BYTES = 64
};

extern u16 g_class_change_table[];
extern u8 g_unlocked_class_flags[];
extern u8 D_801EF370[];
extern const u8 D_801EF3B8[];
extern u8 D_80191010[];
extern CharacterRecord56 D_80193BC0_copy[];
extern u8 D_80193BD1[][0x38];

void bzero(void *dest, s32 bytes);
s32 func_000bedb8(s32 member, s32 new_class);
unsigned char D_8016F520(int);
u8 item_get_category(s32 item_id);
s32 equipment_is_weapon(s32 equipment_id);
int func_0016B6FC(int);
unsigned char func_00195410_helper(int);
u8 class_get_leadership(s32 primary_class, s32 secondary_class);
unsigned char D_8016DEC4(int, int);
u8 func_000bea90(u8 squad_index);
unsigned char D_8016D200(int, int);
s32 inventory_find_item_index(s32 item);
u8 class_get_item_capacity(s32 primary, s32 secondary);
int army_resolve_squad_movement_type(u8, u8, u8, u8, u8);
int func_0016B088(u8, u8, u8, u8, u8);

#define EXCLUDED_RELATED_CLASS(id) \
    (((id) & 0xFF) == 0 || ((((id) & 0xFF) != 0) & (((id) & 0xFF) >= 0x2A)))
/* Direct address views retain the original relocation-free table lookups. */
#define GROUP_STATE (*(ArmyOrgWorkspace **)0x80196AF8U)
#define CLASS_BYTES ((const u8 (*)[2])0x801EF2CCU)

s32 func_000bbd50(s32 class_id)
{
    u32 index;
    s32 result;

    index = class_id & 0xFF;
    if (index >= 0x51U) {
        result = 0;
    } else {
        result = CLASS_BYTES[index][0] & 0xF;
    }
    return result;
}

s32 func_000bbd80(s32 class_id)
{
    u32 index;
    u8 result;

    index = class_id & 0xFF;
    if (index >= 0x51U) {
        result = 0;
    } else {
        result = CLASS_BYTES[index][1];
    }
    return result;
}

static inline u16 class_category_bits(const u16 *table, u8 id)
{
    if (id >= 0x51)
        return 0;
    return ((const u8 *)&table[id])[1];
}

u16 func_000bbdac(u16 category)
{
    s32 increment;
    s32 index, class_slot, count;
    u8 effective_class;
    u8 *state;
    CharacterRecord56 *record;
    u16 mask;
    u16 class_count;
    u16 *table, *entry;
    u16 *roster_table;
    /* The category list supplies one-based IDs from 1 through 9. */
    mask = 1u << (category - 1);
    bzero(g_army_org_workspace + CURRENT_COUNTS, COUNT_ARRAY_BYTES);
    index = 1;
    bzero(g_army_org_workspace + ELIGIBLE_COUNTS, COUNT_ARRAY_BYTES);
    count = 0;
    table = g_class_change_table;
    entry = table + index;
    if (*entry != 0xFFFF) {
        u16 *rows = table;
        int end_marker = 0xFFFF;
        u8 *output = g_army_org_workspace;
        do {
            if ((g_unlocked_class_flags[index / 8] & D_801EF370[index % 8]) &&
                (mask & class_category_bits(rows, index))) {
                *(u16 *)(output + CLASS_IDS) = index;
                output += 2;
                count++;
            }
            entry++;
            index++;
        } while (*entry != end_marker);
    }
    index = 1;
    roster_table = g_class_change_table;

    state = g_army_org_workspace;
    record = &g_player_character_records[1];
    {
        CharacterRecord *character;
        u8 primary;
    next_member:
        character = &record->record;
        primary = character->primary_class_id;

        if (primary) {
            u8 mapped = D_801EF3B8[primary];
            effective_class = character->secondary_class_id;
            if (mapped && g_class_records[primary].related_class_id == effective_class)
                effective_class = mapped;
            if (mask & class_category_bits(roster_table, effective_class)) {
                increment = 1;

                for (class_slot = 0; class_slot < count; class_slot++) {
                    if (*(u16 *)(class_slot * 2 + state + CLASS_IDS) == (u8)effective_class) {
                        increment = 0;
                        break;
                    }
                }
                if ((u16)mask || *(u16 *)(state + SELECTED_CLASS) == effective_class) {
                    u8 *dest = state + class_slot * 2;
                    *(u16 *)(dest + CLASS_IDS) = effective_class;
                    (*(u16 *)(dest + CURRENT_COUNTS))++;
                    (*(u16 *)(dest + ELIGIBLE_COUNTS))++;
                    increment += count;
                    count = increment;
                }
            }
        }
        record++;
        if (++index < PLAYER_CHARACTER_TABLE_COUNT) {
            goto next_member;
        }
    }
    class_count = (u16)count;
    ((u16 *)ARMY_ORG_WORKSPACE->list_entries)[count] = 0;
    for (index = 1; index < PLAYER_CHARACTER_TABLE_COUNT; index++) {
        CharacterRecord *character = &g_player_character_records[index].record;
        u8 primary = character->primary_class_id;
        effective_class = character->secondary_class_id;
        if (primary) {
            s32 member_class;
            u8 mapped = D_801EF3B8[primary];
            if (mapped && g_class_records[primary].related_class_id == effective_class)
                effective_class = mapped;

            class_slot = 0;
            if (class_slot < count) {
                u8 candidate;
                member_class = (u8)effective_class;
            next_class:
                candidate = g_army_org_workspace[class_slot * 2 + CLASS_ID_LOW_BYTE];
                increment = member_class != candidate;
                if (increment && (u8)func_000bedb8((u8)index, candidate)) {
                    u8 *workspace = g_army_org_workspace;
                    s32 offset = class_slot * 2;
                    (*(u16 *)(offset + workspace + ELIGIBLE_COUNTS))++;
                }
                if (++class_slot < count) {
                    goto next_class;
                }
            }
        }
    }
    return class_count;
}

static inline int first_set_bit(u16 bits)
{
    int bit = 0;
    if (bits) {
        do {
            if ((bits >> bit) & 1)
                break;
            bit++;
        } while (1);
        bit++;
    }
    return bit - 1;
}

u16 func_000bc0bc(void)
{
    u8 seen[8];
    u32 category_cursor;
    u16 *entry;
    int index, category, count;
    u16 *table;
    bzero(seen, sizeof(seen));
    table = g_class_change_table;
    index = 1;
    count = 0;
    entry = &table[index];
    if (*entry != 0xFFFF) {
        u16 *rows;
        int combined_mask, end_marker;
        rows = table;
        combined_mask = 3;
        category_cursor = (u32)seen;
        end_marker = 0xFFFF;
        do {
            if (g_unlocked_class_flags[index / 8] & D_801EF370[index % 8]) {
                u16 mask = class_category_bits(rows, index);
                if (mask != 0) {
                    if (mask == combined_mask) {
                        category = first_set_bit(1);
                        if (category >= 0 && !((u8 *)category_cursor)[category]) {
                            ((u8 *)category_cursor)[category]++;
                            count++;
                        }
                        category = first_set_bit(2);
                    } else {
                        category = first_set_bit(mask);
                    }
                    if (category >= 0 && !((u8 *)category_cursor)[category]) {
                        ((u8 *)category_cursor)[category]++;
                        count++;
                    }
                }
            }
            entry++;
            index++;
        } while (*entry != end_marker);
    }
    {
        u32 frame_byte;
        /* KMC reuses the table-address temporary as the packed output index. */
        category_cursor = 0;
        for (index = 0, frame_byte = (u32)seen; index < 9; index++, frame_byte++) {
            /* The ninth byte is the high byte of the return address saved in this frame. */
            if (*(u8 *)frame_byte) {
                (g_army_org_workspace + category_cursor++)[0x1E00] = index + 1;
            }
        }
    }
    return count;
}

u16 func_000bc258(void)
{
    s32 missing;
    s32 squad_index;
    s32 count;

    missing = 0;
    squad_index = 0;
    count = 0;
    ARMY_ORG_WORKSPACE->list_count_1DEC = 0;
    for (; squad_index < ARMY_ORG_PLAYER_SQUAD_LIMIT; squad_index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
        if (squad->leader != ARMY_ORG_EMPTY_SLOT && !(squad->flags & ARMY_ORG_FLAG_LOCKED)) {
            s32 slot;
            for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
                u8 member = squad->members[slot];
                if ((member != ARMY_ORG_EMPTY_SLOT) & (member >= ARMY_ORG_SOLDIER_MEMBER_START)) {
                    s32 soldier_count = func_00040FF4(0, member);
                    u16 soldiers = soldier_count;
                    if ((u8)soldiers && !(D_80191010[member] & 4) && (u8)soldiers != 3) {
                        ((u16 *)ARMY_ORG_WORKSPACE->list_entries)[count++] = member;
                        missing += 3 - (u8)soldier_count;
                    }
                }
            }
        }
    }
    ARMY_ORG_WORKSPACE->list_count_1DEC = count;
    return missing;
}

u16 func_000bc3b8(void)
{
    s32 slot;
    u16 count = 0;
    u16 *output = (u16 *)ARMY_ORG_WORKSPACE->list_entries;
    for (slot = 0; slot < 0x28; slot++) {
        if ((g_item_inventory[slot].field00 != 0) & (g_item_inventory[slot].field03 != 0)) {
            if (D_8016F520(g_item_inventory[slot].field00) == 0) {
                count++;
                *output++ = slot;
            }
        }
    }
    return count;
}

static inline s32 item_matches_filter(u16 filter, u8 category)
{
    if (filter == 6) {
        return (u8)(category - 3) >= 2;
    }
    return (u8)(category - 3) < 2;
}

u16 func_000bc464(u16 filter)
{
    u8 category;
    s32 available;
    u16 count = 0;
    s32 capacity = EQUIPMENT_INVENTORY_CAPACITY;
    s32 item_mode = filter >= 6;
    u16 *output;
    s32 index;
    s32 include_entry;

    if (item_mode) {
        capacity = 40;
    }
    output = (u16 *)ARMY_ORG_WORKSPACE->list_entries;
    for (index = 0; index < capacity; index++) {
        if (item_mode) {
            u16 id = g_item_inventory[index].field00;
            s32 present, stocked;

            available = g_item_inventory[index].field03;
            present = id != 0;
            stocked = available != 0;
            if (!(present & stocked)) {
                continue;
            }
            category = item_get_category(id);
            include_entry = item_matches_filter(filter, category);
        } else {
            u16 id = g_equipment_inventory[index].equipment_id;
            s32 present, stocked;

            available = g_equipment_inventory[index].total_count;
            present = id != 0;
            stocked = available != 0;
            if (!(present & stocked)) {
                continue;
            }
            include_entry = 0;
            category = equipment_get_category(id);
            switch (filter) {
            case 0:
                include_entry += (u8)(category - 21) < 2;
                break;
            case 1:
                include_entry += equipment_is_weapon(id) != 0;
                break;
            case 2:
                include_entry += category == 23;
                break;
            case 3:
                include_entry += (u8)(category - 14) < 2;
                break;
            case 4:
                if ((((u8)(category - 16) < 2) | (category == 18)) ||
                    (u8)(category - 19) < 2) {
                    include_entry++;
                }
                break;
            case 5:
                include_entry += category == 25;
                break;
            }
        }
        if (include_entry) {
            /* KMC keeps the output cursor and count together in this block. */
            do {
                *output++ = index;
                count++;
            } while (0);
        }
    }
    *output = 0;
    return count;
}

void func_000bc684(void)
{
    EquipmentSelector *get_equipment;
    u8 class_id;
    int slot;
    int inventory_index;

    slot = 0;
    get_equipment = g_army_org_default_equipment_getters;
    class_id = ((u8 *)GROUP_STATE)[SELECTED_CLASS + 1];
    do {
        inventory_index = (*get_equipment)(class_id, class_id) & 0xFFFF;
        if (inventory_index != 0) {
            inventory_index = func_0016B6FC(inventory_index);
        } else {
            inventory_index = 0xFFFF;
        }
        get_equipment++;
        ((u16 *)GROUP_STATE->list_entries)[slot] = inventory_index;
        slot++;
    } while (slot < 4);
}

u16 func_000bc718(u16 equipment_id)
{
    u16 count = 0;
    s32 slot;
    u8 category;
    u16 *output;
    if (equipment_id == 0) {
        return 0;
    }
    category = func_00195410_helper(equipment_id);
    output = (u16 *)ARMY_ORG_WORKSPACE->list_entries;
    for (slot = 0; slot < EQUIPMENT_INVENTORY_CAPACITY; slot++) {
        if (g_equipment_inventory[slot].equipment_id != 0 && g_equipment_inventory[slot].total_count != 0 &&
            func_00195410_helper(g_equipment_inventory[slot].equipment_id) == category) {
            count++;
            *output++ = slot;
        }
    }
    *output = 0;
    return count;
}

void func_000bc7e4(s32 clear, s32 keep)
{
    s32 index;
    for (index = 0; index < ARMY_ORG_MEMBER_INIT_COUNT; index++) {
        u8 *member_flags = &ARMY_ORG_WORKSPACE->members[index].flags;
        s32 flags = *member_flags;
        if ((keep & flags) == 0) {
            *member_flags = flags & ~clear;
        }
    }
}

void func_000bc828(s32 clear, s32 keep)
{
    s32 index;
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        s32 flags = squad->flags;
        if ((keep & flags) == 0) {
            squad->flags = flags & ~clear;
        }
    }
}

void func_000bc86c(s32 clear, s32 keep)
{
    s32 index;
    for (index = 0; index < ARMY_ORG_ACTIVE_LEGION_LIMIT; index++) {
        ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[index];
        s32 flags = legion->flags;
        if ((keep & flags) == 0) {
            legion->flags = flags & ~clear;
        }
    }
}

static inline u8 character_is_available(const CharacterRecord *character)
{
    u8 available = 1;

    if (!character->primary_class_id ||
        (character->status_flags & CHARACTER_STATUS_PETRIFIED) || !character->hp) {
        available = 0;
    }
    return available;
}

u16 func_000bc8b0(void)
{
    s32 index;
    s32 offset;
    u16 count;

    for (count = 0, index = 1, offset = ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members) + sizeof(ArmyOrgMember);
         index < PLAYER_CHARACTER_TABLE_COUNT;
         offset += sizeof(ArmyOrgMember), index++) {
        CharacterRecord *character = &g_player_character_records[index].record;
        ArmyOrgMember *member = (ArmyOrgMember *)(g_army_org_workspace + offset);
        u8 primary = character->primary_class_id;
        u8 secondary = character->secondary_class_id;

        if (secondary && !(member->flags & 0xA) && class_get_leadership(primary, secondary)) {
            if ((u8)character_is_available(character)) {
                count++;
            }
        }
    }
    return count;
}

static inline int find_unit(u8 character)
{
    int unit, member;
    for (unit = 0; unit < ARMY_ORG_PLAYER_SQUAD_LIMIT; unit++) {
        ArmyOrgSquad *record = &ARMY_ORG_WORKSPACE->squads[unit];
        if (record->leader != ARMY_ORG_EMPTY_SLOT) {
            for (member = 0; member < ARMY_ORG_SQUAD_FORMATION_SLOTS; member++) {
                if (record->members[member] == character) {
                    return unit;
                }
            }
        }
    }
    return 0xFF;
}

static inline int related_class(u32 primary)
{
    u32 override = ((u8 *)0x801EF3B8)[primary];
    if (override == 0) {
        return ((CharacterClassRecord *)0x80187C14U)[primary].related_class_id;
    }
    return override;
}

s32 func_000bc984(void)
{
    int character, count;
    for (character = 0, count = 0; character < ARMY_ORG_MEMBER_INIT_COUNT; character++) {
        CharacterRecord *record = &g_player_character_records[character].record;
        u8 *flags = &ARMY_ORG_WORKSPACE->members[character].flags;
        u32 primary = record->primary_class_id;
        u32 secondary = record->secondary_class_id;
        u32 related = related_class(primary);
        if ((character == 0) | (character >= PLAYER_CHARACTER_TABLE_COUNT)) {
            *flags |= 0x80;
        } else if ((u8)secondary != 0) {
            if (*flags & ARMY_ORG_FLAG_LOCKED) {
                *flags |= 0x80;
            } else {
                if (*flags & ARMY_ORG_FLAG_ASSIGNED) {
                    ArmyOrgSquad *unit = &ARMY_ORG_WORKSPACE->squads[(u8)find_unit(character)];
                    if (unit->members[unit->leader] == character) {
                        *flags |= 0x80;
                        continue;
                    }
                    if (secondary - 0x24U < 3 ||
                        (secondary >= 0x2A && EXCLUDED_RELATED_CLASS(related))) {
                        *flags |= 0x80;
                        continue;
                    }
                } else if (secondary - 0x24U < 3 ||
                           ((u8)secondary >= 0x2A && EXCLUDED_RELATED_CLASS(related))) {
                    *flags |= 0x80;
                    continue;
                }
                /* KMC barrier: preserves loop-depth register weighting for count. */
                do {
                    *flags &= 0x7F;
                    count++;
                } while (0);
            }
        }
    }
    return (u16)count;
}

u16 func_000bcb90(void)
{
    s32 index;
    s32 count;
    CharacterRecord56 *character;
    for (index = 0, count = 0, character = D_80193BC0_copy; index < ARMY_ORG_MEMBER_INIT_COUNT; character++, index++) {
        u8 *member_flags = &ARMY_ORG_WORKSPACE->members[index].flags;
        if (index == 0 || index >= PLAYER_CHARACTER_TABLE_COUNT) {
            *member_flags |= 0x80;
        } else {
            u8 flags = *member_flags;
            if ((flags & ARMY_ORG_FLAG_LOCKED) || character->record.primary_class_id >= 0x51) {
                *member_flags = flags | 0x80;
            } else {
                *member_flags = flags & 0x7F;
                count++;
            }
        }
    }
    return count;
}

u16 func_000bcc28(void)
{
    s32 index;
    u16 count;
    for (index = 0, count = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        u8 leader;
        if (squad->leader == ARMY_ORG_EMPTY_SLOT) {
            continue;
        }
        leader = squad->members[squad->leader];
        if (squad->flags & (ARMY_ORG_FLAG_ASSIGNED | ARMY_ORG_FLAG_LOCKED)) {
            continue;
        }
        if (D_8016DEC4(D_80193BD1[leader][0], D_80193BD1[leader][1]) != 2) {
            continue;
        }
        if (character_is_available(&D_80193BC0_copy[squad->members[squad->leader]].record) != 0) {
            count++;
        }
    }
    return count;
}

u16 func_000bcd40(void)
{
    s32 index;
    s32 count;
    for (index = 0, count = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        if (squad->leader != ARMY_ORG_EMPTY_SLOT) {
            if (func_000bea90(index) != 0) {
                squad->flags |= 0x80;
            } else {
                count++;
            }
        }
    }
    return count;
}

u16 army_org_get_squad_item_capacity(u8 squad_index)
{
    s32 sum = 0;
    s32 slot = 0;
    for (; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u8 member = ARMY_ORG_WORKSPACE->squads[squad_index].members[slot];
        if (member != ARMY_ORG_EMPTY_SLOT) {
            u8 primary;
            u8 secondary;
            if (member == 0 || member >= PLAYER_CHARACTER_TABLE_COUNT) {
                primary = 1;
                secondary = 1;
            } else {
                CharacterRecord56 *character = &D_80193BC0_copy[member];
                primary = character->record.primary_class_id;
                secondary = character->record.secondary_class_id;
            }
            sum += D_8016D200(primary, secondary);
        }
    }
    return sum;
}

u16 func_000bceb0(void)
{
    u16 count = 0;
    s32 slot;
    for (slot = 0; slot < 0x28; slot++) {
        if (g_item_inventory[slot].field00 != 0) {
            count++;
        }
    }
    return count;
}

static inline int member_capacity(u8 squad_index)
{
    int slot, capacity;
    capacity = 0;
    for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u32 character = GROUP_STATE->squads[squad_index].members[slot];
        if (character != ARMY_ORG_EMPTY_SLOT) {
            u8 primary, secondary;
            if ((character == 0) | (character >= PLAYER_CHARACTER_TABLE_COUNT)) {
                primary = secondary = 1;
            } else {
                CharacterRecord *record = &g_player_character_records[character].record;
                primary = record->primary_class_id;
                secondary = record->secondary_class_id;
            }
            capacity += class_get_item_capacity(primary, secondary);
        }
    }
    return capacity;
}

void army_org_update_squad_item_capacity(s32 squad_index)
{
    int capacity, read_slot, write_slot;
    ArmyOrgSquad *squad = &GROUP_STATE->squads[(u16)squad_index];
    capacity = member_capacity(squad_index);
    for (read_slot = 0, write_slot = 0; read_slot < ARMY_ORG_SQUAD_ITEM_SLOTS; read_slot++) {
        u16 item = squad->items[read_slot];
        if (item != 0) {
            squad->items[write_slot++] = item;
        }
    }
    for (read_slot = (u16)capacity; read_slot < ARMY_ORG_SQUAD_ITEM_SLOTS; read_slot++) {
        u16 item = squad->items[read_slot];
        if (item != 0) {
            u16 stock = inventory_find_item_index(item);
            g_item_inventory[stock].field02--;
            GROUP_STATE->squads[(u16)squad_index].items[read_slot] = 0;
        }
    }
    GROUP_STATE->squads[(u16)squad_index].item_count = capacity;
}

u16 func_000bd0d8(u16 squad_index)
{
    u8 legion_index = ARMY_ORG_WORKSPACE->squads[squad_index].legion;
    u32 address = (u32)ARMY_ORG_WORKSPACE->legions + legion_index * sizeof(ArmyOrgLegion);
    s32 slot;
    if (legion_index != ARMY_ORG_EMPTY_SLOT) {
        /* The search covers nine bytes starting at the five squad slots. */
        for (slot = 0; slot < 9; slot++) {
            if (((u8 *)(address + slot))[ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads)] == squad_index) {
                return slot;
            }
        }
    }
    return 0xFF;
}

/* Collect member class results for the selected nine-slot assignment. */
int army_org_get_squad_movement_type(int assignment_index)
{
    u8 values[5];
    int index;
    u8 *clear_output;
    u8 *output;
    u8 *end;
    ArmyOrgSquad *entry;
    u8 character_index;
    CharacterRecord56 *characters;
    CharacterRecord56 *character;
    u8 result;

    index = 4;
    clear_output = &values[4];
    assignment_index &= 0xFFFF;
    entry = &GROUP_STATE->squads[assignment_index];
    do {
        *clear_output = 0;
        index--;
        clear_output--;
    } while (index >= 0);

    index = 0;
    characters = g_player_character_records;
    output = values;
    end = values + 5;
    for (; index < ARMY_ORG_SQUAD_FORMATION_SLOTS; index++) {
        character_index = entry->members[index];
        if ((character_index != ARMY_ORG_EMPTY_SLOT) & ((int)output < (int)end)) {
            if (character_index >= PLAYER_CHARACTER_TABLE_COUNT) {
                character = g_player_character_records;
            } else {
                character = (CharacterRecord56 *)(character_index * sizeof(*characters) + (u32)characters);
            }
            result = class_get_movement_type(character->record.primary_class_id,
                                   character->record.secondary_class_id);
            *output = result;
            output++;
        }
    }

    return army_resolve_squad_movement_type(values[0], values[1], values[2], values[3],
                         values[4]) & 0xFF;
}

int func_000bd26c(int legion_index)
{
    u8 values[5];
    int index;
    u8 *output;
    ArmyOrgLegion *entry;
    u8 squad_index;
    int sentinel;

    index = 0;
    sentinel = ARMY_ORG_EMPTY_SLOT;
    output = values;
    legion_index &= 0xFFFF;
    entry = &GROUP_STATE->legions[legion_index];
    do {
        squad_index = entry->squads[index];
        if (squad_index != sentinel) {
            *output = ARMY_ORG_WORKSPACE->squads[squad_index].field_1D;
        } else {
            *output = 0;
        }
        index++;
        output++;
    } while (index < ARMY_ORG_LEGION_SQUAD_SLOTS);

    return func_0016B088(values[0], values[1], values[2], values[3],
                         values[4]) & 0xFF;
}

int func_000bd318(int legion_index)
{
    int count;
    int index;
    ArmyOrgLegion *entry;

    count = 11;
    index = 0;
    legion_index &= 0xFFFF;
    entry = &GROUP_STATE->legions[legion_index];
    do {
        count -= entry->squads[index] != ARMY_ORG_EMPTY_SLOT;
        index++;
    } while (index < ARMY_ORG_LEGION_SQUAD_SLOTS);

    return count & 0xFF;
}

s32 func_000bd36c(u16 current, u16 maximum)
{
    s32 remaining;
    s32 limit;

    if (current == maximum) {
        return 0;
    }
    limit = maximum;
    if (current == 0) {
        return 11;
    }
    remaining = limit / 10U;
    remaining = 9 - current / (u32)(u16)remaining;
    return remaining < 0 ? 0 : remaining + 1;
}
