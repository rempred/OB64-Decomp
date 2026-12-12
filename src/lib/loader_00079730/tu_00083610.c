#include "game/character_record.h"
#include "game/cold_boot_loader_79730.h"
#include "game/combat_draw_commands.h"
#include "game/member_sprite_count.h"
#include "game/scenario_formation_display.h"

typedef struct {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 s;
    s16 t;
} Spr836;

typedef struct {
    FormationDisplayState display;
    void *image_30;
} FormationBuffers;

extern Spr836 D_801A7900[];

static u16 D_801A79D8[] = {
    0x0000, 0x0001, 0x5209, 0x6452, 0xFFC5, 0xFFFF, 0x0000, 0x0000
};

static CombatDrawCommand D_801A79E8[] = {
    { 0xE7000000, 0x00000000 },
    { 0xE7000000, 0x00000000 },
    { 0xE3000A01, 0x00000000 },
    { 0xE7000000, 0x00000000 },
    { 0xD9C0F9FA, 0x00000000 },
    { 0xD9FFFFFF, 0x00200004 },
    { 0xFC119623, 0xFF2FFFFF },
    { 0xE200001C, 0x0F0A7008 },
    { 0xFCFFFFFF, 0xFFFCF279 },
    { 0xE3000F00, 0x00000000 },
    { 0xE3000C00, 0x00000000 },
    { 0xE3001201, 0x00000000 },
    { 0xE3001001, 0x00008000 },
    { 0xE7000000, 0x00000000 },
    { 0xDF000000, 0x00000000 },
};

static s8 D_801A7A60[][2] = {
    { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 },
    { 4, 5 }, { 1, 5 }, { 1, 4 }, { 1, 4 }, { 1, 3 }, { 1, 4 }, { 1, 4 }, { 1, 4 },
    { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 5 }, { 1, 4 }, { 1, 5 }, { 1, 5 }, { 1, 4 },
    { 1, 5 }, { 1, 4 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
    { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 6 }, { 2, 8 }, { 2, 6 }, { 2, 6 },
    { 4, 7 }, { 2, 6 }, { 2, 6 }, { 4, 7 }, { 2, 5 }, { 2, 5 }, { 3, 6 }, { 2, 5 },
    { 2, 6 }, { 2, 6 }, { 2, 6 }, { 3, 6 }, { 2, 6 }, { 2, 7 }, { 2, 4 }, { 2, 5 },
    { 2, 6 }, { 2, 6 }, { 2, 9 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 },
};

extern const u16 D_801A7964[];
extern u8 D_801A8228;
extern u8 D_8018ECE4[][6];

void *func_00001330(unsigned int);
void *D_8009DD38(u32 handle);
void *func_000016C4(void *ptr);
u8 class_get_unit_size(int primary_class_id, int secondary_class_id);
int func_00043e18(int primary_class_id, int secondary_class_id);

void func_000851d0(void);

#define FORMATION_CLIP4(value) (((u32)(value) << 2) & \
    (u32)(~(s32)(s16)((u32)(value) << 2) >> 31) & 0xFFCu)
/* Emit screen bounds and the texture origin correction for negative coordinates. */
#define FORMATION_RECTANGLE(left, top, right, bottom) { \
    CombatDrawCommand *rectangle = g_display_list_cursor++; \
    CombatDrawCommand *texture_origin; \
    s32 clipped_x = (s16)((u32)(left) << 2); \
    s32 scaled_top; \
    u32 origin_word; \
    rectangle->first = (FORMATION_CLIP4(right) << 12) | \
        ((FORMATION_CLIP4(bottom) | 0xE4000000u) & 0xFF000FFFu); \
    rectangle->second = (FORMATION_CLIP4(left) << 12) | FORMATION_CLIP4(top); \
    texture_origin = g_display_list_cursor++; \
    texture_origin->first = 0xE1000000u; \
    if (clipped_x < 0) { \
        s32 scaled = clipped_x * 8; \
        scaled &= -(scaled < 1); \
        origin_word = (0u - (u32)scaled) << 16; \
    } else { \
        origin_word = 0; \
    } \
    texture_origin->second = origin_word; \
    scaled_top = (s32)((u32)(top) << 2); \
    if (scaled_top < 0) { \
        s32 scaled = (s32)((u32)(top) << 18) >> 13; \
        scaled &= -(scaled < 1); \
        texture_origin->second = origin_word | (u16)(0u - (u32)scaled); \
    } \
}
#define FORMATION_RECTANGLE_END() \
    COMBAT_DRAW_PAIR(0xF1000000u, 0x04000400u) \
    COMBAT_DRAW_PAIR(0xE7000000u, 0)
