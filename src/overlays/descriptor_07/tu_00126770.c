#include "common/types.h"
#include "game/army_records.h"
#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"
#include "game/unit_cleanup.h"
#include "game/unit_record_lookup.h"

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

typedef double f64;

extern u8 g_scenario_resource_containers[];
extern u8 D_800E7AB9;
extern u16 D_801F36D8[];
extern u16 D_801F3758[];
/* The second dimension records the observed byte-row stride only. */
extern u8 D_801EB520[][32];
extern f32 D_801F0D98;
extern f32 D_801F0D9C;
extern f32 D_801F0DA0;
extern f32 D_801F0DA4;
extern f64 D_801EE780;
extern f64 D_801EE788;
extern f64 D_801EE790;
extern f64 D_801EE798;
extern f64 D_801EE7A0;
extern f64 D_801EE7A8;
extern f64 D_801EE7B0;
extern f64 D_801EE7B8;
extern f64 D_801EE7C0;
extern f64 D_801EE7C8;
extern f32 D_801F3A38;
extern s8 D_801F1039[];
extern u16 D_801F1042[];
extern u8 D_801F1052[];

extern s32 map_unit_find_legion_slot(void *unit);
extern s32 func_0012E950(s32 index);
extern f32 func_800907F0(f32 value);
extern f32 func_80092DB0(f32 value);
extern s32 func_801DBE74(RuntimeUnit *unit);
extern void func_801D376C(RuntimeUnit *unit);
extern void func_00106F34(RuntimeUnit *unit);
extern f32 func_8009CFE0(f32, f32);

#define FIELD(p, type, offset) (*(type *)((u8 *)(p) + (offset)))

/* Keep the original eleven-byte group stride and unchecked row/member
 * results. The native switch table covers selectors 1 through 8.
 *
 * The working floats are shared across cases to preserve GCC 2.7 allocation.
 * The first three cases keep a named zero comparison boundary; case 4 has
 * its own leader value. Once the heading is formed, base/difference hold
 * the actual zero boundary and unit increment for lower normalization. */
