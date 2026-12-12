#include "common/ob64_runtime_strings.h"
#include "game/army_org_class_panel_draw.h"
#include "game/army_org_inventory_menu.h"
#include "game/equipment_data.h"
#include "game/character_equipment.h"
#include "game/scenario_panel_rect.h"
#include "common/bcopy.h"
#include "game/army_org_draw_calls.h"
#include "game/army_org_window_calls.h"
#include "game/army_org_panel_draw.h"
#include "game/army_org_menu_panel.h"
#include "game/army_org.h"
#include "game/combat_draw_commands.h"
#include "game/army_org_squad_panel.h"
#include "game/character_record.h"

/* The menu headers supply the inventory and player record views used here.
 * Keep the alternate declarations private to the scenario header. */
#define ScenarioInventory ScenarioItemInventory
#define g_item_inventory scenario_item_inventory_view
#define g_player_character_records scenario_player_records_view
#include "game/scenario_item_views.h"
#undef g_player_character_records
#undef g_item_inventory
#undef ScenarioInventory

typedef struct {
    s16 cursor;
    u16 first, visible, last;
    s16 alternate;
} InventoryRange;

typedef struct {
    u8 prefix[0x1C];
    u32 icon_bank;
} StockImages;

typedef struct {
    u8 reserved[0x58];
    void *numbers;
} SaleNumberAssets;

typedef struct {
    u8 reserved[0x1BDA];
    s16 index;
} SaleList;

typedef struct {
    u8 reserved[0x176];
    u16 stock;
    u16 quantity;
    u16 field_17A;
} EquipmentOrder;

typedef struct PanelAssets {
    u32 unused;
    u32 image;
    u32 palette;
    u8 reserved[0x58];
    u32 secondary_image;
} PanelAssets;

extern EquipmentStatAdjustment D_801EF298[];
extern AlternateEquipmentStatAdjustment D_801EF2B0[];
extern u8 D_06000100[];
extern u8 D_06000120[];
extern u8 D_060000C0[];
extern u8 D_060063C8[];
extern u8 D_06005EC0[];
extern s8 D_801EEE00[];
extern s8 D_801EEE0C[];
extern s8 D_801EEE14[];
extern s8 D_801EEE1C[];
extern s8 D_801EF938[];
extern s8 D_801EF93C[];
extern s8 *D_801EE404[];
extern s8 *D_801EE46C[];
extern s8 *D_801EE480[];
extern s8 *D_801EE494[];
extern s8 *D_801EE4A4[];
extern s8 *D_80187BD4[];
extern u8 D_060001A0[];
extern u8 D_06003FE8[];
extern u8 D_801EEE24[];
extern u8 D_801EEE2C[];
extern u8 D_801EEE38[];
extern u8 D_801EEE40[];
extern u8 D_801EEE44[];
extern u8 D_801EEE58[];
extern u8 D_06005E30[];
extern u16 D_801EE388[];
extern u8 D_801EEE70[];
extern u32 g_player_goth[];

int func_0005148c(void *text);
int strlen(const s8 *text);
int equipment_get_inflict_flags(int arg0);
u8 equipment_get_protect_flags(int arg0);
u8 func_00045400(int arg0);
u8 func_00045440(int arg0);
u8 func_00045420(s32 item);
u8 func_00045460(s32 item);
void func_00087908(s32 left, s32 top, s32 right, s32 bottom);
u16 func_000bb584(u8 remove, u16 id);
u16 func_000bb694(u8 remove, u16 equipment);
extern s32 army_org_get_class_equipment_set_price(u8 class_id);
extern s32 army_org_calc_class_change_equipment_cost(s32 character, s32 class_id);
extern u8 class_get_item_capacity(s32 primary_class, s32 secondary_class);

static inline s32 panel_coord(s32 base, s32 offset)
{
    return base + offset;
}

static inline void load_stat_palette(u32 palette)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void select_stat_palette(s32 value)
{
    if (value > 0) {
        load_stat_palette((u32)D_06000100);
    } else if (value < 0) {
        load_stat_palette((u32)D_06000120);
    } else {
        load_stat_palette((u32)D_060000C0);
    }
}

