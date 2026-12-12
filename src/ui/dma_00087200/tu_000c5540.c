#include "common/bcopy.h"
#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_org_menu_list.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_selection_message.h"
#include "game/army_org_sprite_preview.h"
#include "game/army_org_window.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/character_equipment_preview.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/class_sprite.h"
#include "game/equipment_data.h"

typedef struct SortName {
    u8 reserved[7];
    u8 key;
} SortName;

typedef struct {
    u8 reserved_00[0x20];
    u16 *palette_20, *palette_24, *palette_28;
    u8 reserved_2C[0x48 - 0x2C];
    u16 *warm, *dark;
    u8 reserved_50[0x68 - 0x50];
    void *resources[2];
    u16 *pixels[2];
    u8 reserved_78[0x9D - 0x78];
    u8 sort_index;
    u8 reserved_9E[2];
    u8 flags;
    u8 reserved_A1[0x5E9 - 0xA1];
    u8 class_id;
} MenuAssets;

#define MENU_ASSETS ((MenuAssets *)g_army_org_workspace)

typedef float f32;

extern u8 D_800E9C0A[];
extern s32 D_801939DC[];
extern u8 g_character_roster_order[];

u8 *D_801CC464(void);
u8 class_get_leadership(s32 primary, s32 secondary);
void func_000bd3d0(s32 table, s32 character, u8 *primary, u8 *secondary);
u16 func_000be27c(u8 table_mode, u8 character);
u16 func_000be494(u8 table_mode, u8 character);
s32 func_000c0c68(ArmyOrgSquad *squad, u8 member, u8 row);
void *resource_free(void *resource);
u16 func_000b86f8(u8 member);

#define SORT_NAMES (*(SortName ***)(g_army_org_workspace + 0x1E24))
#define READ_SOLDIER_PREVIEW(member_id, out_secondary, out_primary, out_weapon, out_count,   \
                             out_status)                                                     \
    do {                                                                                     \
        (out_secondary) = 1;                                                                 \
        (out_primary) = 1;                                                                   \
        (out_weapon) = 0;                                                                    \
        (out_count) = func_000b86f8((u8)(member_id));                                        \
        (out_status) =                                                                       \
            g_player_soldier_pool.status_flags[(member_id) - ARMY_ORG_SOLDIER_MEMBER_START]; \
    } while (0)

s32 func_000c5540(void) {
    s32 pressed = 0;
    if (D_800E9C0A[0xE] == 0) {
        ArmyOrgWindow *window = (ArmyOrgWindow *)D_801CC464();
        if ((window == 0 || window->type == 0) &&
            (D_800E79B0 & 0x10) && !(MENU_ASSETS->flags & 0x80)) {
            pressed = 1;
        }
    }
    return pressed;
}

s32 func_000c55b8(void) {
    s32 pressed = 0;
    if (D_800E9C0A[0xD] == 0) {
        ArmyOrgWindow *window = (ArmyOrgWindow *)D_801CC464();
        if ((window == 0 || window->type == 0) &&
            (D_800E79B0 & 0x2020) && !(MENU_ASSETS->flags & 0x80)) {
            pressed = 1;
        }
    }
    return pressed;
}

static inline u16 *select_palette(s32 bank)
{
    if (bank != 1) {
        if (bank == 0) return MENU_ASSETS->palette_24;
    } else {
        return MENU_ASSETS->palette_28;
    }
    return MENU_ASSETS->palette_20;
}

void func_000c5630(void)
{
    s32 bank;
    u32 index;
    u16 *warm = MENU_ASSETS->warm;
    u16 *dark = MENU_ASSETS->dark;
    u16 *source;

    for (bank = 0; (u32)bank < 3; bank++) {
        source = select_palette(bank);
        for (index = 0; index < 256; index++) {
            u16 pixel = *source++;
            u16 first, second;
            if (!(pixel & 1) || !(pixel & 0xFFFE)) {
                first = second = pixel;
            } else {
                u32 bits = pixel & 0xFFFF;
                float light = (float)(s32)(bits >> 11) * 0.59f +
                    (float)(s32)((bits >> 6) & 31) * 0.3f +
                    (float)(s32)((bits >> 1) & 31) * 0.11f + 0.5f;
                u16 red, green, blue;
                if (light > 31.0f) light = 31.0f;
                red = (u32)light;
                green = (u32)light;
                blue = (u32)(light * 0.8f);
                first = (red << 11) | (green << 6) | (blue << 1) | (pixel & 1);
                red = (u32)(light * 0.5f);
                second = (red << 11) | (red << 6) | (red << 1) | (pixel & 1);
            }
            *warm++ = first;
            *dark++ = second;
        }
    }
}

