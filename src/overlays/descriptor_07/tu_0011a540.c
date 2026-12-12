#include "common/syncprintf.h"
#include "common/types.h"
#include "game/map_unit.h"
#include "game/route_record.h"

typedef float f32;

typedef double f64;

typedef struct RuntimeUnit {
    unsigned char padding_00_A4[0xA4];
    RouteRecord *route;
} RuntimeUnit;

#define MAP_UNIT(unit) ((MapUnit *)(unit))

extern char D_801EE3D0[];
extern struct {
    u8 pad[0x32];
    u8 b32;
} g_scenario_resource_containers;
extern u16 D_801F36D8[][32];
extern f32 D_801F0D98;
extern f32 D_801F0D9C;
extern f32 D_801F0DA0;
extern f32 D_801F0DA4;
extern char D_801EE3EC[];

extern void *resource_alloc(u32 bytes);
extern void *resource_free(void *pointer);
extern double __builtin_fsqrt(double);
extern f32 func_0002CB80(f32 x, f32 z);
extern void *func_000016C4(void *pointer);

static void func_0011A540(float *x, float *y, float *coefficient, s32 count)
{
    float *width = resource_alloc(count * sizeof(float));
    float *slope = resource_alloc(count * sizeof(float));
    s32 i;

    if ((width == 0) | (slope == 0))
        func_00023940(D_801EE3D0);

    /* The endpoint coefficients are zero. Eliminate forwards, then substitute backwards. */
    coefficient[0] = 0.0f;
    coefficient[count - 1] = 0.0f;
    for (i = 0; i < count - 1; i++) {
        width[i] = x[i + 1] - x[i];
        slope[i + 1] = (y[i + 1] - y[i]) / width[i];
    }
    coefficient[1] = slope[2] - slope[1] - width[0] * coefficient[0];
    slope[1] = 2.0f * (x[2] - x[0]);
    for (i = 1; i < count - 2; i++) {
        float ratio = width[i] / slope[i];
        coefficient[i + 1] = slope[i + 2] - slope[i + 1] - coefficient[i] * ratio;
        slope[i + 1] = 2.0f * (x[i + 2] - x[i]) - width[i] * ratio;
    }
    coefficient[count - 2] -= width[count - 2] * coefficient[count - 1];
    for (i = count - 2; i > 0; i--)
        coefficient[i] = (coefficient[i] - width[i] * coefficient[i + 1]) / slope[i];

    resource_free(width);
    resource_free(slope);
}

f32 func_0011A778(f32 t, f32 *x, f32 *y, f32 *m, s32 n)
{
    s32 lo = 0;
    s32 hi = n - 1;
    s32 mid;
    f32 h;
    f32 a;
    f32 b;
    f32 d;
    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (x[mid] < t) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    lo -= lo > 0;
    d = t - x[lo];
    b = m[lo + 1];
    a = m[lo];
    h = x[lo + 1] - x[lo];
    return (((b - a) * d / h + a * 3.0f) * d + ((y[lo + 1] - y[lo]) / h - (a + a + b) * h)) * d + y[lo];
}

void func_0011A850(float *distance, float *x, float *z, float *x_coefficients,
                   float *z_coefficients, s32 count)
{
    s32 i;

    distance[0] = 0.0f;
    for (i = 1; i < count; ++i) {
        float dx = x[i] - x[i - 1];
        float dz = z[i] - z[i - 1];
        distance[i] = (double)distance[i - 1] + __builtin_fsqrt((double)(dx * dx + dz * dz));
    }
    for (i = 1; i < count; ++i) {
        float *end = (float *)((u32)count * 4 + (u32)distance);
        distance[i] /= end[-1];
    }
    func_0011A540(distance, x, x_coefficients, count);
    func_0011A540(distance, z, z_coefficients, count);
}

static inline float sample_coordinate(float value, float *knots, float *points,
                                      float *coefficients, s32 count)
{
    s32 lo = 0;
    s32 hi = count - 1;
    float span, offset;

    while (lo < hi) {
        s32 mid = (lo + hi) / 2;
        if (knots[mid] < value)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo > 0)
        --lo;
    span = knots[lo + 1] - knots[lo];
    offset = value - knots[lo];
    return ((((coefficients[lo + 1] - coefficients[lo]) * offset / span
            + coefficients[lo] * 3.0f) * offset
           + ((points[lo + 1] - points[lo]) / span
              - (2.0f * coefficients[lo] + coefficients[lo + 1]) * span)) * offset + points[lo]);
}

