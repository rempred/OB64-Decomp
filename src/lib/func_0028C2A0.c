#include "game/cutscene_panels.h"
#include "game/chapter_card.h"
#include "game/title_image_header.h"
#include "game/cutscene_sprite_rect.h"
#include "game/cutscene_path_points.h"

/* The loader in func_0028CA1C allocates two extra bytes after the path. */
typedef struct {
    union {
        CutscenePathPoints data;
        /* The final lookahead can reach the first direction bytes. */
        CutscenePathPoint points[17];
    } view;
    u8 alpha;
    u8 style;
} PathRecord;

extern CombatDrawCommand D_8023DF48[];
extern s32 D_8023DE40, D_8023DE44;

#define PATH_COLOR(rgb, alpha) { \
    u32 color = (rgb); \
    CombatDrawCommand *command = g_display_list_cursor++; \
    command->first = prim_cmd; \
    command->second = color | (alpha); \
}
#define TILE_WORD(hi, lo) \
    { \
        u32 high = (hi); \
        u32 low = (lo); \
        CombatDrawCommand *out = g_display_list_cursor++; \
        out->first = high; \
        out->second = low; \
    }

#define EMIT COMBAT_DRAW_PAIR
#define SYNC() EMIT(0xE7000000, 0)
#define PALETTE(address) \
    { \
        display_list->second = (u32)D_8023DF48; \
        TILE_WORD(0xFD100000, (u32)(address)); \
        TILE_WORD(0xE8000000, 0); \
        TILE_WORD(0xF5000100, 0x07000000); \
        TILE_WORD(0xE6000000, 0); \
        EMIT(0xF0000000, 0x0703C000); \
        SYNC(); \
    }
#define PATH_LOAD_BLOCK(pitch, width) \
    { \
        CombatDrawCommand *packet = g_display_list_cursor++; \
        s32 columns; \
        s32 last_texel, numerator, words, denominator; \
        u32 packed; \
        packet->first = 0xF3000000; \
        words = (pitch) / 16; \
        numerator = words > 0 ? (pitch) / 16 + 2047 : 2048; \
        columns = (s16)(width); \
        last_texel = columns - 1; \
        packed = COMBAT_DRAW_FIELD(last_texel < 2047 ? last_texel : 2047, 12, 12) | 0x07000000U; \
        denominator = columns / 16; \
        if (denominator > 0) \
            packet->second = packed | COMBAT_DRAW_FIELD(numerator / (columns / 16), 0, 12); \
        else \
            packet->second = packed | COMBAT_DRAW_FIELD(numerator, 0, 12); \
    }
#define TILE(p, w, h, flags) \
    { \
        TILE_WORD(0xFD500000, (u32)(p)); \
        EMIT(0xF5500000, 0x07000000 | (flags)); \
        EMIT(0xE6000000, 0); \
        PATH_LOAD_BLOCK((s16)(w), (w)); \
        SYNC(); \
        TILE_WORD(0xF5400000 | COMBAT_DRAW_FIELD(((((s16)(w)) >> 1) + 7) >> 3, 9, 9), (flags)); \
        TILE_WORD(0xF2000000, COMBAT_DRAW_FIELD((((s16)(w)) - 1) * 4, 12, 12) | \
                                  COMBAT_DRAW_FIELD(((h) - 1) * 4, 0, 12)); \
    }

#define DRAW_SEGMENT(x0, y0, x1, y1, step) \
    { \
        COMBAT_DRAW_PAIR(pipe_sync, 0); \
        COMBAT_DRAW_PAIR((CUTSCENE_RECT_FIELD(x1, 12) | 0xE4000000) | CUTSCENE_RECT_FIELD(y1, 0), \
                         CUTSCENE_RECT_FIELD(x0, 12) | CUTSCENE_RECT_FIELD(y0, 0)); \
        COMBAT_DRAW_PAIR(0xE1000000, \
                         COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(x0, (s16)(x0), step), 16, 16) | \
                             COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(y0, y0, step), 0, 16)); \
        COMBAT_DRAW_PAIR(0xF1000000, 0x04000400); \
        COMBAT_DRAW_PAIR(pipe_sync, 0); \
    }

