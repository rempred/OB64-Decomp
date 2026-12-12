#include "game/cutscene_sprite_subject.h"
#include "game/cutscene_sprite_rect.h"
#include "common/types.h"
#include "game/cutscene_panels.h"
#include "game/scenario_panel_rect.h"
#include "game/title_image_header.h"
#include "game/army_org_list_cursor.h"
#include "game/class_comparison.h"
#include "game/combat_draw_commands.h"

typedef struct {
    u8 columns[20];
    u8 rows[20];
    u8 pad28[40];
    u8 directions[20];
    u8 intensity;
} PathMarkers;

typedef struct {
    u8 field00[4];
    u8 left, top, right, bottom;
    u8 image;
    u8 intensity;
} GridArea;

typedef struct {
    u8 unk00[0x11];
    u8 cls;
    u8 baseCls;
    u8 level;
    u8 gender;
    u16 maxHp;
    u16 hp;
    u8 element;
    u8 alignment;
    u16 str;
    u16 vit;
    u16 intl;
    u16 men;
    u16 agi;
    u16 dex;
    u8 luck;
    u16 items[4];
    u8 fatigue;
    u8 status;
} Character;

typedef struct {
    Character c;
    u8 unk34[4];
} PlayerChar;

typedef struct {
    s16 end_top;
    s16 end_bottom;
    s16 start_top;
    s16 start_bottom;
    s16 step;
    s16 duration;
    s16 field0C;
} PanelBoundsTransition;

extern u8 D_8023DF48[];
extern s32 D_8023DE40;
extern s32 D_8023DE44;
extern u8 *D_800C47F0[];
extern PlayerChar D_80193BC0_copy[];
extern PanelBoundsTransition *D_8023DE38;
extern u8 D_8022A980;
extern CombatDrawCommand D_8023DFB8[];
extern CombatDrawCommand D_8023E008[];

void bzero(void *destination, s32 size);
void func_00293ABC(s32 left, s32 top, s32 right, s32 bottom);
void func_0028C2A0(u8 mode);
void D_8022B980(u8 *img, s32 x, s32 y);
void *func_00001330(unsigned int size);
void *func_000016C4(void *p);
s32 func_00283D94(s32 end, s32 start, s32 step, s32 duration);
u8 func_00042c30(void);

static void func_00290A78(u8 slot);

#define PAIR COMBAT_DRAW_PAIR
#define SYNC() PAIR(pipe_sync, 0)

static inline u32 subject_color(const PanelSpriteSubject *subject) {
    u32 shade = (u8)(subject->subject.pad00[1] * 200 / 255);
    return (shade << 24) | (shade << 16) | (shade << 8) | 255;
}

#define DRAW_STRIP_RECT(x0, y0, x1, y1, step) { \
    SYNC(); \
    PAIR((CUTSCENE_RECT_FIELD(x1, 12) | 0xE4000000) | CUTSCENE_RECT_FIELD(y1, 0), \
         CUTSCENE_RECT_FIELD(x0, 12) | CUTSCENE_RECT_FIELD(y0, 0)); \
    PAIR(0xE1000000, COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(x0, (s16)(x0), step), 16, 16) | \
                 COMBAT_DRAW_FIELD(-CUTSCENE_RECT_ORIGIN(y0, y0, step), 0, 16)); \
    PAIR(0xF1000000, COMBAT_DRAW_FIELD(step, 16, 16) | COMBAT_DRAW_FIELD(step, 0, 16)); \
    SYNC(); \
}
#define TILE_PACKET(high, low) { \
    u32 first = (high); \
    u32 second = (low); \
    CombatDrawCommand *packet = g_display_list_cursor++; \
    packet->first = first; \
    packet->second = second; \
}
#define LOAD_STRIP(address, format, block) { \
    PAIR(image_format, (u32)(address)); \
    TILE_PACKET(format, load_tile); \
    PAIR(tile_sync, 0); \
    TILE_PACKET(block, block_extent); \
    SYNC(); \
    PAIR(tile_word, 0); \
    PAIR(0xF2000000, 0x0009C03C); \
}