void func_000943a0(s32 unused, s32 address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)address;
    s32 alpha = ((s16 *)((u8 *)window + 0xE0))[page];
    s32 x, y, row, length;
    u8 *state;
    s8 text[64];
    u16 id;
    s32 item;
    u8 inflict, protect;
    s8 *name;

    if (!alpha) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);
    state = g_army_org_workspace;
    if (CATEGORY(state) < 7) {
        id = g_equipment_inventory[ROW_INDEX(state, SELECTION(state))].equipment_id;
        item = (u16)id;
        name = D_801EE404[(u8)equipment_get_category(item)];
        {
            s32 center = func_0005148c(name) / 2 - 52;
            func_0004ef34(name, x - center, y + 2);
        }
        inflict = equipment_get_inflict_flags(item) & 14;
        protect = equipment_get_protect_flags(item) & 14;
        if ((inflict != 0) | (protect != 0)) {
            text[0] = 14;
            strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EEE00);
            strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF938);
            strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_80187BD4[(u8)equipment_get_element(item)]);
            length = strlen(text);
            text[length] = 15;
            text[length + 1] = 0;
            func_0004ef34(text, x + 2, y + 16);
            if (inflict) {
                s32 index = 0;
                do {
                    inflict >>= 1;
                    ++index;
                } while (!(inflict & 1));
                text[0] = 14;
                strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EE4A4[index]);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF93C);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EEE0C);
                length = strlen(text);
                text[length] = 15;
                text[length + 1] = 0;
            } else if (protect) {
                s32 index;
                if ((u8)equipment_get_protect_flags(item) == 0x2E) {
                    index = 8;
                } else {
                    index = 0;
                    do {
                        protect >>= 1;
                        ++index;
                    } while (!(protect & 1));
                }
                text[0] = 14;
                strcpy_0002c950((unsigned char *)(text + 1), (const unsigned char *)D_801EE4A4[index]);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EF93C);
                strcat_0002ca20((unsigned char *)text, (const unsigned char *)D_801EEE14);
                length = strlen(text);
                text[length] = 15;
                text[length + 1] = 0;
            }
            func_0004ef34(text, x + 8, y + 29);
        } else {
            func_0004ef34(D_801EEE00, x + 4, y + 16);
            func_0004ef34(D_80187BD4[(u8)equipment_get_element(item)], x + 32, y + 29);
        }
        load_panel_numbers();
        for (row = 0; row < 7; row++) {
            s32 stat = D_801EF298[row](id);
            s32 resistance = D_801EF2B0[row](id);
            if (row < 6) {
                select_stat_palette(stat);
                func_000885a8(panel_coord(x, row / 3 * 54 + 20), panel_coord(y, row % 3 * 10 + 44), stat, -4);
            }
            select_stat_palette(resistance);
            func_000885a8(x + 74, panel_coord(y, row * 10 + 80), resistance, -4);
        }
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
        func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3A0, ARMY_ORG_PANEL_ASSETS->image + 0x2F48, 32, 48, 2);
        for (row = 0; row < 7; row++) {
            if (row < 6) {
                CombatDrawCommand *rectangle;
                CombatDrawCommand *cmd;
                s32 dx, dy, x0, y0;
                u32 s_field, t_base;
                s32 dy_clip, y_clip;

                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
                rectangle = g_display_list_cursor++;
                dx = row / 3 * 54 + 4;
                x0 = x + dx;
                {
                    u32 hi = COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x0 + 22)), 12, 12);
                    dy = row % 3 * 10 + 44;
                    y0 = y + dy;
                    rectangle->first = COMBAT_DRAW_FIELD(0xe4, 24, 8) | hi |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y0 + 8)), 0, 12);
                }
                rectangle->second = COMBAT_DRAW_FIELD(0, 24, 3) |
                                    COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x0)), 12, 12) |
                                    COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y0)), 0, 12);
                cmd = g_display_list_cursor++;
                cmd->first = COMBAT_DRAW_FIELD(0xe1, 24, 8);
                t_base = (row * 8) << 5;
                s_field = COMBAT_DRAW_FIELD(0 - PANEL_CLIP(x0, PANEL_QUARTER(x0), 1 << 10), 16, 16);
                dy_clip = row % 3 * 10 + 44;
                y_clip = y + dy_clip;
                cmd->second = s_field | COMBAT_DRAW_FIELD(t_base - PANEL_CLIP(y_clip, y_clip << 2, 1 << 10), 0, 16);
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xf1, 24, 8),
                    COMBAT_DRAW_FIELD(1 << 10, 16, 16) | COMBAT_DRAW_FIELD(1 << 10, 0, 16));
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
            }
            func_00087200(x + 72, panel_coord(y, row * 10 + 80), 0x27);
        }
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060063C8);
        for (row = 0; row < 7; row++) {
            s32 dy = row * 10 + 80;
            if (!(row & 1)) {
                load_stat_palette((u32)(D_06005EC0 + row * 16));
            }
            PANEL_RECT(x + 4, y + dy, x + 12, y + dy + 8, (row & 1) * 8, 0);
            func_00087200(x + 16, y + dy, 0x50);
            {
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
                {
                    CombatDrawCommand *rectangle = g_display_list_cursor++;
                    s32 dy_clip;
                    rectangle->first = COMBAT_DRAW_FIELD(0xe4, 24, 8) |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 68)), 12, 12) |
                                       COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + dy + 8)), 0, 12);
                    rectangle->second = COMBAT_DRAW_FIELD(0, 24, 3) |
                                        COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x + 36)), 12, 12) |
                                        COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y + dy)), 0, 12);
                    COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe1, 24, 8),
                        COMBAT_DRAW_FIELD(((0) << 5) - PANEL_CLIP(x + 36, PANEL_QUARTER(x + 36), 1 << 10), 16, 16) |
                        COMBAT_DRAW_FIELD(((16 + row * 8) << 5) -
                            PANEL_CLIP(y + dy_clip, (dy_clip = row * 10 + 80, (y + dy_clip) << 2), 1 << 10), 0, 16));
                    COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xf1, 24, 8),
                        COMBAT_DRAW_FIELD(1 << 10, 16, 16) | COMBAT_DRAW_FIELD(1 << 10, 0, 16));
                }
                COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe7, 24, 8), 0);
            }
        }
    } else {
        id = g_item_inventory[ROW_INDEX(state, SELECTION(state))].field00;
        func_0004ef34(D_801EE46C[func_00045400(id)], x + 4, y + 4);
        func_0004ef34(D_801EE480[func_00045400(id)], x + 32, y + 17);
        func_0004ef34(D_801EEE1C, x + 4, y + 34);
        func_0004ef34(D_801EE494[func_00045440(id)], x + 32, y + 47);
    }
}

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

void func_00096b74(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s16 alpha = *(s16 *)((u8 *)window + page * sizeof(s16) + 0xE0);
    s32 x = window->current[0];
    s32 y = window->current[1];

    if (alpha == 0) {
        return;
    }
    army_org_panel_set_alpha(alpha);
    func_0004ef34(D_801EEE24, x + 21, y + 2);
    func_0004ef34(D_801EEE2C, x + 21, y + 18);
    func_0004ef34(D_801EEE38, x + 21, y + 34);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060059E8);
    {
        s32 row_offset = window->field_E7 * 16;
        s32 cursor_y = y + 4;
        func_00087200(x + 3, row_offset + cursor_y, 0x46);
    }
}

