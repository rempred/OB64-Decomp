#include "game/boot_command_stream.h"
#include "game/chapter_card.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panel_resource.h"
#include "game/cutscene_panels.h"
#include "game/cutscene_sprite_rect.h"
#include "game/cutscene_sprite_subject.h"
#include "game/scenario_panel_rect.h"

typedef struct {
    u8 pad00[0xC8];
    u8 *image;
    u8 *palette;
} PanelTextures;

u8 *D_80227A18(s32 id, s32 n);
u8 func_00042c30(void);
void func_0028BFE8(void);

u8 *cutscene_panel_load_resource(u8 **payload_end) {
    u8 *resource = D_80227A18(0x18855FE, 8);
    TitleImageHeader *image = (TitleImageHeader *)resource;
    *payload_end = image->pixels + (u32)func_0028ac88(image->field03, image->width) * image->height;
    return resource;
}

#define PIPE_SYNC() COMBAT_DRAW_PAIR(0xE7000000, 0)
#define LOAD_PALETTE(address) { \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(address)); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000); \
    PIPE_SYNC(); \
}
#define IMAGE_WIDTH(img) func_0028acdc((img)->field03, (img)->width)
#define WIDTH_WORDS(img) (IMAGE_WIDTH(img) / 16U)
#define STRIP_LAST_TEXEL(img) (((IMAGE_WIDTH(img) * 8) >> 2) - 1)

void func_00291194(u8 mode, Panel *panel) {
    s32 id = mode;
    PanelParameters *params;
    TitleImageHeader *image;
    u8 *pixels;
    u8 *palette = 0;
    s32 x, y;
    s32 line, bytes;

    PIPE_SYNC();
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    params = g_cutscene_panel_params;
    if ((u32)id >= 3) {
        image = params->field0C;
        bytes = func_0028ac88(image->field03, image->width);
        line = (id - 3) * 8;
        pixels = image->pixels;
        pixels += bytes * line;
        palette = (u8 *)g_cutscene_panel_params->field0C +
                  (func_0028ac88(image->field03, image->width) * image->height + 8);
    } else {
        image = params->field08;
        bytes = func_0028ac88(image->field03, image->width);
        line = id * 8;
        pixels = image->pixels;
        pixels += bytes * line;
    }

    if (mode == 4) {
        x = panel->field2C + 50;
    } else {
        x = panel->field2C + 6;
    }
    if (mode != 1) {
        y = panel->field30 - 3;
    } else {
        y = panel->field30 - 5;
    }

    PIPE_SYNC();
    COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
    PIPE_SYNC();
    PIPE_SYNC();
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    if (mode >= 3) {
        LOAD_PALETTE(palette);
    } else {
        LOAD_PALETTE(g_cutscene_panel_params->field04);
    }

    COMBAT_DRAW_PAIR(0xFD500000, (u32)pixels);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    {
        CombatDrawCommand *command = g_display_list_cursor++;
        u32 numerator;
        u32 tile_bits;
        u32 load_word;

        command->first = 0xF3000000;
        numerator = WIDTH_WORDS(image) ? WIDTH_WORDS(image) + 2047 : 2048;
        tile_bits = STRIP_LAST_TEXEL(image) < 2047
            ? 0x07000000 | COMBAT_DRAW_FIELD(STRIP_LAST_TEXEL(image), 12, 12)
            : 0x077FF000;
        if (WIDTH_WORDS(image)) {
            load_word = tile_bits | COMBAT_DRAW_FIELD(numerator / WIDTH_WORDS(image), 0, 12);
        } else {
            load_word = tile_bits | COMBAT_DRAW_FIELD(numerator, 0, 12);
        }
        command->second = load_word;
    }
    PIPE_SYNC();
    COMBAT_DRAW_PAIR(0xF5400000 | COMBAT_DRAW_FIELD(((IMAGE_WIDTH(image) >> 1) + 7) >> 3, 9, 9), 0);
    COMBAT_DRAW_PAIR(0xF2000000, COMBAT_DRAW_FIELD((IMAGE_WIDTH(image) - 1) * 4, 12, 12) | 28);
    PANEL_RECT(x, y, x + IMAGE_WIDTH(image), y + 8, 0, 0);
    PIPE_SYNC();
}