void func_0011A9B8(float value, float *x_out, float *z_out, float *knots,
                   float *x, float *z, float *x_coefficients,
                   float *z_coefficients, s32 count)
{
    *x_out = sample_coordinate(value, knots, x, x_coefficients, count);
    *z_out = sample_coordinate(value, knots, z, z_coefficients, count);
}

void func_0011AB74(f32 value, RuntimeUnit *unit, f32 *firstOut, f32 *secondOut)
{
    RouteRecord *record = unit->route;
    /* Preserve the record re-reads while forming the outgoing stack fields. */
    func_0011A9B8(value, firstOut, secondOut, record->field08,
        record->field00,
        unit->route->field04,
        unit->route->field0C,
        unit->route->field10,
        unit->route->field14);
}

static s32 func_0011ABD4(struct RuntimeUnit *unit, s32 cell)
{
    s32 ties = 0;
    s32 sum_y = 0;
    s32 sum_x = 0;
    s32 found = 0;
    s32 base_x = cell % 64 * 4;
    s32 base_y = cell / 64 * 4;
    u16 best = 0xFFFF;
    u8 *map = (u8 *)((s32 *)&g_scenario_resource_containers)[g_scenario_resource_containers.b32];
    s32 result = base_y * 256 + base_x;
    u16 *cost = D_801F36D8[MAP_UNIT(unit)->unit_kind];
    s32 x;
    s32 y;
    for (x = 0; x < 4; x++) {
        for (y = 0; y < 4; y++) {
            s32 offset = ((base_y + y) << 8) + (base_x + x);
            u16 tile_cost = cost[map[offset]];
            if (tile_cost < best) {
                ties = 0;
                sum_y = 0;
                sum_x = 0;
                best = tile_cost;
                result = offset;
                found = 1;
            } else if (tile_cost == best) {
                ties++;
                sum_x += x;
                sum_y += y;
                found = 1;
            }
        }
    }
    if (!found) {
        result = ((base_y << 8) | 0x101) + base_x;
    } else if (ties != 0) {
        result = ((base_y + sum_y / (ties + 1)) << 8) + (base_x + sum_x / (ties + 1));
    }
    return result;
}

f32 func_0011AD7C(RouteRecord *s)
{
    f32 k = 0.01f;
    f32 x;
    f32 z;
    func_0011A9B8(k, &x, &z, s->field08, s->field00, s->field04, s->field0C, s->field10, s->field14);
    k = k / func_0002CB80(x - *s->field00, z - *s->field04);
    k *= 45.0f;
    return k / 3840.0f;
}

float func_0011AE34(RouteRecord *record)
{
    float k = 0.01f;
    float x;
    float z;
    func_0011A9B8(k, &x, &z, record->field08, record->field00, record->field04,
        record->field0C, record->field10, record->field14);
    return k / func_0002CB80(x - *record->field00, z - *record->field04);
}

