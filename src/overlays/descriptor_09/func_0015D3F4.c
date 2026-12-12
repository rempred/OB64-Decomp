#include "game/display_list_cursor.h"
#include "game/scenario_loader_draw.h"
#include "game/dialogue_text.h"
#include "game/texture_load_calls.h"
#include "game/selection_display_rows.h"
#include "game/ovl09_legion_list.h"

extern u8 D_80214E1C[], D_80214E24[], D_80214E2C[], D_80214E34[];

#define STATE_BYTES ((u8 *)D_80213778)

/* The four halfwords used here are initialized at state + 0x62C by func_00157F2C. */
typedef struct {
    s16 selected, first, shown, last;
} PageRange;

static inline u32 unit_index_flag(s32 index) {
    u32 flag;

    /* The loop note keeps KMC's mask before the style address load. */
    do {
        flag = D_80213778->list.units[index].index & 0x80;
    } while (0);
    return flag;
}

void func_0015D3F4(Panel *panel, s32 slot) {
    s32 x, y;
    GroupOut151 *group;
    LegionListEntry *legion;
    s32 row;
    s32 draw_x, draw_y;
    u8 visible;
    PageRange *page;
    s32 count;

    if (!PANEL_ALPHA(panel, slot)) {
        return;
    }

    page = (PageRange *)(STATE_BYTES + 0x62C);
    count = page->last + 1;
    group = 0;
    legion = 0;
    visible = count < 5 ? count : 4;
    x = panel->field2C;
    y = panel->field30;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000523b4(PANEL_ALPHA(panel, slot));
    if ((s8)D_80213778->pad5F6[0] == 2) {
        COMBAT_DRAW_PAIR(0xE2001E01, 0);
        COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
        COMBAT_DRAW_PAIR(0xFA000000, 0x1236FF90);
        COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
        COMBAT_DRAW_PAIR(0xE7000000, 0);

        /* Keep draw_x distinct from the saved panel X through KMC's CSE passes.
         * Combine cancels both XORs, leaving one reload for the rectangle. */
        draw_x = x ^ page->selected;
        draw_x ^= page->selected;
        draw_y = y + 6;
        draw_y += (page->selected - page->first) * 16;

        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE4000000 | COMBAT_DRAW_FIELD((draw_x + 91) * 4, 12, 12) |
                             COMBAT_DRAW_FIELD((draw_y + 16) * 4, 0, 12),
                         XY_WORD((draw_x + 1) * 4, draw_y * 4));
        COMBAT_DRAW_PAIR(0xE1000000, 0);
        COMBAT_DRAW_PAIR(0xF1000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
        COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A4000);
        COMBAT_DRAW_PAIR(0xE2001E01, 1);
    }

    func_000523b4(PANEL_ALPHA(panel, slot));
    if ((s8)D_80213778->mode == 1) {
        group = &((GroupOut151 *)(STATE_BYTES + 0x358))[STATE_BYTES[0x636]];
    } else {
        legion = &((LegionListEntry *)(STATE_BYTES + 0x2B8))[STATE_BYTES[0x636]];
    }

    draw_x = x + 2;
    draw_y = y + 6;
    for (row = 0; row < visible; row++) {
        s32 index;
        u8 *style;

        if ((s8)D_80213778->mode == 1) {
            index = group->start + page->first + row;
            index = D_80213778->pad5D8[1 + index];
        } else {
            index = legion->members[row + 1];
        }

        if ((s8)D_80213778->pad5F6[0] == 2 && page->selected - page->first == row) {
            style = unit_index_flag(index) ? D_80214E1C : D_80214E24;
        } else {
            style = unit_index_flag(index) ? D_80214E2C : D_80214E34;
        }
        func_0004fe04(style);
        func_0004ef34(D_80213778->list.units[index].record, draw_x, draw_y);
        draw_y += 16;
    }

    func_0004fe04(D_80214E2C);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_001524F4(panel->field2C - 16, PANEL_RECT(panel, 1), panel->field34 + 8, PANEL_RECT(panel, 3));
    if ((s8)D_80213778->pad5F6[0] == 2) {
        s32 distance;

        func_000E4DC8(0x02093576, 2, 5);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        distance = (D_80213778->field5F5 & 0x7F) + 12;
        func_00151F40(x - distance, y + (page->selected - page->first) * 16 + 9, 0x6C);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }

    {
        s16 shown = page->shown;
        if (shown <= page->last) {
            func_000535d0(panel, (u8)page->first, (u8)shown, (u8)page->last,
                          panel->field34 - 4, panel->field30 + 6, panel->field38 - 12);
        }
    }
}
