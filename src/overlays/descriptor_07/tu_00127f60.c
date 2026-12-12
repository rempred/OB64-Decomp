#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"
#include "game/ovl18_map_lookup.h"
#include "game/unit_cleanup.h"

typedef float f32;

typedef double f64;

typedef struct RuntimeUnit RuntimeUnit;

extern const double D_801EE800;
extern f32 D_801F3A38;
extern f64 D_801EE808;
extern f64 D_801EE810;
extern f64 D_801EE818;
extern u8 D_800E7AC3;
extern f32 D_801F0D98;
extern f32 D_801F0D9C;
extern f32 D_801F0DA0;
extern f32 D_801F0DA4;
extern f64 D_801EE820;
extern u16 D_801F36D8[];
extern u8 D_801EB520[];
extern s32 D_801EACD0;
extern u8 D_800E7AB9;

extern f32 func_8009CFE0(f32 first, f32 second);
extern f32 func_801B2708(RuntimeUnit *unit, f32 x, f32 z);
extern f32 func_800907F0(f32 value);
extern f32 func_8009CE20(f32 value);
extern void func_00106CE0(f32 *angle, f32 *field94, f32 step);
extern void D_801B2B78(void *unit);

float func_00127F60(float first, float second)
{
    float difference = first - second;
    float midpoint;

    if (!(difference > 0.0f)) {
        difference = -difference;
    }
    if (difference <= D_801EE800) {
        midpoint = (first + second) / 2.0f;
    } else {
        midpoint = (first + second + 1.0f) / 2.0f;
    }
    while (midpoint < 0.0f) {
        midpoint += 1.0f;
    }
    while (midpoint >= 1.0f) {
        midpoint -= 1.0f;
    }
    return midpoint;
}

f32 func_00128050(RuntimeUnit *record)
{
    MapUnit *unit = (MapUnit *)record;
    f32 result = -1.0f;
    s32 count;
    s32 index;
    s32 *list = ((s32 *)unit->runtime_a0[2]);

    if (list != 0) {
        count = 0;
        if (*list != -1) {
            f64 half = D_801EE808;

            for (index = 0; ((s32 *)unit->runtime_a0[2])[index] != -1; index++) {
                MapUnit *target = g_map_unit_ptrs[((s32 *)unit->runtime_a0[2])[index]];

                if ((target->flags & 0x11) == 0x11 &&
                    func_00147D44((s32)target) >= 200) {
                    f32 dx = target->pos[0] - unit->pos[0];
                    f32 dz = -(target->pos[2] - unit->pos[2]);
                    f32 radius;
                    f32 angle;

                    if (!(unit->flags & 8))
                        radius = D_801F3A38 * 1.5f;
                    else
                        radius = D_801F3A38 * 1.8f;

                    /* Preserve the two observed additions of dz. The retail
                       filter does not square this operand. */
                    if (!(radius * radius < (dx * dx + dz) + dz)) {
                        if (dx == 0.0f) {
                            if (dz > 0.0f)
                                angle = 0.25f;
                            else if (dz < 0.0f)
                                angle = 0.75f;
                            else
                                angle = unit->angle;
                        } else if (dz == 0.0f) {
                            if (dx > 0.0f)
                                angle = 0.0f;
                            else if (dx < 0.0f)
                                angle = 0.5f;
                            else
                                angle = unit->angle;
                        } else {
                            angle = (f32)((f64)func_8009CFE0(dz, dx) / D_801EE810);
                        }
                        angle = (f32)((f64)angle + half);
                        while (angle < 0.0f)
                            angle += 1.0f;
                        while (angle >= 1.0f)
                            angle -= 1.0f;

                        if (result == -1.0f) {
                            result = angle;
                        } else {
                            f32 difference = result - angle;
                            f32 mean;

                            if (!(difference > 0.0f))
                                difference = -difference;
                            if ((f64)difference <= half)
                                mean = (result + angle) / 2.0f;
                            else
                                mean = (result + angle + 1.0f) / 2.0f;
                            while (mean < 0.0f)
                                mean += 1.0f;
                            while (mean >= 1.0f)
                                mean -= 1.0f;
                            result = mean;
                        }
                    }
                }
                count++;
            }
        }
        if ((count == 0) | (result == -1.0f))
            return -1.0f;

        {
            f32 prior = unit->angle;
            f32 difference = result - prior;
            f32 mean;

            if (!(difference > 0.0f))
                difference = -difference;
            if ((f64)difference <= D_801EE818)
                mean = (result + prior) / 2.0f;
            else
                mean = (result + prior + 1.0f) / 2.0f;
            while (mean < 0.0f)
                mean += 1.0f;
            while (mean >= 1.0f)
                mean -= 1.0f;
            return mean;
        }
    }
    return result;
}

