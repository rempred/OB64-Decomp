#include "game/army_org.h"
#include "game/army_org_menu_list.h"
#include "game/army_records.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/member_sprite_count.h"

enum {
    SAVED_FLAG_ACTIVE_MASK = 0x81,
    SAVED_FLAG_ACTIVE = 0x01,
    SAVED_FLAG_LOCKED = 0x04,
    SAVED_FLAG_CLEAR_ACTIVE_MASK = 0x7E,
    MENU_LIST_SENTINEL = 15
};

extern u8 D_80196AD7[];
extern u8 D_80196AA7[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];

u8 class_get_unit_size(int primary, int secondary);
u16 army_org_get_squad_item_capacity(u8 squad);
void func_000c43d8(u8 squad);
u8 func_000bac44(u8 squad);
void bzero(void *dest, s32 size);

static inline void unpack_order(void)
{
    u8 order[ARMY_ORG_PLAYER_SQUAD_LIMIT];
    u8 *cursor;
    u8 *dest;
    int index;
    u8 empty = ARMY_ORG_EMPTY_SLOT;

    cursor = g_army_squad_order;
    dest = order;
    do {
        *dest++ = *cursor;
        *cursor++ = empty;
    } while ((s32)cursor < (s32)(g_army_squad_order + ARMY_ORG_PLAYER_SQUAD_LIMIT));

    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        u8 squad = order[index];
        if (squad < (u32)ARMY_ORG_PLAYER_SQUAD_LIMIT && g_army_squad_order[squad] == ARMY_ORG_EMPTY_SLOT) {
            g_army_squad_order[squad] = index;
        }
    }
}

