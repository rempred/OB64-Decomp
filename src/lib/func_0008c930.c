#include "game/army_org_panel_draw.h"
#include "game/character_equipment.h"
#include "game/character_record.h"
#include "game/equipment_data.h"

extern u8 D_06000080[];
extern u8 D_801EE868[];

u8 func_000431a8(s32 primary, s32 secondary);
void func_0004ef34(void *text, s32 x, s32 y);
void func_00050604(void);
void func_00050614(void);
s32 func_0005148c(void *text);
void func_000876e4(s32 x0, s32 y0, s32 x1, s32 y1);

typedef struct {
    s8 *names[4];
    u16 items[4];
} EquipmentDisplay;

static inline void load_equipment_palette(u32 offset)
{
    u8 *palette = ARMY_ORG_PANEL_ASSETS->palette;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette + offset);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void load_icon(u16 item)
{
    CombatDrawCommand *load = g_display_list_cursor;
    u32 base, offset;

    load[0].first = 0xFD500000;
    base = *(u32 *)(g_army_org_workspace + 0x18);
    g_display_list_cursor = load + 1;
    item--;
    offset = ((item & 0xFFFF) << 8) + 0x200;
    load[0].second = base + offset;
    g_display_list_cursor = load + 2;
    load[1].first = 0xF5500000;
    load[1].second = 0x07000000;
    g_display_list_cursor = load + 3;
    load[2].first = 0xE6000000;
    load[2].second = 0;
    g_display_list_cursor = load + 4;
    load[3].first = 0xF3000000;
    load[3].second = 0x0707F400;
    g_display_list_cursor = load + 5;
    load[4].first = 0xE7000000;
    load[4].second = 0;
    g_display_list_cursor = load + 6;
    load[5].first = 0xF5480400;
    load[5].second = 0;
    g_display_list_cursor = load + 7;
    load[6].first = 0xF2000000;
    load[6].second = 0x3C03C;
}

static inline CharacterRecord *lookup_character(s32 player)
{
    return &g_player_character_records[(u8)player].record;
}

