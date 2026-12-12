#include "common/types.h"
#include "game/army_records.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/record_name_selection.h"

/* Keep the scenario views on their existing address aliases. The roster and
 * inventory code below uses CharacterRecord56 and InventoryEntry. */
#define g_player_character_records D_80193BC0
#define g_item_inventory D_80193AC0
#include "game/scenario_item_views.h"
#undef g_item_inventory
#undef g_player_character_records

typedef struct { u32 key[3]; } NameResourceKeys;

/* The four callbacks start at table_0005cec4 + 0x10. The fixed base keeps
 * KMC's indexed load inside the slot loop. */
#define DEFAULT_EQUIPMENT_SELECTORS ((EquipmentSelector *)0x80186FD4)

/* Partial pool view: maximum is also g_player_soldier_hp_table[99]; target IDs100..255 follow it. */
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];
extern InventoryEntry g_item_inventory[];
extern u8 g_character_roster_order[];
extern NameResourceKeys g_random_name_resource_keys;
extern const u8 *g_unique_character_names[];

extern s32 rand(void);
extern u8 equipment_get_rank(s32 equipment_id);
extern void *resource_load_decompressed(u32 key);
extern void bzero(void *destination, s32 size);
extern u8 *lib_strcpy(u8 *destination, const u8 *source);
extern s32 lib_strcmp(const u8 *first, const u8 *second);
extern void *resource_free(void *resource);

/* Parameterized remainder retains the signed division used by this compiler. */
static inline s32 random_bounded(s32 divisor)
{
    return rand() % divisor;
}

static inline s32 above(s32 value, s32 maximum) { return value > maximum; }

/* Preview an item effect so the caller can retain its value, or apply that saved value. */
s32 func_00041098(u8 apply_effect, s32 effect_value, u16 item_id, u8 target_index)
{
    CharacterRecord *character = &g_player_character_records[target_index].record;
    s32 result = 0;
    u16 amount;
    s32 current;
    u16 *halfword_stat;
    u8 *byte_stat;

    switch (item_id) {
    case 1:
    case 2:
        amount = 100; if (item_id != 1) amount = 300;
        result = amount;
        goto heal;
    case 3:
        amount = 150;
        result = 150;
heal:
        if (apply_effect) {
            if (target_index >= 100) {
                u16 step = g_player_soldier_hp_table[99] / 3U;
                /* Widen after narrowing: keep the cap unit distinct from the countdown step. */
                s32 segment_size = (u16)(D_80190F82.pool.maximum / 3U);
                s16 remaining = D_80190F82.pool.values[target_index - 100];
                s16 count = 0;
                s32 segments;
                u16 limit;
                while (remaining > 0) { remaining -= step; count++; }
                if (count >= 4) count = 3;
                segments = (u8)count;
                if ((u32)segments >= 3) limit = D_80190F82.pool.maximum;
                else limit = segment_size * segments;
                if (limit < g_player_soldier_hp_table[target_index] + amount) g_player_soldier_hp_table[target_index] = limit;
                else g_player_soldier_hp_table[target_index] = g_player_soldier_hp_table[target_index] + amount;
            } else {
                u16 hp = character->hp;
                if (hp != 0) {
                    u16 maximum = character->max_hp;
                    u16 healed;
                    if (maximum < hp + effect_value) healed = maximum;
                    else healed = hp + effect_value;
                    character->hp = healed;
                }
            }
        }
        break;
    case 4:
    case 5:
        amount = 20; if (item_id != 4) amount = 50;
        result = amount;
        if (apply_effect) {
            if (target_index < 100) {
                u8 fatigue;
                if (character->fatigue - effect_value < 0) fatigue = 0;
                else fatigue = character->fatigue - effect_value;
                character->fatigue = fatigue;
            }
        }
        break;
    case 6:
        if (apply_effect) {
            if (target_index >= 100) D_80191010[target_index] &= 0xFB;
            else character->status_flags &= 0xFB;
        }
        break;
    case 7:
        result = character->max_hp;
        if (apply_effect) {
            u16 hp = character->hp;
            if (result >= hp + effect_value) hp = hp + effect_value;
            else hp = character->max_hp;
            character->hp = hp;
            character->status_flags &= 0xFB;
        }
        break;
    case 9:
        if (!apply_effect) { rand(); result = 1; }
        else { character_apply_level_up(character); result = 0; }
        break;
    /* Separate cases preserve the compiler-shared generation and clamp tails. */
    case 10:
        current = character->max_hp;
        halfword_stat = &character->max_hp;
        if (!apply_effect) result = random_bounded(6) + (5);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 11:
        current = character->strength;
        halfword_stat = &character->strength;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 12:
        current = character->vitality;
        halfword_stat = &character->vitality;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 13:
        current = character->intelligence;
        halfword_stat = &character->intelligence;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 14:
        current = character->mentality;
        halfword_stat = &character->mentality;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 15:
        current = character->agility;
        halfword_stat = &character->agility;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 16:
        current = character->dexterity;
        halfword_stat = &character->dexterity;
        if (!apply_effect) result = random_bounded(3) + (2);
        else {
            current += (s16)effect_value;
            if (above(current, 999)) current = 999;
            else if (current < 0) current = 0;
            if (apply_effect) *halfword_stat = current;
            result = 0;
        }
        break;
    case 17:
        current = character->alignment;
        byte_stat = &character->alignment;
        if (!apply_effect) result = random_bounded(3) + (1);
        else {
            current += (s16)effect_value;
            if (above(current, 100)) current = 100;
            else if (current < 0) current = 0;
            if (apply_effect) *byte_stat = current;
            result = 0;
        }
        break;
    case 18:
        current = character->alignment;
        byte_stat = &character->alignment;
        if (!apply_effect) result = random_bounded(3) + (-3);
        else {
            current += (s16)effect_value;
            if (above(current, 100)) current = 100;
            else if (current < 0) current = 0;
            if (apply_effect) *byte_stat = current;
            result = 0;
        }
        break;
    case 19:
        current = character->luck;
        byte_stat = &character->luck;
        if (!apply_effect) result = random_bounded(3) + (-1);
        else {
            current += (s16)effect_value;
            if (above(current, 100)) current = 100;
            else if (current < 0) current = 0;
            if (apply_effect) *byte_stat = current;
            result = 0;
        }
        break;
    }
    return result;
}