void func_00291854(Panel *panel) {
    PanelContent *content = panel->content;
    if (panel->field18 != 0) {
        u8 last_row = content->field5F5 - 1;
        s32 x = panel->field34 - 4;
        s32 top = panel->field30 + 4;
        s32 bottom = panel->field38 - 12;
        u8 visible_rows = content->field5F4;
        u8 first_row = content->field5F1;
        if (visible_rows < last_row) {
            CombatDrawCommand *command = g_display_list_cursor++;
            command->first = 0xFA000000;
            command->second = (u8)panel->field18 | 0xFFFFFF00;
            func_000535d0(panel, first_row, visible_rows, last_row, x, top, bottom);
        }
    }
}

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
#define EMIT COMBAT_DRAW_PAIR
#define SCALED(pixel) ((s32)((u32)(pixel) << coord_shift))
#define NONNEGATIVE(value) ((value) > 0 ? (value) : 0)
#define NONPOSITIVE(value) ((value) < 0 ? (value) : 0)
#define CLIPPED(pixel) ((u32)NONNEGATIVE((s16)SCALED(pixel)) & 0xFFF)
#define DELTA (1 << step_shift)
/* Clipping advances the texture origin in units of 1/32 texel. */
#define ADJUST(pixel) (((s16)SCALED(pixel) * (s16)DELTA) >> 7)
#define CORRECTION(pixel) ((s16)DELTA < 0 ? NONNEGATIVE(ADJUST(pixel)) : NONPOSITIVE(ADJUST(pixel)))
#define LOAD_STRIP(pixels, width, height, flags, count) { \
    EMIT(0xFD500000, (u32)(pixels)); \
    EMIT(0xF5500000, 0x07000000 | (flags)); \
    EMIT(0xE6000000, 0); \
    LOAD_BLOCK(count, (width)); \
    PIPE_SYNC(); \
    EMIT(0xF5400000 | COMBAT_DRAW_FIELD((((width) >> 1) + 7) >> 3, 9, 9), (flags)); \
    EMIT(0xF2000000, COMBAT_DRAW_FIELD(((width) - 1) * 4, 12, 12) | COMBAT_DRAW_FIELD(((height) - 1) * 4, 0, 12)); \
}
/* The texture S test uses a signed halfword. The T test uses the full shifted coordinate. */
#define DRAW_RECT(left, top, right, bottom, texture_s) { \
    PIPE_SYNC(); \
    EMIT(0xE4000000 | (CLIPPED(right) << 12) | CLIPPED(bottom), \
         (CLIPPED(left) << 12) | CLIPPED(top)); \
    EMIT(0xE1000000, \
         ((u32)((texture_s) - ((s16)SCALED(left) < 0 ? CORRECTION(left) : 0)) << 16) | \
         (u16)(-(SCALED(top) < 0 ? CORRECTION(top) : 0))); \
    EMIT(0xF1000000, ((u32)(u16)DELTA << 16) | (u16)DELTA); \
    PIPE_SYNC(); \
}
/* Each image has a body followed by an eight-row strip. */
#define BODY_HEIGHT(image) ((s32)(image)->height - 8)
#define BLOCK_COUNT(width, height) ((((s32)(width) * (height) + 3) >> 2) - 1)
#define DRAW_IMAGE(entry, x0, x1, flags) { \
    u8 *palette; \
    image = boot_command_stream_dispatch(0x02093576, 0, -3, entry); \
    width = func_0028acdc(image->field03, image->width); \
    row_bytes = func_0028ac88(image->field03, image->width); \
    pixels = image->pixels; \
    height = image->height; \
    palette = (u8 *)image + (row_bytes * (s32)(u16)height + 8); \
    LOAD_PALETTE(palette); \
    LOAD_STRIP(pixels, width, BODY_HEIGHT(image), flags, BLOCK_COUNT(width, BODY_HEIGHT(image))); \
    DRAW_RECT(x0, top, x1, bottom - 8u, 0); \
    LOAD_STRIP(pixels + row_bytes * BODY_HEIGHT(image), width, 8, flags, width * 2 - 1); \
    DRAW_RECT(x0, bottom - 8u, x1, bottom, 0); \
}