void func_00096d18(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s16 alpha = *(s16 *)((u8 *)window + page * sizeof(s16) + 0xE0);
    s32 x = window->current[0];
    s32 y = window->current[1];

    if (alpha == 0) {
        return;
    }
    army_org_panel_set_alpha(alpha);
    func_0004ef34(D_801EEE40, x + 21, y + 2);
    func_0004ef34(D_801EEE44, x + 21, y + 14);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060059E8);
    {
        s32 row_offset = (window->field_E7 & 1) * 14;
        s32 cursor_y = y + 4;
        func_00087200(x + 3, row_offset + cursor_y, 0x46);
    }
}

static inline void clip_menu_window(ArmyOrgWindow *window, s32 use_window_height)
{
    CombatDrawCommand *clip;
    u32 top_left, bottom_right;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    clip = g_display_list_cursor++;
    top_left = window->current[0] >= 0
        ? COMBAT_DRAW_FIELD((s32)(window->current[0] * 4.0f), 12, 12) | 0xED000000
        : 0xED000000;
    if (use_window_height) {
        u32 fields = top_left;
        if (window->current[1] >= 0) {
            fields |= COMBAT_DRAW_FIELD((s32)(window->current[1] * 4.0f), 0, 12);
        }
        clip->first = fields;
    } else {
        clip->first = top_left;
    }

    if (use_window_height) {
        u32 right = window->current[2] == 320
            ? 0x4FC000 : COMBAT_DRAW_FIELD((s32)(window->current[2] * 4.0f), 12, 12);
        if (window->current[3] != 240) {
            bottom_right = right | COMBAT_DRAW_FIELD((s32)(window->current[3] * 4.0f), 0, 12);
        } else {
            bottom_right = right | 0x3BC;
        }
        clip->second = bottom_right;
    } else {
        if (window->current[2] != 320) {
            bottom_right = COMBAT_DRAW_FIELD((s32)(window->current[2] * 4.0f), 12, 12) | 0x3BC;
        } else {
            bottom_right = 0x4FC3BC;
        }
        clip->second = bottom_right;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_menu_rows(ArmyOrgWindow *window, u8 page)
{
    s32 x, y, count, row, cursor;
    u8 list_index;
    PanelBorderAssets *assets;
    PanelMenuSelection *ranges;

    if (*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2) == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    assets = *(PanelBorderAssets **)(g_army_org_workspace + 0x1E24);
    ranges = (PanelMenuSelection *)(g_army_org_workspace + 0x1BE4);
    army_org_panel_set_alpha(*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
    func_00087b30(D_06000180, (void *)((u32 *)g_army_org_workspace)[22], 80, 17, 2);
    list_index = (g_army_org_workspace + g_army_org_workspace[0x9D])[0x1E00] - 1;
    count = D_801939E9[list_index].last + 1;
    if (count > 5) {
        count = 5;
    }
    for (row = 0; row < count; row++) {
        func_00088304(x + 8, (row * 22 + y) + 44, ranges->first + row + 1, 1);
    }
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_00087b30(assets->palette, assets->image, 16, 8, 6);
    func_0008c19c(x - 4, y + 28, window->current[2] + 4);
    func_00087b30(assets->palette + 0x20, assets->image + 0x40, 32, 16, 2);
    clip_menu_window(window, 0);
    func_00087200(x + 16, y - 3, 0x37);
    func_00087200(x + 64, y + 28, 0x20);
    if (g_army_org_workspace[0x9A] >= 3) {
        COMBAT_DRAW_PAIR(0xFA000000, 0x80808080);
    }
    clip_menu_window(window, 1);
    func_0008fa7c(assets, x + 8, y + 8, 92, ranges->cursor == -1);
    army_org_panel_set_alpha(*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
    if (ranges->cursor == -1 || g_army_org_workspace[0x9A] >= 3) {
        load_highlight_palette();
    }
    func_0004ef34(D_801EEE48, x + 14, y + 8);
    func_00050614();
    for (row = 0; row < count; row++) {
        func_0009046c(assets, ranges, 0, row, x + 20, (y + 40) + row * 22);
    }
    army_org_panel_reset_scissor();
    cursor = ranges->cursor;
    if (cursor >= 0) {
        draw_menu_cursor(x - 8, (cursor - ranges->first) * 22 + y + 40);
    } else {
        draw_menu_cursor(x - 8, y + 8);
    }
    func_0008bc4c(window, (PanelScrollRange *)ranges, 36, -12);
}

void func_00096eb4(s32 unused, s32 window_address, u8 page)
{
    draw_menu_rows((ArmyOrgWindow *)window_address, page);
}

static inline void draw_tabbed_menu_rows(ArmyOrgWindow *window, u8 page)
{
    s32 x, y, count, row, cursor;
    s32 visible_tab_count;
    u8 list_index;
    PanelBorderAssets *assets;
    PanelMenuSelection *ranges;

    if (*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2) == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    assets = *(PanelBorderAssets **)(g_army_org_workspace + 0x1E24);
    ranges = (PanelMenuSelection *)(g_army_org_workspace + 0x1BDA);
    army_org_panel_set_alpha(*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
    func_00087b30(D_06000180, (void *)((u32 *)g_army_org_workspace)[22], 80, 17, 2);
    list_index = g_army_org_workspace[0x9D];
    count = D_80193A51[list_index].last + 1;
    if (count > 3) {
        count = 3;
    }
    for (row = 0; row < count; row++) {
        func_00088304(x + 8, (row * 22 + y) + 86, ranges->first + row + 1, 1);
    }

    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    if (g_army_org_workspace[0x9A] >= 3) {
        COMBAT_DRAW_PAIR(0xFA000000, 0x80808080);
    }
    func_0008fa7c(assets, x + 8, y + 24, 92, ranges->cursor == -2);
    func_0008fa7c(assets, x + 8, y + 46, 92, ranges->cursor == -1);
    army_org_panel_set_alpha(*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
    func_00087dec(assets->palette + 0xE0, assets->image + 0x440, 48, 16);
    for (row = 0, visible_tab_count = 0; row < 3; row++) {
        if ((g_army_org_workspace + row)[0x1E00] != 0) {
            s32 left = (x + 4) + (visible_tab_count * 15);
            s32 right = left + 14;
            u32 intensity = g_army_org_workspace[0x9D] == row ? 0xFF : 0x60;
            COMBAT_DRAW_PAIR(0xFA000000, (intensity << 24) | (intensity << 16) |
                             (intensity << 8) | (u8)*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
            PANEL_RECT(left, y + 5, right, y + 19, row * 13, 0);
            visible_tab_count++;
        }
    }
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + page * 2));
    if (ranges->cursor == -2 || g_army_org_workspace[0x9A] >= 3) {
        load_highlight_palette();
    }
    func_0004ef34(D_801EEE48, x + 14, y + 24);
    func_00050614();
    if (ranges->cursor == -1 || g_army_org_workspace[0x9A] >= 3) {
        load_highlight_palette();
    }
    func_0004ef34(D_801EEE58, x + 10, y + 46);
    func_00050614();
    for (row = 0; row < count; row++) {
        func_0009046c(assets, ranges, 1, row, x + 20, (y + 82) + row * 22);
    }
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    cursor = ranges->cursor;
    if (cursor >= 0) {
        draw_menu_cursor(x - 8, (cursor - ranges->first) * 22 + y + 82);
    } else {
        draw_menu_cursor(x - 8, cursor * 22 + y + 68);
    }
    func_00087b30(assets->palette, assets->image, 16, 8, 6);
    func_0008c19c(x - 4, y + 68, window->current[2] + 4);
    func_00087b30(assets->palette + 0x20, assets->image + 0x40, 32, 16, 2);
    func_00087200(x + 16, y - 3, 0x37);
    func_00087200(x + 64, y + 68, 0x20);
    func_0008bc4c(window, (PanelScrollRange *)ranges, 80, -12);
}

void func_000978b0(s32 unused, s32 window_address, u8 page)
{
    draw_tabbed_menu_rows((ArmyOrgWindow *)window_address, page);
}

static inline void select_item_palette(u32 palette, u32 count, u32 tile_mode)
{
    COMBAT_DRAW_PAIR(0xFD100000, palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(tile_mode, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, count);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void finish_stock_icon(u16 tile, s32 top, s32 left, u8 *state)
{
    u32 offset = tile * 256 + 512;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, ((StockImages *)state)->icon_bank + offset);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
    func_00087200(left, top, 0x1B);
}

static inline void draw_stock_tile(s32 top, s32 item, s32 x, u8 *state)
{
    finish_stock_icon((u16)(item - 1), top, x + 4, state);
}

static inline s32 stock_cursor_offset(u8 step)
{
    ArmyOrgCursorOffsets pattern = D_801EF8E8;
    s32 offset;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060059E8);
    if (step) {
        u8 *state = g_army_org_workspace;
        u8 frame = state[0x60B];
        offset = pattern.offsets[frame];
        if (step == 1) {
            state[0x60B] = frame + 1;
        }
        if (offset == 99) {
            offset = 0;
            g_army_org_workspace[0x60B] = 0;
        }
    } else {
        offset = 0;
    }
    return offset;
}

static inline void draw_stock_name(s32 item, s32 x, s32 y, s32 row)
{
    s8 *name;
    s32 label_offset = 7;
    label_offset += row * 16;
    name = item_get_name(item);
    func_0004ef34(name, x + 20, y + label_offset);
}

static inline void load_stock_highlight(void)
{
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

void func_000983ac(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s16 alpha = ((s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[page];
    PanelScrollRange *range;
    s32 x, y = window->current[1], row, slot, cursor_y, cursor_x;
    u8 step;
    s32 offset;
    u16 palette_offset;
    u32 tile_mode, count_mode;
    if (alpha == 0) {
        return;
    }
    army_org_panel_set_alpha(alpha);
    range = (PanelScrollRange *)(g_army_org_workspace + 0x1BDA);
    for (row = 0; row < 6; row++) {
        u32 index;
        s32 top = row * 16 + y;
        x = window->current[0];
        slot = row + range->first;
        index = ((u16 *)(g_army_org_workspace + 0x1BEE))[slot];
        if (slot == (s16)range->field_00 && g_army_org_workspace[0x9A]) {
            x += 4;
        }
        if (slot < range->last) {
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
            func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3E0, ARMY_ORG_PANEL_ASSETS->image + 0x34C8, 16,
                          16, 2);
            func_00087200(x + 4, top + 6, 0x13);
        }
        if (slot == range->last) {
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06005E30);
            func_00087200(x + 4, top + 6, 0x13);
        } else if (slot < range->last) {
            index = (u32)g_item_inventory[(u16)index].field00;
            if ((s16)range->field_00 == slot) {
                func_00088fe0(window->current[0], top + 6, window->current[2], top + 22,
                              ((s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[page]);
                if (index != 0xFF) {
                    load_stock_highlight();
                    draw_stock_name(index, x, y, row);
                    func_00050614();
                }
            } else if (index != 0xFF) {
                draw_stock_name(index, x, y, row);
            }
            if (index != 0xFF) {
                u8 *state;
                u32 bank;
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                state = g_army_org_workspace;
                bank = ((StockImages *)state)->icon_bank;
                COMBAT_DRAW_PAIR(0xFD100000, bank);
                COMBAT_DRAW_PAIR(0xE8000000, 0);
                COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
                draw_stock_tile((row * 16 + y) + 6, index, x, state);
            }
        }
    }
    {
        CombatDrawCommand *cmd = g_display_list_cursor;
        u8 *state = g_army_org_workspace;

        cmd->first = 0xDE000000;
        cmd->second = (u32)D_060047F0;
        g_display_list_cursor = cmd + 1;
        func_00087b30(D_06000180, (u8 *)((u32 *)state)[0x58 / 4], 80, 17, 2);
    }
    row = 0;
    tile_mode = 0xF5000100;
    count_mode = 0x0703C000;
    for (; row < 6; row++) {
        s32 index;

        slot = row + range->first;
        x = window->current[0];
        if (slot == (s16)range->field_00 && g_army_org_workspace[0x9A]) {
            x += 4;
        }
        index = ((u16 *)(g_army_org_workspace + 0x1BEE))[slot];
        if ((s16)range->field_00 == slot) {
            select_item_palette((u32)D_060001A0, count_mode, tile_mode);
        } else {
            select_item_palette((u32)D_06000180, count_mode, tile_mode);
        }
        if (slot < range->last) {
            s32 top = (row * 16 + y) + 11;
            func_00088304(x + 111, top, g_item_inventory[index].field02, 2);
            func_00087200(x + 126, top, 0x19);
            func_00088304(x + 135, top, g_item_inventory[index].field03, 2);
        }
    }

    x = window->current[0];
    army_org_panel_reset_scissor();
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_06003FE8);
    func_00087200(x + 32, y - 3, 0x2C);
    func_00087200(x + 106, y - 3, 0x2E);
    func_0008bc4c(window, range, 6, -12);
    cursor_x = x - 8;
    cursor_y = ((s16)range->field_00 - range->first) * 16 + y + 8;
    if (g_army_org_workspace[0x1E22]) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFA6);
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    step = g_army_org_workspace[0x9A] == 0 ? 1 : 2;
    offset = stock_cursor_offset(step);
    func_00087200(cursor_x + offset, cursor_y, 0x46);
    if (g_army_org_workspace[0x1E22]) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
        {
            CombatDrawCommand *cmd = g_display_list_cursor;
            cmd->first = 0xE200001C;
            cmd->second = 0x00504240;
            g_display_list_cursor = cmd + 1;
        }
        palette_offset = D_801EE388[0];
        func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + palette_offset, ARMY_ORG_PANEL_ASSETS->image + 0x8F0,
                      16, 16, 2);
        func_00087200((cursor_x - 4) + offset, cursor_y - 8, 0x3F);
    }
}

#define SALE_RECT(sync, x0, y0, x1, y1, s, t) { \
    COMBAT_DRAW_PAIR((sync), 0); \
    { \
        CombatDrawCommand *rectangle = g_display_list_cursor++; \
        rectangle->first = COMBAT_DRAW_FIELD(0xe4, 24, 8) | COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x1)), 12, 12) | \
                           COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y1)), 0, 12); \
        rectangle->second = COMBAT_DRAW_FIELD(0, 24, 3) | COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x0)), 12, 12) | \
                            COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y0)), 0, 12); \
        COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xe1, 24, 8), \
            COMBAT_DRAW_FIELD(((s) << 5) - PANEL_CLIP(x0, PANEL_QUARTER(x0), 1 << 10), 16, 16) | \
            COMBAT_DRAW_FIELD(((t) << 5) - PANEL_CLIP(y0, (y0) << 2, 1 << 10), 0, 16)); \
        COMBAT_DRAW_PAIR(COMBAT_DRAW_FIELD(0xf1, 24, 8), \
            COMBAT_DRAW_FIELD(1 << 10, 16, 16) | COMBAT_DRAW_FIELD(1 << 10, 0, 16)); \
    } \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