#define FORMATION_PALETTE(image, load_end) \
    COMBAT_DRAW_PAIR(0xFD100000u, (u32)(image)) \
    FORMATION_PALETTE_TAIL(load_end)
#define FORMATION_PALETTE_TAIL(load_end) \
    COMBAT_DRAW_PAIR(0xE8000000u, 0) \
    COMBAT_DRAW_PAIR(0xF5000100u, 0x07000000u) \
    COMBAT_DRAW_PAIR(0xE6000000u, 0) \
    COMBAT_DRAW_PAIR(0xF0000000u, (load_end)) \
    COMBAT_DRAW_PAIR(0xE7000000u, 0)
#define FORMATION_TEXTURE(image, load_tile, load_size, render_header, render_tile, render_size) \
    COMBAT_DRAW_PAIR(0xFD500000u, (u32)(image)) \
    COMBAT_DRAW_PAIR(0xF5500000u, (load_tile)) \
    COMBAT_DRAW_PAIR(0xE6000000u, 0) \
    COMBAT_DRAW_PAIR(0xF3000000u, (load_size)) \
    COMBAT_DRAW_PAIR(0xE7000000u, 0) \
    COMBAT_DRAW_PAIR((render_header), (render_tile)) \
    COMBAT_DRAW_PAIR(0xF2000000u, (render_size))
#define FORMATION_BACKGROUND(image, x, y) \
    FORMATION_TEXTURE((image), 0x07000000u, 0x073EF0ABu, \
                      0xF5481800u, 0, 0x0017C050u) \
    COMBAT_DRAW_PAIR(0xE7000000u, 0) \
    FORMATION_RECTANGLE((x), (y), ((x) + 96), ((y) + 21)) \
    FORMATION_RECTANGLE_END()
#define PAIR COMBAT_DRAW_PAIR
#define TILE(op, x, y) ((u32)(op) | COMBAT_DRAW_FIELD(x, 12, 12) | COMBAT_DRAW_FIELD(y, 0, 12))
#define XY(x, y) (COMBAT_DRAW_FIELD(x, 12, 12) | COMBAT_DRAW_FIELD(y, 0, 12))