void func_0028D0F0(void) {
    s32 left[50], top[50], right[50], bottom[50];
    s32 i;
    PanelSpriteSubject *subject;
    s16 scale;
    PanelPositionState *state;
    u32 pipe_sync, load_tile;
    u32 block_extent;
    u32 tile_sync, image_format, tile_word, load_format, load_block;

    scale = 0x2AA;
    bzero(left, sizeof(left));
    bzero(top, sizeof(top));
    bzero(right, sizeof(right));
    bzero(bottom, sizeof(bottom));
    PAIR(0xDE000000, (u32)D_8023DF48);
    PAIR(0xE200001C, 0x0F0A4000);
    PAIR(0xE7000000, 0);
    state = g_cutscene_panel_position_state;
    if (((u8 *)state)[0x238] == 0) {
        pipe_sync = 0xE7000000;
        load_tile = 0x07000000;
        tile_sync = 0xE6000000;
        image_format = 0xFD500000;
        block_extent = 0x0713F19A;
        tile_word = 0xF5480A00;
        load_format = 0xF5500000;
        load_block = 0xF3000000;

        for (i = 0; i < 50; i++) {
            s32 x, y;
            s32 dx, dy;
            s32 height;
            s32 cell_x, cell_y, origin_x, origin_y;
            s32 first_bottom, second_bottom;
            PanelPositionState *position = g_cutscene_panel_position_state;

            subject = (PanelSpriteSubject *)position->subjects[i];
            if (!subject) {
                continue;
            }

            cell_y = subject->subject.pad00[5];
            cell_x = subject->subject.pad00[4];
            origin_x = ((u8 *)position)[0x244];
            origin_y = ((u8 *)position)[0x245];
            dx = cell_x - origin_x;
            x = D_8023DE40 + dx * 60;
            right[i] = x + 60;
            dy = cell_y - origin_y;
            if (right[i] < -60) {
                goto clear_bounds;
            }
            y = D_8023DE44 + dy * 72;
            bottom[i] = y + 72;
            if (bottom[i] < -72) {
                goto clear_bounds;
            }
            if ((left[i] = x) > 700 || (top[i] = y) > 552) {
clear_bounds:
                left[i] = top[i] = right[i] = bottom[i] = 0;
                continue;
            }

            {
                u32 color = subject_color(subject);
                PAIR(0xFA000000, color);
            }
            SYNC();
            PAIR(0xFD100000, (u32)subject->pixels);
            PAIR(0xE8000000, 0);
            PAIR(0xF5000100, load_tile);
            PAIR(tile_sync, 0);
            PAIR(0xF0000000, 0x073FC000);
            SYNC();

            height = (bottom[i] - top[i]) / 3;
            first_bottom = top[i] + height;
            second_bottom = first_bottom + height;
            LOAD_STRIP(subject->sprite, load_format, load_block);
            DRAW_STRIP_RECT(left[i] * 4, top[i] * 4, right[i] * 4, first_bottom * 4,
                            scale);
            LOAD_STRIP((u8 *)subject->sprite + 0x280, 0xF5500000, 0xF3000000);
            DRAW_STRIP_RECT(left[i] * 4, first_bottom * 4, right[i] * 4, second_bottom * 4,
                            scale);
            LOAD_STRIP((u8 *)subject->sprite + 0x500, 0xF5500000, 0xF3000000);
            DRAW_STRIP_RECT(left[i] * 4, second_bottom * 4, right[i] * 4, bottom[i] * 4,
                            scale);
            SYNC();
        }
    }
    PAIR(0xE7000000, 0);
    PAIR(0xE200001C, 0x0F0A7008);

    for (i = 0; i < 50; i++) {
        subject = (PanelSpriteSubject *)g_cutscene_panel_position_state->subjects[i];
        if (!subject) {
            continue;
        }
        switch ((u16)subject->subject.field2C) {
        case 0x4D:
        case 0x64:
            continue;
        }
        if (left[i] || top[i] || right[i] || bottom[i]) {
            {
                u32 color = subject_color(subject);
                PAIR(0xFA000000, color);
            }
            func_00293ABC(left[i], top[i], right[i], bottom[i]);
        }
    }
}

void func_0028DC98(s16 x, s16 y) {
    u8 x0 = 0;
    u8 y0 = 0;
    u8 i;
    s32 inside;
    if (x >= 2) {
        x0 = x - 2;
    }
    if (y >= 2) {
        y0 = y - 2;
    }
    for (i = 0; i < 10; i++) {
        u8 *r = (*(u8 **) ((u8 *)(g_cutscene_panel_position_state) + (0x168 + i * 4)));
        if (r == ((void *)0)) {
            break;
        }
        inside = r[2] >= x0;
        if (r[3] < y0) {
            inside = 0;
        }
        if (x0 + 12 < r[0]) {
            inside = 0;
        }
        if (y0 + 8 < r[1]) {
            inside = 0;
        }
        if (!inside) {
            r[4] = 0xFF;
            r[6] = 0xFF;
            r[5] = 0xFF;
            r[7] = 0xFF;
        } else {
            r[4] = r[0];
            r[6] = r[2];
            r[5] = r[1];
            r[7] = r[3];
            if (r[0] < x0) {
                r[4] = x0;
            }
            if (r[1] < y0) {
                r[5] = y0;
            }
            if (x0 + 12 < r[2]) {
                r[6] = x0 + 12;
            }
            if (y0 + 8 < r[3]) {
                r[7] = y0 + 8;
            }
        }
    }
}

inline void func_0028DDEC(u8 direction, u8 *horizontal, u8 *vertical) {
    switch (direction) {
    case 3:
        *vertical = 1;
        break;
    case 6:
        *vertical = 1;
        break;
    case 2:
        *horizontal = 1;
        break;
    case 7:
        *horizontal = 1;
        break;
    case 1:
    case 8:
        *horizontal = 1;
        *vertical = 1;
        break;
    }
}

static s32 func_0028DE44(u8 first, u8 second, u8 *first_horizontal, u8 *first_vertical,
                 u8 *second_horizontal, u8 *second_vertical) {
    u8 mask = 15;

    func_0028DDEC(second, second_horizontal, second_vertical);
    func_0028DDEC(first, first_horizontal, first_vertical);
    switch (first) {
    case 1: mask &= 0xF5; break;
    case 2: mask &= 0xF9; break;
    case 3: mask &= 0xF6; break;
    case 4: mask &= 0xFA; break;
    case 5: mask &= 0x08; break;
    case 6: mask &= 0x02; break;
    case 7: mask &= 0x01; break;
    case 8: mask &= 0x04; break;
    }
    switch (second) {
    case 1: mask &= 0xF5; break;
    case 2: mask &= 0xF9; break;
    case 3: mask &= 0xF6; break;
    case 4: mask &= 0xFA; break;
    case 5: mask &= 0x02; break;
    case 6: mask &= 0x04; break;
    case 7: mask &= 0x08; break;
    case 8: mask &= 0x01; break;
    }
    switch (mask) {
    case 1: return 0;
    case 2: return 1;
    case 4: return 2;
    case 8: return 3;
    default: return 0;
    }
}

static void func_0028E000(s16 direction, u8 *horizontal, u8 *vertical, s32 *x, s32 *y) {
    func_0028DDEC(direction, horizontal, vertical);
    switch (direction) {
    case 1:
        *horizontal = 1;
        *vertical = 1;
        *x = 0;
        *y = 0;
        break;
    case 2:
        *horizontal = 1;
        *x = 8;
        *y = 0;
        break;
    case 3:
        *vertical = 1;
        *x = 0;
        *y = 8;
        break;
    case 4:
        *x = 8;
        *y = 8;
        break;
    case 5:
        *x = 8;
        *y = 0;
        break;
    case 6:
        *vertical = 1;
        *x = 0;
        *y = 0;
        break;
    case 7:
        *x = 8;
        *y = 8;
        *horizontal = 1;
        break;
    case 8:
        *x = 0;
        *y = 8;
        *horizontal = 1;
        *vertical = 1;
        break;
    }
    if (direction >= 5) {
        *y += 16;
    }
}

