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

/* Keep the original eleven-byte group stride and unchecked row/member
 * results. The native switch table covers selectors 1 through 8.
 *
 * The working floats are shared across cases to preserve GCC 2.7 allocation.
 * The first three cases keep a named zero comparison boundary; case 4 has
 * its own leader value. Once the heading is formed, base/difference hold
 * the actual zero boundary and unit increment for lower normalization. */
static f32 func_00126770(RuntimeUnit *first, MapUnit *unit)
{
    f32 base, leaderHeading, difference, result, normalizationFloor;
    s32 row = func_0012E968(first);
    s32 member = map_unit_find_legion_slot(first);
    LegionRecord *group = &g_legion_records[row];
    MapUnit *leader = g_map_unit_ptrs[func_0012E950(group->squads[0])];
    if (leader->flags & 0xC000)
        return unit->floats_ac[0];
    switch (group->formation) {
    case 1:
    case 7:
    case 8:
    {
        if (unit->flags & 2)
            base = unit->angle;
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
        if (unit->flags & 2)
            base = unit->angle;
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
        if (unit->flags & 2)
            base = unit->angle;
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
        if (unit->flags & 2)
            base = unit->angle;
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
static inline u16 *select_unit_row(MapUnit *unit)
{
    s32 type = unit->unit_kind;
    if (type == 1)
        return D_801F3758;
    if (type == 7)
        return D_801F3758;
    return (u16 *)((u32)D_801F36D8 + (type << 6));
}

/* Keep the countdown computation within each actual movement path; the
 * compiler shares its flag tail while retaining both float comparisons. */
static inline void update_expiry(MapUnit *unit, f32 step)
{
    f32 remaining = unit->floats_ac[1] - step;
    unit->floats_ac[1] = remaining;
    if (remaining < 0.0f) {
        u32 flags = unit->flags;
        u32 cleared = flags & ~MAP_UNIT_FLAG_NO_DORMANT;
        unit->flags = cleared;
        if (flags & MAP_UNIT_FLAG_LEGION_FOLLOWER)
            unit->flags = cleared | 0x10000;
        if (unit->flags & MAP_UNIT_FLAG_LEGION_ANCHOR)
            unit->flags |= 0x8000;
    }
}

void func_00126D24(RuntimeUnit *runtime)
{
    MapUnit *unit = (MapUnit *)runtime;
    f32 angle = unit->floats_ac[0] * 6.2831855f;
    f32 step = 0.1171875f;
    f32 dx = func_800907F0(angle) * step;
    f32 dz = -(func_80092DB0(angle) * step);
    f32 x = unit->pos[0] + dx;
    f32 z = unit->pos[2] + dz;
    u16 *row;
    u8 *map;
    f32 lowX, highX, lowZ, highZ;
    f32 inside;
    s32 index;

    row = select_unit_row(unit);
    map = ((u8 **)g_scenario_resource_containers)[g_scenario_resource_containers[0x33]];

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
                    f32 gridZ = ((unit->pos[2] + dz) - lowZ) * 64.0f / (highZ - lowZ);
                    f32 gridX = ((unit->pos[0] + dx) - lowX) * 64.0f / (highX - lowX);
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
        if (row[cell] != 0xFFFF && D_801EB520[map[unit->map_cell]][cell] == 0) {
            f32 height;
            f32 newZ;
            unit->pos[0] += dx;
            newZ = unit->pos[2] + dz;
            unit->pos[2] = newZ;
            if (unit->unit_kind == 1)
                height = func_801A66C8(D_800E7AB9, unit->pos[0], newZ);
            else
                height = func_801A63FC(D_800E7AB9, unit->pos[0], newZ);
            unit->pos[1] = height;
            unit->map_cell = index;
            update_expiry(unit, step);
            goto remaining_ready;
        }
    }
    update_expiry(unit, step);
remaining_ready:
    if (unit->flags & MAP_UNIT_FLAG_NO_DORMANT)
        return;
    func_001072B8(unit);
    if (!(unit->flags & MAP_UNIT_FLAG_PLAYER) && func_801DBE74((RuntimeUnit *)unit) != 0)
        return;
    if (unit->bytes_90[1] == 1 && (s32)unit->words_7c[2] != -1) {
        unit->words_7c[2] = -1;
        func_801D376C((RuntimeUnit *)unit);
        if ((s32)unit->words_7c[2] != -1)
            return;
    }
    if ((unit->flags & 0x206) == 6) {
        if (unit->word_24 == unit->field_20) {
            s32 position = (s32)unit->word_24 - 1;
            MapUnit *other = g_map_unit_ptrs[(s32)unit->words_7c[1]];
            MapUnit *point = (MapUnit *)((u8 *)unit + position * sizeof(unit->waypoint_pos));
            f32 gridZ, gridX;
            f32 lowerZ, lowerX;
            /* The pointer keeps the height store before the grid origin load in KMC. */
            f32 *height = &point->waypoint_pos[1];
            point->waypoint_pos[0] = other->pos[0];
            point->waypoint_pos[2] = other->pos[2];
            *height = other->pos[1];
            lowerZ = D_801F0D9C;
            gridZ = (point->waypoint_pos[2] - lowerZ) * 64.0f / (D_801F0DA4 - lowerZ);
            lowerX = D_801F0D98;
            gridX = (point->waypoint_pos[0] - lowerX) * 64.0f / (D_801F0DA0 - lowerX);
            unit->words_58[position] = ((s32)gridZ << 6) + (s32)gridX;
            func_00106F34((RuntimeUnit *)unit);
        }
    }
}

static inline f32 wrap_once(f64 wide)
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
    unit->flags |= MAP_UNIT_FLAG_NO_DORMANT;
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
        unit->floats_ac[0] = func_00126770((RuntimeUnit *)other, unit);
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
        other->flags |= MAP_UNIT_FLAG_NO_DORMANT;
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
            other->floats_ac[0] = func_00126770((RuntimeUnit *)unit, other);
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
