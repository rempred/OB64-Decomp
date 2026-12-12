#include "game/display_list_cursor.h"
#include "game/descriptor_15_tasks.h"
#include "game/loader_2447a0_texture.h"

extern u8 D_80190CA0[];
extern u8 D_801BA568[][2];

static inline u8 *lookup_glyph(u8 *text, u8 *control) {
    Descriptor15TaskScene *scene;
    u8 codepoint;

    *control = 0;
    codepoint = *text;
    scene = D_801B94B8;
    if (codepoint >= 'A' && codepoint <= 'Z') {
        return scene->records + (codepoint - 'A') * 112;
    } else if (codepoint >= 'a' && codepoint <= 'z') {
        return scene->records + (codepoint - 'a' + 26) * 112;
    } else if (codepoint == '.') {
        return scene->records + 52 * 112;
    } else {
        if (codepoint == ' ') {
            *control = 1;
        } else if (codepoint == '\t') {
            /* KMC uses the loop weight to choose the tab and newline registers. */
            do {
                *control = 2;
            } while (0);
        } else if (codepoint == '\n') {
            *control = 3;
        }
        return 0;
    }
}

static inline void read_metric(s16 *advance, s16 *bearing, s16 *y_offset, u8 code) {
    s16 slot;

    *y_offset = 0;
    if (code >= 'A' && code <= 'Z') {
        slot = code - 'A';
    } else if (code >= 'a' && code <= 'z') {
        slot = code - 'a' + 26;
        if (code == 'q' || code == 'g' || code == 'p') {
            *y_offset = 1;
        }
    } else if (code == '.') {
        slot = 52;
    } else {
        return;
    }

    {
        const u8 *widths = (const u8 *)&D_801BA568;
        const u8 *offsets = widths + 1;
        s32 displacement = slot * 2;

        *advance = (s8)widths[displacement];
        *bearing = (s8)offsets[displacement];
    }
}

/* The two halfword arguments preserve the operand order in the branch delay slot. */
static inline u32 glyph_texture_offset(s16 base, s16 offset) {
    return (u32)-NONPOS((s16)((s16)(base + offset) * 4) * 8) & 0xFFFF;
}

void func_001E120C(u8 *initial, s32 initial_x, s32 initial_y) {
    u8 *text = initial;
    u32 x;
    u32 y;
    u32 coordinate;
    s16 clip_y;
    u8 control;
    s16 advance;
    s16 bearing;
    s16 y_offset;

    advance = 0;
    bearing = 0;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80190CA0);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    {
        CombatDrawCommand *p = g_display_list_cursor;
        g_display_list_cursor = p + 1;
        p[0].first = 0xE7000000;
        p[0].second = 0;
        p[1].first = 0xE200001C;
        p[1].second = 0x00504240;
        /* Publish both advances in order before the final setup words. */
        gTitleCardDisplayListCursor = p + 2;
        gTitleCardDisplayListCursor = p + 3;
        p[2].first = 0xE3001001;
        p[2].second = 0x8000;
    }

    /* Reuse this temporary for the next X so KMC keeps the incoming Y for clipping. */
    coordinate = initial_y;
    y = coordinate;
    x = initial_x;
    if (*text != 0) {
        clip_y = (s16)coordinate;
        do {
            u8 *glyph;
            u32 left;

            glyph = lookup_glyph(text, &control);
            read_metric(&advance, &bearing, &y_offset, *text++);
            if (control == 1) {
                x += 13;
            } else if (control == 2) {
                x = 180;
            } else if (control == 3) {
                x = 60;
            } else if (glyph) {
                s32 x_bearing = (u16)bearing;

                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xFD500000, (u32)glyph);
                COMBAT_DRAW_PAIR(0xF5500000, 0x07010040);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                left = x + x_bearing;
                COMBAT_DRAW_PAIR(0xF3000000, 0x07037800);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5400200, 0x00010040);
                COMBAT_DRAW_PAIR(0xF2000000, 0x0003C034);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                {
                    u32 right = QUARTER_COORD((left + 11) * 4) << 12;
                    u32 bottom = QUARTER_COORD(((y + (u16)y_offset) + 14) * 4);
                    u32 left_field = QUARTER_COORD(left * 4) << 12;
                    u32 top = QUARTER_COORD((y + (u16)y_offset) * 4);
                    COMBAT_DRAW_PAIR((0xE4000000 | right) | bottom, left_field | top);
                }
                COMBAT_DRAW_PAIR(
                    0xE1000000,
                    (((s16)(left * 4) < 0) ? ((u32)(-NONPOS((s16)(left * 4) * 8)) << 16) : 0U) |
                        ((clip_y + y_offset) * 4 < 0 ? glyph_texture_offset((s16)y, y_offset) : 0U));
                COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
                coordinate = x + (u16)advance;
                x = coordinate;
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
        } while (*text);
    }
}
