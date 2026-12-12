#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_records.h"
#include "game/character_equipment.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/member_sprite_count.h"

extern CharacterRecord56 D_80193BC0_copy[];
extern u8 D_80191010[];
extern u16 g_player_soldier_hp_table[];

void bzero(void *memory, s32 bytes);
int D_8016B6FC(int);
int D_8016B738(int);
u8 class_get_unit_size(int primary, int secondary);
unsigned char D_8016D2A8(int, int);

/* The reserve count precedes the three-Soldier value by one byte. */
#define RESERVE_COUNT (((u8 *)g_player_soldier_hp_table)[0xC5])
#define FULL_VALUE (g_player_soldier_hp_table[0x63])

void army_org_compact_squad_order(void) {
    u8 seen[30];
    s32 i;
    s32 n;
    bzero(seen, 30);
    n = 0;
    for (i = 0; i < 30; i++) {
        s32 g = g_army_squad_order[i];
        if (g != 0xFF && ARMY_ORG_WORKSPACE->squads[g].leader != 0xFF) {
            if (++seen[g] == 1) {
                g_army_squad_order[n] = g;
                n++;
            }
        } else {
            g_army_squad_order[n] = 0xFF;
        }
    }
    for (i = 0; i < 30; i++) {
        if (ARMY_ORG_WORKSPACE->squads[i].leader != 0xFF && seen[i] == 0) {
            g_army_squad_order[n] = i;
            n++;
            seen[i]++;
        }
    }
    if (n < 30) {
        g_army_squad_order[n] = 0xFF;
    }
}

void army_org_compact_legion_order(void) {
    u8 seen[10];
    s32 i;
    s32 n;
    bzero(seen, 10);
    n = 0;
    for (i = 0; i < 10; i++) {
        s32 g = g_army_legion_order[i];
        if (g != 0xFF) {
            ArmyOrgLegion *gr = ARMY_ORG_WORKSPACE->legions;
            if (gr[g].count != 0) {
                if (++seen[g] == 1) {
                    g_army_legion_order[n] = g;
                    n++;
                }
                continue;
            }
        }
        g_army_legion_order[n] = 0xFF;
    }
    for (i = 0; i < 10; i++) {
        ArmyOrgLegion *gr = ARMY_ORG_WORKSPACE->legions;
        if (gr[i].count != 0 && seen[i] == 0) {
            g_army_legion_order[n] = i;
            n++;
            seen[i]++;
        }
    }
    if (n < 6) {
        g_army_legion_order[n] = 0xFF;
    }
}

void func_000bb1ec(u8 k) {
    CharacterRecord *c = &D_80193BC0_copy[k].record;
    s32 i;
    u16 id;
    for (i = 0; i < 4; i++) {
        switch (i) {
            case 0:
                id = c->equipment_slot_0;
                c->equipment_slot_0 = 0;
                break;
            case 1:
                id = c->equipment_slot_1;
                c->equipment_slot_1 = 0;
                break;
            case 2:
                id = c->equipment_slot_2;
                c->equipment_slot_2 = 0;
                break;
            default:
                id = c->equipment_slot_3;
                c->equipment_slot_3 = 0;
                break;
        }
        if (id != 0) {
            g_equipment_inventory[(u16)D_8016B6FC(id)].equipped_count--;
        }
    }
}

void func_000bb2f4(u8 *record, u16 slot, s32 value)
{
    CharacterRecord *character = (CharacterRecord *)record;

    switch (slot) {
    case 1:
        character->equipment_slot_0 = value;
        break;
    case 2:
        character->equipment_slot_1 = value;
        break;
    case 3:
        character->equipment_slot_2 = value;
        break;
    case 4:
        character->equipment_slot_3 = value;
        break;
    }
}

/* Get class equipment for the selected character and callback slot. */
u16 army_org_get_default_equipment_slot(s32 table_mode, u8 character_index, u8 slot)
{
    const CharacterRecord *character;
    u32 equipment_id;

    if ((table_mode & 0xFF) == 0) {
        character = &g_player_character_records[character_index].record;
    } else {
        character = &g_scenario_character_records[character_index];
    }

    if (slot == 0) {
        equipment_id = 0;
    } else {
        equipment_id = g_army_org_default_equipment_getters[slot - 1](
            character->primary_class_id, character->secondary_class_id);
    }
    return (u16)equipment_id;
}

