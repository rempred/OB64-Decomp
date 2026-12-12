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
extern f32 func_801B2708(RuntimeUnit *unit, f32 field08, f32 field10);
extern f32 func_800907F0(f32 value);
extern f32 func_8009CE20(f32 value);
extern void func_00106CE0(f32 *field18, f32 *field94, f32 step);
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

#define UNIT_FIELD(type, offset) (*(type *)((u8 *)unit + (offset)))

f32 func_00128050(RuntimeUnit *unit)
{
    f32 result = -1.0f;
    s32 count;
    s32 index;
    s32 *list = UNIT_FIELD(s32 *, 0xA8);

    if (list != 0) {
        count = 0;
        if (*list != -1) {
            f64 half = D_801EE808;

            for (index = 0; UNIT_FIELD(s32 *, 0xA8)[index] != -1; index++) {
                MapUnit *target = g_map_unit_ptrs[UNIT_FIELD(s32 *, 0xA8)[index]];

                if ((target->flags & 0x11) == 0x11 &&
                    func_00147D44((s32)target) >= 200) {
                    f32 dx = target->pos[0] - UNIT_FIELD(f32, 0x08);
                    f32 dz = -(target->pos[2] - UNIT_FIELD(f32, 0x10));
                    f32 radius;
                    f32 angle;

                    if (!(UNIT_FIELD(u32, 0x00) & 8))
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
                                angle = UNIT_FIELD(f32, 0x18);
                        } else if (dz == 0.0f) {
                            if (dx > 0.0f)
                                angle = 0.0f;
                            else if (dx < 0.0f)
                                angle = 0.5f;
                            else
                                angle = UNIT_FIELD(f32, 0x18);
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
            f32 prior = UNIT_FIELD(f32, 0x18);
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
#define CELL_AVAILABLE() (D_801F36D8[(UNIT_FIELD(u32, 0x70) << 5) + lookup[cell]] != 0xFFFF && D_801EB520[((u32)lookup[UNIT_FIELD(s32, 0x14)] << 5) + lookup[cell]] == 0)

static s32 func_001284C4(RuntimeUnit *unit, f32 *output08, f32 *output10)
{
    s32 adjustment = !(UNIT_FIELD(u32, 0x00) & 8) ? 5 : 0;
    f32 query = func_801B2708(unit, UNIT_FIELD(f32, 0x08), UNIT_FIELD(f32, 0x10));
    f64 wide;
    f32 angle;
    f32 step08;
    f32 step10;
    f32 test08;
    f32 numeric_value;
    f32 sine08;
    s32 outside;
    s32 column;
    s32 row;
    u32 cell;
    u32 selector_address;
    u8 *lookup;

    wide = (f64)(UNIT_FIELD(f32, 0x94) + UNIT_FIELD(f32, 0x94));
    wide *= D_801EE820;
    angle = (f32)wide;
    sine08 = func_800907F0(angle);
    /* These real values both use F4 in retail. The scale is finished
       before the cosine call; no old value is kept across that call. */
    numeric_value = 0.00390625f;
    step08 = sine08 * ((19.0f - query) * numeric_value / (f32)(adjustment + 17));
    step10 = func_8009CE20(angle) * step08;
    outside = 1;
    {
    f32 candidate08;
    f32 raw10;
    f32 candidate10;
    candidate08 = UNIT_FIELD(f32, 0x08) + step08;
    numeric_value = D_801F0D98;
    raw10 = UNIT_FIELD(f32, 0x10);
    candidate10 = raw10 - step10;

    if (numeric_value < candidate08 && candidate08 < D_801F0DA0 &&
        D_801F0D9C < candidate10 && candidate10 < D_801F0DA4)
        outside = 0;
    }

    cell = 0;
    if (outside == 0) {
        f32 grid08 = ((UNIT_FIELD(f32, 0x08) + step08) - D_801F0D98) * 64.0f /
                     (D_801F0DA0 - D_801F0D98);
        f32 grid10 = ((UNIT_FIELD(f32, 0x10) - step10) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid08;
        row = (s32)grid10;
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
        u32 row_index = UNIT_FIELD(u32, 0x70);
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[UNIT_FIELD(s32, 0x14)] << 5);
            if (map_row[map_column] == 0) {
        *output08 = UNIT_FIELD(f32, 0x08) + step08;
        *output10 = UNIT_FIELD(f32, 0x10) - step10;
        return 1;
            }
        }
        }
    }

    test08 = UNIT_FIELD(f32, 0x08) + step10;
    {
        f32 grid08 = (test08 - D_801F0D98) * 64.0f / (D_801F0DA0 - D_801F0D98);
        f32 grid10 = ((UNIT_FIELD(f32, 0x10) + step08) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid08;
        row = (s32)grid10;
        cell = ((u32)row << 6) + (u32)column;
    }
    outside = (((u32)column < 64) & (row >= 0)) && row < 64;
    if (outside != 0) {
        u32 row_index = UNIT_FIELD(u32, 0x70);
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[UNIT_FIELD(s32, 0x14)] << 5);
            if (map_row[map_column] == 0) {
        *output08 = test08;
        *output10 = UNIT_FIELD(f32, 0x10) + step08;
        return 1;
            }
        }
    }

    step10 = UNIT_FIELD(f32, 0x08) - step10;
    {
        f32 grid08 = (step10 - D_801F0D98) * 64.0f / (D_801F0DA0 - D_801F0D98);
        f32 grid10 = ((UNIT_FIELD(f32, 0x10) - step08) - D_801F0D9C) * 64.0f /
                     (D_801F0DA4 - D_801F0D9C);
        column = (s32)grid08;
        row = (s32)grid10;
        cell = ((u32)row << 6) + (u32)column;
    }
    outside = (((u32)column < 64) & (row >= 0)) && row < 64;
    if (outside != 0) {
        u32 row_index = UNIT_FIELD(u32, 0x70);
        u32 row_base = (u32)D_801F36D8;
        u16 *row_data = (u16 *)(row_base + (row_index << 6));
        u8 map_column = lookup[cell];
        if (row_data[map_column] != 0xFFFF) {
            u8 *map_row = D_801EB520 + ((u32)lookup[UNIT_FIELD(s32, 0x14)] << 5);
            if (map_row[map_column] == 0) {
        *output08 = step10;
        *output10 = UNIT_FIELD(f32, 0x10) - step08;
        return 1;
            }
        }
    }
    *output08 = UNIT_FIELD(f32, 0x08);
    *output10 = UNIT_FIELD(f32, 0x10);
    return 0;
}

void func_0012896C(void *arg0) {
    (*(signed char *)((signed char *)(arg0) + (0x91))) = 2;
    (*(int *)((signed char *)(arg0) + (0x88))) = 0x5A;
}

/* This test uses the signed word at +0x88. */
void func_00128980(void *object)
{
    s32 *field_88 = (s32 *)((u8 *)object + 0x88);

    if (*field_88 < 0) {
        func_001072B8(object);
        *field_88 = 0x5A;
    }
}

void func_001289BC(RuntimeUnit *unit)
{
    f32 output08;
    f32 output10;
    f32 query = func_00128050(unit);
    s32 next;

    /* Branch-local counter publications give the pinned compiler the retail
       store order before the helper argument setup. Unsigned subtraction
       preserves the observed 32-bit decrement wrap. */
    if (query != -1.0f) {
        next = D_801EACD0;
        if (next < 0) {
            UNIT_FIELD(f32, 0x94) = query;
            D_801EACD0 = 10;
        } else {
            D_801EACD0 = (s32)((u32)next - 1);
        }
    } else {
        D_801EACD0 = (s32)((u32)D_801EACD0 - 1);
    }
    func_00106CE0(&UNIT_FIELD(f32, 0x18), &UNIT_FIELD(f32, 0x94), 1.0f);
    UNIT_FIELD(f32, 0x1C) = UNIT_FIELD(f32, 0x18);
    if (func_001284C4(unit, &output08, &output10) != 0) {
        /* Capture both returned values before publishing either field. */
        f32 field08 = output08;
        f32 field10 = output10;
        s32 field70 = UNIT_FIELD(s32, 0x70);
        UNIT_FIELD(f32, 0x08) = field08;
        UNIT_FIELD(f32, 0x10) = field10;
        if (field70 == 1) {
            UNIT_FIELD(f32, 0x0C) = func_000F3428(D_800E7AB9, field08, field10);
        } else {
            UNIT_FIELD(f32, 0x0C) = func_000F315C(D_800E7AB9, output08, output10);
        }
    }
    if ((UNIT_FIELD(u8, 0xB8) & 0xF0) != 0x30) {
        UNIT_FIELD(u8, 0xB8) = 0x30;
    }
    UNIT_FIELD(u8, 0xB9) = 2;
}

s32 func_00128AD0(RuntimeUnit *unit)
{
    f32 position[3];
    f32 minimum;
    f32 radius;
    s32 best;
    s32 *cursor;
    s32 index;

    if (UNIT_FIELD(s32 *, 0xA8) == 0)
        return -1;

    minimum = 4050.0f;
    radius = D_801F3A38 * 1.8f;
    best = -1;
    if (UNIT_FIELD(u32, 0x00) & 0x2000) {
        position[0] = UNIT_FIELD(f32, 0x28);
        position[1] = UNIT_FIELD(f32, 0x2C);
        position[2] = UNIT_FIELD(f32, 0x30);
    } else {
        position[0] = UNIT_FIELD(f32, 0x08);
        position[1] = UNIT_FIELD(f32, 0x0C);
        position[2] = UNIT_FIELD(f32, 0x10);
    }

    cursor = UNIT_FIELD(s32 *, 0xA8);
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

void func_00128BF4(RuntimeUnit *unit, s32 index, s32 mode)
{
    u32 flags;

    UNIT_FIELD(u32, 0x00) |= 0x2000;
    func_001072B8(unit);
    if (mode == 0) {
        u8 field91 = UNIT_FIELD(u8, 0x91);
        f32 field18 = UNIT_FIELD(f32, 0x18);

        UNIT_FIELD(u8, 0x98) = field91;
        UNIT_FIELD(f32, 0x9C) = field18;
    }

    flags = UNIT_FIELD(u32, 0x00);
    /* Keep this assignment before the byte/word literals: its shorter
       compiler lifetime restores the retail saved-register allocation.
       The pinned scheduler emits the store in its retail instruction position. */
    UNIT_FIELD(s32, 0x84) = index;
    UNIT_FIELD(u8, 0x91) = 1;
    UNIT_FIELD(u8, 0x20) = 1;
    UNIT_FIELD(s32, 0x24) = 1;
    flags &= ~4;
    flags &= ~0x200;
    UNIT_FIELD(u32, 0x00) = flags;

    if (mode == 0) {
        f32 field08 = UNIT_FIELD(f32, 0x08);
        f32 field0C = UNIT_FIELD(f32, 0x0C);
        f32 field10 = UNIT_FIELD(f32, 0x10);
        s32 field14 = UNIT_FIELD(s32, 0x14);

        UNIT_FIELD(f32, 0x28) = field08;
        UNIT_FIELD(f32, 0x2C) = field0C;
        UNIT_FIELD(f32, 0x30) = field10;
        UNIT_FIELD(s32, 0x58) = field14;
    }

    UNIT_FIELD(f32, 0x4C) = g_map_unit_ptrs[UNIT_FIELD(s32, 0x84)]->pos[0];
    UNIT_FIELD(f32, 0x50) = g_map_unit_ptrs[UNIT_FIELD(s32, 0x84)]->pos[1];
    UNIT_FIELD(f32, 0x54) = g_map_unit_ptrs[UNIT_FIELD(s32, 0x84)]->pos[2];
    UNIT_FIELD(s32, 0x64) = g_map_unit_ptrs[UNIT_FIELD(s32, 0x84)]->map_cell;
}

void func_00128D18(u32 *u) {
    D_801B2B78(u);
    *u &= ~0x2000;
}