#define EMIT COMBAT_DRAW_PAIR
#define MARKER_SYNC() EMIT(0xE7000000, 0)
#define MARKER_PALETTE(address) { \
    EMIT(0xFD100000, (u32)(address)); \
    EMIT(0xE8000000, 0); \
    EMIT(0xF5000100, 0x07000000); \
    EMIT(0xE6000000, 0); \
    EMIT(0xF0000000, 0x0703C000); \
    MARKER_SYNC(); \
}
#define TILE_IMAGE(p, w, h, flags, slot, divisor_width, count) { \
    EMIT(0xFD500000, (u32)(p)); \
    EMIT(0xF5500000, (slot) | (flags)); \
    EMIT(0xE6000000, 0); \
    { \
        CombatDrawCommand *packet; \
        s32 words, numerator, last; \
        u32 fields; \
        packet = g_display_list_cursor++; \
        packet->first = 0xF3000000; \
        words = (divisor_width) / 16; \
        numerator = words > 0 ? words + 2047 : 2048; \
        last = (count); \
        last = last < 2047 ? last : 2047; \
        fields = (slot) | COMBAT_DRAW_FIELD(last, 12, 12); \
        packet->second = fields | (words > 0 ? COMBAT_DRAW_FIELD(numerator / words, 0, 12) \
                                             : COMBAT_DRAW_FIELD(numerator, 0, 12)); \
    } \
    MARKER_SYNC(); \
    EMIT(0xF5400000 | COMBAT_DRAW_FIELD((((w) >> 1) + 7) >> 3, 9, 9), (flags)); \
    EMIT(0xF2000000, COMBAT_DRAW_FIELD(((w) - 1) * 4, 12, 12) | COMBAT_DRAW_FIELD(((h) - 1) * 4, 0, 12)); \
}
#define SCREEN_FIELD(coord, shift) COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(coord)), shift, 12)
#define TEXTURE_STEP(x0, y0, s, t) { \
    EMIT(0xE1000000, COMBAT_DRAW_FIELD(((u32)(s) << 5) - PANEL_CLIP(x0, PANEL_QUARTER(x0), 512), 16, 16) | \
                     COMBAT_DRAW_FIELD(((u32)(t) << 5) - PANEL_CLIP(y0, ((s32)((u32)(y0) << 2)), 512), 0, 16)); \
    EMIT(0xF1000000, COMBAT_DRAW_FIELD(512, 16, 16) | COMBAT_DRAW_FIELD(512, 0, 16)); \
}
#define MARKER_BYTE_OFFSET(out, row, stride) do { \
    (out) = (u16)((row) * (stride)); \
} while (0)

static inline s32 marker_row_bytes(s32 format, u32 width)
{
    if (format == 3) return ((width + 3) >> 2) << 4;
    if (format == 2) return ((width + 3) >> 2) << 3;
    if (format == 1) return ((width + 7) >> 3) << 3;
    return ((width + 15) >> 4) << 3;
}