/* Read an equipment halfword from the selected persistent character table. */
u16 func_000bb3d8(s32 table_mode, u8 character_index, u8 slot)
{
    const CharacterRecord *character;

    if ((table_mode & 0xFF) == 0) {
        character = &g_player_character_records[character_index].record;
    } else {
        character = &g_scenario_character_records[character_index];
    }

    switch (slot) {
    case 1:
        return character->equipment_slot_0;
    case 2:
        return character->equipment_slot_1;
    case 3:
        return character->equipment_slot_2;
    default:
        return character->equipment_slot_3;
    }
}

/* Read a character's equipment slot, falling back to its class equipment. */
u16 army_org_get_character_equipment(s32 table_mode, s32 character_index, s32 slot)
{
    const CharacterRecord *character;
    u8 primary_class_id;
    u8 secondary_class_id;
    u32 equipment_id;
    u32 callback_slot;

    if ((table_mode & 0xFF) == 0) {
        character = &g_player_character_records[(u8)character_index].record;
    } else {
        character = &g_scenario_character_records[(u8)character_index];
    }

    primary_class_id = character->primary_class_id;
    secondary_class_id = character->secondary_class_id;

    switch ((u8)slot) {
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

    callback_slot = (u8)slot;
    if ((u16)equipment_id == 0 && ((callback_slot != 0) & (callback_slot < 5))) {
        equipment_id = g_army_org_default_equipment_getters[callback_slot - 1](
            primary_class_id, secondary_class_id);
    }
    return (u16)equipment_id;
}

u16 func_000bb584(u8 remove, u16 id) {
    s32 i;
    s32 j;
    s32 count;
    for (i = 0, count = 0; i < ARMY_ORG_PLAYER_SQUAD_LIMIT; i++) {
        ArmyOrgWorkspace *workspace = ARMY_ORG_WORKSPACE;
        ArmyOrgSquad *squad = &workspace->squads[i];
        if (squad->leader == ARMY_ORG_EMPTY_SLOT || (squad->flags & ARMY_ORG_FLAG_LOCKED)) {
            continue;
        }
        for (j = 0; j < 10; j++) {
            u16 *item = (u16 *)((u8 *)squad + j * sizeof(u16) + ARMY_ORG_OFFSETOF(ArmyOrgSquad, items));
            if (*item == id) {
                count++;
                if (remove) {
                    g_item_inventory[(u16)D_8016B738(*item)].field02--;
                    *item = 0;
                }
            }
        }
    }
    return count;
}

static inline u32 stored_slot_equipment(const CharacterRecord *character, u16 slot)
{
    switch ((u8)slot) {
    case 1: return character->equipment_slot_0;
    case 2: return character->equipment_slot_1;
    case 3: return character->equipment_slot_2;
    default: return character->equipment_slot_3;
    }
}

static inline u32 slot_equipment_or_default(u32 slot, u32 character_offset, u32 base, u32 selector_base)
{
    u32 callback_slot, primary, secondary, item;
    const CharacterRecord *character;
    u16 slot_word = slot;
    character = (const CharacterRecord *)(character_offset + base);
    primary = character->primary_class_id;
    secondary = character->secondary_class_id;
    item = stored_slot_equipment(character, (u8)slot_word);
    callback_slot = (u8)slot_word;
    if ((u16)item == 0 && ((callback_slot != 0) & (callback_slot < 5))) {
        item = (*(EquipmentSelector *)(selector_base + callback_slot * sizeof(EquipmentSelector)))(primary, secondary);
    }
    return (u16)item;
}

u16 func_000bb694(u8 remove, u16 equipment)
{
    s32 member;
    s32 slot;
    s32 count;
    CharacterRecord56 *players = g_player_character_records;
    u32 selector_base = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);

    count = 0;
    for (member = 1; member < PLAYER_CHARACTER_TABLE_COUNT; member++) {
        CharacterRecord *record = &players[member].record;
        u8 primary = record->primary_class_id;
        u8 secondary = record->secondary_class_id;

        if (secondary && !(ARMY_ORG_WORKSPACE->members[member].flags & ARMY_ORG_FLAG_LOCKED)) {
            for (slot = 1; slot < 5; slot++) {
                u16 selected = slot_equipment_or_default(slot, (u8)member * sizeof(CharacterRecord56),
                        (u32)players, selector_base);

                if (selected == equipment &&
                        (u16)(*(EquipmentSelector *)(selector_base + slot * sizeof(EquipmentSelector)))(primary, secondary) != selected) {
                    count++;
                    if (remove) {
                        g_equipment_inventory[(u16)inventory_find_equipment_index(selected)].equipped_count--;
                        switch ((u16)slot) {
                        case 1: record->equipment_slot_0 = 0; break;
                        case 2: record->equipment_slot_1 = 0; break;
                        case 3: record->equipment_slot_2 = 0; break;
                        case 4: record->equipment_slot_3 = 0; break;
                        }
                    }
                }
            }
        }
    }
    return count;
}