/* Flat views express the observed strides without imposing a column domain
   or a capacity on either byte map. */

static s32 func_001284C4(MapUnit *unit, f32 *output_x, f32 *output_z)
{
    s32 adjustment = !(unit->flags & 8) ? 5 : 0;
    f32 query = func_801B2708((RuntimeUnit *)unit, unit->pos[0], unit->pos[2]);
    f64 wide;
    f32 angle;
    f32 step_x;
    f32 step_z;
    f32 test_x;
    f32 numeric_value;
    f32 sine_x;
    s32 outside;
    s32 column;
    s32 row;
    u32 cell;
    u32 selector_address;
    u8 *lookup;

    wide = (f64)(unit->float_94 + unit->float_94);
    wide *= D_801EE820;
    angle = (f32)wide;
    sine_x = func_800907F0(angle);
    /* These real values both use F4 in retail. The scale is finished
       before the cosine call; no old value is kept across that call. */
    numeric_value = 0.00390625f;
    step_x = sine_x * ((19.0f - query) * numeric_value / (f32)(adjustment + 17));
    step_z = func_8009CE20(angle) * step_x;
    outside = 1;
    {
        f32 candidate_x;
        f32 raw_z;
        f32 candidate_z;
        candidate_x = unit->pos[0] + step_x;
        numeric_value = D_801F0D98;
        raw_z = unit->pos[2];
        candidate_z = raw_z - step_z;

        if (numeric_value < candidate_x && candidate_x < D_801F0DA0 &&
            D_801F0D9C < candidate_z && candidate_z < D_801F0DA4)
            outside = 0;
    }

    cell = 0;
    if (outside == 0) {
        f32 grid_x = ((unit->pos[0] + step_x) - D_801F0D98) * 64.0f /
                     (D_801F0DA0 - D_801F0D98);
        f32 grid_z = ((unit->pos[2] - step_z) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid_x;
        row = (s32)grid_z;
        cell = ((u32)row << 6) + (u32)column;
    } else {
        row = 0;
        column = 0;
    }
    selector_address = (u32)&D_800E7AC3;
    /* The byte scale is -1020..0; subtracting it keeps the real base
       operand first through the pinned compiler's combining pass. */
    selector_address -= (s32)*(u8 *)selector_address * -4;
    lookup = *(u8 **)(selector_address - 0x33);
    if (outside == 0) {
        s32 inside = (((u32)column < 64) & (row >= 0)) && row < 64;
        if (inside != 0) {
        u32 row_index = (u32)unit->unit_kind;
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[unit->map_cell] << 5);
            if (map_row[map_column] == 0) {
                *output_x = unit->pos[0] + step_x;
                *output_z = unit->pos[2] - step_z;
                return 1;
            }
        }
        }
    }

    test_x = unit->pos[0] + step_z;
    {
        f32 grid_x = (test_x - D_801F0D98) * 64.0f / (D_801F0DA0 - D_801F0D98);
        f32 grid_z = ((unit->pos[2] + step_x) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid_x;
        row = (s32)grid_z;
        cell = ((u32)row << 6) + (u32)column;
    }
    outside = (((u32)column < 64) & (row >= 0)) && row < 64;
    if (outside != 0) {
        u32 row_index = (u32)unit->unit_kind;
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[unit->map_cell] << 5);
            if (map_row[map_column] == 0) {
                *output_x = test_x;
                *output_z = unit->pos[2] + step_x;
                return 1;
            }
        }
    }

    step_z = unit->pos[0] - step_z;
    {
        f32 grid_x = (step_z - D_801F0D98) * 64.0f / (D_801F0DA0 - D_801F0D98);
        f32 grid_z = ((unit->pos[2] - step_x) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid_x;
        row = (s32)grid_z;
        cell = ((u32)row << 6) + (u32)column;
    }
    outside = (((u32)column < 64) & (row >= 0)) && row < 64;
    if (outside != 0) {
        u32 row_index = (u32)unit->unit_kind;
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[unit->map_cell] << 5);
            if (map_row[map_column] == 0) {
                *output_x = step_z;
                *output_z = unit->pos[2] - step_x;
                return 1;
            }
        }
    }
    *output_x = unit->pos[0];
    *output_z = unit->pos[2];
    return 0;
}

void func_0012896C(void *record)
{
    MapUnit *unit = record;

    unit->bytes_90[1] = 2;
    unit->words_7c[3] = 0x5A;
}

void func_00128980(void *record)
{
    MapUnit *unit = record;

    if ((s32)unit->words_7c[3] < 0) {
        func_001072B8(record);
        unit->words_7c[3] = 0x5A;
    }
}