int inventory_find_equipment_index(int equipment_id)
{
    int count;
    InventoryEntry *record;

    count = 0;
    equipment_id &= 0xFFFF;
    record = g_equipment_inventory;
    for (; count < 0x116; count++, record++) {
        if (record->equipment_id == equipment_id) {
            return count & 0xFFFF;
        }
    }
    return 0x1FF;
}

int inventory_find_item_index(int item_id)
{
    int count;
    InventoryEntry *record;

    count = 0;
    item_id &= 0xFFFF;
    record = g_item_inventory;
    for (; count < 0x28; count++, record++) {
        if (record->equipment_id == item_id) {
            return count & 0xFFFF;
        }
    }
    return 0x1FF;
}

static inline u16 find_entry(InventoryEntry *entries, u16 equipment_id, int length)
{
    int index;
    InventoryEntry *entry;
    u32 id;
    index = 0;
    id = equipment_id;
    entry = entries;
    for (; index < length; ++index, ++entry) {
        if (entry->equipment_id == id)
            return index;
    }
    return 0x1FF;
}

void inventory_recount_equipped(void)
{
    u16 item = 0;
    s32 row, slot;
    u16 index;
    SquadRecord *unit;
    CharacterRecord *character;
    InventoryEntry *items;
    InventoryEntry *equipment;

    for (row = 39; row >= 0; row--)
        g_item_inventory[row].equipped_count = 0;
    for (row = 277; row >= 0; row--)
        g_equipment_inventory[row].equipped_count = 0;

    row = 0;
    items = g_item_inventory;
    for (; row < 30; row++) {
        unit = &g_squad_records[row];
        if (unit->flags & 1) {
            for (slot = 0; slot < 10; slot++) {
                item = unit->items[slot];
                if (item) {
                    index = find_entry(items, item, 40);
                    items[index].equipped_count = g_item_inventory[index].equipped_count + 1;
                }
            }
        }
    }
    row = 1;
    equipment = g_equipment_inventory;
    for (; row < CHARACTER_TABLE_CAPACITY; row++) {
        character = &g_player_character_records[row].record;
        if (character->primary_class_id) {
            for (slot = 0; slot < 4; slot++) {
                switch (slot) {
                case 0: item = character->equipment_slot_0; break;
                case 1: item = character->equipment_slot_1; break;
                case 2: item = character->equipment_slot_2; break;
                case 3: item = character->equipment_slot_3; break;
                }
                if (item) {
                    index = find_entry(equipment, item, EQUIPMENT_INVENTORY_CAPACITY);
                    equipment[index].equipped_count = g_equipment_inventory[index].equipped_count + 1;
                }
                item = DEFAULT_EQUIPMENT_SELECTORS[slot](character->primary_class_id, character->secondary_class_id);
                if (item) {
                    index = find_entry(equipment, item, EQUIPMENT_INVENTORY_CAPACITY);
                    equipment[index].equipped_count = g_equipment_inventory[index].equipped_count + 1;
                }
            }
        }
    }
}