static inline u16 inventory_entry_price(s32 equipment, u16 entry)
{
    s32 price, id;

    if (equipment) {
        id = g_equipment_inventory[entry].equipment_id;
        price = g_equipment_table[(u16)id].price;
    } else {
        id = g_item_inventory[entry].field00;
        price = ITEM_TABLE[(u16)id].price;
    }
    return price;
}

/* The source price is a table halfword. KMC retains signed division's
 * round-toward-zero adjustment before the shift. */
static inline s32 sale_unit_price(s32 listed_price)
{
    u16 table_price = (u16)listed_price;
    s32 dividend = table_price;

    if (listed_price < 0) {
        dividend = listed_price + 3;
    }
    return dividend >> 2;
}

void func_00098e08(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s16 alpha = *(s16 *)((u8 *)window + page * 2 + 0xE0);
    u32 pipe_sync;
    u32 display_list;
    s32 image_mode;
    u32 end_word;
    u32 render_tile;
    u32 tile_extent;
    s32 quantity_x;
    s32 amount_x;
    s32 x, y;
    u16 entry;
    s32 quantity;
    s32 price;
    s32 unit_price;
    u8 *state;

    if (alpha == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);
    entry = *(u16 *)&ARMY_ORG_WORKSPACE->list_entries[((SaleList *)g_army_org_workspace)->index];
    price = inventory_entry_price(CATEGORY(g_army_org_workspace) < 7, entry);
    state = g_army_org_workspace;
    quantity = *(u16 *)(state + 0x178);
    unit_price = sale_unit_price(price);
    amount_x = x + 76;
    pipe_sync = 0xE7000000;
    display_list = 0xDE000000;
    image_mode = 2;
    end_word = 0x073FF200;
    render_tile = 0xF5400800;
    tile_extent = 0x000FC0FC;

    COMBAT_DRAW_PAIR(display_list, (u32)D_060047A0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(ARMY_ORG_PANEL_ASSETS->image + 0x948));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, end_word);
    COMBAT_DRAW_PAIR(pipe_sync, 0);
    COMBAT_DRAW_PAIR(render_tile, 0);
    COMBAT_DRAW_PAIR(0xF2000000, tile_extent);
    func_00088b10(amount_x, y + 10, unit_price * quantity, 7);
    quantity_x = x + 12;
    func_00088b10(quantity_x, y + 10, quantity, 2);
    func_00088b10(x + 38, y + 10, *(u16 *)(state + 0x176), 2);
    COMBAT_DRAW_PAIR(display_list, (u32)D_060047F0);
    func_00087b30(D_06000180, ((SaleNumberAssets *)g_army_org_workspace)->numbers, 80, 17, image_mode);
    func_00087200(x + 28, y + 10, 0x19);
    func_00087200(*(u16 *)(state + 0x17A) ? x + 13 : x + 20, y + 19, 0x39);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x320, ARMY_ORG_PANEL_ASSETS->image + 0x2828, 48, 32, image_mode);
    func_00087200(x + 128, y + 12, 0x1A);
    COMBAT_DRAW_PAIR(pipe_sync, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(pipe_sync, 0);
    func_00087200(quantity_x, y - 6, 0x4E);
    func_00087200(amount_x, y - 6, 0x24);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x840, ARMY_ORG_PANEL_ASSETS->image + 0x5AC8, 16, 8, 11);
    SALE_RECT(pipe_sync, x + 64, window->current[1], x + 68, window->current[3], 0, 0);
    if (g_army_org_workspace[0x9A] == 2) {
        draw_menu_cursor(x - 8, y + 10);
    }
}

