#include "game/army_org_class_panel_draw.h"
#include "game/character_record.h"
#include "game/scenario_panel_rect.h"
#include "game/army_org_menu_panel.h"
#include "game/character_equipment_preview.h"
#include "game/equipment_data.h"
#include "game/army_org_panel_draw.h"
#include "game/battle_clash.h"
#include "game/army_org_draw_calls.h"
#include "game/army_org.h"
#include "game/combat_draw_commands.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_selection_list.h"

typedef struct {
    u8 pad0[4];
    u8 *img;
    u8 *pal;
} Res87;

typedef struct {
    u8 pad0[0xC];
    s32 x;
    s32 y;
    s32 w;
    s32 h;
    u8 pad1C[0xE0 - 0x1C];
    s16 alpha[1];
} WinG87;

typedef struct {
    u8 pad0[4];
    struct Ent87 {
        s16 x;
        s16 y;
        u8 f;
        u8 pad[5];
    } e[8];
    s32 n;
    s32 id;
} Slot87;

typedef struct {
    u8 pad0[0x30];
    u8 *p30;
    void *p34[2];
    u8 *p3C;
    void *p40[2];
    u8 pad48[8];
    u8 *p50;
    u8 *p54;
    u8 pad58[0x78 - 0x58];
    s32 cur78;
    u8 pad7C[0x1AB8 - 0x7C];
    Slot87 slot[2];
    u8 pad1B70[0x1BD0 - 0x1B70];
    s32 slotSel;
} Main87;

typedef struct {
    u8 pad00[0x0C];
    s32 x;
    s32 y;
    s32 right;
    u8 pad18[0xE0 - 0x18];
    s16 alpha[0];
} ScreenWindow;

typedef struct {
    u8 pad00[4];
    u8 *image;
    u8 *palette;
    u8 pad0c[0x58 - 0x0C];
    u8 *image58;
    u8 pad5c[8];
    u8 *image64;
    u8 pad68[0x5E8 - 0x68];
    u16 class_index;
    u8 pad5ea[0x1BF6 - 0x5EA];
    u16 first_value;
    u8 pad1bf8[2];
    u16 second_value;
} ScreenResources;

enum { EQUIPMENT_SLOTS = 4 };

extern u8 D_060001A0[];
extern u8 D_06003FE8[];
extern u8 D_801EE868[];
extern u32 g_player_goth[];
extern signed char D_80196A58[];
extern u8 D_06005B78[];
extern u8 D_06000100[];
extern u8 D_06000120[];
extern u8 D_060000C0[];

u8 equipment_get_rank(s32 equipment);
u16 army_org_get_default_equipment_slot(s32 table, u8 member, u8 slot);
void func_00087908(s32 left, s32 top, s32 right, s32 bottom);
u8 func_000bbad0(void);
void D_80179034(void *, int, int);
s32 D_8017B58C(void *text);
void *D_8016B070(u8 strategy);
u16 func_000bd43c(s32 table_mode, s32 member, s32 stat_index);
u16 func_000bb3d8(s32 table_mode, u8 character_index, u8 slot);
s32 func_000bf228(s32 equipment_id);
void memset_00023780(void *destination, s32 count);

static inline void draw_selected_counts(s32 x, s32 y, s32 row, s32 slot, u8 class_id)
{
    func_00088304(x + 62, (y + row * 34) + 44,
                  ((u16 *)((u32)g_army_org_workspace + ((u32)slot << 1)))[0x1C2E / 2], 2);
    func_00087200(x + 78, (y + row * 34) + 44, 0x19);
    func_00088304(x + 109, (y + row * 34) + 44,
                  ((u16 *)((u32)g_army_org_workspace + ((u32)slot << 1)))[0x1C6E / 2], 2);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0008c474(class_id, x + 4, (y + row * 34) + 30);
}