s32 func_000c58b0(u8 selection)
{
    u8 primary, secondary, member;
    u8 class_id;
    u16 equipment;
    u16 squad_index;
    s32 index;
    s32 count;
    u8 member_class;
    s32 result;

    switch (selection) {
    case 1:
        member = (u8)((ArmyOrgSelection *)g_army_org_workspace)->member;
        if ((member >= PLAYER_CHARACTER_TABLE_COUNT) | (member == 0)) {
            member_class = 1;
        } else {
            s16 secondary_id = (s8)g_player_character_records[member].record.secondary_class_id;
            member_class = secondary_id;
        }
        result = 0x160000 | member_class;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        member = (u8)((ArmyOrgSelection *)g_army_org_workspace)->member;
        result = 0x100000 | army_org_get_character_equipment(
            0, member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0, (u8)(selection + 0xFF));
        break;
    case 6:
        squad_index = ((ArmyOrgSelection *)g_army_org_workspace)->squad;
        D_801939DC[0] = ARMY_ORG_WORKSPACE->squads[squad_index].field_1E;
        result = 0x15002E;
        break;
    case 8:
        func_000bd3d0(0, (u8)((ArmyOrgSelection *)g_army_org_workspace)->member,
                      &primary, &secondary);
        result = class_get_leadership(primary, secondary) == 2 ? 0x150005 : 0x150004;
        break;
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        squad_index = ((ArmyOrgSelection *)g_army_org_workspace)->squad;
        equipment = ARMY_ORG_WORKSPACE->squads[squad_index].items[selection - 9];
        if (equipment) {
            D_801939DC[0] = equipment;
            D_801939DC[1] = ITEM_TABLE[equipment].price;
            result = 0x15002F;
        } else {
            result = 0x150026;
        }
        break;
    case 19:
        class_id = MENU_ASSETS->class_id;
        result = class_id ? (0x160000 | class_id) : 0x150048;
        break;
    case 20:
    case 21:
    case 22:
    case 23:
        class_id = MENU_ASSETS->class_id;
        count = 0;
        for (index = 0; index < 4; index++) {
            equipment = g_army_org_default_equipment_getters[index](class_id, class_id);
            if (equipment) {
                if (count == selection - 20) {
                    break;
                }
                count++;
            }
        }
        result = 0x100000 | equipment;
        break;
    case 24:
    case 25:
    case 26:
    case 27:
        class_id = MENU_ASSETS->class_id;
        equipment = g_army_org_default_equipment_getters[selection - 24](class_id, class_id);
        D_801939DC[0] = equipment;
        D_801939DC[1] = equipment_get_price(equipment);
        D_801939DC[2] = g_equipment_table[equipment].flags & 0x80 ? 0x6D : 0x6C;
        result = 0x150042;
        break;
    case 28:
        member = (u8)((ArmyOrgSelection *)g_army_org_workspace)->member;
        if ((member >= PLAYER_CHARACTER_TABLE_COUNT) | (member == 0)) {
            primary = secondary = 1;
        } else {
            primary = g_player_character_records[member].record.primary_class_id;
            secondary = g_player_character_records[member].record.secondary_class_id;
        }
        result = (class_get_movement_type(primary, secondary) + 0x6D) | 0x150000;
        break;
    case 0:
    default:
        result = 0x30000;
        break;
    }
    return result;
}

static s32 func_000c5c30(u8 squad_index, u8 mode, u8 *member_count)
{
    s32 total = 0;
    s32 slot;
    ArmyOrgSquad *squad;

    *member_count = 0;
    squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
    for (slot = 0; slot < ARMY_ORG_SQUAD_FORMATION_SLOTS; slot++) {
        u8 member = squad->members[slot];
        u32 record_address;

        if ((member >= PLAYER_CHARACTER_TABLE_COUNT && ((mode == 2) | (mode == 5))) ||
            member == ARMY_ORG_EMPTY_SLOT) {
            continue;
        }
        record_address = (u32)g_player_character_records + member * sizeof(CharacterRecord56);
        switch (mode) {
        case 2:
            total += ((CharacterRecord56 *)record_address)->record.level;
            break;
        case 3:
            total += func_000c0c68(squad, member, 2 - slot / 3);
            break;
        case 4:
            total += func_000be27c(0, member);
            total += func_000be494(0, member);
            break;
        case 5:
            total += ((CharacterRecord56 *)record_address)->record.alignment;
            break;
        }
        (*member_count)++;
    }
    return total;
}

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

