#include "common/ob64_runtime_strings.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/ovl_17_records.h"
#include "game/record_name_selection.h"

typedef struct { u8 rows[3][6]; } ByteRows;

typedef struct { u8 rows[8][6]; } PackedRows;

typedef struct { u8 id, count; } StockPreset;

typedef struct { u8 field, units[5]; } UnitList;

typedef struct { UnitList rows[2]; } UnitLists;

typedef struct {
    u8 element, alignment;
    u16 strength, vitality, intelligence, mentality, agility, dexterity;
} InitialStats;

extern const ByteRows D_8019C880;
extern const PackedRows D_8019C894;
extern u8 D_801939D0;
extern u8 D_801939D1;
extern u8 D_80196AA7[];
extern u8 g_character_roster_order[];
extern CharacterRecord56 D_80193BC0_copy[];
extern u8 D_80190F81;
extern s8 D_80196A58[];
extern s8 D_8019C510[];
extern s32 g_player_goth;
extern u8 D_80196AE9;
extern s8 D_8019C624[][2];
extern u8 D_8019C520[];
extern StockPreset D_8019C618[];
extern MemberPlacement D_8019C668[][5];
extern UnitLists D_8019C8C4;
extern s8 D_8019C6C4[][2];
extern MemberPlacement D_8019C714[][5];
extern InitialStats D_8019C748[];
extern s32 D_8019C774[];

void bzero(void *destination, unsigned int size);
int D_8016B6FC(int);
s32 army_resolve_squad_movement_type(u8 first, u8 second, u8 third, u8 fourth, u8 fifth);

void func_0006d3d0(void)
{
    ByteRows bytes;
    PackedRows packed;
    s32 row, col, output;

    D_801939D0 = 0;
    D_801939D1 = 0;
    bzero(D_80196A58, 0x94);
    bytes = D_8019C880;
    output = 0;
    for (row = 0; row < 3; row++) {
        for (col = 0; col < 6; col++) {
            D_80196A58[0x7f + output++] = bytes.rows[row][col];
        }
    }

    {
        s32 row, col, output;
        packed = D_8019C894;
        output = 0;
        for (row = 0; row < 8; row++) {
            for (col = 0; col < 6; col += 2) {
                D_80196AA7[output++] = packed.rows[row][col] | (packed.rows[row][col + 1] << 4);
            }
        }
    }
    bzero(g_player_character_records, 0x15e0);
    bzero(g_squad_records, 0x4e2);
    bzero(g_legion_records, 0x6e);
    bzero(&g_player_soldier_pool, 0x16c);
    bzero(g_equipment_inventory, 0x458);
    bzero(g_item_inventory, 0xa0);
    bzero(g_army_legion_order, 10);
    bzero(g_army_squad_order, 0x1e);
    bzero(g_character_roster_order, 0x64);
}

static inline u16 find_empty_equipment_slot(void) {
    s32 i;
    for (i = 0; i < 0x116; i++) {
        if (g_equipment_inventory[i].equipment_id == 0) {
            return i;
        }
    }
    return 0x1FF;
}

void func_0006d634(u8 *src, s32 count) {
    s32 i;
    s32 equipment_slot;
    for (i = 0; i < count; i++) {
        g_equipment_inventory[i].equipment_id = ((InventoryEntry *)src)[i].equipment_id;
        g_equipment_inventory[i].total_count = src[i * sizeof(InventoryEntry) + 2];
    }
    for (i = 0; i < 100; i++) {
        u8 primary_class = D_80193BC0_copy[i].record.primary_class_id;
        u8 secondary_class = D_80193BC0_copy[i].record.secondary_class_id;
        if (primary_class == 0) {
            continue;
        }
        for (equipment_slot = 0; equipment_slot < 4; equipment_slot++) {
            u16 id = g_class_default_equipment_getters[equipment_slot](primary_class, secondary_class);
            u16 slot;
            if (id == 0) {
                continue;
            }
            slot = D_8016B6FC(id);
            if (slot == 0x1FF) {
                slot = find_empty_equipment_slot();
            }
            g_equipment_inventory[slot].equipment_id = id;
            g_equipment_inventory[slot].equipped_count++;
            g_equipment_inventory[slot].total_count++;
        }
    }
}