static inline void draw_class_panel(ArmyOrgWindow *window, u8 page)
{
    s32 alpha;
    s32 x, y;
    s32 slot, row;
    s32 pending;
    u8 class_id;
    PanelScrollRange *range;
    s32 current_alpha = ((s16 *)((u8 *)window + 0xE0))[page];
    x = window->current[0];
    y = window->current[1];
    if (current_alpha == 0)
        return;
    alpha = (s16)current_alpha;
    range = (PanelScrollRange *)(g_army_org_workspace + 0x1BE4);
    pending = window->pending != 0;
    army_org_panel_set_alpha(pending ? 255 : alpha);
    load_panel_numbers();
    func_00087dec(ARMY_ORG_PANEL_ASSETS->palette + 0x5E0, ARMY_ORG_PANEL_ASSETS->image + 0x5128, 112,
                  14);
    {
        s32 visible = 0;
        u8 *state = g_army_org_workspace;
        row = 0;
        if (g_army_org_workspace[0x1DFF]) {
            do {
                u8 tab = (state + row)[0x1E00];
                if (tab) {
                    s32 left = (x + 4) + visible * 15;
                    u32 shade = state[0x9D] == row ? 255 : 96;
                    COMBAT_DRAW_PAIR(0xFA000000, (shade << 24) | (shade << 16) | (shade << 8) |
                                                     (u8)((s16 *)((u8 *)window + 0xE0))[page]);
                    PANEL_RECT(left, y + 7, left + 14, y + 21, ((state + row)[0x1E00] - 1) * 14, 0);
                    visible++;
                }
                state = g_army_org_workspace;
                row++;
            } while (row < (s32)state[0x1DFF]);
        }
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    army_org_panel_set_alpha(alpha);
    slot = (s16)range->field_00;
    class_id = (g_army_org_workspace + slot * 2)[0x1BEF];
    func_0004ef34((void *)g_class_records[class_id].name_ptr, x + 42, y + 28);
    {
        CombatDrawCommand *cmd = g_display_list_cursor;
        u8 *state = g_army_org_workspace;
        cmd->first = 0xFA000000;
        cmd->second = 0xFFFFFF00 | alpha;
        g_display_list_cursor = cmd + 1;
        load_class_labels(state);
    }
    /* The selected class occupies the first display row. */
    row = 0;
    army_org_panel_set_alpha(pending && slot == (s16)range->field_00 ? 255 : alpha);
    func_00087200(x + 42, (y + row * 34) + 44, 0x28);
    func_00087200(x + 88, (y + row * 34) + 44, 0x2A);
    {
        CombatDrawCommand *cmd = g_display_list_cursor;
        u8 *state = g_army_org_workspace;

        cmd->first = 0xDE000000;
        cmd->second = (u32)D_060047F0;
        g_display_list_cursor = cmd + 1;
        func_00087b30(D_06000180, (u8 *)((u32 *)state)[0x58 / 4], 80, 17, 2);
    }
    army_org_panel_set_alpha(pending && slot == (s16)range->field_00 ? 255 : alpha);
    draw_selected_counts(x, y, row, slot, class_id);
    army_org_panel_set_alpha(alpha);
    reset_class_scissor_and_load_labels();
    func_00087200(x + 4, y - 4, 0x22);
    clip_class_window(window, 0);
}

void func_0009b0f0(s32 unused, s32 address, u8 page)
{
    draw_class_panel((ArmyOrgWindow *)address, page);
}

static inline void clip_class_y(ArmyOrgWindow *window)
{
    CombatDrawCommand *p;
    u32 top, bottom;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    p = g_display_list_cursor++;
    top =
        window->current[1] >= 0 ? 0xED000000 | ((s32)(window->current[1] * 4.0f) & 0xFFF) : 0xED000000;
    p->first = top;
    bottom =
        window->current[3] != 240 ? 0x4FC000 | ((s32)(window->current[3] * 4.0f) & 0xFFF) : 0x4FC3BC;
    p->second = bottom;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_class_values(s32 x, s32 y, s32 offset, s32 slot, u8 class_id)
{
    {
        u8 *state = g_army_org_workspace;
        CombatDrawCommand *cmd = g_display_list_cursor;

        cmd->first = 0xDE000000;
        cmd->second = (u32)D_060047F0;
        g_display_list_cursor = cmd + 1;
        func_00087b30(D_06000180, (u8 *)((u32 *)state)[0x58 / 4], 80, 17, 2);
    }
    func_00088304(x + 62, y + offset + 44,
                  ((u16 *)((u32)g_army_org_workspace + ((u32)slot << 1)))[0x1C2E / 2], 2);
    func_00087200(x + 78, y + offset + 44, 0x19);
    func_00088304(x + 109, y + offset + 44,
                  ((u16 *)((u32)g_army_org_workspace + ((u32)slot << 1)))[0x1C6E / 2], 2);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0008c474(class_id, x + 4, y + offset + 30);
}

static inline void draw_scrolling_class_panel(ArmyOrgWindow *window, u8 page)
{

    u8 class_id;
    s32 alpha;
    s32 x, y;
    s32 slot, row;
    PanelScrollRange *range;
    s32 current_alpha = ((s16 *)((u8 *)window + 0xE0))[page];
    x = window->current[0];
    y = window->current[1];
    if (current_alpha == 0)
        return;
    alpha = (s16)current_alpha;
    range = (PanelScrollRange *)(g_army_org_workspace + 0x1BDA);
    clip_class_window(window, 3);
    army_org_panel_set_alpha(alpha);
    for (row = 0; row < 3; row++) {
        slot = row + range->first;
        if (slot > range->last)
            break;
        class_id = (g_army_org_workspace + 2 * slot)[0x1BEF];
        func_0004ef34((void *)g_class_records[class_id].name_ptr, x + 42, y + row * 34 + 28);
    }
    army_org_panel_set_alpha(alpha);
    load_panel_numbers();
    func_00087dec(ARMY_ORG_PANEL_ASSETS->palette + 0x5E0, ARMY_ORG_PANEL_ASSETS->image + 0x5128, 112,
                  14);
    {
        s32 visible = 0;
        for (row = 0; row < g_army_org_workspace[0x1DFF]; row++) {
            u8 tab = (g_army_org_workspace + row)[0x1E00];
            if (tab) {
                s32 left = (x + 4) + visible * 15;
                u32 shade = g_army_org_workspace[0x9D] == row ? 255 : 96;
                COMBAT_DRAW_PAIR(0xFA000000, (shade << 24) | (shade << 16) | (shade << 8) |
                                                 (u8)((s16 *)((u8 *)window + 0xE0))[page]);
                PANEL_RECT(left, y + 7, left + 14, y + 21,
                           ((g_army_org_workspace + row)[0x1E00] - 1) * 14, 0);
                visible++;
            }
        }
    }
    {
        CombatDrawCommand *p = g_display_list_cursor;
        u8 *state = g_army_org_workspace;
        p[0].first = 0xE7000000;
        p[0].second = 0;
        g_display_list_cursor = p + 1;
        p[1].first = 0xFA000000;
        p[1].second = 0xFFFFFF00 | alpha;
        g_display_list_cursor = p + 2;
        load_class_labels(state);
    }
    for (row = 0; row < 3; row++) {
        slot = row + range->first;
        if (slot > range->last)
            break;
        func_00087200(x + 42, y + row * 34 + 44, 0x28);
        func_00087200(x + 88, y + row * 34 + 44, 0x2A);
    }
    for (row = 0; row < 3; row++) {

        slot = row + range->first;
        if (slot > range->last)
            break;
        class_id = (g_army_org_workspace + 2 * slot)[0x1BEF];
        draw_class_values(x, y, row * 34, slot, class_id);
    }
    reset_class_scissor_and_load_labels();
    func_00087200(x + 4, y - 4, 0x22);
    clip_class_y(window);
    func_0008bc4c(window, range, 28, -12);
    draw_menu_cursor(x - 8, ((s16)range->field_00 - range->first) * 34 + y + 28);
    clip_class_window(window, 0);
}

void func_0009bc80(s32 unused, s32 address, u8 page)
{
    draw_scrolling_class_panel((ArmyOrgWindow *)address, page);
}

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

void func_0009db5c(s32 unused, s32 window_address, u8 layer)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    s32 x, y, show_legions, index;

    if (*(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + layer * 2) == 0) {
        return;
    }
    show_legions = func_000bbad0() != 0;
    x = window->current[0];
    y = window->current[1];
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
    func_00087b30(D_06000180, (void *)((u32 *)g_army_org_workspace)[22], 80, 17, 2);
    func_00088304(x + 32, y + 14, g_player_soldier_pool.total_count, 3);
    func_00088304(x + 100, y + 14, ARMY_ORG_WORKSPACE->member_count - 1, 2);
    func_00088304(x + 168, y + 14, ARMY_ORG_WORKSPACE->squad_count, 2);
    if (show_legions) {
        func_00088304(x + 236, y + 14, ARMY_ORG_WORKSPACE->legion_count, 1);
    }

    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x560, ARMY_ORG_PANEL_ASSETS->image + 0x44F8, 48, 16, 2);
    func_00087200(x + 12, y + 8, 0x73);
    func_00087200(x + 144, y + 8, 0x74);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x580, ARMY_ORG_PANEL_ASSETS->image + 0x4678, 32, 16, 2);
    func_00087200(x + 80, y + 8, 0x75);
    if (show_legions) {
        func_00087200(x + 216, y + 8, 0x76);
    }
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x540, ARMY_ORG_PANEL_ASSETS->image + 0x40F8, 64, 32, 2);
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
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_00087200(x + 13, y - 6, 0x6E);
    func_00087200(x + 73, y - 6, 0x6F);
    func_00087200(x + 156, y - 6, 0x70);
    if (show_legions) {
        func_00087200(x + 219, y - 6, 0x72);
    }
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x840, ARMY_ORG_PANEL_ASSETS->image + 0x5AC8, 16, 8, 11);
    for (index = 1; (show_legions ? index < 4 : index < 3); index++) {
        s32 right = x + index * 68;
        PANEL_RECT(right - 4u, window->current[1], right, window->current[3], 0, 0);
    }
}

