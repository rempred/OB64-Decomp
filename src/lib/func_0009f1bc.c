#include "game/army_org_menu_panel.h"
#include "game/army_org_selection_list.h"
#include "game/character_equipment_preview.h"
#include "game/scenario_panel_rect.h"

extern u8 D_06000100[], D_06000120[], D_060000C0[], D_060047A0[];
u16 func_000bd43c(s32 table_mode, s32 member, s32 stat_index);

static inline s32 stat_row_offset(s32 row, s32 pad)
{
    return row * 10 + pad;
}

static inline s32 above(s32 value, s32 maximum)
{
    return value > maximum;
}

static inline void load_number_palette(u32 address)
{
    COMBAT_DRAW_PAIR(0xFD100000, address);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_0009f1bc(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s16 alpha = ((ArmyOrgWindow *)((u8 *)window + page * 2))->alpha;
    s32 x;
    s32 y;
    s32 row;
    s16 selected;
    u8 member;
    u16 preview_item;
    PanelScrollRange *range;

    if (!alpha) {
        return;
    }

    selected = (s16)((ArmyOrgSelection *)g_army_org_workspace)->member;
    x = window->current[0];
    y = window->current[1];
    member = selected < 100 ? selected : 0;
    range = (PanelScrollRange *)(g_army_org_workspace + PREVIEW_SELECTION_INDEX_OFFSET);

    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3A0, ARMY_ORG_PANEL_ASSETS->image + 0x2F48, 32,
                  48, 2);
    for (row = 0; row < 6; row++) {
        s32 dy = row * 10 + 6;
        PANEL_RECT(x + 2, y + dy, x + 24, y + dy + 8, 0, row * 8);
    }

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(ARMY_ORG_PANEL_ASSETS->image + 0x948));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400800, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0xFC0FC);

    {
        u16 has_equip = army_org_get_character_equipment(0, g_army_org_workspace[0x18B],
                                                         g_army_org_workspace[0x1E21]);
        preview_item = 0;
        if (has_equip) {
            u16 index = ((u16 *)(g_army_org_workspace +
                                 PREVIEW_INVENTORY_INDICES_OFFSET))[(s16)range->field_00];
            preview_item = g_equipment_inventory[index].equipment_id;
        }
    }

    for (row = 0; row < 6; row++) {
        s32 slot;
        s32 result = func_000bd43c(0, member, (u8)row);
        s32 current = result + army_org_sum_preview_stat_bonus(0, member, (u8)row);

        {
            s32 disp = current;
            if (above(disp, 999)) {
                disp = 999;
            }
            func_000885a8(x + 25, y + stat_row_offset(row, 7), disp, -3);
        }

        for (slot = 1; slot < 5; slot++) {
            if (slot == *(u16 *)(g_army_org_workspace + PREVIEW_EQUIPMENT_SLOT_OFFSET)) {
                if (preview_item) {
                    result += (table_000dbcd0.stat[row])(preview_item);
                }
            } else {
                result += (table_000dbcd0.stat[row])(
                    army_org_get_character_equipment(0, member, (u8)slot));
            }
        }

        if (current < result) {
            load_number_palette((u32)D_06000100);
        } else if (result < current) {
            load_number_palette((u32)D_06000120);
        } else {
            load_number_palette((u32)D_060000C0);
        }

        {
            s32 disp = result;
            if (above(disp, 999)) {
                disp = 999;
            }
            func_000885a8(x + 54, y + stat_row_offset(row, 7), disp, -3);
        }

        load_number_palette((u32)D_060000C0);
        func_00087200(x + 46, y + stat_row_offset(row, 7), 0x44);

        if (current < result) {
            func_00087200(x + 75, y + stat_row_offset(row, 6), 0x42);
            func_00087200(x + 84, y + stat_row_offset(row, 7), 0x40);
        } else if (result < current) {
            func_00087200(x + 75, y + stat_row_offset(row, 7), 0x43);
            func_00087200(x + 84, y + stat_row_offset(row, 7), 0x41);
        }
    }
}
