#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/member_sprite_count.h"

typedef struct MenuSquad {
    u8 number;
    u8 flags;
    u8 legion;
    u8 leader;
    u8 members[9];
    u8 source;
    u8 reserved_0E[15];
    u8 field_1D;
    u8 field_1E;
    u8 field_1F;
    u8 item_count;
    u8 reserved_21;
    u16 items[10];
} MenuSquad;

typedef struct MenuLegion {
    u8 number;
    u8 flags;
    u8 squads[5];
    u8 field_07;
    u8 count;
    u8 capacity;
    u8 field_0A;
    u8 field_0B;
    u8 field_0C;
    u8 source;
} MenuLegion;

typedef struct MenuMember {
    u8 flags;
    u8 kind;
} MenuMember;

typedef struct Organization {
    u8 reserved_000[0x2C0];
    s32 independent_squads;
    s32 squad_count;
    u8 reserved_2C8[0x5D4 - 0x2C8];
    s32 free_members;
    s32 member_count;
    s32 legion_count;
    u8 reserved_5E0[0x10D4 - 0x5E0];
    MenuLegion legions[12];
    MenuSquad squads[33];
    MenuMember members[256];
} Organization;

typedef struct ArmySquadRecord {
    u8 number;
    u8 flags;
    u8 members[5];
    u8 positions[5];
    u8 field_0C;
    u8 items[10];
    u8 field_17;
    u8 field_18;
} ArmySquadRecord;

typedef struct ArmyLegionRecord {
    u8 number;
    u8 flags;
    u8 squads[5];
    u8 field_07;
    u8 field_08;
    u8 field_09;
    u8 field_0A;
} ArmyLegionRecord;

typedef struct MenuList {
    u8 values[6];
    u8 flags[6];
    u8 last;
} MenuList;

enum {
    PLAYER_SQUAD_LIMIT = 30,
    MENU_LEGION_CAPACITY = 12,
    ACTIVE_LEGION_LIMIT = 10,
    MENU_MEMBER_INIT_COUNT = 220,
    SOLDIER_MEMBER_START = 100,
    SOLDIER_MEMBER_END = 121,
    SQUAD_FORMATION_SLOTS = 9,
    SQUAD_MEMBER_SLOTS = 5,
    SQUAD_ITEM_SLOTS = 10,
    LEGION_SQUAD_SLOTS = 5,
    EMPTY_SLOT = 0xFF,
    SAVED_FLAG_ACTIVE_MASK = 0x81,
    SAVED_FLAG_ACTIVE = 0x01,
    SAVED_FLAG_LOCKED = 0x04,
    SAVED_FLAG_CLEAR_ACTIVE_MASK = 0x7E,
    MENU_FLAG_ASSIGNED = 0x08,
    MENU_FLAG_LOCKED = 0x10,
    MENU_FLAG_SOLDIER = 0x40,
    MENU_LIST_SENTINEL = 15
};

extern ArmySquadRecord g_squad_records[];
extern ArmyLegionRecord g_legion_records[];
extern u8 g_army_squad_order[];
extern MenuList D_80193A51[];
extern MenuList D_801939E9[];
extern u8 D_80196AD7[];
extern u8 D_80196AA7[];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];

u8 class_get_unit_size(int primary, int secondary);
u16 func_000bcdd8(u8 squad);
void func_000c43d8(u8 squad);
u8 army_org_count_squad_soldier_slots(u16 squad);

static inline Organization *army_org_menu(void)
{
    return (Organization *)g_army_org_workspace;
}

static inline void unpack_order(void)
{
    u8 order[PLAYER_SQUAD_LIMIT];
    u8 *cursor;
    u8 *dest;
    int index;
    u8 empty = EMPTY_SLOT;

    cursor = g_army_squad_order;
    dest = order;
    do {
        *dest++ = *cursor;
        *cursor++ = empty;
    } while ((s32)cursor < (s32)(g_army_squad_order + PLAYER_SQUAD_LIMIT));

    for (index = 0; index < PLAYER_SQUAD_LIMIT; index++) {
        u8 squad = order[index];
        if (squad < (u32)PLAYER_SQUAD_LIMIT && g_army_squad_order[squad] == EMPTY_SLOT) {
            g_army_squad_order[squad] = index;
        }
    }
}