void func_0009e084(s32 unused, s32 window_address, u8 k) {
    WinG87 *w = (WinG87 *)window_address;
    s16 alpha = w->alpha[k];
    s32 x = w->x;
    s32 y = w->y;
    if (alpha == 0) {
        return;
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = (alpha | 0xFFFFFF00); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    if (alpha == 0xFF) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0xF0A7008); };
    } else {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x504240); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFC119623); _g->second = (0xFF2FFFFF); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_060047A0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFD500000); _g->second = ((u32)(((Res87 *)g_army_org_workspace)->img + 0x948)); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5500000); _g->second = (0x7000000); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE6000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF3000000); _g->second = (0x73FF200); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF5400800); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xF2000000); _g->second = (0xFC0FC); };
    func_00088b10(x + 8, y + 8, (s32)g_player_goth[0], 7);
    func_00087b30(((Res87 *)g_army_org_workspace)->pal + 0x320, ((Res87 *)g_army_org_workspace)->img + 0x2828, 0x30, 0x10, 2);
    func_00087200((x + 0x3C), y + 0xA, 0x1A);
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xED000000); _g->second = (0x4FC3BC); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    func_00087200((x + 8), y - 6, 0x1E);
    func_00087200((x + 0x20), y - 6, 0x1F);
}

void func_0009e35c(s32 unused, s32 window_address, u8 k) {
    u8 *w = (u8 *)window_address;
    s16 alpha = (*(s16 *)((u8 *)(w + k * 2) + (0xE0)));
    s32 x = (*(s32 *)((u8 *)(w) + (0x14)));
    s32 y = (*(s32 *)((u8 *)(w) + (0x10)));
    s32 n;
    if (alpha == 0) {
        return;
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = (alpha | 0xFFFFFF00); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    if (alpha == 0xFF) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0xF0A7008); };
    } else {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x504240); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFC119623); _g->second = (0xFF2FFFFF); };
    n = D_8017B58C(D_80196A58);
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xED000000); _g->second = (0x4FC3BC); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xDE000000); _g->second = ((u32)D_06005B78); };
    func_00087b30(((Res87 *)g_army_org_workspace)->pal + 0x520, ((Res87 *)g_army_org_workspace)->img + 0x3E28, 0x20, 0x2D,
                             10);
    {
        s32 w = n + 0x20;
        func_00087200((x - w), y, 0x66);
    }
    {
        s32 w = n + 0x10;
        func_000873a0(x - w, y + 3, x - 0x10, 0x68);
        func_00087200((x - 0x10), y, 0x67);
        D_80179034(D_80196A58, x - w, y + 6);
    }
}