static void func_0028E13C(s32 index)
{
    u32 first_slot, palette_tile, palette_extent;
    u32 load_slot;
    s32 format;
    u32 columns;
    s8 x_offsets[2] = {8, -24}, y_offsets[2] = {6, -22};
    PanelPositionState *state;
    PathMarkers *path;
    TitleImageHeader *image, *source;
    u8 *pixels, *palette;
    u32 shade;
    s32 stride, width, tile_row, atlas_row, i;
    u32 image_rows;
    s32 x0, x1, y0, y1;

    path = (PathMarkers *)g_cutscene_panel_position_state->subjects[index + 100];
    if (!path) return;
    image = (TitleImageHeader *)g_cutscene_panel_position_state->subjects[132];
    stride = marker_row_bytes(image->field03, image->width);
    format = image->field03;
    columns = image->width;
    if (format == 3) width = ((columns + 3) >> 2) << 2;
    else if (format == 2) width = ((columns + 3) >> 2) << 2;
    else if (format == 1) width = ((columns + 7) >> 3) << 3;
    else width = ((columns + 15) >> 4) << 4;

    image_rows = image->height;
    load_slot = 0x07000000;
    source = (TitleImageHeader *)g_cutscene_panel_position_state->subjects[132];
    palette = (u8 *)source + (stride * image_rows + 8);
    MARKER_SYNC();
    first_slot = 0x07000000;
    shade = (u8)(path->intensity * 200 / 255);
    EMIT(0xFA000000, (shade << 24) | (shade << 16) | (shade << 8) | 255);
    palette_tile = 0xF5000100;
    palette_extent = 0x0703C000;
    MARKER_SYNC();
    pixels = source->pixels;
    EMIT(0xFD100000, (u32)palette);
    EMIT(0xE8000000, 0);
    EMIT(palette_tile, first_slot);
    EMIT(0xE6000000, 0);
    {
        CombatDrawCommand *load = g_display_list_cursor++;
        load->second = palette_extent;
        load->first = 0xF0000000;
    }
    MARKER_SYNC();

    TILE_IMAGE(source->pixels, width, image->height >> 1, 0, load_slot, width,
               ((width * (image->height >> 1)) >> 2) - 1);
    for (i = 0; path->directions[i]; i++) {
        u8 h = 0, v = 0;
        s32 s, t;
        func_0028E000(path->directions[i], &h, &v, &s, &t);
        state = g_cutscene_panel_position_state;
        x0 = D_8023DE40 + (path->columns[i] - ((u8 *)state)[0x244] + v) * 60 + x_offsets[v];
        if ((u32)(x0 + 15) >= 655) continue;
        y0 = D_8023DE44 + (path->rows[i] - ((u8 *)state)[0x245] + h) * 72 + y_offsets[h];
        if ((u32)(y0 + 15) < 495) {
            MARKER_SYNC();
            EMIT((0xE4000000 | SCREEN_FIELD(x0 + 16, 12)) | SCREEN_FIELD(y0 + 16, 0),
                 SCREEN_FIELD(x0, 12) | SCREEN_FIELD(y0, 0));
            TEXTURE_STEP(x0, y0, s, t);
            MARKER_SYNC();
        }
    }
    MARKER_SYNC();
    MARKER_PALETTE(palette);
    for (i = 0; path->directions[i]; i++) {
        u8 h, v, next_h, next_v;
        u8 next;
        s32 within_right;
        u16 tile;
        s32 swap;
        PanelPositionState *position;
        h = 0;
        next_h = 0;
        v = 0;
        next_v = 0;
        next = i + 1;
        if (!path->directions[i + 1]) next = 0;
        tile = (u16)func_0028DE44(path->directions[i], path->directions[next], &h, &v, &next_h, &next_v);
        position = g_cutscene_panel_position_state;
        x0 = D_8023DE40 + (path->columns[i] - ((u8 *)position)[0x244] + v) * 60 + x_offsets[v];
        y0 = D_8023DE44 + (path->rows[i] - ((u8 *)position)[0x245] + h) * 72 + y_offsets[h];
        x1 = D_8023DE40 + (path->columns[next] - ((u8 *)position)[0x244] + next_v) * 60 + x_offsets[next_v];
        y1 = D_8023DE44 + (path->rows[next] - ((u8 *)position)[0x245] + next_h) * 72 + y_offsets[next_h];
        if (x1 < x0) {
            swap = x0;
            x0 = x1;
            x1 = swap;
        }
        if (y1 < y0) {
            swap = y0;
            y0 = y1;
            y1 = swap;
        }
        if (path->columns[i] == path->columns[next]) {
            x1 = x0 + 16;
            y0 += 16;
        } else {
            y1 = y0 + 16;
            x0 += 16;
        }
        do {
            atlas_row = image->height >> 1;
            tile_row = (u16)tile * 8;
            atlas_row += tile_row;
            within_right = x0 <= 640;
            MARKER_BYTE_OFFSET(tile, atlas_row, stride);
        } while (0);
        if (!within_right) continue;
        if (y0 > 480) continue;
        if (x1 < 0) continue;
        if (y1 < 0) continue;
        if (x1 > 640) x1 = 640;
        if (y1 > 480) y1 = 480;
        TILE_IMAGE(pixels + tile, width, 8, 0x90240, 0x07000000, width, width * 2 - 1);
        MARKER_SYNC();
        {
            u32 first, second;
            second = SCREEN_FIELD(x0, 12) | SCREEN_FIELD(y0, 0);
            first = (0xE4000000 | SCREEN_FIELD(x1, 12)) | SCREEN_FIELD(y1, 0);
            EMIT(first, second);
        }
        TEXTURE_STEP(x0, y0, 8, 0);
        MARKER_SYNC();
    }
    MARKER_SYNC();
}

#define CAP_EDGE(value, limit) do { if ((value) > (limit)) (value) = (limit); } while (0)
#define RECT_FIELD(pixel, shift) CUTSCENE_RECT_FIELD((pixel) * 4, shift)

void func_0028ED60(void) {
    s32 slot;

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8023DF48);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A4000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);

    for (slot = 0; slot < 10; slot++) {
        GridArea *area;
        u8 *state;
        s32 left, top, right, bottom;
        s32 s, t;
        s32 origin_x;
        s32 edge_x, edge_y;
        s32 column;
        u32 intensity;

        area = (GridArea *)g_cutscene_panel_position_state->subjects[90 + slot];
        if (!area) {
            break;
        }
        if (slot == 1) {
            func_0028C2A0(1);
        }
        {
            CombatDrawCommand *shade = g_display_list_cursor++;
            CombatDrawCommand *sync;

            shade->first = 0xFA000000;
            intensity = area->intensity;
            sync = g_display_list_cursor++;
            sync->first = 0xE7000000;
            sync->second = 0;
            shade->second = (intensity << 24) | (intensity << 16) | (intensity << 8) | 255;
        }

        /* KMC uses these block boundaries when allocating the four screen edges
         * and scheduling the image load against the signed texture remainders. */
        do {
            column = area->left;
            state = (u8 *)g_cutscene_panel_position_state;
            origin_x = state[0x244];
            left = D_8023DE40 + (column - origin_x) * 60 - 12;
            top = D_8023DE44 + (area->top - state[0x245]) * 72 - 10;
            edge_x = D_8023DE40;
            edge_x += (area->right - (s16)(origin_x - 1)) * 60;
            right = edge_x + 12;
            edge_y = D_8023DE44;
            edge_y += (area->bottom - (s16)(state[0x245] - 1)) * 72;
            bottom = edge_y + 10;
        } while (0);

        do {
            if (left > 640) goto draw_markers;
            if (top > 480) goto draw_markers;
            if (right < -16) goto draw_markers;
            if (bottom < -16) goto draw_markers;
        } while (0);

        do {
wrap_left:
            if (left <= -64) {
                left += 64;
                goto wrap_left;
            }
        } while (0);
wrap_top:
        if (top <= -64) {
            top += 64;
            goto wrap_top;
        }
        CAP_EDGE(right, 640);
        CAP_EDGE(bottom, 480);

        do {
            s = area->left * 60 - 12;
            t = area->top * 72 - 10;
            s %= 64;
            t %= 64;
            func_00290A78(area->image);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE4000000 | RECT_FIELD(right, 12) | RECT_FIELD(bottom, 0),
                             RECT_FIELD(left, 12) | RECT_FIELD(top, 0));
            COMBAT_DRAW_PAIR(0xE1000000,
                             COMBAT_DRAW_FIELD(s * 16 - CUTSCENE_RECT_ORIGIN(left * 4, (s16)(left * 4), 512), 16, 16) |
                             COMBAT_DRAW_FIELD(t * 16 - CUTSCENE_RECT_ORIGIN(top * 4, top * 4, 512), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x02000200);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        } while (0);

draw_markers:
        func_0028E13C(slot);
    }
}