void func_00041910(int direction)
{
    s32 row;
    LegionRecord *entry;
    for (row = 0; row < 10; row++) {
        entry = &g_legion_records[row];
        switch ((u8)direction) {
        case 0:
            entry->field_0A -= 5;
            break;
        case 1:
            entry->field_0A += 5;
            break;
        }
    }
}

void character_delete_record(u8 roster, u8 member_index)
{
    CharacterRecord *character;
    u16 equipment_id = 0;
    u16 inventory_index;
    s32 slot;
    s32 next;
    InventoryEntry *inventory;

    if (roster == 0) {
        character = &g_player_character_records[member_index].record;
        slot = 0;
        inventory = g_equipment_inventory;
        for (; slot < 4; ++slot) {
            switch (slot) {
            case 0:
                equipment_id = character->equipment_slot_0;
                break;
            case 1:
                equipment_id = character->equipment_slot_1;
                break;
            case 2:
                equipment_id = character->equipment_slot_2;
                break;
            case 3:
                equipment_id = character->equipment_slot_3;
                break;
            }

            if (equipment_id != 0) {
                inventory_index = find_entry(inventory, equipment_id, EQUIPMENT_INVENTORY_CAPACITY);
                inventory[inventory_index].equipped_count =
                    g_equipment_inventory[inventory_index].equipped_count - 1;
            }

            equipment_id = DEFAULT_EQUIPMENT_SELECTORS[slot](
                character->primary_class_id, character->secondary_class_id);
            if (equipment_id != 0) {
                inventory_index = find_entry(inventory, equipment_id, EQUIPMENT_INVENTORY_CAPACITY);
                if (equipment_get_rank(equipment_id) == 0) {
                    inventory[inventory_index].total_count =
                        g_equipment_inventory[inventory_index].total_count - 1;
                }
                inventory[inventory_index].equipped_count =
                    g_equipment_inventory[inventory_index].equipped_count - 1;
                if (g_equipment_inventory[inventory_index].total_count == 0) {
                    g_equipment_inventory[inventory_index].equipment_id = 0;
                }
            }
        }

        for (slot = 1; slot < CHARACTER_TABLE_CAPACITY; slot++) {
            if (g_character_roster_order[slot] == member_index) {
                next = slot;
                while (next < CHARACTER_TABLE_CAPACITY - 1) {
                    s32 source = next + 1;
                    g_character_roster_order[next] = g_character_roster_order[source];
                    next = source;
                }
                g_character_roster_order[next] = 0xFF;
            }
        }
    } else {
        character = &g_scenario_character_records[member_index];
    }

    character->primary_class_id = 0;
    character->secondary_class_id = 0;
    character->status_flags = 0;
}