void func_0009e580(s32 unused, s32 window_address, u8 layer)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    ArmyOrgSquad *squad;
    ArmyOrgListCursor *selected;
    s32 x, y, index;
    u8 squad_number;
    s32 cursor_row;
    s16 alpha;
    u8 *workspace;

    alpha = *(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + layer * 2);
    if (alpha == 0) {
        return;
    }
    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);

    workspace = g_army_org_workspace;
    selected = (ArmyOrgListCursor *)(workspace + 0x1BDA);
    squad_number = (u8)((ArmyOrgSelection *)workspace)->squad;
    if (squad_number < 0x80) {
        squad = &((ArmyOrgWorkspace *)workspace)->squads[squad_number];
        for (index = 0; index < 4; index++) {
            s32 text_y, selected_row;
            s32 row_y = index * 16 + y;
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            selected_row = selected->position;
            if (selected_row == index) {
                func_00088fe0(x, row_y + 4, window->current[2], row_y + 20, *(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + layer * 2));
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
            text_y = (y + 5) + index * 16;
            func_0004ef34(D_8016B070((u8)index), x + 20, text_y);
            func_00050614();
            if (index == squad->field_1E) {
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
                func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x440, ARMY_ORG_PANEL_ASSETS->image + 0x39C8, 64, 16, 2);
                func_00087200(x + 4, text_y, 0x18);
            }
        }
    } else {
        func_0008acf0(x + 4, y + 16, *(s16 *)((u8 *)window + ARMY_ORG_OFFSETOF(ArmyOrgWindow, alpha) + layer * 2), 1);
    }

    army_org_panel_reset_scissor();
    cursor_row = selected->position;
    draw_menu_cursor(x - 8, (cursor_row * 16 + y) + 4);
}