static inline void draw_equipment_order(ArmyOrgWindow *window, EquipmentOrder *state, s32 x, s32 y, s32 quantity)
{
    s32 price = 0;
    u32 image_op = 0xFD500000;
    u32 set_tile = 0xF5500000;
    u32 block_op = 0xF3000000;
    u32 size_op = 0xF2000000;
    u32 legend = (u32)D_060047A0;
    u32 end_word = 0x073FF200;
    u32 render_tile = 0xF5400800;
    u16 stock;
    u32 tile_extent;
    u32 call_list = 0xDE000000;
    u32 load_tile = 0x07000000;
    u32 load_sync = 0xE6000000;
    u32 pipe = 0xE7000000;
    {
        tile_extent = 0x000FC0FC;
        COMBAT_DRAW_PAIR(call_list, legend);
        COMBAT_DRAW_PAIR(image_op, (u32)(ARMY_ORG_PANEL_ASSETS->image + 0x948));
        COMBAT_DRAW_PAIR(set_tile, load_tile);
        COMBAT_DRAW_PAIR(load_sync, 0);
        COMBAT_DRAW_PAIR(block_op, end_word);
        COMBAT_DRAW_PAIR(pipe, 0);
        COMBAT_DRAW_PAIR(render_tile, 0);
        COMBAT_DRAW_PAIR(size_op, tile_extent);
    }
    price = army_org_get_class_equipment_set_price(g_army_org_workspace[0x5E9]);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
    func_00087b30(D_06000180, ((void **)g_army_org_workspace)[22], 80, 17, 2);
    func_00087200(x + 61, y + 8, 0x19);
    func_00088304(x + 69, y + 8, state->stock, 2);
    func_00087200(state->field_17A ? x + 47 : x + 54, y + 18, 0x39);
    {
        COMBAT_DRAW_PAIR(call_list, legend);
        COMBAT_DRAW_PAIR(image_op, (u32)(ARMY_ORG_PANEL_ASSETS->image + 0x948));
        COMBAT_DRAW_PAIR(set_tile, load_tile);
        COMBAT_DRAW_PAIR(load_sync, 0);
        COMBAT_DRAW_PAIR(block_op, end_word);
        COMBAT_DRAW_PAIR(pipe, 0);
        COMBAT_DRAW_PAIR(render_tile, 0);
        COMBAT_DRAW_PAIR(size_op, tile_extent);
        stock = state->stock;
    }
    if (quantity > stock ||
        g_player_goth[0] < (u32)(price * state->quantity)) {
        COMBAT_DRAW_PAIR(0xFD100000, (u32)D_06000120);
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, load_tile);
        COMBAT_DRAW_PAIR(load_sync, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(pipe, 0);
    } else {
        COMBAT_DRAW_PAIR(0xFD100000, (u32)D_060000C0);
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, load_tile);
        COMBAT_DRAW_PAIR(load_sync, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(pipe, 0);
    }
    func_00088b10(x + 46, y + 8, quantity, 2);
    func_00088b10(x + 10, y + 34, quantity * price, -7);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x320, ARMY_ORG_PANEL_ASSETS->image + 0x2828, 48, 32, 2);
    func_00087200(x + 86, y + 10, 0x53);
    func_00087200(x + 66, y + 36, 0x1A);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x300, ARMY_ORG_PANEL_ASSETS->image + 0x27E8, 16, 8, 4);
    army_org_panel_reset_scissor();
    func_000873a0(x, window->current[1] + 24, window->current[2], 0x56);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x320, ARMY_ORG_PANEL_ASSETS->image + 0x2828, 48, 32, 2);
    func_00087200(x + 10, y + 22, 0x23);
    draw_menu_cursor(x - 8, y + 8);
}