#define PIPE_SYNC() PAIR(0xE7000000, 0)
#define LOAD_PALETTE(address) { \
    PAIR(0xFD100000, (u32)(address)); \
    PAIR(0xE8000000, 0); \
    PAIR(palette_tile, 0x07000000); \
    PAIR(0xE6000000, 0); \
    PAIR(0xF0000000, 0x0703C000); \
    PIPE_SYNC(); \
}
/* The CI4 load count and the DXT fraction occupy separate 12-bit fields. */
#define LOAD_BLOCK(count, width) { \
    CombatDrawCommand *packet = g_display_list_cursor++; \
    s32 last_texel, numerator; \
    u32 fields; \
    packet->first = 0xF3000000; \
    numerator = (width) / 16 > 0 ? (width) / 16 + 2047 : 2048; \
    last_texel = (count); \
    fields = 0x07000000 | COMBAT_DRAW_FIELD(last_texel < 2047 ? last_texel : 2047, 12, 12); \
    if ((width) / 16 > 0) { \
        packet->second = fields | COMBAT_DRAW_FIELD(numerator / ((width) / 16), 0, 12); \
    } else { \
        packet->second = fields | COMBAT_DRAW_FIELD(numerator, 0, 12); \
    } \
}
#define SET_LINE(w) (0xF5400000 | COMBAT_DRAW_FIELD((((w) >> 1) + 7) >> 3, 9, 9))
#define STRIP_SIZE(w) (COMBAT_DRAW_FIELD(((w) - 1) * 4, 12, 12) | 28)
#define TOP_LEFT(x, y) (COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(x)), 12, 12) | \
                        COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(y)), 0, 12))
#define DRAW_STRIP(left, top, right, bottom_field, texture_s, origin_t) { \
    PIPE_SYNC(); \
    PAIR((CUTSCENE_RECT_FIELD((right) * 4, 12) | 0xE4000000) | (bottom_field), TOP_LEFT(left, top)); \
    PAIR(0xE1000000, COMBAT_DRAW_FIELD(((texture_s) << 5) - PANEL_CLIP(left, PANEL_QUARTER(left), 512), 16, 16) | \
                     COMBAT_DRAW_FIELD(-(origin_t), 0, 16)); \
    PAIR(0xF1000000, 0x02000200); \
    PIPE_SYNC(); \
}

void func_0028F18C(void) {
    u32 render_opcode, render_mode, palette_tile;
    PanelPositionState *state = g_cutscene_panel_position_state;
    TitleImageHeader *image = (TitleImageHeader *)state->subjects[131];
    PanelPositionState *position;
    s32 cell_x, world_x, world_y, scroll_x;
    u32 columns, height, groups;
    u8 *palette, *base, *pixels;
    u32 row_bytes;
    s32 width, x, y;
    s16 frame;
    s32 texture_s;
    u16 strip_y;

    if (((u8 *)state)[0x23B] == 1) {
        return;
    }
    render_opcode = 0xE200001C;
    render_mode = 0x00504240;
    palette_tile = 0xF5000100;

    PAIR(0xDE000000, (u32)D_8023DF48);
    PAIR(render_opcode, render_mode);
    PIPE_SYNC();

    columns = image->width;
    height = image->height;
    groups = (columns + 15U) >> 4;
    row_bytes = groups * 8;
    width = groups << 4;
    base = (u8 *)state->subjects[131];
    PAIR(0xFA000000, 0xFFFFFFFF);
    PIPE_SYNC();
    palette = base + (row_bytes * height + 8);
    pixels = base + sizeof(TitleImageHeader);
    LOAD_PALETTE(palette);

    PAIR(0xFD500000, (u32)pixels);
    PAIR(0xF5500000, 0x07000000);
    PAIR(0xE6000000, 0);
    LOAD_BLOCK((s32)(groups * 32) - 1, width);
    PIPE_SYNC();
    PAIR(SET_LINE(width), 0);
    PAIR(0xF2000000, STRIP_SIZE(width));

    position = g_cutscene_panel_position_state;
    world_x = *(s32 *)((u8 *)position + 0x1B8);
    cell_x = ((u8 *)position)[0x244];
    world_y = *(s32 *)((u8 *)position + 0x1E0);
    scroll_x = D_8023DE40;
    x = world_x - cell_x * 60 + scroll_x - 52;
    y = world_y - ((u8 *)position)[0x245] * 72 + D_8023DE44 - 54;
    frame = ((u8 *)position)[0x239] >> 2;
    /* Both strips use the low halfword of Y for the texture-origin test. */
    strip_y = (u16)y;
    texture_s = frame * 16;
    DRAW_STRIP(x, y, x + 32, CUTSCENE_RECT_FIELD((y + 16) * 4, 0), frame * 16,
               CUTSCENE_RECT_ORIGIN(strip_y * 4, (s16)strip_y, 512));

    PAIR(0xFD500000, (u32)(pixels + 8 * row_bytes));
    PAIR(0xF5500000, 0x07000000);
    PAIR(0xE6000000, 0);
    LOAD_BLOCK(width * 2 - 1, width);
    PIPE_SYNC();
    PAIR(SET_LINE(width), 0);
    PAIR(0xF2000000, STRIP_SIZE(width));
    DRAW_STRIP(x, strip_y + 16, x + 32, COMBAT_DRAW_FIELD(PANEL_POSITIVE(PANEL_QUARTER(strip_y + 32)), 0, 12),
               texture_s, PANEL_CLIP(strip_y + 16, ((s16)strip_y + 16) * 4, 512));
    PIPE_SYNC();
}

#define STATE g_cutscene_panel_position_state

static inline u16 subject_key(PanelSubject *subject, s32 index) {
    return ((u16 *)(subject->pad00 + 0x14))[index];
}