static f32 func_00126770(RuntimeUnit *first, RuntimeUnit *unit)
{
    f32 base, leaderHeading, difference, result, normalizationFloor;
    s32 row = func_0012E968(first);
    s32 member = map_unit_find_legion_slot(first);
    LegionRecord *group = &g_legion_records[row];
    MapUnit *leader = g_map_unit_ptrs[func_0012E950(group->squads[0])];
    if (leader->flags & 0xC000)
        return FIELD(unit, f32, 0xAC);
    switch (group->formation) {
    case 1:
    case 7:
    case 8:
    {
        if (FIELD(unit, u32, 0) & 2)
            base = FIELD(unit, f32, 0x18);
        else
            base = leader->angle - 0.5f;
        normalizationFloor = 0.0f;
        if (base < normalizationFloor)
            base += 1.0f;
        leaderHeading = leader->angle;
        difference = base - leaderHeading;
        if (difference < normalizationFloor)
            difference += 1.0f;
        difference -= 0.5f;
        if (difference < normalizationFloor)
            difference += 1.0f;
        base = 1.0f;
        result = base - difference + leaderHeading;
        if (result < normalizationFloor) {
            difference = 1.0f;
            base = normalizationFloor;
            do {
                result += difference;
            } while (result < base);
        }
        while (1.0f <= result)
            result -= 1.0f;
        return result;
    }
    case 2:
minusEighth:
    {
        if (FIELD(unit, u32, 0) & 2)
            base = FIELD(unit, f32, 0x18);
        else
            base = leader->angle - 0.5f;
        normalizationFloor = 0.0f;
        if (base < normalizationFloor)
            base += 1.0f;
        leaderHeading = leader->angle;
        difference = base - leaderHeading;
        if (difference < normalizationFloor)
            difference += 1.0f;
        difference -= 0.5f;
        if (difference < normalizationFloor)
            difference += 1.0f;
        base = 0.125f;
        base = difference - base;
        result = 1.125f - base + leaderHeading;
        if (result < normalizationFloor) {
            difference = 1.0f;
            base = normalizationFloor;
            do {
                result += difference;
            } while (result < base);
        }
        while (1.0f <= result)
            result -= 1.0f;
        return result;
    }
    case 3:
plusEighth:
    {
        if (FIELD(unit, u32, 0) & 2)
            base = FIELD(unit, f32, 0x18);
        else
            base = leader->angle - 0.5f;
        normalizationFloor = 0.0f;
        if (base < normalizationFloor)
            base += 1.0f;
        leaderHeading = leader->angle;
        difference = base - leaderHeading;
        if (difference < normalizationFloor)
            difference += 1.0f;
        difference -= 0.5f;
        if (difference < normalizationFloor)
            difference += 1.0f;
        base = 0.125f;
        base = difference + base;
        result = 0.875f - base + leaderHeading;
        if (result < normalizationFloor) {
            difference = 1.0f;
            base = normalizationFloor;
            do {
                result += difference;
            } while (result < base);
        }
        while (1.0f <= result)
            result -= 1.0f;
        return result;
    }
    case 4:
    {
        f32 quarterLeaderHeading;
        if (FIELD(unit, u32, 0) & 2)
            base = FIELD(unit, f32, 0x18);
        else
            base = leader->angle - 0.25f;
        if (base < 0.0f)
            base += 1.0f;
        quarterLeaderHeading = leader->angle;
        difference = base - quarterLeaderHeading;
        if (difference < 0.0f)
            difference += 1.0f;
        base = 1.0f;
        result = base - difference + quarterLeaderHeading;
        if (result < 0.0f) {
            difference = 1.0f;
            base = 0.0f;
            do {
                result += difference;
            } while (result < base);
        }
        while (1.0f <= result)
            result -= 1.0f;
        return result;
    }
    case 5:
    case 6:
        if ((member == 1) | (member == 3))
            goto minusEighth;
        goto plusEighth;
    default:
        if ((member == 1) | (member == 3))
            goto plusEighth;
        goto minusEighth;
    }
}

/* Returning the shared row preserves its actual lifetime through the
 * compatibility lookup. No row or map capacity is inferred. */
static inline u16 *select_unit_row(RuntimeUnit *unit)
{
    s32 type = FIELD(unit, s32, 0x70);
    if (type == 1)
        return D_801F3758;
    if (type == 7)
        return D_801F3758;
    return (u16 *)((u32)D_801F36D8 + (type << 6));
}

/* Keep the countdown computation within each actual movement path; the
 * compiler shares its flag tail while retaining both float comparisons. */
static inline void update_expiry(RuntimeUnit *unit, f32 step)
{
    f32 remaining = FIELD(unit, f32, 0xB0) - step;
    FIELD(unit, f32, 0xB0) = remaining;
    if (remaining < 0.0f) {
        u32 flags = FIELD(unit, u32, 0x00);
        u32 cleared = flags & ~0x1000U;
        FIELD(unit, u32, 0x00) = cleared;
        if (flags & 0x40)
            FIELD(unit, u32, 0x00) = cleared | 0x10000;
        if (FIELD(unit, u32, 0x00) & 0x80)
            FIELD(unit, u32, 0x00) |= 0x8000;
    }
}

