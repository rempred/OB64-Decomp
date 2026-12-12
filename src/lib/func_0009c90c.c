#include "game/army_org_menu_panel.h"
#include "game/character_equipment_preview.h"
#include "game/equipment_data.h"

extern u8 D_060001A0[], D_06003FE8[], D_801EE868[];
u8 equipment_get_rank(s32 equipment);
u16 army_org_get_default_equipment_slot(s32 table, u8 member, u8 slot);
void func_00087908(s32 left, s32 top, s32 right, s32 bottom);

static inline void load_slot_background(void)
{
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3E0, ARMY_ORG_PANEL_ASSETS->image + 0x34C8,
                  16, 16, 2);
}

#define PANEL_ALPHA(win, layer) ((s16 *)((u8 *)(win) + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[layer]

static inline void draw_rank_strip(s32 x, s32 y, ArmyOrgWindow *window, u8 page)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFA000000, PANEL_ALPHA(window, page) <= 128
                                     ? 0xFFFFFF00 | PANEL_ALPHA(window, page) : 0xFFFFFF80);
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
    func_00087908(x + 20, y + 10, x + 108, y + 18);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void load_number_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_inventory_counts(u16 index, s32 y, s32 x, long row_offset)
{
    s32 top = row_offset + y;
    s32 number_x;
    top += 11;
    number_x = x + 111;
    if (index == EQUIPMENT_INVENTORY_NOT_FOUND) {
        func_00087200(x + 126, top, 0x19);
    } else {
        u8 used = g_equipment_inventory[index].equipped_count;
        u8 total = g_equipment_inventory[index].total_count;
        func_00088304(number_x, top, used, 2);
        func_00087200(x + 126, top, 0x19);
        func_00088304(x + 135, top, total, 2);
    }
}

static inline void draw_inventory_icon(u16 equipment, long top, s32 left, u8 *state, s32 y)
{
    u16 tile;
    u32 offset;

    /* Keep the row addition before the tile conversion for KMC scheduling. */
    top += y;
    tile = equipment - 1;
    offset = tile * 256 + 512;
    top += 6;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, ((u32 *)state)[6] + offset);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    func_00087200(left, top, 0x1B);
}

static inline void clip_inventory_x(ArmyOrgWindow *window)
{
    CombatDrawCommand *command;
    s32 left, right;
    u32 lower, upper;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    command = g_display_list_cursor++;
    left = window->current[0];
    upper = left < 0 ? 0xED000000 : (0xED000000 | (((u32)(s32)((float)left * 4.0f) & 0xFFF) << 12));
    command->first = upper;
    right = window->current[2];
    lower = right == 320 ? 0x4FC3BC : (((u32)(s32)((float)right * 4.0f) & 0xFFF) << 12) | 0x3BC;
    command->second = lower;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_inventory_panel(ArmyOrgWindow *window, u8 page)
{
    s32 alpha = PANEL_ALPHA(window, page);
    s32 x = window->current[0];
    s32 y = window->current[1];
    s32 row, slot;
    u16 id;
    u8 member;
    PanelScrollRange *range;

    if (!alpha) {
        return;
    }
    range = (PanelScrollRange *)(g_army_org_workspace + PREVIEW_SELECTION_INDEX_OFFSET);
    member = g_army_org_workspace[0x18B];
    army_org_panel_set_alpha(alpha);
    if (((member == 0) | (member >= CHARACTER_TABLE_CAPACITY)) == 0) {
        id = army_org_get_default_equipment_slot(0, member, g_army_org_workspace[0x1E21]);
    } else {
        id = 0;
    }

    if (!id) {
        load_slot_background();
        func_00087200(x + 4, y + 6, 0x13);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        func_0008acf0(x + 16, y + 16, PANEL_ALPHA(window, page), 0);
        draw_rank_strip(x, y, window, page);
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
        army_org_panel_set_alpha(PANEL_ALPHA(window, page));
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
        func_00087b30(D_06000180, (void *)((u32 *)g_army_org_workspace)[22], 80, 17, 2);
        func_00087200(x + 126, y + 11, 0x19);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    } else {
        equipment_get_rank(id);
        for (row = 0; row < 4; row++) {
            s32 top = row * 16 + y;
            slot = row + range->first;
            id = g_equipment_inventory[
                ((u16 *)(g_army_org_workspace + PREVIEW_INVENTORY_INDICES_OFFSET))[slot]].equipment_id;
            if (slot <= range->last) {
                u8 *state;
                u32 bank;
                load_slot_background();
                func_00087200(x + 4, top + 6, 0x13);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                if (equipment_get_rank(id) == 0) {
                    draw_rank_strip(x, top, window, page);
                    army_org_panel_set_alpha(PANEL_ALPHA(window, page));
                    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                }
                if ((s16)range->field_00 == slot && g_army_org_workspace[0x9A] == 1) {
                    func_00088fe0(x, top + 6, window->current[2], top + 22, PANEL_ALPHA(window, page));
                    load_highlight_palette();
                    func_0004ef34(equipment_get_name(id), x + 20, top + 7);
                    func_00050614();
                } else {
                    func_0004ef34(equipment_get_name(id), x + 20, top + 7);
                }
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                state = g_army_org_workspace;
                bank = ((u32 *)state)[6];
                COMBAT_DRAW_PAIR(0xFD100000, bank);
                COMBAT_DRAW_PAIR(0xE8000000, 0);
                COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
                draw_inventory_icon(id, row * 16, x + 4, state, y);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
        }
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
        func_00087b30(D_06000180, (void *)((u32 *)g_army_org_workspace)[22], 80, 17, 2);
        for (row = 0; row < 4; row++) {
            s32 index;
            slot = row + range->first;
            if ((s16)range->field_00 == slot && g_army_org_workspace[0x9A]) {
                load_number_palette((u32)D_060001A0);
            } else {
                load_number_palette((u32)D_06000180);
            }
            index = ((u16 *)(g_army_org_workspace + PREVIEW_INVENTORY_INDICES_OFFSET))[slot];
            if (g_equipment_inventory[index].equipment_id == *(s32 *)(g_army_org_workspace + 0x24FC)) {
                if (slot <= range->last) {
                    func_00087200(x + 112, y + row * 16 + 11, 0x3A);
                }
            } else if (slot <= range->last) {
                draw_inventory_counts(index, y, x, row * 16);
            }
        }
        clip_inventory_x(window);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06003FE8);
        func_00087200(x + 32, y - 3, 0x2C);
        func_00087200(x + 106, y - 3, 0x2E);
        army_org_panel_reset_scissor();
        func_0008bc4c(window, range, 6, -12);
    }
    if (g_army_org_workspace[0x9A]) {
        army_org_panel_reset_scissor();
        draw_menu_cursor(x - 8, ((s16)range->field_00 - range->first) * 16 + y + 8);
    }
}

void func_0009c90c(s32 unused, s32 window_address, u8 page)
{
    draw_inventory_panel((ArmyOrgWindow *)window_address, page);
}