void func_002918F4(u8 unused, s32 left, s32 top, s32 right, s32 bottom) {
    u8 *pixels;
    TitleImageHeader *image;
    u8 mode = func_00042c30();
    s16 coord_shift;
    s16 step_shift;
    s16 width, row_bytes;
    u16 height;

    func_0028BFE8();
    coord_shift = 2;
    if (mode == 1) {
        coord_shift = 3;
        step_shift = 9;
    } else {
        step_shift = 10;
    }
    EMIT(0xFA000000, 0xFFFFFFFF);
    PIPE_SYNC();

    DRAW_IMAGE(1, left + 8u, right - 8u, 0x40);
    DRAW_IMAGE(0, left, left + 8u, 0);
    DRAW_IMAGE(2, right - 8u, right, 0);
    PIPE_SYNC();
}

void func_00293208(Panel *panel) {
    s16 coord_shift;
    s32 step_shift;

    u8 mode = func_00042c30();
    coord_shift = 2;
    if (mode == 1) {
        coord_shift = 3;
        step_shift = 9;
    } else {
        step_shift = 10;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    CUTSCENE_LOAD_40X48(g_cutscene_panel_params->field00, g_cutscene_panel_params->field10);
    CUTSCENE_SCALED_RECT((panel->field34 - 48) << coord_shift, (panel->field30 + 5) << coord_shift,
                         (panel->field34 - 8) << coord_shift, (panel->field30 + 53) << coord_shift,
                         1 << step_shift);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_002935F8(s16 x, s16 y, u8 alpha) {
    PanelSpriteSubject *subject = (PanelSpriteSubject *)g_cutscene_panel_position_state->subjects[g_cutscene_panel_position_state->field23D];
    s16 coord_shift;
    s32 step_shift;

    func_0028BFE8();
    if (func_00042c30() == 1) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFA000000, 0xC8C8C800 | alpha);
        COMBAT_DRAW_PAIR(0xFC11FE23, 0xFFFFF3F9);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        coord_shift = 3;
        step_shift = 9;
    } else {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        coord_shift = 2;
        step_shift = 10;
    }
    {
        CUTSCENE_LOAD_40X48(subject->pixels, subject->sprite);
    }
    CUTSCENE_SCALED_RECT(x << coord_shift, y << coord_shift, (x + 40) << coord_shift,
                         (y + 48) << coord_shift, 1 << step_shift);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

#define TEXTURES ((PanelTextures *)g_panel_list)
#define LOAD_TILE(address, flags) { \
    EMIT(0xFD500000, (u32)(address)); \
    EMIT(0xF5500000, 0x07000000 | (flags)); \
    EMIT(0xE6000000, 0); \
    EMIT(0xF3000000, 0x0701F800); \
    PIPE_SYNC(); \
    EMIT(0xF5400200, (flags)); \
    EMIT(0xF2000000, 0x0003C01C); \
}

void func_00293ABC(s32 left, s32 top, s32 right, s32 bottom) {
    u8 *image = TEXTURES->image + 0x900;
    u8 *palette = TEXTURES->palette + 0x40;
    s32 coord_shift = 2;
    s32 step_shift = 10;

    EMIT(0xE3000C00, 0);
    PIPE_SYNC();
    LOAD_PALETTE(palette);
    LOAD_TILE(image, 0x8C240);
    DRAW_RECT(left - 4u, top - 4u, right, top + 4u, 256);
    DRAW_RECT(left - 4u, top - 4u, left + 4u, bottom, 256);
    LOAD_TILE(image + 0x40, 0x8C040);
    DRAW_RECT(right - 4u, top - 4u, right + 4u, bottom, 256);
    LOAD_TILE(image + 0xC0, 0xC240);
    DRAW_RECT(left - 4u, bottom - 4u, right, bottom + 4u, 256);
    LOAD_TILE(image + 0x80, 0xC040);
    DRAW_RECT(right - 4u, bottom - 4u, right + 4u, bottom + 4u, 256);
    PIPE_SYNC();
}