void army_org_unpack_workspace(void)
{
    u8 unused_order[ARMY_ORG_PLAYER_SQUAD_LIMIT];
    int index;
    int slot;
    ArmyOrgSquad *squad;
    ArmyOrgLegion *legion;
    ArmyOrgMember *member;
    int selected;

    unpack_order();
    /* Retail code initializes this stack array before unpacking the menu tables. */
    {
        int empty = ARMY_ORG_EMPTY_SLOT;
        index = ARMY_ORG_PLAYER_SQUAD_LIMIT - 1;
        do {
            unused_order[index] = empty;
        } while (--index >= 0);
    }

    army_org_get_workspace()->squad_count = 0;
    army_org_get_workspace()->independent_squads = 0;
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        squad = &army_org_get_workspace()->squads[index];
        squad->leader = ARMY_ORG_EMPTY_SLOT;
        squad->source = ARMY_ORG_EMPTY_SLOT;
        squad->flags = 0;
    }

    army_org_get_workspace()->legion_count = 0;
    for (index = 0; index < ARMY_ORG_LEGION_CAPACITY; index++) {
        legion = &army_org_get_workspace()->legions[index];
        legion->flags = 0;
        legion->count = 0;
        legion->source = ARMY_ORG_EMPTY_SLOT;
    }

    army_org_get_workspace()->free_members = 0;
    army_org_get_workspace()->member_count = 0;
    for (index = 0; index < ARMY_ORG_MEMBER_INIT_COUNT; index++) {
        member = &army_org_get_workspace()->members[index];
        member->flags = 0;
    }

    for (index = 0; index < CHARACTER_TABLE_CAPACITY; index++) {
        if (g_player_character_records[index].record.primary_class_id) {
            CharacterRecord *record;
            u8 primary;
            u8 secondary;

            member = &army_org_get_workspace()->members[index];
            record = &g_player_character_records[index].record;
            primary = record->primary_class_id;
            secondary = record->secondary_class_id;
            /* Retail repeats the nonzero class check after reading the record. */
            if (primary) {
                army_org_get_workspace()->member_count++;
                if (class_get_unit_size(primary, secondary) == 2) {
                    member->kind = 3;
                } else {
                    member->kind = 1;
                }
            }
        }
    }

    army_org_get_workspace()->free_members = army_org_get_workspace()->member_count;
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        SquadRecord *saved = &g_squad_records[index];

        selected = index;
        if ((saved->flags & SAVED_FLAG_ACTIVE_MASK) != SAVED_FLAG_ACTIVE) {
            continue;
        }
        squad = &army_org_get_workspace()->squads[index];
        squad->flags = 0;
        slot = ARMY_ORG_SQUAD_FORMATION_SLOTS - 1;
        if (saved->flags & SAVED_FLAG_LOCKED) {
            squad->flags = ARMY_ORG_FLAG_LOCKED;
        }
        {
            /* Decrementing a shifted view preserves retail's base+8 / offset+4 store loop. */
            ArmyOrgSquad *slot_view = (ArmyOrgSquad *)((u8 *)squad + (ARMY_ORG_SQUAD_FORMATION_SLOTS - 1));
            for (; slot >= 0; slot--, slot_view = (ArmyOrgSquad *)((u8 *)slot_view - 1)) {
                slot_view->members[0] = ARMY_ORG_EMPTY_SLOT;
            }
        }
        for (slot = ARMY_ORG_SQUAD_ITEM_SLOTS - 1; slot >= 0; slot--) {
            squad->items[slot] = 0;
        }
        for (slot = 0; slot < ARMY_ORG_SQUAD_MEMBER_SLOTS; slot++) {
            if (saved->members[slot]) {
                if (slot == 0) {
                    squad->leader = saved->positions[0];
                }
                squad->members[saved->positions[slot]] = saved->members[slot];
                member = &army_org_get_workspace()->members[saved->members[slot]];
                if (saved->members[slot] >= ARMY_ORG_SOLDIER_MEMBER_START) {
                    member->flags = ARMY_ORG_FLAG_SOLDIER | ARMY_ORG_FLAG_ASSIGNED;
                } else {
                    member->flags = ARMY_ORG_FLAG_ASSIGNED;
                    army_org_get_workspace()->free_members--;
                }
                if (squad->flags & ARMY_ORG_FLAG_LOCKED) {
                    member->flags |= ARMY_ORG_FLAG_LOCKED;
                }
            }
        }
        slot = 0;
        squad->item_count = 0;
        for (; slot < ARMY_ORG_SQUAD_ITEM_SLOTS; slot++) {
            squad->items[slot] = saved->items[slot];
            if (squad->items[slot]) {
                squad->item_count++;
            }
        }
        squad->item_count = army_org_get_squad_item_capacity((u8)selected);
        squad->number = saved->number;
        squad->field_1D = saved->field_18;
        squad->field_1E = saved->field_17;
        squad->field_1F = saved->field_0C;
        squad->source = index;
        saved->flags &= SAVED_FLAG_CLEAR_ACTIVE_MASK;
        army_org_get_workspace()->independent_squads++;
        army_org_get_workspace()->squad_count++;
    }

    for (index = 0; index < ARMY_ORG_ACTIVE_LEGION_LIMIT; index++) {
        LegionRecord *saved = &g_legion_records[index];

        selected = index;
        if ((saved->flags & SAVED_FLAG_ACTIVE_MASK) != SAVED_FLAG_ACTIVE) {
            continue;
        }
        legion = &army_org_get_workspace()->legions[index];
        legion->count = 0;
        legion->flags = 0;
        if (saved->flags & SAVED_FLAG_LOCKED) {
            legion->flags = ARMY_ORG_FLAG_LOCKED;
        }
        for (slot = 0; slot < ARMY_ORG_LEGION_SQUAD_SLOTS; slot++) {
            u8 squad_index = saved->squads[slot];
            if (squad_index != ARMY_ORG_EMPTY_SLOT) {
                legion->squads[slot] = squad_index;
                army_org_get_workspace()->squads[squad_index].legion = selected;
                army_org_get_workspace()->squads[legion->squads[slot]].flags = ARMY_ORG_FLAG_ASSIGNED;
                if (saved->flags & SAVED_FLAG_LOCKED) {
                    army_org_get_workspace()->squads[legion->squads[slot]].flags |= ARMY_ORG_FLAG_LOCKED;
                }
                army_org_get_workspace()->independent_squads--;
                func_000c43d8(legion->squads[slot]);
                legion->count++;
            }
        }
        legion->number = saved->number;
        legion->capacity = 1 + army_org_count_squad_soldier_slots(legion->squads[0]);
        legion->field_0A = saved->move_type;
        legion->field_0B = saved->field_0A;
        legion->field_0C = saved->field_07;
        legion->field_07 = saved->formation;
        legion->source = index;
        saved->flags &= SAVED_FLAG_CLEAR_ACTIVE_MASK;
        army_org_get_workspace()->legion_count++;
    }

    for (index = 0; index < 3; index++) {
        for (slot = 0; slot < 6; slot++) {
            u8 packed = D_80196AD7[index * 6 + slot];
            if ((packed & MENU_LIST_SENTINEL) == MENU_LIST_SENTINEL) {
                D_80193A51[index].values[slot] = MENU_LIST_SENTINEL;
                break;
            }
            D_80193A51[index].flags[slot] = packed >> 7;
            D_80193A51[index].values[slot] = packed & MENU_LIST_SENTINEL;
        }
        D_80193A51[index].last = slot - 1;
    }

    for (index = 0; index < 8; index++) {
        for (slot = 0; slot < 6; slot++) {
            u8 packed = D_80196AA7[index * 3 + slot / 2];
            int flag;

            if (slot & 1) {
                packed = (s8)packed >> 4;
            }
            if ((packed & MENU_LIST_SENTINEL) == MENU_LIST_SENTINEL) {
                D_801939E9[index].values[slot] = MENU_LIST_SENTINEL;
                break;
            }
            flag = (packed >> 3) & 1;
            packed &= 7;
            D_801939E9[index].flags[slot] = flag;
            D_801939E9[index].values[slot] = packed;
        }
        D_801939E9[index].last = slot - 1;
    }

    for (index = ARMY_ORG_SOLDIER_MEMBER_START; index < ARMY_ORG_SOLDIER_MEMBER_END; index++) {
        member = &army_org_get_workspace()->members[index];
        if ((u8)func_00040FF4(0, index) && !(member->flags & ARMY_ORG_FLAG_SOLDIER)) {
            g_player_soldier_hp_table[index] = 0;
            D_80191010[index] = 0;
        }
    }
}