void func_0009ea40(s32 unused, s32 window_address, u8 k) {
    WinG87 *w = (WinG87 *)window_address;
    s16 alpha = w->alpha[k];
    s32 x = w->x;
    s32 y = w->y;
    Slot87 *sl;
    if (alpha == 0) {
        return;
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFA000000); _g->second = (alpha | 0xFFFFFF00); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3000C00); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001201); _g->second = (0); };
    if (alpha == 0xFF) {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0xF0A7008); };
    } else {
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE200001C); _g->second = (0x504240); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xFC119623); _g->second = (0xFF2FFFFF); };
    sl = &((Main87 *)g_army_org_workspace)->slot[((Main87 *)g_army_org_workspace)->slotSel];
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xED000000); _g->second = (0x4FC3BC); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE7000000); _g->second = (0); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (0xE3001001); _g->second = (0x8000); };
    func_00087b30(((Res87 *)g_army_org_workspace)->pal + 0x5A0, ((Res87 *)g_army_org_workspace)->img + 0x4778, 0x20, 0x1B, 2);
    func_00087200(x, y, 0x77);
    func_00087200((x + 0x56), y, 0x78);
    func_00087b30(((Res87 *)g_army_org_workspace)->pal + 0x5A0, ((Res87 *)g_army_org_workspace)->img + 0x4928, 0x10, 0x1B, 0xC);
    func_00087200((x + 0x1A), y, 0x79);
    func_00087b30(((Main87 *)g_army_org_workspace)->p3C, ((Main87 *)g_army_org_workspace)->p54 + sl->e[((Main87 *)g_army_org_workspace)->cur78].f * 0x1A0, 0x40, 0xD, 2);
    func_00087200((x + 0x18), y + 6, 0x58);
    func_00087dec(((Main87 *)g_army_org_workspace)->p30, ((Main87 *)g_army_org_workspace)->p50 + (sl->e[((Main87 *)g_army_org_workspace)->cur78].f << 8), 0x10, 0x10);
    func_00087200((x + 5), y + 5, 0x1B);
}