void func_0028C2A0(u8 mode)
{
    CombatDrawCommand *display_list;
    s16 inset = 4;
    PanelPositionState *state = g_cutscene_panel_position_state;
    TitleImageHeader *image = (TitleImageHeader *)state->subjects[0x208 / 4];
    /* Reuse the pitch as the point index to keep the KMC register allocation. */
    s16 pitch_or_point;
    u32 groups;
    u16 cols;
    u32 rows;
    u8 *pixels, *lookup;
    u16 pass;
    s16 slot;
    s32 origin_x, origin_y;
    u32 sentinel;
    u32 pipe_sync;
    u32 prim_cmd;

    cols = image->width;
    rows = image->height;
    pixels = image->pixels;
    display_list = g_display_list_cursor++;
    display_list->first = 0xDE000000;

    groups = (cols + 15U) >> 4;
    pitch_or_point = groups << 3;
    lookup = pixels + ((s16)pitch_or_point) * rows;
    PALETTE(lookup);
    TILE(pixels, pitch_or_point, 4, 0x4010);
    SYNC();
    origin_x = ((u8 *)g_cutscene_panel_position_state)[0x244] * 60 - D_8023DE40;
    origin_y = ((u8 *)g_cutscene_panel_position_state)[0x245] * 72 - D_8023DE44;
    pass = 0;
    sentinel = 0xFFFF;
    pipe_sync = 0xE7000000;
    prim_cmd = 0xFA000000;
    while ((s16)pass < 2) {
        s32 seg_inset, end_inset;
        if ((s16)pass == 1)
            inset = 0;
        seg_inset = inset;
        end_inset = seg_inset + 4;
        for (slot = 0; slot < 40; ++slot) {
            PathRecord *path = (PathRecord *)g_cutscene_panel_position_state->subjects[50 + slot];
            if (path == 0)
                continue;
            if (mode == 1) {
                if ((path->view.data.first_directions[0] & 15) != 15)
                    continue;
            } else {
                if ((path->view.data.first_directions[0] & 15) == 15)
                    continue;
            }
            for (pitch_or_point = 0; pitch_or_point < 16; pitch_or_point++) {
                u32 ax, ay, bx, by;
                s32 left, right, top, bottom;
                s32 pass_num = (s16)pass;
                ax = path->view.points[pitch_or_point].x;
                if (ax == sentinel)
                    break;
                bx = path->view.points[pitch_or_point + 1].x;
                if (bx == sentinel)
                    break;
                if (bx < ax) {
                    right = ax;
                    bottom = path->view.points[pitch_or_point].y;
                    left = bx;
                    top = path->view.points[pitch_or_point + 1].y;
                } else {
                    ay = path->view.points[pitch_or_point].y;
                    by = path->view.points[pitch_or_point + 1].y;
                    if (by < ay) {
                        right = ax;
                        bottom = ay;
                        left = bx;
                        top = by;
                    } else {
                        left = ax;
                        top = ay;
                        right = bx;
                        bottom = by;
                    }
                }
                left = left - origin_x + seg_inset;
                top = top - origin_y + seg_inset;
                right = right - origin_x + end_inset;
                bottom = bottom - origin_y + end_inset;
                if (left > 640) continue;
                if (top > 480) continue;
                if (right < 0) continue;
                if (bottom < 0) continue;
                if (left < 0)
                    left = -1;
                if (top < 0)
                    top = -1;
                if (right > 640)
                    right = 641;
                if (bottom > 480)
                    bottom = 481;
                EMIT(pipe_sync, 0);
                if (pass_num == 0) {
                    EMIT(prim_cmd, path->alpha);
                } else {
                    switch (path->style) {
                    case 2:
                        PATH_COLOR(0xB4000000, path->alpha);
                        break;
                    case 3:
                        PATH_COLOR(0x0062C800, path->alpha);
                        break;
                    default:
                        PATH_COLOR(0xB4B4B400, path->alpha);
                        break;
                    }
                }
                if ((left + 4 == right) & (pass_num == 0))
                    bottom -= 4;
                DRAW_SEGMENT(left * 4 + 2, top * 4, right * 4 + 2, bottom * 4, 1024);
            }
        }
        ++pass;
    }
    SYNC();
}