/* Assign a character name and check randomly chosen names for collisions. */
void character_assign_name(s32 table_mode, u8 record_index)
{
    CharacterRecord *character;
    s32 primary_class_id;
    s32 attempts_left;
    u32 table_selector;
    u32 keys[3];

    if ((u8)table_mode == 0) {
        character = &g_player_character_records[record_index].record;
    } else {
        character = &g_scenario_character_records[record_index];
    }

    primary_class_id = character->primary_class_id;
    if (((u8)primary_class_id < 0x51) || ((u32)(primary_class_id - 0x72) < 3)) {
        attempts_left = 0x20;
        /* Keep the byte mode as a word outside the retry loop. KMC otherwise
         * leaves the mode-one constant inside the conditional second scan. */
        table_selector = (u8)table_mode;
        do {
            u8 *name_table;
            u8 *chosen_name;
            s32 names_to_skip;
            s32 duplicate_name;
            s32 other_index;
            u32 *name_resource_key;

            name_resource_key = &keys[character->gender];
            *(NameResourceKeys *)keys = g_random_name_resource_keys;
            name_table = resource_load_decompressed(*name_resource_key);
            names_to_skip = rand() % 256;
            chosen_name = name_table;
            while (names_to_skip != 0) {
                while (*chosen_name++ != 0) {
                }
                names_to_skip--;
            }

            bzero(character->name, 0x11);
            lib_strcpy(character->name, chosen_name);
            resource_free(name_table);
            attempts_left--;

            duplicate_name = 0;
            for (other_index = 1; other_index < 100; other_index++) {
                if ((table_selector == 0) && (record_index != other_index) &&
                    (g_player_character_records[other_index].record.primary_class_id != 0) &&
                    (lib_strcmp(character->name, g_player_character_records[other_index].record.name) == 0)) {
                    duplicate_name++;
                    break;
                }
            }
            if (duplicate_name == 0) {
                for (other_index = 1; other_index < 100; other_index++) {
                    if ((table_selector == 1) && (record_index != other_index) &&
                        (g_scenario_character_records[other_index].primary_class_id != 0) &&
                        (lib_strcmp(character->name, g_scenario_character_records[other_index].name) == 0)) {
                        duplicate_name++;
                        break;
                    }
                }
            }
            attempts_left &= -(duplicate_name != 0);
        } while (attempts_left != 0);
    } else {
        lib_strcpy(character->name, g_unique_character_names[(u8)primary_class_id]);
    }
}

u8 character_find_protagonist_index(void)
{
    s32 index;

    for (index = 0; index < 100; index++) {
        if ((u32)(g_player_character_records[index].record.primary_class_id - 0x51) < 3)
            return index;
    }
    return 0xFF;
}

u8 func_00041ec0(void)
{
    u8 used[30];
    s32 index;
    SquadRecord *row;

    bzero(used, sizeof(used));
    for (index = 0; index < 30; index++) {
        row = &g_squad_records[index];
        if (row->flags & 1)
            used[row->number - 1] = 1;
    }
    for (index = 0; index < 30; index++) {
        if (!used[index])
            break;
    }
    return index + 1;
}

u8 func_00041f48(void)
{
    u8 used[100];
    s32 index;
    CharacterRecord56 *character;

    bzero(used, sizeof(used));
    for (index = 1; index < 100; index++) {
        character = &g_player_character_records[index];
        if (character->record.primary_class_id)
            used[character->field_34] = 1;
    }
    for (index = 1; index < 100; index++) {
        if (!used[index])
            break;
    }
    return index;
}

void func_00041fc8(u8 selected)
{
    u8 slot = 0;
    s32 index;

    for (index = 0; index < 100; index++) {
        s32 member = g_character_roster_order[index];
        if ((!member && index != 0) ||
            (!g_player_character_records[member].record.primary_class_id && member != selected) ||
            member > 100) {
            slot = index;
            break;
        }
    }
    g_character_roster_order[slot] = selected;
}

void func_00042050(u8 selected)
{
    s32 largest = 0;
    s32 index;
    for (index = 0; index < 30; index++) {
        if ((g_squad_records[index].flags & 1) && index != selected) {
            s32 value = g_army_squad_order[index];
            if (value < 30) {
                if (largest < value)
                    largest = value;
            }
        }
    }
    g_army_squad_order[selected] = largest + 1;
}
