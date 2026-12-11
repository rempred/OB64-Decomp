#include "game/army_org_squad_panel.h"
#include "game/character_record.h"

extern u8 class_get_item_capacity(s32 primary_class, s32 secondary_class);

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
