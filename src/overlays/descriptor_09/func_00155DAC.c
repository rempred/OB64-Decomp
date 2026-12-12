#include "game/scenario_loader_draw.h"
#include "game/unit_record_lookup.h"
#include "game/ovl09_menu.h"
#include "game/map_unit.h"

extern s32 D_801F3658;
void func_0015638C(s32 x, s32 spacing, s16 alpha, u8 count, u8 position, u8 group, u8 selected,
                   u8 returning, u8 draw);

static inline u8 count_in_group(MenuEntry *rows, u8 group) {
    u8 count = 0;
    u8 index = 0;
    MenuEntry *entry;

    do {
        entry = &rows[index];
        if (entry->group == group) {
            count++;
        }
        index++;
    } while (entry->end != -1);
    return count;
}

static inline s32 menu_center(s32 middle, s32 delta, s32 spread) {
    return middle - (delta * spread) / 255;
}

void func_00155DAC(Panel *panel, s32 slot) {
    MenuState *menu;
    MenuEntry *entry = 0;
    u8 new_count, group, enabled, draw;
    u16 opacity;
    s32 x, spacing;
    /* The saved-register offsets leave this gap in the KMC frame. */
    u8 unused_frame[16];

    if (!PANEL_ALPHA(panel, slot)) {
        return;
    }

    draw = 0;
    enabled = 0;
    group = 0;
    menu = D_80213670;
    new_count = 0;

    if (menu->transition < 255) {
        s32 phase;
        u8 old_count;

        entry = &menu->entries[menu->current];
        if (!menu->reverse) {
            group = entry->next;
            enabled = entry->next != 4;
        } else {
            group = entry->previous;
            enabled = 1;
        }
        new_count = count_in_group(D_80213670->entries, group);
        if (entry->next > 0) {
            draw = 1;
        }

        opacity = (u16)D_80213670->transition;
        phase = D_80213670->transition;
        old_count = D_80213670->count;
        x = menu_center(((320 - new_count * 18) >> 1), old_count - new_count, phase * 9);
        if (old_count < new_count) {
            spacing = ((float)(new_count - old_count) / (float)(old_count - 1) * 18.0f) *
                      (255 - phase) / 255.0f + 18.0f;
        } else {
            s32 min_spacing = (new_count - 1) * 18 / old_count;

            spacing = (18 - min_spacing) * phase / 255 + min_spacing;
        }
    } else {
        s32 count, phase, half_width;

        opacity = (u16)menu->opacity;
        phase = menu->opacity;
        count = menu->count - 1;
        half_width = phase * 9;
        x = 151 - (count * half_width) / 255;
        spacing = (half_width * 2) / 255;
    }

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4((s16)opacity);
    D_8018F480 = 0;
    func_0015638C(x, spacing, opacity, D_80213670->count, D_80213670->position, D_80213670->group,
                  D_80213670->last, D_80213670->returning, draw);

    if (D_80213670->transition != 255) {
        MenuState *current = D_80213670;
        s8 selected;
        s8 ordinal;
        u8 current_count;
        u8 entry_index;
        s32 phase, half_width, delta, middle;
        s32 next_count, shift;
        s16 incoming_alpha;
        MenuEntry *cursor;

        /* KMC uses loop depth to weight the selected position and entry index. */
        do {
            if (!current->reverse && entry->next == 4) {
                do {
                    selected = g_legion_records[func_0012E968(g_map_unit_ptrs[D_801F3658])].formation - 1;
                } while (0);
                break;
            }
            selected = current->saved[group];
        } while (0);

        ordinal = -1;
        cursor = D_80213670->entries;
        do {
            entry = cursor;
            if (entry->group == group) {
                ordinal++;
            }
            cursor = entry + 1;
        } while (ordinal != selected);
        do {
            entry_index = (u8)entry->end;
        } while (0);

        current_count = D_80213670->count;
        next_count = new_count;
        phase = (s16)opacity;
        delta = current_count - next_count;
        half_width = phase * 9;
        middle = (320 - next_count * 18) >> 1;
        shift = delta * half_width / 255;

        /* Both one-trip scopes keep the center in v1 and the phase product in a0. */
        do {
            do {
                x = middle - shift;
            } while (0);
        } while (0);

        if (current_count < new_count) {
            s32 min_spacing = (current_count - 1) * 18 / next_count;

            spacing = (18 - min_spacing) * (255 - phase) / 255 + min_spacing;
        } else {
            spacing = ((float)delta / (float)(next_count - 1) * 18.0f) * phase / 255.0f + 18.0f;
        }

        incoming_alpha = (s16)(255 - (u16)D_80213670->transition);

        COMBAT_DRAW_PAIR(0xE7000000, 0);
        func_000523b4(incoming_alpha);
        func_0015638C(x, spacing, incoming_alpha, new_count, selected, group, entry_index, enabled, 1);
    }
}