#define SCREEN_RES ((ScreenResources *)g_army_org_workspace)

void func_0009ed1c(void *unused, u8 *screen, s32 slot)
{
    ScreenWindow *window = (ScreenWindow *)screen;
    s32 alpha = window->alpha[slot & 0xFF];
    s32 x;
    s32 y;
    CombatDrawCommand *command;

    if (alpha == 0) {
        return;
    }
    x = window->x;
    y = window->y;
    COMBAT_DRAW_PAIR(0xFA000000, alpha | 0xFFFFFF00);
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001201, 0);
    if (alpha == 0xFF) {
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    } else {
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    }
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    func_0004ef34((void *)g_class_records[SCREEN_RES->class_index].name_ptr, x + 4, y + 4);

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047A0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(SCREEN_RES->image + 0x948));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400800, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x000FC0FC);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_060047F0);
    func_00087b30(D_06000180, SCREEN_RES->image58, 80, 17, 2);
    func_00088304(x + 0x65, y + 7, (unsigned short)(SCREEN_RES->first_value), -2);
    func_00087200(x + 0x75, y + 7, 0x19);
    func_00088304(x + 0x7E, y + 7, (unsigned short)(SCREEN_RES->second_value), -2);
    func_00087b30(SCREEN_RES->palette + 0x300,
                  SCREEN_RES->image + 0x27E8, 16, 8, 4);

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_00087b30(SCREEN_RES->image64,
                  SCREEN_RES->image64 + 0x2E0, 48, 32, 2);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    command = g_display_list_cursor++;
    command->first = 0xED000000 |
        (window->x < 0 ? 0 :
         COMBAT_DRAW_FIELD((s32)(window->x * 4.0f), 12, 12));
    command->second = window->right == 320 ? 0x004FC3BC :
        COMBAT_DRAW_FIELD((s32)(window->right * 4.0f), 12, 12) | 0x3BC;
    COMBAT_DRAW_PAIR(0xE7000000, 0);

    func_00087200(x + 8, y - 6, 0x22);
    func_00087200(x + 0x65, y - 6, 0x28);
    func_00087200(x + 0x7C, y - 6, 0x2B);
    func_00087200(x + 0x60, y + 0x15, 0x47);
}

static inline s32 stat_row_offset(s32 row, s32 pad)
{
    return row * 10 + pad;
}

static inline s32 above(s32 value, s32 maximum)
{
    return value > maximum;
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

static inline s32 equipment_range_present(const u16 *begin, const u16 *end, s32 count)
{
    return end && count > 0 && end - begin >= count;
}

static inline void load_equipment_tile(u16 item)
{
    u8 *bank;
    u16 tile = item - 1;
    CombatDrawCommand *image = g_display_list_cursor;
    image->first = 0xFD500000;
    bank = *(u8 **)(g_army_org_workspace + 0x18);
    g_display_list_cursor = image + 1;
    image->second = (u32)(bank + ((u32)tile * 256 + 512));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0707F400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C03C);
}

static inline void draw_class_slot(s32 left, s32 top, u32 equipment_id)
{
    load_equipment_tile(equipment_id);
    func_00087200(left, top, 0x1B);
}