void func_000994cc(s32 unused, s32 window_address, u8 page)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s32 x, y;
    EquipmentOrder *state;
    s32 quantity;

    if (((ArmyOrgWindow *)((u8 *)window + page * 2))->alpha == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    state = (EquipmentOrder *)g_army_org_workspace;
    quantity = state->quantity;
    func_0004ef34(D_801EEE70, x + 10, y + 4);

    draw_equipment_order(window, state, x, y, quantity);
}

static inline void load_palette(u32 address)
{
    COMBAT_DRAW_PAIR(0xFD100000, address);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline u32 selection_value(u32 character, u32 class_id, u32 enabled)
{
    if ((enabled != 0) & (class_id != 0xFF)) {
        return army_org_calc_class_change_equipment_cost(character, class_id);
    }
    return 0;
}

void func_00099b1c(void *unused, u8 *screen, s32 slot)
{
    s32 x, y;
    s32 opacity = *(s16 *)(screen + (u8)slot * 2 + 0xE0);
    u8 *state;
    u32 value;
    if (opacity == 0) {
        return;
    }
    x = *(s32 *)(screen + 0xC);
    y = *(s32 *)(screen + 0x10);
    COMBAT_DRAW_PAIR(0xFA000000, opacity | 0xFFFFFF00);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (opacity == 255) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    state = g_army_org_workspace;
    COMBAT_DRAW_PAIR(0xFD500000, ((PanelAssets *)state)->image + 0x948);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400800, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x000FC0FC);
    value = selection_value(state[0x18B], state[0x5E9], state[0x60C]);
    if (value > g_player_goth[0]) {
        load_palette((u32)D_06000120);
    } else {
        load_palette((u32)D_060000C0);
    }

    func_00088b10(x + 4, y + 6, (int)(value), -4);
    func_00087b30((void *)(((PanelAssets *)g_army_org_workspace)->palette + 0x300),
                  (void *)(((PanelAssets *)g_army_org_workspace)->image + 0x27E8), 18, 8, 4);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0008b5e4(x + 7, y - 6, 3);
    func_000873a0(x + 11, y - 6, *(s32 *)(screen + 0x14), 0x56);
    func_00087b30((void *)(((PanelAssets *)g_army_org_workspace)->palette + 0x320),
                  (void *)(((PanelAssets *)g_army_org_workspace)->image + 0x2828), 48, 16, 2);
    func_00087200(x + 36, y + 7, 0x1A);
    func_00087b30((void *)(((PanelAssets *)g_army_org_workspace)->secondary_image),
                  (void *)(((PanelAssets *)g_army_org_workspace)->secondary_image + 0x2E0), 48, 32, 2);
    func_00087200(x + 4, y - 7, 0x4B);
}