void func_0008c930(s32 x, s32 y, s32 member, s32 alpha)
{
    EquipmentDisplay display;
    s32 slot, mask;
    s32 primary, secondary;
    u8 player;
    CharacterRecord *character;
    ArmyOrgPanelAssets *assets;
    CombatDrawCommand *cmd;

    player = member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0;
    secondary = 1;
    primary = 1;
    cmd = g_display_list_cursor;
    assets = ARMY_ORG_PANEL_ASSETS;
    character = lookup_character(player);
    cmd->first = 0xDE000000;
    cmd->second = (u32)D_801EE868;
    g_display_list_cursor = cmd + 1;
    func_00087b30(assets->palette + 0x3E0, assets->image + 0x34C8, 16, 16, 2);
    func_00087200(x + 90, y + 6, 0x13);
    func_00087200(x + 160, y + 6, 0x13);
    func_00087200(x + 90, y + 32, 0x13);
    func_00087200(x + 160, y + 32, 0x13);

    if (member != 255) {
        display.items[0] = g_player_character_records[member].record.equipment_slot_0;
        display.items[1] = g_player_character_records[member].record.equipment_slot_1;
        display.items[2] = g_player_character_records[member].record.equipment_slot_2;
        display.items[3] = g_player_character_records[member].record.equipment_slot_3;
        if ((u32)(member - 1) < 99) {
            primary = character->primary_class_id;
            secondary = character->secondary_class_id;
        } else {
            primary = 1;
        }
        for (slot = 0; slot < 4; slot++) {
            u16 item = display.items[slot];

            if (item == 0) {
                item = g_army_org_default_equipment_getters[slot]((u8)primary, (u8)secondary);
            }
            display.items[slot] = item;
            display.names[slot] = equipment_get_name(item);
        }
    }

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha < 129 ? (alpha | ~0xFF) : -128);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C03C);
    for (mask = 1, slot = 0; slot < 4; slot++, mask *= 2) {
        s32 dx, dy, left, top, right, bottom;

        if (member != 255 && display.items[slot] && !(func_000431a8((u8)primary, (u8)secondary) & mask)) {
            load_equipment_palette(0x8C0);
        } else if (member == 255 || !display.items[slot]) {
            load_equipment_palette(0x900);
        } else {
            load_equipment_palette(0x8E0);
        }
        dx = (slot & 1) * 174;
        dy = (slot / 2) * 26;
        left = dx + 2;
        top = dy + 6;
        right = dx + 90;
        bottom = dy + 22;
        func_000876e4(x + left, y + top, x + right, y + bottom);
    }

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    army_org_panel_set_alpha(alpha);
    if (member != 255) {
        u32 icon_table;
        u8 *work;

        slot = 0;
        do {
            if (display.items[slot] != 0) {
                s32 name_x, name_y, width;

                if (slot & 1) {
                    name_x = x + 177;
                } else {
                    width = func_0005148c(display.names[slot]) - 90;
                    name_x = x - width;
                }
                if (slot / 2) {
                    name_y = y + 33;
                } else {
                    name_y = y + 7;
                }
                if (g_army_org_workspace[0x9F] == 1 &&
                    display.items[slot] != (u16)g_army_org_default_equipment_getters[slot]((u8)primary, (u8)secondary)) {
                    s32 dx = (slot & 1) * 158 + 2;
                    s32 dy = (slot / 2) * 26 + 6;
                    s32 left = x + dx;
                    s32 top = y + dy;
                    func_00088fe0(left, top, left + 104, top + 16, alpha);
                    func_00050604();
                    {
                        CombatDrawCommand *load = g_display_list_cursor;
                        u8 *palette = D_06000080;
                        g_display_list_cursor = load + 1;
                        load[0].first = 0xFD100000;
                        load[0].second = (u32)palette;
                        g_display_list_cursor = load + 2;
                        load[1].first = 0xE8000000;
                        load[1].second = 0;
                        g_display_list_cursor = load + 3;
                        load[2].first = 0xF5000100;
                        load[2].second = 0x07000000;
                        g_display_list_cursor = load + 4;
                        load[3].first = 0xE6000000;
                        load[3].second = 0;
                        g_display_list_cursor = load + 5;
                        load[4].first = 0xF0000000;
                        load[4].second = 0x0703C000;
                        g_display_list_cursor = load + 6;
                        load[5].first = 0xE7000000;
                        load[5].second = 0;
                    }
                }
                func_0004ef34(display.names[slot], name_x, name_y);
                func_00050614();
            }
            slot++;
        } while (slot < 4);
        {
            CombatDrawCommand *load;
            load = g_display_list_cursor;
            work = g_army_org_workspace;
            load[0].first = 0xE3001001;
            load[0].second = 0x8000;
            g_display_list_cursor = load + 1;
            icon_table = ((u32 *)work)[6];
            g_display_list_cursor = load + 2;
            load[1].first = 0xFD100000;
            load[1].second = icon_table;
            g_display_list_cursor = load + 3;
            load[2].first = 0xE8000000;
            load[2].second = 0;
            g_display_list_cursor = load + 4;
            load[3].first = 0xF5000100;
            load[3].second = 0x07000000;
            g_display_list_cursor = load + 5;
            load[4].first = 0xE6000000;
            load[4].second = 0;
            g_display_list_cursor = load + 6;
            load[5].first = 0xF0000000;
            load[5].second = 0x073FC000;
            g_display_list_cursor = load + 7;
            load[6].first = 0xE7000000;
            load[6].second = 0;
        }
        for (slot = 0; slot < 4; slot++) {
            if (display.items[slot] != 0) {
                s32 icon_x, icon_y;

                if (slot & 1) {
                    icon_x = x + 160;
                } else {
                    icon_x = x + 90;
                }
                if (slot / 2) {
                    icon_y = y + 32;
                } else {
                    icon_y = y + 6;
                }
                load_icon(display.items[slot]);
                func_00087200(icon_x, icon_y, 0x1B);
            }
        }
    }
}
