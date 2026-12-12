#include "common/types.h"
#include "game/combat_draw.h"
#include "game/combat_types.h"
#include "game/scene_projection.h"

static const double D_801D0650;
static const double D_801D0658;
static const double D_801D0660;
static const double D_801D0668;
static const double D_801D0670;
static const double D_801D0678;

static unsigned char *g_battle_class_status_immunity_table;
static u8 *D_801D06D4;
static u8 *D_801D06D8;
static u8 *D_801D06DC;

extern unsigned char *D_801CFCC0;

void func_00020d40(float matrix[4][4], float, float, float, float, float, float, float, float, float);
void guMtxCatF(float first[4][4], float second[4][4], float output[4][4]);
float sinf(float);
float func_00020bf0(float);
extern void func_00023780(void *, unsigned int);
extern double rand_gaussian_cached(void);
extern u32 func_8009DAF4(u32);
extern void *func_80070F30(u32);
extern void *func_8009DBB8(void *, unsigned int);
extern void *func_800712C4(void *);

void func_00210200(float *output, float *point, float matrix[4][4],
                   float *target, float *eye, float *up, float angle)
{
    float view[4][4];
    float position[3];
    float projection_scale, depth;

    func_00020d40(view, eye[0], eye[1], eye[2], target[0], target[1], target[2],
                  up[0], up[1], up[2]);
    guMtxCatF(matrix, view, view);
    {
        float x = point[0], y = point[1], z = point[2];
        position[0] = x * view[0][0] + y * view[1][0] + z * view[2][0] + view[3][0];
        position[1] = x * view[0][1] + y * view[1][1] + z * view[2][1] + view[3][1];
        position[2] = x * view[0][2] + y * view[1][2] + z * view[2][2] + view[3][2];
    }
    /* The half-angle and its projected depth share a temporary in retail. */
    projection_scale = angle * D_801D0650 / D_801D0658;
    depth = position[2] * sinf(projection_scale);
    projection_scale = depth / func_00020bf0(projection_scale);
    output[0] = (D_801D0668 - position[0] * 320.0f / (projection_scale * D_801D0660)) / D_801D0670;
    output[1] = (240.0f - position[1] * 240.0f / projection_scale) / 2.0f;
}

void func_002103EC(CombatDrawVertex *vertex, int xInput, int yInput, int uInput, int vInput)
{
    short x = xInput;
    short y = yInput;
    short u = uInput;
    short v = vInput;
    func_00023780(vertex, 16);
    vertex->x = x;
    vertex->y = y;
    vertex->u = (unsigned int)u << 6;
    vertex->v = (unsigned int)v << 6;
    vertex->field_0C[3] = 255;
}

int func_00210464(int start, int end) {
    int sum = 0;

    if (start >= end) {
        do {
            sum += start;
            start--;
        } while (start >= end);
    }
    return sum;
}

s32 func_0021048C(s32 n) {
    s32 s = 0;
    for (; n > 0; n--) {
        s += n;
    }
    return s;
}

void func_002104AC(u8 *dst, u8 *src, s32 n)
{
  dst += n;
  src += n;
  while (0 != (n--))
  {
    *(--dst) = *(--src);
  }
}

s32 func_002104E8(u32 n) {
    if (n < 10) {
        return 1;
    }
    if (n < 100) {
        return 2;
    }
    if (n < 1000) {
        return 3;
    }
    if (n < 10000) {
        return 4;
    }
    if (n < 100000) {
        return 5;
    }
    if (n < 1000000) {
        return 6;
    }
    if (n < 10000000) {
        return 7;
    }
    if (n < 100000000) {
        return 8;
    }
    if (n < 1000000000) {
        return 9;
    }
    return 10;
}

int func_00210598(int limit)
{
    int sample = (int)((unsigned)limit + 1u);

    while ((sample < (int)(0u - (unsigned)limit)) | (sample > limit)) {
        sample = (int)((rand_gaussian_cached() / D_801D0678) * limit);
    }
    return sample;
}