void func_0028F918(u8 mode) {
    s32 slot, entry;
    if (mode == 1) {
        PanelSubject *focus;
        ((u8 *)STATE)[0x238] = 0;
        focus = STATE->subjects[STATE->field23D];
        for (slot = 0; slot < 50; slot++) {
            PanelSubject *subject = STATE->subjects[slot];
            if (!subject) continue;
            focus->pad00[1] = 255;
            for (entry = 0; entry < focus->pad00[7]; entry++) {
                u16 key = subject_key(focus, entry);
                if (key & 0xF000) {
                    if (subject->pad00[0] == ((key >> 12) & 7)) {
                        subject->pad00[1] = 150;
                        break;
                    }
                } else if ((u16)subject->field2C == key) {
                    subject->pad00[1] = 150;
                    break;
                }
            }
            if (entry < focus->pad00[7]) continue;
            if (subject != focus) subject->pad00[1] = 60;
        }
        for (slot = 0; slot < 40; slot++) {
            u8 *path = (u8 *)STATE->subjects[50 + slot];
            if (!path) continue;
            for (entry = 0; entry < focus->pad00[7]; entry++) {
                if (slot == focus->pad00[8 + entry]) {
                    path[0x80] = 255;
                    break;
                }
            }
            if (entry >= focus->pad00[7]) path[0x80] = 0;
        }
        for (slot = 0; slot < 10; slot++) {
            u8 *area = (u8 *)STATE->subjects[90 + slot];
            u8 *markers = (u8 *)STATE->subjects[100 + slot];
            if (!area) break;
            if (focus->pad00[0] == area[8] && focus->pad00[0] != 0) {
                area[9] = 255;
                if (markers) markers[0x64] = 255;
            } else {
                for (entry = 0; entry < focus->pad00[7]; entry++) {
                    u16 key = subject_key(focus, entry);
                    if ((key & 0xF000) && area[8] == ((key >> 12) & 7)) {
                        area[9] = 255;
                        if (markers) markers[0x64] = 255;
                        break;
                    }
                }
                if (entry >= focus->pad00[7]) {
                    area[9] = 60;
                    if (markers) markers[0x64] = 60;
                }
            }
        }
    } else if (!mode) {
        ((u8 *)STATE)[0x238] = 0;
        for (slot = 0; slot < 50; slot++) {
            PanelSubject *subject = STATE->subjects[slot];
            if (subject) subject->pad00[1] = 255;
        }
        for (slot = 0; slot < 40; slot++) {
            u8 *path = (u8 *)STATE->subjects[50 + slot];
            if (path) path[0x80] = 255;
        }
        for (slot = 0; slot < 10; slot++) {
            u8 *area = (u8 *)STATE->subjects[90 + slot];
            u8 *markers;
            if (!area) break;
            area[9] = 255;
            markers = (u8 *)STATE->subjects[100 + slot];
            if (markers) markers[0x64] = 255;
        }
    } else {
        ((u8 *)STATE)[0x238] = 1;
        for (slot = 0; slot < 50; slot++) {
            PanelSubject *subject = STATE->subjects[slot];
            if (subject) subject->pad00[1] = 60;
        }
        for (slot = 0; slot < 40; slot++) {
            u8 *path = (u8 *)STATE->subjects[50 + slot];
            if (path) path[0x80] = 0;
        }
        for (slot = 0; slot < 10; slot++) {
            u8 *area = (u8 *)STATE->subjects[90 + slot];
            u8 *markers;
            if (!area) break;
            area[9] = 60;
            markers = (u8 *)STATE->subjects[100 + slot];
            if (markers) markers[0x64] = 60;
        }
    }
}

static inline s32 position_word(PanelPositionState *state, s32 offset) {
    return *(s32 *)((u8 *)state + offset);
}

static s32 func_0028FCE8(s32 test_only) {
    s32 x = position_word(g_cutscene_panel_position_state, 0x230) - 52;
    s32 y = position_word(g_cutscene_panel_position_state, 0x234) - 54;
    s32 slot;

    for (slot = 0; slot < 50; slot++) {
        PanelPositionState *state = g_cutscene_panel_position_state;
        PanelSubject *subject = state->subjects[slot];
        s32 left, top;

        if (subject == 0) {
            continue;
        }
        left = subject->pad00[4] * 60;
        top = subject->pad00[5] * 72;
        if (x < left || left + 60 < x) {
            continue;
        }
        if (y < top || top + 72 < y) {
            continue;
        }
        if (test_only == 1) {
            return 1;
        }
        if (state->field23C != 1) {
            PanelPositionState *cursor;
            state->field23E = slot;
            cursor = g_cutscene_panel_position_state;
            left = subject->pad00[4] - ((u8 *)cursor)[0x244];
            top = subject->pad00[5] - ((u8 *)cursor)[0x245];
            /* After the hit, the saved slot index is free to hold the quadrant. */
            slot = 0;
            if ((left == 4) | (top == 2)) {
                x = position_word(cursor, 0x1C4) - position_word(cursor, 0x1B8);
                y = position_word(cursor, 0x1EC) - position_word(cursor, 0x1E0);
                if (left < 4) {
                    x = 0;
                }
                if (left > 4) {
                    x = 1;
                }
                if (top < 2) {
                    y = 0;
                }
                if (top > 2) {
                    y = 1;
                }
                if (y > 0) {
                    slot = 2;
                }
                slot += x > 0;
            } else {
                if (top > 2) {
                    slot = 2;
                }
                slot += left > 4;
            }
            g_cutscene_panel_position_state->position = slot;
        }
        return 1;
    }
    return 0;
}

inline void func_0028FE78(u8 dir) {
    switch (dir) {
        case 4:
            if (D_8023DE40 >= 0x35) {
                ((u8 *)g_cutscene_panel_position_state)[0x244]--;
                D_8023DE40 -= 60;
            }
            break;
        case 5:
            if (D_8023DE40 < 0x35) {
                ((u8 *)g_cutscene_panel_position_state)[0x244]++;
                D_8023DE40 += 60;
            }
            break;
        case 6:
            if (D_8023DE44 >= 0x37) {
                ((u8 *)g_cutscene_panel_position_state)[0x245]--;
                D_8023DE44 -= 72;
            }
            break;
        case 7:
            if (D_8023DE44 < 0x37) {
                ((u8 *)g_cutscene_panel_position_state)[0x245]++;
                D_8023DE44 += 72;
            }
            break;
    }
}