static void func_00083610(s32 x, s32 y, u16 k) {
    Spr836 *e = &D_801A7900[k];
    s32 pad;
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((e->x1 + x) << 2)) > (0) ? ((s16)((e->x1 + x) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((e->y1 + y) << 2)) > (0) ? ((s16)((e->y1 + y) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((e->x0 + x) << 2)) > (0) ? ((s16)((e->x0 + x) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->y0) << 2)) > (0) ? ((s16)((y + e->y0) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)((e->x0 + x) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((e->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((e->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((e->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((e->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - ((((y + e->y0) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((y + e->y0) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((y + e->y0) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((y + e->y0) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((y + e->y0) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_000837f0(void) {
    D_801A7960 = func_00001330(sizeof(FormationBuffers));
    D_801A7960->member_image_14 = (u32)D_8009DD38(0x1DBB2AC);
    D_801A7960->member_image_18 = (u32)D_8009DD38(0x1DB47A0);
    D_801A7960->member_image_1C = (u32)D_8009DD38(0x1DC3320);
    D_801A7960->field_20[0] = (u32)func_00001330(0xC00);
    D_801A7960->field_20[1] = (u32)func_00001330(0xC00);
    func_000851d0();
    D_801A7960->background_image = (u32)D_8009DD38(0x1DF9F8C);
    D_801A7960->cell_image = (u32)D_8009DD38(0x1DB3672);
    ((FormationBuffers *)D_801A7960)->image_30 = D_8009DD38(0x1DC3064);
}

void func_000838d0(void) {
    func_000016C4(((FormationBuffers *)D_801A7960)->image_30);
    func_000016C4((void *)D_801A7960->cell_image);
    func_000016C4((void *)D_801A7960->background_image);
    func_000016C4((void *)D_801A7960->field_20[1]);
    func_000016C4((void *)D_801A7960->field_20[0]);
    func_000016C4((void *)D_801A7960->member_image_1C);
    func_000016C4((void *)D_801A7960->member_image_18);
    func_000016C4((void *)D_801A7960->member_image_14);
    func_000016C4(D_801A7960);
}

/* Build formation display flags from the five members of a scenario record. */
void func_00083970(s32 use_source_positions, const SquadRecord *source_record)
{
    FormationDisplayState *display;
    s32 slot;
    s32 position;
    u8 member_id;
    u32 member_index;
    u8 primary_class;
    u8 secondary_class;
    u8 *cell;

    display = D_801A7960;
    slot = 0;
    display->source_record = source_record;
    /* The flag bytes immediately follow the stored scenario pointer. */
    do {
        u8 *reset_cell = (u8 *)display + slot;
        if (slot < 9) {
            reset_cell[sizeof(display->source_record)] = 0xF;
        } else {
            reset_cell[sizeof(display->source_record)] = 0;
        }
        slot++;
    } while (slot < 15);

    slot = 0;
    do {
        if (use_source_positions == 0) {
            position = 8 - source_record->positions[slot];
        } else {
            position = source_record->positions[slot];
        }
        member_id = source_record->members[slot];
        member_index = member_id;
        secondary_class = 0;
        if (member_index >= 100) {
            primary_class = 0;
            member_id = 0;
        } else if (display->source_record->flags & 0x80) {
            primary_class = g_scenario_character_records[member_index].primary_class_id;
            secondary_class = g_scenario_character_records[member_index].secondary_class_id;
        } else {
            primary_class = g_player_character_records[member_index].record.primary_class_id;
            secondary_class = g_player_character_records[member_index].record.secondary_class_id;
        }

        if (member_id != 0 && class_get_unit_size(primary_class, secondary_class) == 2) {
            /* The switches apply the column-specific masks to adjacent flag bytes. */
            cell = (u8 *)display + position;
            cell[4] = 0xF;
            if (position < 6) {
                cell[13] |= 3;
                switch (position % 3) {
                case 0:
                    cell[14] |= 1;
                    cell[5] |= 5;
                    break;
                case 1:
                    cell[14] |= 1;
                    cell[12] |= 2;
                    cell[3] |= 0xA;
                    cell[5] |= 5;
                    break;
                case 2:
                    cell[12] |= 2;
                    cell[3] |= 0xA;
                    break;
                }
            }
            if (position >= 3) {
                u8 *previous_cell = (u8 *)display + position;
                previous_cell[1] &= 3;
                switch (position % 3) {
                case 0:
                    previous_cell[2] &= 0xB;
                    break;
                case 1:
                    previous_cell[2] &= 0xB;
                    previous_cell[0] &= 7;
                    break;
                case 2:
                    previous_cell[0] &= 7;
                    break;
                }
            }
        }
        slot++;
    } while (slot < 5);
}

/* Draw the formation background, index masks, and the five member sprites. */
void func_00083c5c(s32 x, s32 y)
{
    FormationDisplayState *display;
    const SquadRecord *source_record;
    s32 index;
    /* The halfword count preserves the compiler scheduling of the cell setup. */
    s16 palette_colors;
    u32 alternate;
    CombatDrawCommand *initial_command;

    initial_command = g_display_list_cursor++;
    display = D_801A7960;
    initial_command->first = 0xDE000000u;
    initial_command->second = (u32)D_801A79E8;
    source_record = display->source_record;
    COMBAT_DRAW_PAIR(0xD7000002u, 0x80008000u)
    FORMATION_PALETTE(display->background_image, 0x073FC000u)
    FORMATION_BACKGROUND(display->background_image + 0x300, x, y)
    y += 21;
    FORMATION_BACKGROUND(D_801A7960->background_image + 0xAE0, x, y)
    y += 21;
    FORMATION_BACKGROUND(D_801A7960->background_image + 0x12C0, x, y)

    FORMATION_TEXTURE(D_801A7960->cell_image, 0x07000000u, 0x073FF400u,
                      0xF5400400u, 0, 0x0007C1FCu)
    x += 36;
    y -= 32;
    index = 0;
    palette_colors = 16;
    for (; index < 15; index++) {
        if (index < 6 || index > 8) {
            s32 column;
            s32 column_quotient;
            s32 row;
            s32 layer;
            s32 palette_offset;
            s32 cell_x;
            s32 projected_x;
            s32 projected_y;
            s32 cell_y;
            CombatDrawCommand *palette_command;

            /* Keep the variable palette offset multiplication in the native loop. */
            goto *&&cell_palette;
cell_palette:
            column_quotient = index / 3;
            layer = index / 9;
            palette_command = g_display_list_cursor++;
            palette_command->first = 0xFD100000u;
            palette_offset = (index & 1) * palette_colors;
            COMBAT_DRAW_PAIR(0xE8000000u, 0)
            COMBAT_DRAW_PAIR(0xF5000100u, 0x07000000u)
            COMBAT_DRAW_PAIR(0xE6000000u, 0)
            column = index - column_quotient * 3;
            projected_x = x - column * 19;
            palette_command->second = (u32)(D_801A7964 + palette_offset);
            COMBAT_DRAW_PAIR(0xF0000000u, 0x0703C000u)
            row = (index - layer * 9) / 3;
            COMBAT_DRAW_PAIR(0xE7000000u, 0)
            cell_x = projected_x + row * 10 + layer * 10;
            projected_y = column * 6;
            projected_y -= 12;
            cell_y = y + projected_y + row * 15 + layer * 10;
            switch (display->cell_flags[index]) {
            case 15:
                func_00083610(cell_x, cell_y, 0);
                break;
            case 11:
                func_00083610(cell_x, cell_y, 7);
                break;
            case 10:
                func_00083610(cell_x, cell_y, 4);
                break;
            case 7:
                func_00083610(cell_x, cell_y, 6);
                break;
            case 5:
                func_00083610(cell_x, cell_y, 5);
                break;
            case 3:
                func_00083610(cell_x, cell_y, 1);
                break;
            case 2:
                func_00083610(cell_x, cell_y, 2);
                break;
            case 1:
                func_00083610(cell_x, cell_y, 3);
                break;
            }
        }
    }

    /* Address-taken labels retain the retail zero-mode tests. The compiler
     * removes each computed jump to the immediately following statement. */
    alternate = 0;
    COMBAT_DRAW_PAIR(0xD7000000u, 0x80008000u)
    for (index = 0; index < 5; index++) {
        u32 member_id = source_record->members[index];
        u8 tile_index;
        if (member_id != 0) {
            s32 position = 8 - source_record->positions[index];
            s32 column_quotient = position / 3;
            s32 column = position - column_quotient * 3;
            s32 member_x = x + 8;
            s32 projected_x = member_x - column * 19;
            s32 layer = position / 9;
            s32 row = position - layer * 9;
            s32 projected_y;
            s32 member_y;

            row /= 3;
            member_x = projected_x + row * 10 + layer * 10;
            projected_y = y + column * 6 + row * 15;
            member_y = projected_y + layer * 10;

            if (member_id >= 100) {
                u8 sprite = func_00040FF4(D_801A8228, member_id);
                if (sprite != 0) {
                    CombatDrawCommand *sync = g_display_list_cursor++;
                    FormationDisplayState *sprite_display = D_801A7960;
                    CombatDrawCommand *palette_command;
                    u32 palette;

                    sync->first = 0xE7000000u;
                    sync->second = 0;
                    palette_command = g_display_list_cursor++;
                    palette_command->first = 0xFD100000u;
                    palette = sprite_display->member_image_14;
                    tile_index = sprite - 1;
                    goto *&&palette_mode_1;
palette_mode_1:
                    if (alternate == 0) {
                        palette += 0x200;
                    }
                    palette_command->second = palette;
                    FORMATION_PALETTE_TAIL(0x073FC000u)
                    COMBAT_DRAW_PAIR(0xD7000002u, 0x80008000u)
                    {
                        s32 image_offset = tile_index * 0x180 + 0x400;
                        FORMATION_TEXTURE(sprite_display->member_image_14 + image_offset,
                                          0x07080200u, 0x070BF400u,
                                          0xF5480400u, 0x00080200u, 0x0003C05Cu)
                    }
                    COMBAT_DRAW_PAIR(0xE7000000u, 0)
                    FORMATION_RECTANGLE(member_x, member_y - 24, member_x + 16, member_y)
                    FORMATION_RECTANGLE_END()
                }
            } else {
                u8 primary_class;
                u8 secondary_class;
                u8 member_size;

                {
                    goto *&&palette_mode_2;
palette_mode_2:
                    if (alternate != 0) {
                        primary_class = g_scenario_character_records[member_id].primary_class_id;
                        secondary_class = g_scenario_character_records[member_id].secondary_class_id;
                    } else {
                        primary_class = g_player_character_records[member_id].record.primary_class_id;
                        secondary_class = g_player_character_records[member_id].record.secondary_class_id;
                    }
                }
                member_size = class_get_unit_size(primary_class, secondary_class);
                tile_index = func_00043e18(primary_class, secondary_class);
                COMBAT_DRAW_PAIR(0xE7000000u, 0)
                switch (member_size) {
                case 1: {
                    u32 image;
                    u32 palette;
                    CombatDrawCommand *palette_command;
                    if (D_8018ECE4[primary_class][0] & 0x80) {
                        image = D_801A7960->member_image_1C;
                    } else {
                        image = D_801A7960->member_image_14;
                    }
                    palette_command = g_display_list_cursor++;
                    palette_command->first = 0xFD100000u;
                    palette = image;
                    goto *&&palette_mode_3;
palette_mode_3:
                    if (alternate == 0) {
                        palette += 0x200;
                    }
                    palette_command->second = palette;
                    FORMATION_PALETTE_TAIL(0x073FC000u)
                    {
                        s32 image_offset = tile_index * 0x180 + 0x400;
                        FORMATION_TEXTURE(image + image_offset,
                                          0x07080200u, 0x070BF400u,
                                          0xF5480400u, 0x00080200u, 0x0003C05Cu)
                    }
                    COMBAT_DRAW_PAIR(0xE7000000u, 0)
                    FORMATION_RECTANGLE(member_x, member_y - 24, member_x + 16, member_y)
                    FORMATION_RECTANGLE_END()
                    break;
                }
                case 2: {
                    CombatDrawCommand *sync = g_display_list_cursor++;
                    FormationDisplayState *sprite_display = D_801A7960;
                    CombatDrawCommand *palette_command;
                    u32 palette;

                    sync->first = 0xE7000000u;
                    sync->second = 0;
                    palette_command = g_display_list_cursor++;
                    palette_command->first = 0xFD100000u;
                    palette = sprite_display->member_image_18;
                    goto *&&palette_mode_4;
palette_mode_4:
                    if (alternate == 0) {
                        palette += 0x200;
                    }
                    palette_command->second = palette;
                    FORMATION_PALETTE_TAIL(0x073FC000u)
                    {
                        s32 image_offset = tile_index * 0x380 + 0x400;
                        FORMATION_TEXTURE(sprite_display->member_image_18 + image_offset,
                                          0x07000000u, 0x071BF200u,
                                          0xF5480800u, 0, 0x0007C06Cu)
                    }
                    COMBAT_DRAW_PAIR(0xE7000000u, 0)
                    FORMATION_RECTANGLE(member_x - 8, member_y - 28, member_x + 24, member_y)
                    FORMATION_RECTANGLE_END()
                    break;
                }
                }
            }
        }
    }
}

void func_000851d0(void)
{
    s32 bank;
    u32 index;
    u16 *warm = (u16 *)D_801A7960->field_20[0];
    u16 *dark = (u16 *)D_801A7960->field_20[1];
    u16 *source;

    for (bank = 0; (u32)bank < 3; bank++) {
        if (bank == 1) goto bank1;
        if (bank != 0) goto bank2;
        source = (u16 *)D_801A7960->member_image_14;
        goto convert;
bank1:
        source = (u16 *)D_801A7960->member_image_1C;
        goto convert;
bank2:
        source = (u16 *)D_801A7960->member_image_18;
convert:
        for (index = 0; index < 256; index++) {
            u16 pixel = *source++;
            u16 first, second;
            if (!(pixel & 1) || !(pixel & 0xFFFE)) {
                first = second = pixel;
            } else {
                u32 bits = pixel & 0xFFFF;
                float light = (float)(s32)(bits >> 11) * 0.59f +
                    (float)(s32)((bits >> 6) & 31) * 0.3f +
                    (float)(s32)((bits >> 1) & 31) * 0.11f + 0.5f;
                u16 red, green, blue;
                if (light > 31.0f) light = 31.0f;
                red = (u32)light;
                green = (u32)light;
                blue = (u32)(light * 0.8f);
                first = (red << 11) | (green << 6) | (blue << 1) | (pixel & 1);
                red = (u32)(light * 0.5f);
                second = (red << 11) | (red << 6) | (red << 1) | (pixel & 1);
            }
            *warm++ = first;
            *dark++ = second;
        }
    }
}

void func_00085450(s32 x, s32 y, s32 c)
{
    s32 column = (c - 'A') % 16;
    s32 s = column * 16;
    s32 row = (c - 'A') / 16;
    s32 t = row * 16;
    PAIR(0xFD08007F, (u32)((u8 *)D_80197AF8->palette + 0x20));
    PAIR(0xF5080200, 0x07080200);
    PAIR(0xE6000000, 0);
    PAIR(TILE(0xF4000000, s * 2, t * 4), TILE(0x07000000, (s + 16) * 2, (t + 16) * 4));
    PAIR(0xE7000000, 0);
    PAIR(0xF5000200, 0x00080200);
    PAIR(TILE(0xF2000000, s * 4, t * 4), XY((s + 16) * 4, (t + 16) * 4));
    PAIR(0xE7000000, 0);
    PAIR(TILE(0xE4000000, (x + 16) * 4, (y + 16) * 4), XY(x * 4, y * 4));
    PAIR(0xE1000000, COMBAT_DRAW_FIELD(column * 512, 16, 16) | COMBAT_DRAW_FIELD(t * 32, 0, 16));
    PAIR(0xF1000000, 0x04000400);
    PAIR(0xE7000000, 0);
}

void func_00085684(s32 x, s32 y, u8 *s) {
    u8 c;
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xFD100000;
        _g->second = (u32)D_80197AF8->palette;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xE8000000;
        _g->second = 0;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xF5000100;
        _g->second = 0x7000000;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xE6000000;
        _g->second = 0;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xF0000000;
        _g->second = 0x703C000;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xE7000000;
        _g->second = 0;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xE200001C;
        _g->second = 0xF0A7008;
    }
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xE3001001;
        _g->second = 0x8000;
    }
    while ((c = *s) != 0) {
        u32 k = c - 'A';
        s++;
        if (k >= 59) {
            x += 8;
            continue;
        }
        x -= D_801A7A60[k][0];
        func_00085450(x, y, c);
        x = x + (16 - D_801A7A60[k][1]);
    }
}