void func_00126D24(RuntimeUnit *unit)
{
    f32 angle = FIELD(unit, f32, 0xAC) * 6.2831855f;
    f32 step = 0.1171875f;
    f32 dx = func_800907F0(angle) * step;
    f32 dz = -(func_80092DB0(angle) * step);
    f32 x = FIELD(unit, f32, 0x08) + dx;
    f32 z = FIELD(unit, f32, 0x10) + dz;
    u16 *row;
    u8 *map;
    f32 lowX, highX, lowZ, highZ;
    f32 inside;
    s32 index;

    row = select_unit_row(unit);
    map = *(u8 **)(g_scenario_resource_containers + g_scenario_resource_containers[0x33] * 4);

    /* Keep the observed floating status and ordered comparisons. In
     * particular, an unordered coordinate does not enter the map reads. */
    index = 0;
    lowX = D_801F0D98;
    if (lowX < x) {
        highX = D_801F0DA0;
        if (x < highX) {
            lowZ = D_801F0D9C;
            if (lowZ < z) {
                highZ = D_801F0DA4;
                if (z < highZ) {
                    f32 gridZ = ((FIELD(unit, f32, 0x10) + dz) - lowZ) * 64.0f / (highZ - lowZ);
                    f32 gridX = ((FIELD(unit, f32, 0x08) + dx) - lowX) * 64.0f / (highX - lowX);
                    index = ((s32)gridZ << 6) + (s32)gridX;
                    inside = 1.0f;
                    goto bounds_ready;
                }
            }
        }
    }
    inside = 0.0f;
bounds_ready:
    if (inside != 0.0f) {
        u8 cell = map[index];
        if (row[cell] != 0xFFFF && D_801EB520[map[FIELD(unit, s32, 0x14)]][cell] == 0) {
            f32 height;
            f32 newZ;
            FIELD(unit, f32, 0x08) += dx;
            newZ = FIELD(unit, f32, 0x10) + dz;
            FIELD(unit, f32, 0x10) = newZ;
            if (FIELD(unit, s32, 0x70) == 1)
                height = func_801A66C8(D_800E7AB9, FIELD(unit, f32, 0x08), newZ);
            else
                height = func_801A63FC(D_800E7AB9, FIELD(unit, f32, 0x08), newZ);
            FIELD(unit, f32, 0x0C) = height;
            FIELD(unit, s32, 0x14) = index;
            update_expiry(unit, step);
            goto remaining_ready;
        }
    }
    update_expiry(unit, step);
remaining_ready:
    if (FIELD(unit, u32, 0x00) & 0x1000)
        return;
    func_001072B8(unit);
    if (!(FIELD(unit, u32, 0x00) & 8) && func_801DBE74(unit) != 0)
        return;
    if (FIELD(unit, u8, 0x91) == 1 && FIELD(unit, s32, 0x84) != -1) {
        FIELD(unit, s32, 0x84) = -1;
        func_801D376C(unit);
        if (FIELD(unit, s32, 0x84) != -1)
            return;
    }
    if ((FIELD(unit, u32, 0x00) & 0x206) == 6) {
        if (FIELD(unit, s32, 0x24) == FIELD(unit, u8, 0x20)) {
            s32 position = FIELD(unit, s32, 0x24) - 1;
            MapUnit *other = g_map_unit_ptrs[FIELD(unit, s32, 0x80)];
            RuntimeUnit *point = (RuntimeUnit *)((u8 *)unit + position * 12);
            f32 gridZ, gridX;
            f32 lowerZ, lowerX;
            FIELD(point, f32, 0x28) = other->pos[0];
            FIELD(point, f32, 0x30) = other->pos[2];
            FIELD(point, f32, 0x2C) = other->pos[1];
            lowerZ = D_801F0D9C;
            gridZ = (FIELD(point, f32, 0x30) - lowerZ) * 64.0f / (D_801F0DA4 - lowerZ);
            lowerX = D_801F0D98;
            gridX = (FIELD(point, f32, 0x28) - lowerX) * 64.0f / (D_801F0DA0 - lowerX);
            FIELD(unit, s32, 0x58 + position * 4) = ((s32)gridZ << 6) + (s32)gridX;
            /* The accepted full helper reads only the unit argument. Its
             * residual a1/a2/a3 values are not additional callee inputs. */
            func_00106F34(unit);
        }
    }
}

static __inline__ f32 wrap_once(f64 wide)
{
    f32 floor = 0.0f;
    f32 value = (f32)wide;
    if (value < floor)
        value += 1.0f;
    if (value >= 1.0f)
        value -= 1.0f;
    return value;
}