#define SORT_ORDER D_80193A51[MENU_ASSETS->sort_index]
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

void func_000c6678(void)
{
    s32 first, second, key, comparison, sort_key;
    s32 first_index, second_index, first_id, second_id, last;
    u8 reverse, category;

    category = (u8)(CATEGORY(g_army_org_workspace) - 1);
    last = ARMY_ORG_WORKSPACE->field_1DED - 1;

    if (category < 6) {
        for (first = 0; first < last; first++) {
            first_index = ROW_INDEX(g_army_org_workspace, first);
            first_id = g_equipment_inventory[first_index].equipment_id;
            for (second = first + 1; second <= last; second++) {
                second_index = ROW_INDEX(g_army_org_workspace, second);
                second_id = g_equipment_inventory[second_index].equipment_id;
                key = 0;
                do {
                    sort_key = D_801939E9[category].values[key];
                    reverse = D_801939E9[category].flags[key];
                    switch (sort_key) {
                    case 0:
                        comparison = g_equipment_table[second_id].category - g_equipment_table[first_id].category;
                        break;
                    case 1:
                        if (category == 1) {
                            comparison = equipment_get_strength_bonus(second_id) - equipment_get_strength_bonus(first_id);
                        } else {
                            comparison = equipment_get_physical_resistance_bonus((u16)second_id) - equipment_get_physical_resistance_bonus((u16)first_id);
                        }
                        break;
                    case 2:
                        comparison = g_equipment_table[second_id].element - g_equipment_table[first_id].element;
                        break;
                    case 3:
                        comparison = g_equipment_inventory[second_index].total_count - g_equipment_inventory[first_index].total_count;
                        break;
                    case 4:
                        comparison = g_equipment_table[second_id].price - g_equipment_table[first_id].price;
                        break;
                    case 5:
                    default:
                        comparison = SORT_NAMES[0][second_id].key - SORT_NAMES[0][first_id].key;
                        break;
                    }
                    key++;
                } while (!comparison && key <= D_801939E9[category].last);
                if (reverse) {
                    comparison = -comparison;
                }
                if (comparison < 0) {
                    InventoryEntry swap;
                    memcpy(&g_equipment_inventory[first_index], &swap, sizeof(swap));
                    memcpy(&g_equipment_inventory[second_index], &g_equipment_inventory[first_index], sizeof(swap));
                    memcpy(&swap, &g_equipment_inventory[second_index], sizeof(swap));
                    first_id = second_id;
                }
            }
        }
    } else {
        for (first = 0; first < last; first++) {
            first_index = ROW_INDEX(g_army_org_workspace, first);
            first_id = g_item_inventory[first_index].field00;
            for (second = first + 1; second <= last; second++) {
                second_index = ROW_INDEX(g_army_org_workspace, second);
                second_id = g_item_inventory[second_index].field00;
                key = 0;
                do {
                    sort_key = D_801939E9[category].values[key];
                    reverse = D_801939E9[category].flags[key];
                    switch (sort_key) {
                    case 0:
                        comparison = ITEM_TABLE[second_id].field_04[0] - ITEM_TABLE[first_id].field_04[0];
                        break;
                    case 1:
                    case 2:
                        comparison = 0;
                        break;
                    case 3:
                        comparison = g_item_inventory[second_index].field03 - g_item_inventory[first_index].field03;
                        break;
                    case 4:
                        comparison = ITEM_TABLE[second_id].price - ITEM_TABLE[first_id].price;
                        break;
                    case 5:
                    default:
                        comparison = SORT_NAMES[1][second_id].key - SORT_NAMES[1][first_id].key;
                        break;
                    }
                    key++;
                } while (!comparison && key <= D_801939E9[category].last);
                if (reverse) {
                    comparison = -comparison;
                }
                if (comparison < 0) {
                    ScenarioInventory swap;
                    memcpy(&g_item_inventory[first_index], &swap, sizeof(swap));
                    memcpy(&g_item_inventory[second_index], &g_item_inventory[first_index], sizeof(swap));
                    memcpy(&swap, &g_item_inventory[second_index], sizeof(swap));
                    first_id = second_id;
                }
            }
        }
    }
}

