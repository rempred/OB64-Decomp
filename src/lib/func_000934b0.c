#include "game/army_org_panel_draw.h"
#include "game/character_equipment_preview.h"
#include "game/equipment_data.h"

extern u8 D_801EE868[], D_060047F0[], D_06000180[], D_06003FE8[];
extern void func_00087908(s32 x0, s32 y0, s32 x1, s32 y1);
extern void func_0004ef34(void *text, s32 x, s32 y);

static inline s32 equipment_y(long last, long y)
{
    return y + last;
}

static inline void draw_capacity_area(s32 y, s32 x, s32 row)
{
    s32 upper = equipment_y(row * 16 + 8, y);
    func_00087908(x + 22, upper, x + 110, upper + 8);
}

static inline void restore_slot_alpha(s32 alpha)
{
    COMBAT_DRAW_PAIR(0xFA000000, (u32)(0xFFFFFF00 | (u8)alpha));
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (alpha == 255) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
}

static inline void draw_capacity_strip(s32 x, s32 y, s32 row, s32 alpha)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFA000000, alpha <= 128 ? (u32)(0xFFFFFF00 | (u8)alpha) : 0xFFFFFF80);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0x240);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C03C);
    {
        u32 palette = (u32)ARMY_ORG_PANEL_ASSETS->palette + 0x8E0;
        COMBAT_DRAW_PAIR(0xFD100000, palette);
    }
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    draw_capacity_area(y, x, row);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
}

static inline void draw_equipment_label(int row, s32 x, int y, u16 id)
{
    void *label = equipment_get_name(id);
    func_0004ef34(label, x + 22, equipment_y(row * 16 + 5, y));
}

static inline void draw_equipment_icon(u16 *equipment, int row, s32 slot, s32 x, int y)
{
    u8 *state;
    u32 bank;
    u32 offset;
    s32 top;

    state = g_army_org_workspace;
    bank = *(u32 *)(state + 0x18);
    COMBAT_DRAW_PAIR(0xFD100000, bank);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    top = row * 16;
    top += y;
    top += 4;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    offset = (u16)(equipment[slot] - 1) * 256 + 512;
    COMBAT_DRAW_PAIR(0xFD500000, ((u32 *)state)[6] + offset);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    func_00087200(x + 4, top, 0x1B);
}

static inline void draw_stock_values(int index, s32 y, s32 x, long row_offset)
{
    s32 number_x;
    s32 top;

    top = row_offset + y;
    top += 8;
    number_x = x + 113;
    if (index == EQUIPMENT_INVENTORY_NOT_FOUND) {
        func_00087200(x + 128, top, 0x19);
    } else {
        u8 used = g_equipment_inventory[index].equipped_count;
        u8 total = g_equipment_inventory[index].total_count;
        func_00088304(number_x, top, used, 2);
        func_00087200(x + 128, top, 0x19);
        func_00088304(x + 137, top, total, 2);
    }
}

static inline void draw_class_equipment_panel(ArmyOrgWindow *window, u8 page)
{
    s32 alpha = ((s16 *)((u8 *)window + 0xE0))[page];
    s32 x, y, slot, row;
    u16 selected_class;
    u8 class_id;
    u16 equipment[4];

    if (alpha == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    selected_class = *(u16 *)(g_army_org_workspace + 0x5E8);

    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3E0, ARMY_ORG_PANEL_ASSETS->image + 0x34C8, 16, 16, 2);
    class_id = ((u32)selected_class) & 0xff;
    for (slot = 0; slot < 4; slot++) {
        func_00087200(x + 4, y + slot * 16 + 4, 0x13);
        equipment[slot] = g_army_org_default_equipment_getters[slot](class_id, class_id);
    }
    {
        CombatDrawCommand *cmd = g_display_list_cursor;
        u8 *state = g_army_org_workspace;
        cmd->first = 0xDE000000;
        cmd->second = (u32)D_060047F0;
        g_display_list_cursor = cmd + 1;
        func_00087b30(D_06000180, (void *)((u32 *)state)[22], 80, 17, 2);
    }
    row = 0;
    for (slot = 0; slot < 4; slot++) {
        int index;
        long row_offset;

        index = *(u16 *)((u8 *)g_army_org_workspace + slot * sizeof(u16) + PREVIEW_INVENTORY_INDICES_OFFSET);
        if (index == 0xffff) {
            continue;
        }
        row_offset = row * 16;
        draw_stock_values(index, y, x, row_offset);
        row++;
    }
    row = 0;
    for (slot = 0; slot < 4; slot++) {
        if (equipment[slot] != 0) {
            u16 index = ((u16 *)(g_army_org_workspace + PREVIEW_INVENTORY_INDICES_OFFSET))[slot];
            if (g_equipment_inventory[index].total_count == EQUIPMENT_INVENTORY_MAX_STACK) {
                draw_capacity_strip(x, y, row, alpha);
                restore_slot_alpha(alpha);
                COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            } else {
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                restore_slot_alpha(((ArmyOrgWindow *)((u8 *)window + 2 * page))->alpha);
                COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
            draw_equipment_icon(equipment, row, slot, x, y);
            draw_equipment_label(row, x, y, equipment[slot]);
            row++;
        }
    }
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06003FE8);
    func_00087200(x + 32, y - 5, 0x2C);
    func_00087200(x + 108, y - 5, 0x2E);
}

void func_000934b0(s32 unused, s32 window_address, u8 page)
{
    draw_class_equipment_panel((ArmyOrgWindow *)window_address, page);
}