void army_org_unpack_workspace(void)
{
    u8 unused_order[PLAYER_SQUAD_LIMIT];
    int index;
    int slot;
    MenuSquad *squad;
    MenuLegion *legion;
    MenuMember *member;
    int selected;

    unpack_order();
    /* Retail code initializes this stack array before unpacking the menu tables. */
    {
        int empty = EMPTY_SLOT;
        index = PLAYER_SQUAD_LIMIT - 1;
        do {
            unused_order[index] = empty;
        } while (--index >= 0);
    }

    army_org_menu()->squad_count = 0;
    army_org_menu()->independent_squads = 0;
    for (index = 0; index < PLAYER_SQUAD_LIMIT; index++) {
        squad = &army_org_menu()->squads[index];
        squad->leader = EMPTY_SLOT;
        squad->source = EMPTY_SLOT;
        squad->flags = 0;
    }

    army_org_menu()->legion_count = 0;
    for (index = 0; index < MENU_LEGION_CAPACITY; index++) {
        legion = &army_org_menu()->legions[index];
        legion->flags = 0;
        legion->count = 0;
        legion->source = EMPTY_SLOT;
    }

    army_org_menu()->free_members = 0;
    army_org_menu()->member_count = 0;
    for (index = 0; index < MENU_MEMBER_INIT_COUNT; index++) {
        member = &army_org_menu()->members[index];
        member->flags = 0;
    }

    for (index = 0; index < CHARACTER_TABLE_CAPACITY; index++) {
        if (g_player_character_records[index].record.primary_class_id) {
            CharacterRecord *record;
            u8 primary;
            u8 secondary;

            member = &army_org_menu()->members[index];
            record = &g_player_character_records[index].record;
            primary = record->primary_class_id;
            secondary = record->secondary_class_id;
            /* Retail repeats the nonzero class check after reading the record. */
            if (primary) {
                army_org_menu()->member_count++;
                if (class_get_unit_size(primary, secondary) == 2) {
                    member->kind = 3;
                } else {
                    member->kind = 1;
                }
            }
        }
    }

    army_org_menu()->free_members = army_org_menu()->member_count;
    for (index = 0; index < PLAYER_SQUAD_LIMIT; index++) {
        ArmySquadRecord *saved = &g_squad_records[index];

        selected = index;
        if ((saved->flags & SAVED_FLAG_ACTIVE_MASK) != SAVED_FLAG_ACTIVE) {
            continue;
        }
        squad = &army_org_menu()->squads[index];
        squad->flags = 0;
        slot = SQUAD_FORMATION_SLOTS - 1;
        if (saved->flags & SAVED_FLAG_LOCKED) {
            squad->flags = MENU_FLAG_LOCKED;
        }
        {
            /* Decrementing a shifted view preserves retail's base+8 / offset+4 store loop. */
            MenuSquad *slot_view = (MenuSquad *)((u8 *)squad + (SQUAD_FORMATION_SLOTS - 1));
            for (; slot >= 0; slot--, slot_view = (MenuSquad *)((u8 *)slot_view - 1)) {
                slot_view->members[0] = EMPTY_SLOT;
            }
        }
        for (slot = SQUAD_ITEM_SLOTS - 1; slot >= 0; slot--) {
            squad->items[slot] = 0;
        }
        for (slot = 0; slot < SQUAD_MEMBER_SLOTS; slot++) {
            if (saved->members[slot]) {
                if (slot == 0) {
                    squad->leader = saved->positions[0];
                }
                squad->members[saved->positions[slot]] = saved->members[slot];
                member = &army_org_menu()->members[saved->members[slot]];
                if (saved->members[slot] >= SOLDIER_MEMBER_START) {
                    member->flags = MENU_FLAG_SOLDIER | MENU_FLAG_ASSIGNED;
                } else {
                    member->flags = MENU_FLAG_ASSIGNED;
                    army_org_menu()->free_members--;
                }
                if (squad->flags & MENU_FLAG_LOCKED) {
                    member->flags |= MENU_FLAG_LOCKED;
                }
            }
        }
        slot = 0;
        squad->item_count = 0;
        for (; slot < SQUAD_ITEM_SLOTS; slot++) {
            squad->items[slot] = saved->items[slot];
            if (squad->items[slot]) {
                squad->item_count++;
            }
        }
        squad->item_count = func_000bcdd8((u8)selected);
        squad->number = saved->number;
        squad->field_1D = saved->field_18;
        squad->field_1E = saved->field_17;
        squad->field_1F = saved->field_0C;
        squad->source = index;
        saved->flags &= SAVED_FLAG_CLEAR_ACTIVE_MASK;
        army_org_menu()->independent_squads++;
        army_org_menu()->squad_count++;
    }

    for (index = 0; index < ACTIVE_LEGION_LIMIT; index++) {
        ArmyLegionRecord *saved = &g_legion_records[index];

        selected = index;
        if ((saved->flags & SAVED_FLAG_ACTIVE_MASK) != SAVED_FLAG_ACTIVE) {
            continue;
        }
        legion = &army_org_menu()->legions[index];
        legion->count = 0;
        legion->flags = 0;
        if (saved->flags & SAVED_FLAG_LOCKED) {
            legion->flags = MENU_FLAG_LOCKED;
        }
        for (slot = 0; slot < LEGION_SQUAD_SLOTS; slot++) {
            u8 squad_index = saved->squads[slot];
            if (squad_index != EMPTY_SLOT) {
                legion->squads[slot] = squad_index;
                army_org_menu()->squads[squad_index].legion = selected;
                army_org_menu()->squads[legion->squads[slot]].flags = MENU_FLAG_ASSIGNED;
                if (saved->flags & SAVED_FLAG_LOCKED) {
                    army_org_menu()->squads[legion->squads[slot]].flags |= MENU_FLAG_LOCKED;
                }
                army_org_menu()->independent_squads--;
                func_000c43d8(legion->squads[slot]);
                legion->count++;
            }
        }
        legion->number = saved->number;
        legion->capacity = 1 + army_org_count_squad_soldier_slots(legion->squads[0]);
        legion->field_0A = saved->field_09;
        legion->field_0B = saved->field_0A;
        legion->field_0C = saved->field_07;
        legion->field_07 = saved->field_08;
        legion->source = index;
        saved->flags &= SAVED_FLAG_CLEAR_ACTIVE_MASK;
        army_org_menu()->legion_count++;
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

    for (index = SOLDIER_MEMBER_START; index < SOLDIER_MEMBER_END; index++) {
        member = &army_org_menu()->members[index];
        if ((u8)func_00040FF4(0, index) && !(member->flags & MENU_FLAG_SOLDIER)) {
            g_player_soldier_hp_table[index] = 0;
            D_80191010[index] = 0;
        }
    }
}