void func_0006d7d8(MemberPlacement (*placements)[5], s32 count)
{
    u8 movement[5];
    s32 unit_index;
    u32 slot;

    for (unit_index = 0; unit_index < count; unit_index++) {
        g_squad_records[unit_index].number = unit_index + 1;
        g_squad_records[unit_index].flags = 1;
        for (slot = 0; slot < 5; slot++) {
            u8 member = placements[unit_index][slot].member;
            if (member == 0) {
                movement[slot] = 0;
            } else {
                u32 index;
                CharacterRecord *character;
                if (member >= 100) {
                    D_80190F81 -= 3;
                }
                g_squad_records[unit_index].members[slot] = placements[unit_index][slot].member;
                g_squad_records[unit_index].positions[slot] = placements[unit_index][slot].position;
                index = placements[unit_index][slot].member;
                index &= -(index < 100U);
                character = &g_player_character_records[index].record;
                movement[slot] = class_get_movement_type(character->primary_class_id, character->secondary_class_id);
            }
        }
        g_squad_records[unit_index].field_18 =
            army_resolve_squad_movement_type(movement[0], movement[1], movement[2], movement[3], movement[4]);
    }
}

void func_0006d96c(void)
{
    /* KMC shares the current unit index and the resulting group size. */
    u32 unit_or_size;
    s32 i;
    s32 character_count;
    s32 preset_index;
    u16 hp;

    func_0006d3d0();
    func_0002C950((unsigned char *)D_80196A58, (const unsigned char *)D_8019C510);
    character_count = 35;
    preset_index = 0;
    g_player_goth = 10000;
    D_80196AE9 = 1;
    for (i = 0; i < character_count; i++) {
        CharacterRecord56 *entry = &g_player_character_records[i];
        CharacterRecord *character = &entry->record;
        s32 level;
        u8 base;

        if (i == 0) {
            character->primary_class_id = 1;
            level = 5;
        } else {
            s8 *preset = D_8019C624[preset_index];
            character->primary_class_id = (u8)preset[0];
            level = (s8)preset[1] + 20;
            preset_index++;
        }
        base = g_class_records[character->primary_class_id].related_class_id;
        if (base == 0) {
            base = character->primary_class_id;
        }
        character->level = level;
        character->secondary_class_id = base;
        entry->field_34 = i;
        character->equipment_slot_0 = 0;
        character->equipment_slot_1 = 0;
        character->equipment_slot_2 = 0;
        character->equipment_slot_3 = 0;
        character_init_stats_to_level(character, character->level);
        character_assign_name(0, i);
    }
    for (i = 0; i < character_count; i++) {
        g_character_roster_order[i] = i;
    }

    {
        s32 reserve;
        hp = g_player_character_records[0].record.max_hp;
        g_player_soldier_pool.total_count = g_player_soldier_pool.reserve_count = 50;
        g_player_soldier_pool.max_hp = hp;
        for (reserve = 0; reserve < 120; reserve++) {
            g_player_soldier_pool.hp[reserve] = hp;
            g_player_soldier_pool.status_flags[reserve] = 0;
        }
    }
    func_0006d634(D_8019C520, 62);
    {
        s32 slot;
        StockPreset *stock = D_8019C618;
        for (slot = 0; slot < 6; slot++) {
            g_item_inventory[slot].field00 = stock[slot].id;
            g_item_inventory[slot].field03 = stock[slot].count;
        }
    }
    func_0006d7d8(D_8019C668, 9);

    {
        UnitLists lists = D_8019C8C4;
        u8 movement[5];
        s32 group;
        s32 group_count = 2;
        for (group = 0; group < group_count; group++) {
            u32 slot;

            g_legion_records[group].number = group + 1;
            g_legion_records[group].flags = 1;
            g_legion_records[group].formation = lists.rows[group].field;
            for (slot = 0; slot < 5; slot++) {
                unit_or_size = lists.rows[group].units[slot];
                if (unit_or_size == 255) {
                    movement[slot] = 0;
                } else {
                    movement[slot] = g_squad_records[unit_or_size].field_18;
                }
                g_legion_records[group].squads[slot] = unit_or_size;
            }
            g_legion_records[group].move_type = army_resolve_squad_movement_type(movement[0], movement[1], movement[2], movement[3], movement[4]);
            {
                u32 pos;
                unit_or_size = 11;
                for (pos = 0; pos < 5; pos++) {
                    unit_or_size -= g_legion_records[group].squads[pos] == 255;
                }
            }
            g_legion_records[group].field_0A = unit_or_size;
        }
    }
}