void func_00127154(s32 first_index, s32 second_index, s32 mode)
{
    MapUnit *unit = g_map_unit_ptrs[second_index];
    MapUnit *other = g_map_unit_ptrs[first_index];
    /* The real result/division/result phases share this working float.
     * Separate scalars change the native register choices. */
    f32 first, second, base, value;
    /* Reuse the actual divisor and fallback-conversion phases. */
    f64 double_work;
    s32 slot;

    if (unit->flags & 2)
        func_001072B8(unit);
    if (other->flags & 2)
        func_001072B8(other);
    unit->flags |= 0x1000;
    second = unit->pos[0] - other->pos[0];
    first = other->pos[2] - unit->pos[2];
    if (second == 0.0f) {
        if (0.0f < first)
            base = 0.25f;
        else if (first < 0.0f)
            base = 0.75f;
        else
            base = 0.0f;
    } else if (first == 0.0f) {
        if (0.0f < second)
            base = 0.0f;
        else if (second < 0.0f)
            base = 0.5f;
        else
            base = 0.0f;
    } else {
        base = (f32)((f64)func_8009CFE0(first, second) / (double_work = D_801EE780));
    }
    while (base < 0.0f)
        base += 1.0f;
    while (base >= 1.0f)
        base -= 1.0f;
    {
        f32 difference, scaled;
        f64 converted;
        difference = unit->angle - base;
        while (difference < 0.0f)
            difference += 1.0f;
        while (difference >= 1.0f)
            difference -= 1.0f;
        converted = (f64)difference;
        /* Keep the single-step normalization in each real range arm.
         * A common inline call shares float constants across the lower loop
         * and changes the emitted instructions. */
        if (D_801EE788 < converted && converted < D_801EE790)
            value = wrap_once(D_801EE798 - converted);
        else {
            double_work = (f64)difference;
            value = wrap_once(D_801EE7A0 - double_work);
        }
        value += base;
        while (value < 0.0f)
            value += 1.0f;
        while (value >= 1.0f)
            value -= 1.0f;
        scaled = D_801F3A38 * 1.5f;
        unit->floats_ac[0] = value;
        unit->bytes_b4[0] = first_index;
        unit->floats_ac[1] = scaled;
    }
    if ((other->flags & 0xC0) == 0x40)
        unit->floats_ac[0] = func_00126770((RuntimeUnit *)other, (RuntimeUnit *)unit);
    for (slot = 0; slot < 8; ++slot) {
        if (D_801F1039[slot] == unit->squad_index)
            break;
    }
    if (slot != 8) {
        D_801F1039[slot] = -1;
        D_801F1042[slot] = 0xFFFF;
        D_801F1052[slot] = 0;
    }
    if (mode) {
        f32 difference, scaled;
        other->flags |= 0x1000;
        value = unit->floats_ac[1];
        value /= 2.0f;
        base = (f32)((f64)base - D_801EE7A8);
        unit->floats_ac[1] = value;
        while (base < 0.0f)
            base += 1.0f;
        while (base >= 1.0f)
            base -= 1.0f;
        difference = other->angle - base;
        if (difference < 0.0f)
            difference += 1.0f;
        if (D_801EE7B0 < (f64)difference && (f64)difference < D_801EE7B8) {
            value = (f32)(D_801EE7C0 - (f64)difference);
            while (value < 0.0f)
                value += 1.0f;
            while (value >= 1.0f)
                value -= 1.0f;
        } else {
            value = (f32)(D_801EE7C8 - (f64)difference);
        }
        value += base;
        while (value < 0.0f)
            value += 1.0f;
        while (value >= 1.0f)
            value -= 1.0f;
        other->floats_ac[0] = value;
        scaled = unit->floats_ac[1];
        other->bytes_b4[0] = second_index;
        other->floats_ac[1] = scaled;
        if ((unit->flags & 0xC0) == 0x40)
            other->floats_ac[0] = func_00126770((RuntimeUnit *)unit, (RuntimeUnit *)other);
        for (slot = 0; slot < 8; ++slot) {
            if (D_801F1039[slot] == other->squad_index)
                break;
        }
        if (slot != 8) {
            D_801F1039[slot] = -1;
            D_801F1042[slot] = 0xFFFF;
            D_801F1052[slot] = 0;
        }
    }
}