static inline void draw_squad_number(s32 digits, s32 bound, s32 value, s32 top, s32 left)
{
    if (value < 10000)
        bound = value;
    func_000885a8(left, top, bound, digits);
}

void func_00099f84(s32 unused, s32 window_address, u8 page)
{
    struct {
        s32 movement;
        s32 attack, stats;
        s32 base_attack, base_stats;
        s32 capacity;
        s32 preview_attack, preview_stats, preview_capacity;
    } numbers;
    s32 column_x;
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    u8 *workspace;
    u8 selected;
    u8 comparison;
    ArmyOrgSquad *before;
    ArmyOrgSquad *after;
    s32 attack_y;
    s32 stats_y;
    s32 x;
    s32 y;
    s32 column;
    CombatDrawCommand *scissor;
    s32 *base_stats_out;
    s32 *base_attack_out;

    if (*(s16 *)((u8 *)window + page * 2 + 0xE0) == 0)
        return;

    x = window->current[0];
    y = window->current[1] - 1;
    load_squad_numbers();
    workspace = g_army_org_workspace;

    if (window->id == 0x12) {
        comparison = 30;
        selected = workspace[0x193];
    } else {
        comparison = 31;
        selected = workspace[0x195];
    }

    before = &ARMY_ORG_WORKSPACE->squads[selected];
    after = &ARMY_ORG_WORKSPACE->squads[comparison];
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3A0, ARMY_ORG_PANEL_ASSETS->image + 0x2F48, 32,
                  48, 2);
    column = 0;
    func_00087200(x + 46, y + 42, 0x27);
    func_00087200(x + 88, y + 42, 0x27);
    base_attack_out = &numbers.base_attack;
    load_squad_numbers();
    base_stats_out = &numbers.base_stats;
    attack_y = y + 13;
    stats_y = y + 23;
    column_x = 24;
    for (; column < 4; column++) {
        s32 left = x + column_x;

        numbers.attack = 0;
        numbers.stats = 0;
        numbers.preview_attack = 0;
        numbers.preview_stats = 0;
        numbers.base_attack = 0;
        numbers.base_stats = 0;

        func_000C0EDC(before, column, &numbers.movement, &numbers.attack, &numbers.stats,
                      base_attack_out, base_stats_out, &numbers.capacity);
        func_000C0EDC(after, column, &numbers.movement, &numbers.preview_attack,
                      &numbers.preview_stats, base_attack_out, base_stats_out,
                      &numbers.preview_capacity);

        func_000881dc(numbers.preview_attack - numbers.attack);
        draw_squad_number(-4, 9999, numbers.preview_attack, attack_y, left);
        func_000881dc(numbers.preview_stats - numbers.stats);
        {
            s32 value = numbers.preview_stats;
            func_000885a8(left, stats_y, value >= 10000 ? 9999 : value, -4);
        }
        column_x += 34;
    }
    func_000881dc(numbers.preview_capacity - numbers.capacity);
    func_000885a8(x + 52, y + 44, numbers.preview_capacity, -2);
    if (before->field_1D != after->field_1D)
        func_00087200(x + 120, y + 43, 0x44);
    draw_squad_column_labels(x, y);
    func_000ab0fc(before->field_1D, x + 88, y + 41);
    if (before->field_1D != after->field_1D)
        func_000ab0fc(after->field_1D, x + 122, y + 41);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x2E0, ARMY_ORG_PANEL_ASSETS->image + 0x27A8, 16,
                  8, 2);
    func_00087200(x + 34, y + 43, 0x4D);
    if (before->legion != ARMY_ORG_EMPTY_SLOT) {
        ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[before->legion];
        for (column = 0; column < 5; column++) {
            if (legion->squads[column] == selected)
                break;
        }
        func_0008d8ec(x + 4, y + 39, legion->field_07, (u16)column);
    }
    draw_squad_bottom(x, y, window);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    {
        u32 upper_left, lower_right;
        scissor = g_display_list_cursor++;
        upper_left =
            (0xED000000 | (window->current[0] < 0
                               ? 0
                               : COMBAT_DRAW_FIELD((s32)(window->current[0] * 4.0f), 12, 12))) |
            (window->current[1] < 0 ? 0
                                    : COMBAT_DRAW_FIELD((s32)(window->current[1] * 4.0f), 0, 12));
        scissor->first = upper_left;
        lower_right = (window->current[2] == 320
                           ? 0x4FC000
                           : COMBAT_DRAW_FIELD((s32)(window->current[2] * 4.0f), 12, 12)) |
                      (window->current[3] == 240
                           ? 0x3BC
                           : COMBAT_DRAW_FIELD((s32)(window->current[3] * 4.0f), 0, 12));
        scissor->second = lower_right;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void setup_squad_numbers(s32 *marker, u32 end_word, u32 render_tile, u32 tile_extent)
{
    *marker = 0;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(ARMY_ORG_PANEL_ASSETS->image + 0x948));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, end_word);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(render_tile, 0);
    COMBAT_DRAW_PAIR(0xF2000000, tile_extent);
}