void func_0006dcc4(void)
{
    s32 i;
    s32 character_count;
    s32 preset_index;
    u16 hp;

    func_0006d3d0();
    func_0002C950((unsigned char *)D_80196A58, (const unsigned char *)D_8019C510);
    character_count = 41;
    preset_index = 0;
    g_player_goth = 10000;
    D_80196AE9 = 0;
    for (i = 0; i < character_count; i++) {
        CharacterRecord56 *entry = &g_player_character_records[i];
        CharacterRecord *character = &entry->record;
        s32 level;
        u8 base;

        if (i == 0) {
            character->primary_class_id = 1;
            level = 5;
        } else {
            s8 *preset = D_8019C6C4[preset_index];
            character->primary_class_id = (u8)preset[0];
            level = (s8)preset[1] + 7;
            preset_index++;
        }
        base = g_class_records[character->primary_class_id].related_class_id;
        if (base == 0) {
            base = character->primary_class_id;
        }
        character->level = level;
        character->secondary_class_id = base;
        entry->field_34 = i;
        character->equipment_slot_0 = 0;
        character->equipment_slot_1 = 0;
        character->equipment_slot_2 = 0;
        character->equipment_slot_3 = 0;
        character_init_stats_to_level(character, character->level);
        character_assign_name(0, i);
    }
    for (i = 0; i < character_count; i++) {
        g_character_roster_order[i] = i;
    }

    {
        u32 row;
        InitialStats *stats = D_8019C748;
        for (row = 0; row < 3; row++) {
            CharacterRecord *character = &g_player_character_records[D_8019C774[row]].record;
            character->element = stats[row].element;
            character->alignment = stats[row].alignment;
            character->strength = stats[row].strength;
            character->vitality = stats[row].vitality;
            character->intelligence = stats[row].intelligence;
            character->mentality = stats[row].mentality;
            character->agility = stats[row].agility;
            character->dexterity = stats[row].dexterity;
        }
    }

    {
        s32 reserve;
        hp = g_player_character_records[0].record.max_hp;
        g_player_soldier_pool.total_count = g_player_soldier_pool.reserve_count = 30;
        g_player_soldier_pool.max_hp = hp;
        for (reserve = 0; reserve < 120; reserve++) {
            g_player_soldier_pool.hp[reserve] = hp;
            g_player_soldier_pool.status_flags[reserve] = 0;
        }
    }
    func_0006d634(D_8019C520, 62);
    {
        s32 slot;
        StockPreset *stock = D_8019C618;
        for (slot = 0; slot < 6; slot++) {
            g_item_inventory[slot].field00 = stock[slot].id;
            g_item_inventory[slot].field03 = stock[slot].count;
        }
    }
    func_0006d7d8(D_8019C714, 5);
}

void func_0006df34(void) {
    func_0006d3d0();
    func_0002C950((unsigned char *)D_80196A58, (const unsigned char *)D_8019C510);
    g_player_goth = 1000;
    D_80196AE9 = 0;
}