void func_0011AECC(RuntimeUnit *unit)
{
    s32 *route = (s32 *)MAP_UNIT(unit)->runtime_68;
    s32 count = 0;
    s32 i;
    s32 pointIndex;
    s32 phaseCount;
    RouteRecord *record;
    f32 lowX, lowZ, spanX, spanZ;
    f32 *x, *z, *distance, *x_coefficients, *z_coefficients;
    f32 sample_x, sample_z;
    f32 *x_target;
    f32 *target_end;

    if (route[0] != -1) {
        do {
            ++count;
        } while (route[count] != -1);
    }
    if (count < 3)
        return;

    record = resource_alloc(sizeof(*record));
    if (record == 0)
        func_00023940(D_801EE3EC);
    lowX = D_801F0D98;
    lowZ = D_801F0D9C;
    spanX = D_801F0DA0 - lowX;
    spanZ = D_801F0DA4 - lowZ;
    record->field00 = resource_alloc(count * sizeof(f32));
    record->field04 = resource_alloc(count * sizeof(f32));
    record->field08 = resource_alloc(count * sizeof(f32));
    record->field0C = resource_alloc(count * sizeof(f32));
    record->field10 = resource_alloc(count * sizeof(f32));
    record->field00[0] = MAP_UNIT(unit)->pos[0];
    record->field04[0] = MAP_UNIT(unit)->pos[2];

    pointIndex = 1;
    while (pointIndex < count) {
        /* The real route argument is consumed before the returned point. */
        s32 point = route[pointIndex];
        point = func_0011ABD4(unit, point);
        record->field00[pointIndex] = lowX + (f32)(point % 256) * spanX / 256.0f + spanX / 512.0f;
        record->field04[pointIndex] = lowZ + (f32)(point / 256) * spanZ / 256.0f + spanZ / 512.0f;
        ++pointIndex;
    }
    if (MAP_UNIT(unit)->bytes_90[1] == 1 && (s32)MAP_UNIT(unit)->words_7c[2] != -1) {
        /* The existing source float is consumed before destination setup. */
        x_target = MAP_UNIT(unit)->dest_pos;
        record->field00[pointIndex - 1] = *x_target;
        record->field04[pointIndex - 1] = MAP_UNIT(unit)->dest_pos[2];
    } else {
        MapUnit *point;
        u32 x_address;
        x_target = record->field00;
        /* Form the real address separately, then advance its pointer. */
        x_address = (u32)pointIndex * 4 + (u32)x_target;
        x_target = (f32 *)x_address;
        point = (MapUnit *)((u8 *)unit + ((s32)MAP_UNIT(unit)->word_24 - 1) * sizeof(point->waypoint_pos));
        x_target[-1] = point->waypoint_pos[0];
        {
            target_end = record->field04;
            point = (MapUnit *)((u8 *)unit + ((s32)MAP_UNIT(unit)->word_24 - 1) * sizeof(point->waypoint_pos));
            target_end[pointIndex - 1] = point->waypoint_pos[2];
        }
    }

    {
        f32 *captured_z = record->field04;
        distance = record->field08;
        x = record->field00;
        z = captured_z;
    }
    x_coefficients = record->field0C;
    z_coefficients = record->field10;
    record->field14 = count;
    phaseCount = count;
    distance[0] = 0.0f;
    for (i = 1; i < phaseCount; ++i) {
        f32 dx = x[i] - x[i - 1];
        f32 dz = z[i] - z[i - 1];
        distance[i] = (f64)distance[i - 1] + __builtin_fsqrt((f64)(dx * dx + dz * dz));
    }
    for (i = 1; i < phaseCount; ++i) {
        /* KMC requires the offset operand first here. */
        target_end = (f32 *)((u32)phaseCount * 4 + (u32)distance);
        distance[i] /= target_end[-1];
    }
    func_0011A540(distance, x, x_coefficients, phaseCount);
    func_0011A540(distance, z, z_coefficients, phaseCount);
    {
        f32 value = 0.01f;
        record->field1C = 0.0f;
        func_0011A9B8(value, &sample_x, &sample_z, record->field08,
            record->field00, record->field04, record->field0C, record->field10, record->field14);
        value = func_0002CB80(sample_x - record->field00[0], sample_z - record->field04[0]);
        value = 0.01f / value;
        value = value * 45.0f / 3840.0f;
        record->field18 = value;
    }
    unit->route = record;
}

void func_0011B344(RuntimeUnit *owner)
{
    if (owner->route != 0) {
        if (owner->route->field00 != 0) {
            func_000016C4(owner->route->field00);
            owner->route->field00 = 0;
        }
        if (owner->route->field04 != 0) {
            func_000016C4(owner->route->field04);
            owner->route->field04 = 0;
        }
        if (owner->route->field08 != 0) {
            func_000016C4(owner->route->field08);
            owner->route->field08 = 0;
        }
        if (owner->route->field0C != 0) {
            func_000016C4(owner->route->field0C);
            owner->route->field0C = 0;
        }
        if (owner->route->field10 != 0) {
            func_000016C4(owner->route->field10);
            owner->route->field10 = 0;
        }
    }
    if (owner->route != 0) {
        func_000016C4(owner->route);
        owner->route = 0;
    }
}