void func_0028FFB8(void) {
    u8 f = ((u8 *)g_cutscene_panel_position_state)[0x23A];
    s32 sy = ((u8 *)g_cutscene_panel_position_state)[0x245];
    u32 sx = ((u8 *)g_cutscene_panel_position_state)[0x244];
    s16 y = (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x234))) - 0x36;
    s16 x = (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x230))) - 0x34;
    s16 top = (sy + 1) * 72;
    s16 right = (sx + 8) * 60;
    s16 bot = (sy + 4) * 72;
    s16 left = (sx + 1) * 60;
    if (x < (s16)left && !(f & 2)) {
        if (((u8 *)g_cutscene_panel_position_state)[0x240] < sx) {
            f |= 1;
        }
    } else if ((s16)right < x && !(f & 1)) {
        if (((u8 *)g_cutscene_panel_position_state)[0x244] <= ((u8 *)g_cutscene_panel_position_state)[0x242]) {
            f |= 2;
        }
    }
    if ((s16)top > y && !(f & 8)) {
        if (((u8 *)g_cutscene_panel_position_state)[0x245] > ((u8 *)g_cutscene_panel_position_state)[0x241]) {
            f |= 4;
        }
    } else if ((s16)bot < y && !(f & 4)) {
        if (((u8 *)g_cutscene_panel_position_state)[0x245] <= ((u8 *)g_cutscene_panel_position_state)[0x243]) {
            f |= 8;
        }
    }
    if (f & 1) {
        if (D_8023DE40 >= 0x71) {
            func_0028FE78(4);
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8))) < 0) {
                f &= 0xE;
            }
        } else if (D_8023DE40 < 0x35) {
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8))) < 0) {
                f &= 0xE;
            }
        }
        if (f & 1) {
            D_8023DE40 += (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8)));
        }
    }
    if (f & 2) {
        if (D_8023DE40 < -7) {
            func_0028FE78(5);
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8))) > 0) {
                f &= 0xD;
            }
        } else if (D_8023DE40 >= 0x35) {
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8))) > 0) {
                f &= 0xD;
            }
        }
        if (f & 2) {
            D_8023DE40 += (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1BC))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1B8)));
        }
    }
    if (f & 4) {
        if (D_8023DE44 >= 0x7F) {
            func_0028FE78(6);
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0))) < 0) {
                f &= 0xB;
            }
        } else if (D_8023DE44 < 0x37) {
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0))) < 0) {
                f &= 0xB;
            }
        }
        if (f & 4) {
            D_8023DE44 += (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0)));
        }
    }
    if (f & 8) {
        if (D_8023DE44 < -0x11) {
            func_0028FE78(7);
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0))) > 0) {
                f &= 7;
            }
        } else if (D_8023DE44 >= 0x37) {
            if ((*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0))) > 0) {
                f &= 7;
            }
        }
        if (f & 8) {
            D_8023DE44 += (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E4))) - (*(s32 *)((u8 *)(g_cutscene_panel_position_state) + (0x1E0)));
        }
    }
    ((u8 *)g_cutscene_panel_position_state)[0x23A] = f;
    if (f) {
        func_0028DC98(((u8 *)g_cutscene_panel_position_state)[0x244], ((u8 *)g_cutscene_panel_position_state)[0x245]);
    }
}

#define BYTE_AT(off) (((u8 *)STATE)[off])
#define WORD_AT(off) (*(s32 *)((u8 *)STATE + (off)))

void func_00290410(void) {
    s8 *stick = (s8 *)D_800C47F0[0];
    float x = 0.0f, y = 0.0f;
    s32 digital_move = 0;
    u8 sample_index;
    u16 *buttons;
    PanelPositionState *history;

    if (!STATE) {
        return;
    }
    BYTE_AT(0x239)++;
    if ((BYTE_AT(0x239) >> 2) >= 4) {
        BYTE_AT(0x239) = 0;
    }
    if (BYTE_AT(0x23B) == 1) {
        return;
    }

    buttons = &D_800E79B0;
    if (*buttons & 0x800) {
        WORD_AT(0x234) -= 15;
        digital_move = 1;
    }
    if (*buttons & 0x400) {
        WORD_AT(0x234) += 15;
        digital_move = 1;
    }
    if (*buttons & 0x100) {
        WORD_AT(0x230) += 15;
        digital_move = 1;
    }
    if (*buttons & 0x200) {
        WORD_AT(0x230) -= 15;
        digital_move = 1;
    }
    if ((stick != 0) & (digital_move != 1)) {
        if ((u8)(stick[2] + 4) >= 9) {
            x = stick[2] / 3.0f;
        }
        if ((u8)(stick[3] + 4) >= 9) {
            y = stick[3] / 3.0f;
        }
        if (x > 0) {
            WORD_AT(0x230) += (s16)x;
        }
        if (x < 0) {
            WORD_AT(0x230) += (s16)x;
        }
        if (y < 0) {
            WORD_AT(0x234) -= (s16)y;
        }
        if (y > 0) {
            WORD_AT(0x234) -= (s16)y;
        }
    }
    if (WORD_AT(0x230) <= BYTE_AT(0x240) * 60 + 52) {
        WORD_AT(0x230) = BYTE_AT(0x240) * 60 + 52;
    } else if (WORD_AT(0x230) > (BYTE_AT(0x242) + 1) * 60 + 52) {
        WORD_AT(0x230) = (BYTE_AT(0x242) + 1) * 60 + 52;
    }
    if (WORD_AT(0x234) <= BYTE_AT(0x241) * 72 + 54) {
        WORD_AT(0x234) = BYTE_AT(0x241) * 72 + 54;
    } else if (WORD_AT(0x234) > (BYTE_AT(0x243) + 1) * 72 + 54) {
        WORD_AT(0x234) = (BYTE_AT(0x243) + 1) * 72 + 54;
    }

    sample_index = 7;
    history = STATE;
    do {
        u8 *sample = (u8 *)history + sample_index * 4;
        *(s32 *)(sample + 0x1B4) = *(s32 *)(sample + 0x1B0);
        *(s32 *)(sample + 0x1DC) = *(s32 *)(sample + 0x1D8);
        sample_index--;
    } while (sample_index != 0);

    WORD_AT(0x1B8) = WORD_AT(0x230);
    WORD_AT(0x1E0) = WORD_AT(0x234);
    if (((digital_move != 1) & (x == 0.0f)) && y == 0.0f) {
        if ((u8)func_0028FCE8(0) && STATE->field23C != 2) {
            STATE->field23C = 1;
        }
    } else {
        STATE->field23C = 0;
    }
    func_0028FFB8();
}