void func_0009a8bc(s32 unused, s32 window_address, u8 page)
{
    s32 column_x, origin_y;
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    ArmyOrgSquad *squad;
    s32 x, y, column, slot;
    s32 capacity;
    struct {
        s32 marker, first, second, previous_first, previous_second, next_capacity;
    } stats;
    u8 selected, empty;

    if (((s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha)))[page] == 0) {
        return;
    }
    x = window->current[0];
    origin_y = window->current[1];
    load_squad_numbers();
    selected = g_army_org_workspace[0x18D];
    squad = (ArmyOrgSquad *)((u32)ARMY_ORG_WORKSPACE->squads + selected * sizeof(*squad));
    capacity = 0;
    y = origin_y - 1;
    empty = 1;
    if (selected < 0x80) {
        slot = 0;
        capacity = slot;
        for (; slot < 9; ++slot) {
            u8 member = squad->members[slot];
            if (member != ARMY_ORG_EMPTY_SLOT) {
                CharacterRecord *record;
                record = &g_player_character_records[0].record;
                if (member < 100)
                    record = &g_player_character_records[member].record;
                empty = 0;
                capacity +=
                    class_get_item_capacity(record->primary_class_id, record->secondary_class_id);
            }
        }
    }
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3A0, ARMY_ORG_PANEL_ASSETS->image + 0x2F48, 32,
                  48, 2);
    func_00087200(x + 46, y + 43, 0x27);
    func_00087200(x + 88, y + 43, 0x27);
    setup_squad_numbers(&stats.marker, 0x073FF200, 0xF5400800, 0x000FC0FC);

    /* At 0x9AC20 retail clears the marker for an invalid squad. Only the valid path initializes
     * next_capacity before the later marker test. */
    if (selected >= 0x80) {
        stats.marker = 0;
    } else {
        stats.next_capacity = 0;
        {
            s32 *second_ptr, *first_before;
            s32 first_y, second_y;
            column = 0;
            second_ptr = &stats.second;
            first_before = &stats.previous_first;
            first_y = y + 13;
            second_y = y + 23;
            column_x = 24;
        next_column: {
            s32 left, value, shown, fits;
            stats.first = 0;
            stats.second = 0;
            stats.previous_first = 0;
            stats.previous_second = 0;
            func_000C0EDC(squad, column, &stats.marker, &stats.first, second_ptr, first_before,
                          &stats.previous_second, &stats.next_capacity);
            func_000881dc(stats.first - stats.previous_first);
            shown = 9999;
            value = stats.first;
            left = x + column_x;
            fits = value < 10000;
            if (fits)
                shown = value;
            func_000885a8(left, first_y, shown, -4);
            func_000881dc(stats.second - stats.previous_second);
            value = stats.second;
            fits = value <= 9999;
            shown = fits ? value : 9999;
            func_000885a8(left, second_y, shown, -4);
        }
            column++;
            column_x += 34;
            if (column < 4)
                goto next_column;
        }
        func_000881dc(stats.next_capacity - capacity);
        func_000885a8(x + 52, y + 44, stats.next_capacity, -2);
        if (empty || stats.marker != squad->field_1D)
            func_00087200(x + 120, y + 43, 0x44);
    }
    draw_squad_column_labels(x, y);
    if (!empty)
        func_000ab0fc(squad->field_1D, x + 88, y + 41);
    if (stats.next_capacity) {
        if (empty && stats.marker != ARMY_ORG_EMPTY_SLOT) {
            func_000ab0fc((u8)stats.marker, x + 122, y + 41);
        } else if (stats.marker != squad->field_1D) {
            func_000ab0fc((u8)stats.marker, x + 122, y + 41);
        }
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x2E0, ARMY_ORG_PANEL_ASSETS->image + 0x27A8, 16,
                  8, 2);
    func_00087200(x + 34, y + 43, 0x4D);
    if (!empty) {
        if (squad->legion != ARMY_ORG_EMPTY_SLOT) {
            ArmyOrgLegion *legion = &ARMY_ORG_WORKSPACE->legions[squad->legion];

            for (slot = 0; slot < 5; slot++) {
                if (legion->squads[slot] == selected)
                    break;
            }
            func_0008d8ec(x + 4, y + 39, legion->field_07, (u16)slot);
        }
    }
    draw_squad_bottom(x, y, window);
}