void func_0009fa70(s32 unused, s32 window_address, u8 layer)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)window_address;
    u16 defaults[EQUIPMENT_SLOTS];
    u16 equipment[2 * EQUIPMENT_SLOTS];
    s16 alpha;
    s32 x;
    s32 y;
    s32 slot_index;
    u8 *state;
    s32 member;

    alpha = ((ArmyOrgWindow *)((u8 *)window + layer * sizeof(window->alpha)))->alpha;
    if (alpha == 0) {
        return;
    }

    x = window->current[0];
    y = window->current[1];
    army_org_panel_set_alpha(alpha);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801EE868);
    func_00087b30(ARMY_ORG_PANEL_ASSETS->palette + 0x3E0, ARMY_ORG_PANEL_ASSETS->image + 0x34C8, 16, 16, 2);
    slot_index = 0;
    do {
        func_00087200((x + 6) + ((slot_index & 1) * 0x16),
                      (y + 0x0A) + ((slot_index / 2) * 0x16),
                      0x13);
        slot_index++;
    } while (slot_index < EQUIPMENT_SLOTS);

    state = g_army_org_workspace;
    if (state[0x60C] == 0) {
        return;
    }

    {
        u8 selected_member = (u8)((ArmyOrgSelection *)state)->member;
        memset_00023780(equipment, EQUIPMENT_SLOTS * sizeof(*equipment));
        member = selected_member;
        if (equipment_range_present(equipment + EQUIPMENT_SLOTS, equipment + 2 * EQUIPMENT_SLOTS, EQUIPMENT_SLOTS)) {
            u8 member_index = member;
            slot_index = 0;
            do {
                s32 next = slot_index + 1;
                u8 slot = next;
                u16 stored;
                u16 item;
                stored = func_000bb3d8(0, member_index, slot);
                equipment[slot_index] = stored;
                item = army_org_get_character_equipment(0, member_index, slot);
                equipment[slot_index + EQUIPMENT_SLOTS] = item;
                if (equipment[slot_index] == item) {
                    equipment[slot_index + EQUIPMENT_SLOTS] = 0;
                }
                slot_index = next;
            } while (slot_index < EQUIPMENT_SLOTS);
        }
    }

    {
        u8 *menu = g_army_org_workspace;
        {
            u32 palette = ((u32 *)menu)[6];
            COMBAT_DRAW_PAIR(0xFD100000, palette);
        }
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);

        if (menu[0x5E9] == 0xFF) {
            return;
        }

        {
            u8 selection = menu[0x5E9];

            for (slot_index = 0; slot_index < EQUIPMENT_SLOTS; slot_index++) {
                u32 equipment_id = g_army_org_default_equipment_getters[slot_index](selection, selection);

                if ((u16)equipment_id != 0) {
                    draw_class_slot(((slot_index & 1) * 22) + x + 6, ((slot_index / 2) * 22) + y + 10, equipment_id);
                }
                defaults[slot_index] = equipment_id;
            }
        }

    }
    for (slot_index = 0; slot_index < EQUIPMENT_SLOTS; slot_index++) {
        u16 *slot = &defaults[slot_index];

        if (*slot != 0) {
            s32 inventory_index = inventory_find_equipment_index(*slot) & 0xFFFF;
            s32 available = 0;
            s32 scan;

            if (inventory_index != EQUIPMENT_INVENTORY_NOT_FOUND) {
                available = g_equipment_inventory[inventory_index].equipped_count
                         < g_equipment_inventory[inventory_index].total_count;
            }

            for (scan = 0; scan < 2 * EQUIPMENT_SLOTS; scan++) {
                if (*slot == equipment[scan]) {
                    available++;
                    break;
                }
            }

            if ((u8)available == 0
                    && (*(u16 *)(g_army_org_workspace + 0x12C) & 0x10)) {
                if (func_000bf228(*slot) & 0xFF) {
                    u8 *icon = *(u8 **)(g_army_org_workspace + 0x64);
                    func_00087b30(icon + 0x240,
                                  icon + 0xB8D8,
                                  0x10, 9, 2);
                    func_00087200((x + 5) + ((slot_index & 1) * 0x16),
                                  (y + 0x12) + ((slot_index / 2) * 0x16),
                                  0x65);
                } else {
                    u8 *icon = *(u8 **)(g_army_org_workspace + 0x64);
                    func_00087b30(icon + 0x220,
                                  icon + 0xB868,
                                  0x20, 7, 2);
                    func_00087200((x + 4) + ((slot_index & 1) * 0x16),
                                  (y + 0x14) + ((slot_index / 2) * 0x16),
                                  0x5A);
                }
            }
        }
    }
}