void func_002907E8(int value)
{
    void *state = *(void **)0x8023DE30;

    *(signed char *)((unsigned char *)state + 0x23B) = value;
}

int func_002907F8(void) {
    return (*(unsigned char *)((signed char *)(*(void **)0x8023DE30) + (0x23C))) != 1;
}

void func_00290810(int value)
{
    void *state = *(void **)0x8023DE30;

    *(signed char *)((unsigned char *)state + 0x23C) = value;
}

/* Check HP and status bit 2 for the first matching class. */
s32 func_00290820(u8 class_id) {
    u8 character_index;
    for (character_index = 0; character_index < 100; character_index++) {
        if (D_8016FF5C(D_80193BC0_copy[character_index].c.cls, class_id)) {
            if (D_80193BC0_copy[character_index].c.status & 4) {
                return 1;
            }
            return D_80193BC0_copy[character_index].c.hp == 0;
        }
    }
    return 0;
}

void func_002908CC(struct TitleImageHeader *image) {
    u8 *img = (u8 *)image;
    u16 w = (*(u16 *)((u8 *)(img) + (4)));
    s32 row;
    s32 h;
    if (img[3] == 3) {
        row = ((u32)(w + 3) >> 2) << 4;
    } else if (img[3] == 2) {
        row = ((u32)(w + 3) >> 2) << 3;
    } else if (img[3] == 1) {
        row = ((u32)(w + 7) >> 3) << 3;
    } else {
        row = ((u32)(w + 15) >> 4) << 3;
    }
    h = (*(u16 *)((u8 *)(img) + (6)));
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)(D_8023DF48); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xFA) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (0)))); _g->second = (((unsigned int)(((unsigned int)(255) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(255) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(255) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(255) & ((0x01 << (8)) - 1)) << (0)))); };
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(img + (row * h + 8)); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(256) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((255)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xD7) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (11))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((1)) & ((0x01 << (7)) - 1)) << (1)))); _g->second = (((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (0)))); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    D_8022B980(img, 0, 0);
}

static void func_00290A78(u8 slot) {
    TitleImageHeader *image = *(TitleImageHeader **)(0x214 + ((u32)g_cutscene_panel_position_state + ((u32)slot << 2)));
    u32 palette_offset = (((image->width + 15U) >> 4) << 3) * image->height;
    u8 *pixels = image->pixels;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (palette_offset + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)pixels);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07014050);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x070FF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400400, 0x00014050);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0007C07C);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00290C50(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    D_8022A980 = 0x80;
    if (D_8023DE38 == ((void *)0)) {
        D_8023DE38 = func_00001330(0xE);
    }
    D_8023DE38->start_top = a;
    D_8023DE38->start_bottom = b;
    D_8023DE38->end_top = c;
    D_8023DE38->end_bottom = d;
    D_8023DE38->step = 0;
    D_8023DE38->duration = e;
    D_8023DE38->field0C = f;
}

void func_00290CF8(void) {
    PanelBoundsTransition *p = D_8023DE38;
    if (p != ((void *)0)) {
        if (p->step == p->duration) {
            if (p->field0C == 0) {
                func_000016C4(p);
                D_8023DE38 = ((void *)0);
            }
        } else {
            p->step++;
        }
    }
}

#define DRAW_FLAT_BAND(left, top, right, bottom) { \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
    COMBAT_DRAW_PAIR(0xE4000000 | COMBAT_DRAW_FIELD(right * 4, 12, 12) | \
                     COMBAT_DRAW_FIELD(bottom * 4, 0, 12), \
                     COMBAT_DRAW_FIELD(left * 4, 12, 12) | COMBAT_DRAW_FIELD(top * 4, 0, 12)); \
    COMBAT_DRAW_PAIR(0xE1000000, 0); \
    COMBAT_DRAW_PAIR(0xF1000000, 0); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

void func_00290D50(void) {
    s32 top;
    s32 bottom;

    if (D_8023DE38 == 0) {
        return;
    }
    top = func_00283D94(D_8023DE38->end_top, D_8023DE38->start_top,
                        D_8023DE38->step, D_8023DE38->duration);
    bottom = func_00283D94(D_8023DE38->end_bottom, D_8023DE38->start_bottom,
                           D_8023DE38->step, D_8023DE38->duration);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8023DFB8);
    if (func_00042c30() == 0) {
        DRAW_FLAT_BAND(0, 0, 319, top);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        DRAW_FLAT_BAND(0, bottom, 320, 240);
    } else {
        func_00290A78(0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        PANEL_RECT(0, 0, 640, top, 0, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        PANEL_RECT(0, bottom, 640, 480, 0, 0);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8023E008);
}

s32 func_002910DC(void) {
    PanelBoundsTransition *p = D_8023DE38;
    s32 r = 0;
    if (p != ((void *)0)) {
        r = p->step != p->duration;
    }
    return r;
}

void func_00291104(void) {
    func_000016C4(D_8023DE38);
    D_8023DE38 = ((void *)0);
}