int battle_class_has_status_immunity(int first, int second, int selector)
{
    switch ((u32)selector) {
    case 2: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 8) || (g_battle_class_status_immunity_table[(u32)second - 1u] & 8)) result = 1;
        return result;
    }
    case 8: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 4) || (g_battle_class_status_immunity_table[(u32)second - 1u] & 4)) result = 1;
        return result;
    }
    case 4: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 2) || (g_battle_class_status_immunity_table[(u32)second - 1u] & 2)) result = 1;
        return result;
    }
    case 16: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 1) || (g_battle_class_status_immunity_table[(u32)second - 1u] & 1)) result = 1;
        return result;
    }
    default:
        return 0;
    }
}

s32 func_00210730(u8 *e, s32 n) {
    u8 *node = D_801D06D4;
    u8 *base;
    s32 r;
    u32 i = 0;
    u8 k = node[0];
    r = 0;
    if (k != 0xFF) {
        base = node;
        do {
            if (k == e[i]) {
                if (node[1] != 0) {
                    r = node[1];
                }
                i++;
                node = base + *(u16 *)(node + 2);
                if (i >= n) {
                    break;
                }
            } else {
                node += 4;
            }
            k = node[0];
        } while (k != 0xFF);
    }
    return r;
}

s32 func_0021079C(u8 *e, s32 n, u8 *out) {
    u8 *node = D_801D06D8;
    u8 r;
    u8 r2 = 0;
    u32 i = 0;
    u8 k = node[0];
    r = 0xFF;
    if (k != 0xFF) {
        do {
            if (k == e[i]) {
                if (node[1] != 0xFF) {
                    r = node[1];
                }
                if (node[2] != 0xFF) {
                    r2 = node[2];
                }
                i++;
                node = D_801D06D8 + *(u16 *)(node + 4);
                if (i >= n) {
                    break;
                }
            } else {
                node += 6;
            }
            k = node[0];
        } while (k != 0xFF);
    }
    if (out != ((void *)0)) {
        *out = r2;
    }
    return r;
}

s32 func_00210820(u8 *e, s32 n) {
    u8 *node = D_801D06DC;
    u8 *base;
    s32 r;
    u32 i = 0;
    u8 k = node[0];
    r = 0;
    if (k != 0xFF) {
        base = node;
        do {
            if (k == e[i]) {
                if (node[1] != 0) {
                    r = node[1];
                }
                i++;
                node = base + *(u16 *)(node + 2);
                if (i >= n) {
                    break;
                }
            } else {
                node += 4;
            }
            k = node[0];
        } while (k != 0xFF);
    }
    return r;
}

void battle_load_lookup_tables(void)
{
    unsigned char *base, *first, *second, *third;
    /* Reusing the widened offset preserves the measured load/add lifetimes. */
    u32 offset;
    D_801CFCC0 = func_80070F30(func_8009DAF4(0x31823A));
    func_8009DBB8(D_801CFCC0, 0x31823A);
    base = D_801CFCC0;
    offset = ((u16 *)base)[0];
    first = base + offset;
    offset = ((u16 *)base)[1];
    second = base + offset;
    offset = ((u16 *)base)[2];
    third = base + offset;
    D_801D06D4 = first;
    D_801D06D8 = second;
    D_801D06DC = third;
    g_battle_class_status_immunity_table = func_80070F30(func_8009DAF4(0x3188AE));
    func_8009DBB8(g_battle_class_status_immunity_table, 0x3188AE);
}

void battle_free_lookup_tables(void)
{
    func_800712C4(D_801CFCC0);
    D_801CFCC0 = 0;
    func_800712C4(g_battle_class_status_immunity_table);
    g_battle_class_status_immunity_table = 0;
}

/* Keep the initializers after their uses so KMC loads the named doubles. */
static const double D_801D0650 = 3.141592653589793;
static const double D_801D0658 = 360.0;
static const double D_801D0660 = 1.3;
static const double D_801D0668 = 320.0;
static const double D_801D0670 = 2.0;
static const double D_801D0678 = 1.5;