static inline void rebuild_order(void)
{
    u8 order[30], *dest, *source;
    int count, index;
    u8 empty = 0xFF;
    u8 *base = order;
    source = g_army_squad_order;
    dest = base;
    do {
        *dest++ = *source;
        *source++ = empty;
    } while ((s32)source < (s32)(g_army_squad_order + 30));
    count = 0;
    for (index = 0; index < 30; index++) {
        int squad = base[index];
        if (squad < 30U && g_army_squad_order[squad] == 0xFF) {
            g_army_squad_order[squad] = count++;
        }
    }
}

void func_000c1d68(void)
{
    u8 order[ARMY_ORG_PLAYER_SQUAD_LIMIT];
    int index, slot, count, position, packed_offset;
    for (index = 0; index < PLAYER_CHARACTER_TABLE_COUNT; index++) {
        CharacterRecord56 *character = &g_player_character_records[index];
        character->record.status_flags &= ~CHARACTER_STATUS_SQUAD_LEADER;
    }
    {
        int empty = ARMY_ORG_EMPTY_SLOT;
        index = ARMY_ORG_PLAYER_SQUAD_LIMIT - 1;
        do {
            order[index] = empty;
        } while (--index >= 0);
    }
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++) {
        ArmyOrgSquad *squad = &ARMY_ORG_WORKSPACE->squads[index];
        SquadRecord *saved;
        int source;
        u8 flags;
        if (squad->leader == ARMY_ORG_EMPTY_SLOT)
            continue;
        source = squad->source;
        if (source == ARMY_ORG_EMPTY_SLOT) {
            for (slot = 0; slot < 50; slot++) {
                if (!(g_squad_records[slot].flags & 1))
                    break;
            }
            source = slot;
            bzero(&g_squad_records[source], sizeof(SquadRecord));
        }
        order[func_000bac44(index)] = source;
        if (squad->legion != ARMY_ORG_EMPTY_SLOT) {
            for (slot = 0; slot < ARMY_ORG_LEGION_SQUAD_SLOTS; slot++) {
                if (ARMY_ORG_WORKSPACE->legions[squad->legion].squads[slot] == index)
                    ARMY_ORG_WORKSPACE->legions[squad->legion].squads[slot] = source;
            }
        }
        saved = &g_squad_records[source];
        for (slot = 0; slot < ARMY_ORG_SQUAD_MEMBER_SLOTS; slot++) {
            saved->members[slot] = 0;
            saved->positions[slot] = 0;
        }
        count = 1;
        for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
            u8 member = squad->members[slot];
            position = count;
            if (member != ARMY_ORG_EMPTY_SLOT) {
                if (slot == squad->leader) {
                    CharacterRecord56 *character = &g_player_character_records[member];
                    position = 0;
                    character->record.status_flags |= CHARACTER_STATUS_SQUAD_LEADER;
                }
                member = squad->members[slot];
                count += position != 0;
                saved->positions[position] = slot;
                saved->members[position] = member;
            }
        }
        bzero(saved->items, 10);
        packed_offset = 0;
        for (slot = 0; slot < ARMY_ORG_SQUAD_ITEM_SLOTS; slot++) {
            u16 item = squad->items[slot];
            if (item)
                saved->items[packed_offset++] = item;
        }
        flags = saved->flags;
        saved->number = squad->number;
        saved->field_18 = squad->field_1D;
        saved->field_17 = squad->field_1E;
        saved->field_0C = squad->field_1F;
        saved->flags = flags | 1;
        if (squad->flags & ARMY_ORG_FLAG_LOCKED)
            saved->flags = flags | 5;
    }
    for (index = 0; index < ARMY_ORG_ACTIVE_LEGION_LIMIT; index++) {
        ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[index];
        LegionRecord *saved;
        int source;
        u8 flags;
        if (!legion->count)
            continue;
        source = legion->source;
        if (source == ARMY_ORG_EMPTY_SLOT) {
            for (slot = 0; slot < 10; slot++) {
                if (!(g_legion_records[slot].flags & 1)) {
                    count = 0;
                    {
                        int reserved;
                        for (reserved = 0; reserved < 6; reserved++) {
                            ArmyOrgLegion *other = &ARMY_ORG_WORKSPACE->legions[reserved];
                            if (other->count && other->source == slot)
                                count++;
                        }
                    }
                    if (!count)
                        break;
                }
            }
            source = slot;
            g_army_legion_order[index] = source;
            bzero(&g_legion_records[source], sizeof(LegionRecord));
        }
        saved = &g_legion_records[source];
        for (slot = 0; slot < ARMY_ORG_LEGION_SQUAD_SLOTS; slot++) {
            saved->squads[slot] = legion->squads[slot];
            if (!slot)
                g_squad_records[legion->squads[0]].flags |= 2;
        }
        flags = saved->flags;
        saved->number = legion->number;
        saved->move_type = legion->field_0A;
        saved->field_0A = legion->field_0B;
        saved->field_07 = legion->field_0C;
        saved->formation = legion->field_07;
        saved->flags = flags | 1;
        if (legion->flags & ARMY_ORG_FLAG_LOCKED)
            saved->flags = flags | 5;
    }
    for (index = 0; index < ARMY_ORG_PLAYER_SQUAD_LIMIT; index++)
        g_army_squad_order[index] = order[index];
    rebuild_order();

    /* Pack the three byte lists, followed by the eight nibble lists. */
    {
        u8 *bytes = D_80196AD7;
        int group_offset;
        MenuList *list;
        for (group_offset = 0, list = D_80193A51; group_offset < 18; group_offset += 6, list++) {
            int start;
            slot = 0;
            start = group_offset;
            for (; slot < 6; slot++) {
                u8 *dest = (u8 *)((start + slot) + (u32)bytes);
                u32 value = list->values[slot] & 15;
                u8 packed;
                if (list->flags[slot])
                    packed = value | 0x80;
                else
                    packed = value;
                *dest = packed;
            }
        }
    }
    {
        u8 *bytes;
        u8 *row;
        packed_offset = 0;
        index = 0;
        bytes = D_80196AA7;
        row = (u8 *)D_801939E9;
        for (; index < 8; index++) {
            s32 end;
            u8 *dest;
            slot = (s32)row;
            end = (s32)row + 6;
            dest = (u8 *)(packed_offset++ + (u32)bytes);
        pack_pair:
            {
                MenuList *entry = (MenuList *)slot;
                u32 low_value;
                int packed_pair, value;
                value = entry->values[1] << 4;
                packed_pair = entry->flags[0];
                low_value = entry->values[0];
                if (packed_pair)
                    value |= 8;
                packed_pair = low_value | value;
                value = entry->flags[1];
                if (!value)
                    value = packed_pair;
                else
                    value = packed_pair | 128;
                *dest = value;
                slot += 2;
            }
            if (slot < end) {
                dest = (u8 *)(packed_offset++ + (u32)bytes);
                goto pack_pair;
            }
            row += sizeof(MenuList);
        }
    }
}