void army_org_load_class_sprite(s32 resource_index, s32 grayscale)
{
    u16 *loaded_pixels;
    u16 *pixels;
    u8 *data;
    u8 *early_data;
    u16 active_index;
    void *resource;
    u32 index;

    early_data = g_army_org_workspace;
    active_index = ((ArmyOrgSpritePreview *)early_data)->active;
    resource = ((MenuAssets *)early_data)->resources[active_index];
    if (resource != 0) {
        resource_free(resource);
        early_data = g_army_org_workspace;
        active_index = ((ArmyOrgSpritePreview *)early_data)->active;
        ((MenuAssets *)early_data)->resources[active_index] = 0;
    }

    resource = class_load_sprite(resource_index & 0xFF, *(u8 *)0x801939D3, &loaded_pixels);
    data = g_army_org_workspace;
    active_index = ((ArmyOrgSpritePreview *)data)->active;
    ((MenuAssets *)data)->resources[active_index] = resource;
    active_index = ((ArmyOrgSpritePreview *)data)->active;
    ((MenuAssets *)data)->pixels[active_index] = loaded_pixels;

    if ((grayscale & 0xFF) != 0) {
        pixels = loaded_pixels;
        for (index = 0; index < 80; index++, pixels++) {
            u16 pixel = *pixels;
            u32 packed = pixel & 0xFFFF;
            f32 intensity;
            u32 first_channel;
            u32 red;
            u32 green;
            u32 blue;

            intensity = ((f32)(s32)(packed >> 11) * 0.59f)
                + ((f32)(s32)((packed >> 6) & 0x1F) * 0.3f)
                + ((f32)(s32)((packed >> 1) & 0x1F) * 0.11f)
                + 0.5f;
            if (31.0f < intensity) {
                intensity = 31.0f;
            }
            first_channel = (u32)intensity;
            red = first_channel;
            green = (u32)intensity;
            blue = (u32)(intensity * 0.8f);
            *pixels = (red << 11) | (green << 6) | (blue << 1) | (pixel & 1);
        }
    }
}

void func_000c6e38(u16 member)
{
    u16 index = member;
    u8 variant;
    u8 primary, secondary;
    u16 weapon;
    SpriteTable *table;

    switch (g_player_character_records[index].record.secondary_class_id) {
    case 11: case 15: case 20: case 22: case 26: case 33: case 34:
        func_000c6fe8(member);
        break;
    default:
        advance_sprite_preview();
        variant = D_801939D3;
        primary = g_player_character_records[index].record.primary_class_id;
        secondary = g_player_character_records[index].record.secondary_class_id;
        weapon = preview_weapon((u8)index);
        table = func_000708c0(primary, secondary, variant, 1, weapon, 1);
        ARMY_ORG_SPRITE_PREVIEW->tables[ARMY_ORG_SPRITE_PREVIEW->active] = table;
        break;
    }
}

void func_000c6fe8(u16 member)
{
    u8 primary, secondary, variant;
    s32 status, grayscale;
    s32 weapon;
    s32 count;
    s32 side;
    SpriteTable *table;
    u16 equipment;

    if (member == ARMY_ORG_EMPTY_SLOT) {
        return;
    }
    advance_sprite_preview();
    variant = D_801939D3;
    side = 1;
    if (member >= ARMY_ORG_SOLDIER_MEMBER_START) {
        READ_SOLDIER_PREVIEW(member, secondary, primary, weapon, count, status);
    } else {
        primary = g_player_character_records[member].record.primary_class_id;
        secondary = g_player_character_records[member].record.secondary_class_id;
        equipment = preview_weapon((u8)member);
        status = g_player_character_records[member].record.status_flags;
        weapon = equipment;
        count = 1;
    }
    grayscale = status & CHARACTER_STATUS_PETRIFIED;
    if (grayscale) {
        table = func_00070890(primary, secondary, variant, side, weapon, count);
        status = ARMY_ORG_SPRITE_PREVIEW->active;
        ARMY_ORG_SPRITE_PREVIEW->tables[status] = table;
    } else {
        table = func_00070864(primary, secondary, variant, side, weapon, count);
        ARMY_ORG_SPRITE_PREVIEW->tables[ARMY_ORG_SPRITE_PREVIEW->active] = table;
    }

    army_org_load_class_sprite(primary, grayscale);
}