u8 army_org_get_squad_slot_cost(u16 squad)
{
    int slot = 0;
    u8 count = 0;
    ArmyOrgSquad *entry = &ARMY_ORG_WORKSPACE->squads[squad];

    for (; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u8 member = entry->members[slot];
        if ((member >= ARMY_ORG_SOLDIER_MEMBER_START) & (member != ARMY_ORG_EMPTY_SLOT)) {
            member = 0;
        }
        if (member != ARMY_ORG_EMPTY_SLOT) {
            CharacterRecord *record = &g_player_character_records[member].record;
            if (class_get_unit_size(record->primary_class_id, record->secondary_class_id) == 2) {
                count += 2;
            } else {
                count++;
            }
        }
    }
    return count;
}

int func_000bb9e4(void *state)
{
    const CharacterRecord *character = state;

    return character->primary_class_id >= 0x51;
}

u8 func_000bb9f4(CharacterRecord *c) {
    s32 i;
    s32 bit = 1;
    u8 n;
    for (i = 0, n = 0; i < 4; i++, bit <<= 1) {
        if ((u16)g_army_org_default_equipment_getters[i](c->primary_class_id, c->secondary_class_id) != 0) {
            if (!(D_8016D2A8(c->primary_class_id, c->secondary_class_id) & bit)) {
                n++;
            }
        }
    }
    return n;
}

int func_000bba9c(void *entry) {
    const CharacterRecord *character = entry;
    int result = 1;

    if (character->primary_class_id == 0 ||
        (character->status_flags & CHARACTER_STATUS_PETRIFIED) ||
        character->hp == 0) {
        result = 0;
    }
    return result;
}

unsigned char func_000bbad0(void)
{
    return *(unsigned char *)0x80196AE9;
}

s32 func_000bbadc(u8 *a, u8 *b) {
    s32 r;
    *a = 0;
    *b = 0;
    r = 0;
    if (ARMY_ORG_WORKSPACE->squad_count >= 0x1E) {
        *a = ARMY_ORG_WORKSPACE->squad_count - 0x1D;
        r = 1;
    }
    if (ARMY_ORG_WORKSPACE->member_count >= 0x60) {
        *b = ARMY_ORG_WORKSPACE->member_count - 0x5F;
        r = 1;
    }
    return r;
}

u8 army_org_count_squad_soldier_slots(u16 squad)
{
    u8 count = 0;
    s32 slot;
    ArmyOrgWorkspace *workspace = army_org_get_workspace();

    for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        if (workspace->squads[squad].members[slot] >= ARMY_ORG_SOLDIER_MEMBER_START
            && workspace->squads[squad].members[slot] != ARMY_ORG_EMPTY_SLOT) {
            count++;
        }
    }
    return count;
}

u8 func_000bbb9c(u8 sq) {
    u8 n = 0;
    s32 i;
    ArmyOrgLegion *s = &ARMY_ORG_WORKSPACE->legions[sq];
    for (i = 0; i < 5; i++) {
        if (s->squads[i] != 0xFF) {
            n++;
        }
    }
    return n;
}

u16 army_org_replenish_soldiers_from_reserve(u8 *state)
{
    /* The caller passes the menu state. Retail fetches it again for each list test. */
    u16 assigned = 0;
    int index;

    for (index = 0; index < ARMY_ORG_WORKSPACE->list_count_1DEC; index++) {
        u8 member = (ARMY_ORG_WORKSPACE->list_entries + index)->value;
        u8 shortfall = 3 - func_00040FF4(0, member);
        u8 needed = shortfall;
        if (needed != 3 && !(D_80191010[member] & 4)) {
            int reserve_count = RESERVE_COUNT;
            u8 available = reserve_count;
            if (available >= needed) {
                g_player_soldier_hp_table[member] = FULL_VALUE;
                assigned += needed;
                RESERVE_COUNT -= shortfall;
            } else if (available != 0) {
                g_player_soldier_hp_table[member] += (FULL_VALUE / 3U) * available;
                assigned += available;
                RESERVE_COUNT = 0;
            } else {
                break;
            }
            if (!RESERVE_COUNT) {
                break;
            }
        }
    }
    return assigned;
}