void func_001289BC(RuntimeUnit *record)
{
    f32 output_x;
    f32 output_z;
    f32 query = func_00128050(record);
    s32 next;
    MapUnit *unit = (MapUnit *)record;

    /* Branch-local counter publications give the pinned compiler the retail
       store order before the helper argument setup. Unsigned subtraction
       preserves the observed 32-bit decrement wrap. */
    if (query != -1.0f) {
        next = D_801EACD0;
        if (next < 0) {
            unit->float_94 = query;
            D_801EACD0 = 10;
        } else {
            D_801EACD0 = (s32)((u32)next - 1);
        }
    } else {
        D_801EACD0 = (s32)((u32)D_801EACD0 - 1);
    }
    func_00106CE0(&unit->angle, &unit->float_94, 1.0f);
    unit->target_angle = unit->angle;
    if (func_001284C4(unit, &output_x, &output_z) != 0) {
        /* Capture both returned values before publishing either field. */
        f32 x = output_x;
        f32 z = output_z;
        s32 unit_kind = unit->unit_kind;
        unit->pos[0] = x;
        unit->pos[2] = z;
        if (unit_kind == 1) {
            unit->pos[1] = func_000F3428(D_800E7AB9, x, z);
        } else {
            unit->pos[1] = func_000F315C(D_800E7AB9, output_x, output_z);
        }
    }
    if ((unit->bytes_b8[0] & 0xF0) != 0x30) {
        unit->bytes_b8[0] = 0x30;
    }
    unit->bytes_b8[1] = 2;
}

s32 func_00128AD0(RuntimeUnit *record)
{
    MapUnit *unit = (MapUnit *)record;
    f32 position[3];
    f32 minimum;
    f32 radius;
    s32 best;
    s32 *cursor;
    s32 index;

    if (((s32 *)unit->runtime_a0[2]) == 0)
        return -1;

    minimum = 4050.0f;
    radius = D_801F3A38 * 1.8f;
    best = -1;
    if (unit->flags & 0x2000) {
        position[0] = unit->waypoint_pos[0];
        position[1] = unit->waypoint_pos[1];
        position[2] = unit->waypoint_pos[2];
    } else {
        position[0] = unit->pos[0];
        position[1] = unit->pos[1];
        position[2] = unit->pos[2];
    }

    cursor = ((s32 *)unit->runtime_a0[2]);
    for (index = *cursor; index != -1; index = *cursor) {
        MapUnit *target = g_map_unit_ptrs[index];

        if ((target->flags & 0x11) == 0x11) {
            f32 dx = position[0] - target->pos[0];
            f32 dz = position[2] - target->pos[2];
            f32 distance = dx * dx + dz * dz;

            if (distance <= minimum) {
                minimum = distance;
                best = index;
            }
        }
        cursor++;
    }
    if (minimum < radius * radius)
        return best;
    return -1;
}

void func_00128BF4(RuntimeUnit *record, s32 index, s32 mode)
{
    MapUnit *unit = (MapUnit *)record;
    u32 flags;

    unit->flags |= 0x2000;
    func_001072B8(unit);
    if (mode == 0) {
        u8 saved_byte = unit->bytes_90[1];
        f32 angle = unit->angle;

        unit->byte_98 = saved_byte;
        unit->float_9c = angle;
    }

    flags = unit->flags;
    /* Keep this assignment before the byte/word literals: its shorter
       compiler lifetime restores the retail saved-register allocation.
       The pinned scheduler emits the store in its retail instruction position. */
    unit->words_7c[2] = index;
    unit->bytes_90[1] = 1;
    unit->field_20 = 1;
    unit->word_24 = 1;
    flags &= ~4;
    flags &= ~0x200;
    unit->flags = flags;

    if (mode == 0) {
        f32 x = unit->pos[0];
        f32 y = unit->pos[1];
        f32 z = unit->pos[2];
        s32 cell = unit->map_cell;

        unit->waypoint_pos[0] = x;
        unit->waypoint_pos[1] = y;
        unit->waypoint_pos[2] = z;
        unit->words_58[0] = cell;
    }

    unit->dest_pos[0] = g_map_unit_ptrs[((s32)unit->words_7c[2])]->pos[0];
    unit->dest_pos[1] = g_map_unit_ptrs[((s32)unit->words_7c[2])]->pos[1];
    unit->dest_pos[2] = g_map_unit_ptrs[((s32)unit->words_7c[2])]->pos[2];
    unit->home_tile = g_map_unit_ptrs[((s32)unit->words_7c[2])]->map_cell;
}

void func_00128D18(u32 *u) {
    D_801B2B78(u);
    *u &= ~0x2000;
}
