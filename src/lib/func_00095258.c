#include "common/bcopy.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_inventory_menu.h"
#include "game/equipment_data.h"
#include "game/scenario_panel_rect.h"

extern u8 D_060001A0[], D_06003FE8[], D_801EE868[];
extern s8 *D_801EE404[], *D_801EE480[], *D_80187BD4[];
u8 func_00045400(s32 item);
u8 func_00045420(s32 item);
u8 func_00045460(s32 item);
s32 func_0005148c(void *text);
void func_00087908(s32 left, s32 top, s32 right, s32 bottom);
u16 func_000bb584(u8 remove, u16 id);
u16 func_000bb694(u8 remove, u16 equipment);

typedef struct {
    s16 cursor;
    u16 first, visible, last;
    s16 alternate;
} InventoryRange;

#define PAGE_ALPHA (((s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[page])
#define ACTIVE_MODE ((g_army_org_workspace[0x9A] != 0) & (g_army_org_workspace[0x9A] < 3))
#define INVENTORY_LABELS (*(s8 ***)(g_army_org_workspace + 0x1E24))

static inline void inventory_palette(u8 *palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

#define LOAD_INVENTORY_ICON(bank, id) { \
    u32 palette = (bank); \
    u16 tile; \
    u32 offset; \
    COMBAT_DRAW_PAIR(0xFD100000, palette); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000); \
    tile = (id) - 1; \
    offset = tile * 256 + 512; \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xFD500000, (bank) + offset); \
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xF5480400, 0); \
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C); \
}

