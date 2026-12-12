#include "common/types.h"

typedef float f32;

typedef double f64;

extern f64 D_80239510[];
extern f64 D_80239568[];
extern const double D_80239360;

float __builtin_sqrtf(float value);
void *resource_alloc(u32 bytes);
void *resource_free(void *pointer);

void func_002A1860(f32 *x, f32 *y, f32 *z, s16 n) {
    s32 i;
    f64 t;
    z[0] = 0.0f;
    z[n - 1] = 0.0f;
    for (i = 0; i < n - 1; i++) {
        D_80239510[i] = x[i + 1] - x[i];
        D_80239568[(i + 1) - 1] = (y[i + 1] - y[i]) / D_80239510[i];
    }
    z[1] = D_80239568[(2) - 1] - D_80239568[(1) - 1] - D_80239510[0] * z[0];
    D_80239568[(1) - 1] = 2.0f * (x[2] - x[0]);
    for (i = 1; i < n - 2; i++) {
        t = D_80239510[i] / D_80239568[(i) - 1];
        z[i + 1] = D_80239568[(i + 2) - 1] - D_80239568[(i + 1) - 1] - z[i] * t;
        D_80239568[(i + 1) - 1] = 2.0f * (x[i + 2] - x[i]) - D_80239510[i] * t;
    }
    z[n - 2] -= D_80239510[n - 2] * z[n - 1];
    for (i = n - 2; i > 0; i--) {
        z[i] = (z[i] - D_80239510[i] * z[i + 1]) / D_80239568[(i) - 1];
    }
}

f32 func_002A1AA4(f32 t, f32 *x, f32 *y, f32 *m, s16 n) {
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

void func_002A1B7C(float *distance, float *x, float *y, float *coeff_x, float *coeff_y, s16 count)
{
    s32 i;
    distance[0] = 0.0f;
    for (i = 1; i < count; i++) {
        float dx = x[i] - x[i-1];
        float dy = y[i] - y[i-1];
        distance[i] = distance[i-1] + __builtin_sqrtf(dx * dx + dy * dy);
    }
    for (i = 1; i < count; i++)
        distance[i] /= distance[count-1];
    func_002A1860(distance, x, coeff_x, count);
    func_002A1860(distance, y, coeff_y, count);
}

static inline f32 SplineFA5(f32 x, f32 *t, f32 *y, f32 *m, s16 n) {
    s32 lo = 0;
    s32 hi = n - 1;
    s32 mid;
    f32 d;
    f32 h;
    while (lo < hi) {
        mid = (lo + hi) / 2;
        if (t[mid] < x) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    lo -= lo > 0;
    d = x - t[lo];
    h = t[lo + 1] - t[lo];
    return ((((m[lo + 1] - m[lo]) * d) / h + m[lo] * 3.0f) * d +
            ((y[lo + 1] - y[lo]) / h - (2.0f * m[lo] + m[lo + 1]) * h)) * d + y[lo];
}

static void func_002A1CF4(f32 x, f32 *outA, f32 *outB, f32 *t, f32 *yA, f32 *yB, f32 *mA, f32 *mB, s16 n) {
    *outA = SplineFA5(x, t, yA, mA, n);
    *outB = SplineFA5(x, t, yB, mB, n);
}

void func_002A1EC4(f32 *out_x, f32 *out_y, s16 samples, s16 count, f32 *x, f32 *y)
{
    s16 sample;
    s32 i;
    f32 *distance, *coeff_x, *coeff_y;

    if (count == 2) {
        f32 step_x = (x[1] - x[0]) / samples;
        f32 step_y = (y[1] - y[0]) / samples;
        out_x[0] = x[0];
        out_y[0] = y[0];
        for (sample = 1; sample < samples; sample++) {
            out_x[sample] = out_x[sample - 1] + step_x;
            out_y[sample] = out_y[sample - 1] + step_y;
        }
    } else {
        distance = resource_alloc(count * sizeof(f32));
        coeff_x = resource_alloc(count * sizeof(f32));
        coeff_y = resource_alloc(count * sizeof(f32));
        distance[0] = 0.0f;
        for (i = 1; i < count; i++) {
            f32 dx = x[i] - x[i-1];
            f32 dy = y[i] - y[i-1];
            distance[i] = distance[i-1] + __builtin_sqrtf(dx * dx + dy * dy);
        }
        for (i = 1; i < count; i++)
            distance[i] /= distance[count-1];
        func_002A1860(distance, x, coeff_x, count);
        func_002A1860(distance, y, coeff_y, count);
        for (sample = 0; sample < samples; sample++) {
            func_002A1CF4(D_80239360 / samples * sample, out_x, out_y, distance,
                          x, y, coeff_x, coeff_y, count);
            out_x++;
            out_y++;
        }
        resource_free(distance);
        resource_free(coeff_x);
        resource_free(coeff_y);
    }
}
