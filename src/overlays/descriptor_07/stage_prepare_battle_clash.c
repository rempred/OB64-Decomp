#include "common/types.h"

typedef struct {
    u32 flags;
    u8 index;
    u8 pad_05[3];
    float x;
    float y;
    float z;
    s32 cell;
    float angle;
    u8 pad_1c[4];
    u8 field_20;
    u8 pad_21[0x4f];
    s32 kind;
    s32 location;
} StageUnit;

typedef struct {
    u8 index;
    u8 flags;
    u8 pad[2];
    float angle;
    float distance;
} ClashSide;

typedef struct {
    u8 flags;
    u8 terrain;
    u8 hour;
    u8 pad;
    ClashSide first;
    ClashSide second;
} BattleClashDescriptor;

extern StageUnit *g_map_unit_ptrs[];
extern StageUnit *D_801F0D28;
extern BattleClashDescriptor g_battle_clash_descriptor;
extern u8 D_80193670;
extern u8 D_801976E9;
extern u8 D_801976DD;
extern u8 D_800E7AC3;
extern u16 g_stage_clock_hour;
extern u16 D_801F36D8[][32];
extern double D_801EE3B8;
extern double D_801EE3C0;

extern int func_0013A268(float, float);
extern int func_801DD208(void);
extern int stage_check_active_legion_support(void *, float *);
extern float func_0002d3e0(float, float);
extern void func_80093380(void *, u32);

static inline void set_clash_side_angle(ClashSide *side, StageUnit *other, StageUnit *current, const double *divisor)
{
    float dx = other->x - current->x;
    float dz = -(other->z - current->z);
    float heading;

    if (dx == 0.0f) {
        heading = dz >= 0.0f ? 0.25f : 0.75f;
    } else if (dz == 0.0f) {
        heading = dx >= 0.0f ? 0.0f : 0.5f;
    } else {
        heading = func_0002d3e0(dz, dx) / *divisor;
    }
    heading -= current->angle;
    if (heading < 0.0f) {
        do {
            heading += 1.0f;
        } while (heading < 0.0f);
    }
    while (heading >= 1.0f) {
        heading -= 1.0f;
    }
    side->angle = heading;
}

static inline void set_clash_side_flags(ClashSide *side, StageUnit *current, float *distance_buf)
{
    if (stage_check_active_legion_support(current, distance_buf)) {
        side->flags |= 1;
        side->distance = *distance_buf;
    } else {
        side->distance = 0.0f;
        side->flags &= ~1;
    }
    if (current->flags & 0x20000) {
        side->flags |= 2;
    } else {
        side->flags &= ~2;
    }
    if (current->flags & 0x1000) {
        side->flags |= 4;
    } else {
        side->flags &= ~4;
    }
}

static inline void mark_second_unit(StageUnit *unit)
{
    u32 flags = unit->flags;

    flags |= 0x01000000;
    flags |= 0x80000000;
    unit->flags = flags;
}

void stage_prepare_battle_clash(s32 first_index, s32 second_index)
{
    float distance;
    u8 use_second;
    int special;
    StageUnit *second;
    StageUnit *first;
    BattleClashDescriptor *clash;
    ClashSide *first_side;
    ClashSide *second_side;
    u8 *map;
    u16 *terrain_row;
    u8 tile;
    u32 tile_index;
    int location;
    int missing;
    u8 *terrain_selector;

    second = D_801F0D28;
    special = second_index >= 256;
    first = g_map_unit_ptrs[first_index];
    use_second = 0;
    missing = -1;
    if (!special) {
        second = g_map_unit_ptrs[second_index];
        location = first->location;
        /* Retail prepares the location comparison even though both arms set the same flags. */
        if (location == missing) {
            mark_second_unit(second);
        } else {
            mark_second_unit(second);
        }
        if (location != missing) {
            location = first->location;
        }
    }
    if (first->index >= 30) {
        first->flags |= 0x1000000;
    }

    clash = &g_battle_clash_descriptor;
    first_side = &clash->first;
    second_side = &clash->second;
    clash->flags = 1;
    if (special) {
        clash->flags |= 0x40;
    }

    /* Retail indexes the 4-byte map pointer table at (&D_800E7AC3 - 0x33) via D_800E7AC3. */
    terrain_selector = &D_800E7AC3;
    terrain_selector -= (s32)*terrain_selector * -4;
    map = *(u8 **)(terrain_selector - 0x33);
    terrain_row = D_801F36D8[first->kind];
    if (!special) {
        if (!(second->flags & 2) || !second->field_20) {
            tile = map[second->cell];
            D_801976E9 |= 8;
            use_second = 1;
        } else if (!(first->flags & 2) || !first->field_20) {
            tile = map[first->cell];
            D_801976DD |= 8;
        } else {
            tile = map[second->cell];
            use_second = 1;
        }
    } else {
        tile = map[first->cell];
    }

    tile_index = tile;
    if (terrain_row[tile_index] != 0xffff) {
        if (func_0013A268(first->x, first->z)) {
            clash->terrain = 100;
        } else if (use_second) {
            if (second->location == -1) {
                if (tile_index != 15 && tile_index != 19) {
                    clash->terrain = tile;
                } else {
                    clash->terrain = func_801DD208() ? 11 : 3;
                }
            } else {
                clash->terrain = second->location | 128;
            }
        } else {
            if (first->location == -1) {
                if (tile_index != 15 && tile_index != 19) {
                    clash->terrain = tile;
                } else {
                    clash->terrain = func_801DD208() ? 11 : 3;
                }
            } else {
                clash->terrain = first->location | 128;
            }
        }
    } else {
        clash->terrain = func_801DD208() ? 11 : 3;
    }

    clash->hour = g_stage_clock_hour;
    if (!special) {
        second_side->index = second_index;
        set_clash_side_angle(second_side, first, second, &D_801EE3B8);
        set_clash_side_flags(second_side, second, &distance);
    } else {
        second_side->index = second_index;
    }
    first_side->index = first_index;
    if (!special) {
        set_clash_side_angle(first_side, second, first, &D_801EE3C0);
    } else {
        first_side->angle = 0;
    }
    set_clash_side_flags(first_side, first, &distance);
    func_80093380(&D_80193670, 4);
}