static inline void draw_inventory(ArmyOrgWindow *window, u8 page)
{
    InventoryRange *range = (InventoryRange *)(g_army_org_workspace + 0x1BDA);
    s32 x, y = window->current[1], row, top, slot, index;
    u16 id;
    s8 label[16];
    s8 *detail = 0, *name;
    s32 count, visible;

    if (!PAGE_ALPHA) {
        return;
    }
    army_org_panel_set_alpha(PAGE_ALPHA);
    for (row = 0; row < 8; row++) {
        u16 *item;
        u8 dim;
        top = row * 16 + y;
        x = window->current[0];
        slot = row + range->first;
        index = ROW_INDEX(g_army_org_workspace, slot);
        if ((range->alternate == slot || range->cursor == slot) && g_army_org_workspace[0x9A] == 2) {
            x += 4;
        }
        if (slot <= range->last) {
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
            func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3E0, ARMY_ORG_PANEL_ASSETS->image + 0x34C8, 16, 16, 2);
            func_00087200(x + 4, top + 20, 0x13);
            dim = 0;
            if (CATEGORY(g_army_org_workspace) < 7) {
                item = &g_equipment_inventory[index].equipment_id;
            } else {
                item = &g_item_inventory[index].field00;
            }
            if (g_army_org_workspace[0x1E2C] & 1) {
                if (CATEGORY(g_army_org_workspace) >= 7 && !(func_00045460(*item) & 1)) {
                    dim++;
                }
            }
            if (dim) {
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                COMBAT_DRAW_PAIR(0xFA000000, PAGE_ALPHA <= 128 ? (0xFFFFFF00 | PAGE_ALPHA) : 0xFFFFFF80);
                COMBAT_DRAW_PAIR(0xFD500000, (u32)ARMY_ORG_PANEL_ASSETS->image + 0x5B48);
                COMBAT_DRAW_PAIR(0xF5500000, 0x07000240);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x0703F800);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5400200, 0x240);
                COMBAT_DRAW_PAIR(0xF2000000, 0x3C03C);
                inventory_palette(ARMY_ORG_PANEL_ASSETS->palette + 0x8E0);
                func_00087908(x + 20, top + 24, x + 108, top + 32);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
                army_org_panel_set_alpha(PAGE_ALPHA);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            if (range->cursor == slot && ACTIVE_MODE) {
                func_00088fe0(window->current[0], top + 20, window->current[2], top + 36, PAGE_ALPHA);
                load_highlight_palette();
            } else if (range->alternate == slot && g_army_org_workspace[0x9A] == 2) {
                func_000891d8(window->current[0], top + 20, window->current[2], top + 36, PAGE_ALPHA);
                load_highlight_palette();
            }
            if (CATEGORY(g_army_org_workspace) < 7) {
                id = g_equipment_inventory[index].equipment_id;
                name = equipment_get_name(id);
                switch (g_army_org_workspace[0x1DFE]) {
                case 0:
                    if ((u8)D_801EE404[equipment_get_category(id)][0] == 14) {
                        memcpy(D_801EE404[equipment_get_category(id)], label, 5);
                        label[5] = 15;
                        label[6] = 0;
                    } else {
                        memcpy(D_801EE404[equipment_get_category(id)], label, 4);
                        label[4] = 0;
                    }
                    break;
                case 5:
                    detail = INVENTORY_LABELS[0] + id * 8;
                    break;
                }
            } else {
                id = g_item_inventory[index].field00;
                name = item_get_name(id);
                switch (g_army_org_workspace[0x1DFE]) {
                case 0:
                    if ((u8)D_801EE404[equipment_get_category(id)][0] == 14) {
                        memcpy(D_801EE480[func_00045400(id)], label, 5);
                        label[5] = 15;
                        label[6] = 0;
                    } else {
                        memcpy(D_801EE480[func_00045400(id)], label, 4);
                        label[4] = 0;
                    }
                    break;
                case 5:
                    detail = INVENTORY_LABELS[1] + id * 8;
                    break;
                }
            }
            switch (g_army_org_workspace[0x1DFE]) {
            case 0:
                {
                    s32 offset = (33 - func_0005148c(label)) / 2;
                    s32 left = x + 115;
                    func_0004ef34(label, offset + left, top + 21);
                }
                break;
            case 2:
                detail = D_80187BD4[CATEGORY(g_army_org_workspace) < 7 ? (u8)equipment_get_element(id) : 8];
                memcpy(detail, label, 5);
                label[5] = 0;
                {
                    s32 offset = (33 - func_0005148c(label)) / 2;
                    s32 left = x + 115;
                    func_0004ef34(label, offset + left, top + 21);
                }
                break;
            case 5:
                func_0004ef34(detail, x + 115, top + 21);
                break;
            }
            func_0004ef34(name, x + 20, top + 21);
            func_00050614();
            COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            if (CATEGORY(g_army_org_workspace) < 7) {
                LOAD_INVENTORY_ICON(((u32 *)g_army_org_workspace)[6], id);
                func_00087200(x + 4, top + 20, 0x1B);
            } else {
                LOAD_INVENTORY_ICON(((u32 *)g_army_org_workspace)[7], id);
                func_00087200(x + 4, top + 20, 0x1B);
            }
        }
    }
    {
        CombatDrawCommand *command = g_display_list_cursor;
        u8 *state = g_army_org_workspace;
        command->first = 0xDE000000;
        command->second = (u32)D_060047F0;
        g_display_list_cursor = command + 1;
        func_00087b30(D_06000180, (void *)((u32 *)state)[22], 80, 17, 2);
    }
    for (row = 0; row < 8; row++) {
        top = row * 16 + y;
        x = window->current[0];
        slot = row + range->first;
        index = ROW_INDEX(g_army_org_workspace, slot);
        if ((range->alternate == slot || range->cursor == slot) && g_army_org_workspace[0x9A] == 2) {
            x += 4;
        }
        if (slot <= range->last) {
            if ((range->cursor == slot && ACTIVE_MODE) ||
                (range->alternate == slot && g_army_org_workspace[0x9A] == 2)) {
                inventory_palette(D_060001A0);
            } else {
                inventory_palette(D_06000180);
            }
            if (CATEGORY(g_army_org_workspace) < 7) {
                switch (g_army_org_workspace[0x1DFE]) {
                case 3:
                    func_00088304(x + 111, top + 24, g_equipment_inventory[index].equipped_count, 2);
                    func_00087200(x + 126, top + 24, 25);
                    func_00088304(x + 135, top + 24, g_equipment_inventory[index].total_count, 2);
                    break;
                case 1:
                    if (CATEGORY(g_army_org_workspace) == 2) {
                        func_00088304(x + 121, top + 24, equipment_get_strength_bonus(g_equipment_inventory[index].equipment_id), -4);
                    } else {
                        func_00088304(x + 121, top + 24, equipment_get_physical_resistance_bonus(g_equipment_inventory[index].equipment_id), -4);
                    }
                    break;
                case 4:
                    func_00088304(x + 107, top + 24, g_equipment_table[g_equipment_inventory[index].equipment_id].price, -6);
                    break;
                case 8:
                    func_00088304(x + 111, top + 24, func_000bb694(0, g_equipment_inventory[index].equipment_id), 2);
                    func_00087200(x + 126, top + 24, 25);
                    func_00088304(x + 135, top + 24, g_equipment_inventory[index].equipped_count, 2);
                    break;
                }
            } else {
                switch (g_army_org_workspace[0x1DFE]) {
                case 3:
                    if (!func_00045420(g_item_inventory[index].field00)) {
                        func_00088304(x + 111, top + 24, g_item_inventory[index].field02, 2);
                    } else {
                        func_00087200(x + 112, top + 27, 57);
                        func_00087200(x + 119, top + 27, 57);
                    }
                    func_00087200(x + 126, top + 24, 25);
                    func_00088304(x + 135, top + 24, g_item_inventory[index].field03, 2);
                    break;
                case 4:
                    func_00088304(x + 107, top + 24, ITEM_TABLE[g_item_inventory[index].field00].price, -6);
                    break;
                case 8:
                    func_00088304(x + 111, top + 24, func_000bb584(0, g_item_inventory[index].field00), 2);
                    func_00087200(x + 126, top + 24, 25);
                    func_00088304(x + 135, top + 24, g_item_inventory[index].field02, 2);
                    break;
                }
            }
        }
    }
    x = window->current[0];
    func_00087dec(ARMY_ORG_PANEL_ASSETS->palette + 0x5E0, ARMY_ORG_PANEL_ASSETS->image + 0x4B08, 112, 14);
    if (g_army_org_workspace[0x1E2C] & 1) {
        /* Keep the decrement separate so KMC preserves the second flag load. */
        count = 8;
        count--;
    } else {
        count = 8;
    }
    if (g_army_org_workspace[0x1E2C] & 1) {
        PANEL_RECT(x + 4, y + 5, x + 18, y + 19, 84, 0);
    } else {
        for (row = 0, visible = 0; row < count; row++) {
            if ((g_army_org_workspace + row)[0x1E00]) {
                s32 left = (x + 4) + visible * 15;
                u32 intensity = g_army_org_workspace[0x9D] == row ? 255 : 96;
                COMBAT_DRAW_PAIR(0xFA000000, (intensity << 24) | (intensity << 16) | (intensity << 8) | (u8)PAGE_ALPHA);
                PANEL_RECT(left, y + 5, left + 14, y + 19, ((g_army_org_workspace + row)[0x1E00] - 1) * 14, 0);
                visible++;
            }
        }
    }
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)PAGE_ALPHA);
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06003FE8);
    func_00087200(x + 32, y - 3, 0x2C);
    switch (g_army_org_workspace[0x1DFE]) {
    case 0:
        func_00087200(x + 116, y - 3, 0x31);
        break;
    case 3:
        func_00087200(x + 106, y - 3, 0x2E);
        break;
    case 1:
        if (CATEGORY(g_army_org_workspace) == 2) {
            func_00087200(x + 116, y - 3, 0x35);
        } else {
            func_00087200(x + 116, y - 3, 0x36);
        }
        break;
    case 2:
        func_00087200(x + 116, y - 3, 0x33);
        break;
    case 4:
        func_00087200(x + 126, y - 3, 0x32);
        break;
    case 5:
        func_00087200(x + 118, y - 3, 0x34);
        break;
    case 8:
        func_00087200(x + 98, y - 3, 0x38);
        func_00087200(x + 127, y - 3, 0x30);
        func_00087200(x + 136, y - 3, 0x2F);
        break;
    }
    if ((window->flags & 4) && ACTIVE_MODE) {
        draw_menu_cursor(x - 8, (range->cursor - range->first) * 16 + y + 23);
    }
    func_0008bc4c(window, (PanelScrollRange *)range, 24, -12);
}

void func_00095258(s32 unused, s32 window_address, u8 page)
{
    draw_inventory((ArmyOrgWindow *)window_address, page);
}
