#include "common/types.h"
#include "game/boot_euler_matrix.h"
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
    func_00023780(vertex, sizeof(*vertex));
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

s32 func_0021048C(s32 value) {
    s32 sum = 0;
    for (; value > 0; value--) {
        sum += value;
    }
    return sum;
}

void func_002104AC(u8 *dst, u8 *src, s32 bytes)
{
  dst += bytes;
  src += bytes;
  while (0 != bytes--) {
        *--dst = *--src;
  }
}

s32 func_002104E8(u32 value) {
    if (value < 10) {
        return 1;
    }
    if (value < 100) {
        return 2;
    }
    if (value < 1000) {
        return 3;
    }
    if (value < 10000) {
        return 4;
    }
    if (value < 100000) {
        return 5;
    }
    if (value < 1000000) {
        return 6;
    }
    if (value < 10000000) {
        return 7;
    }
    if (value < 100000000) {
        return 8;
    }
    if (value < 1000000000) {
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
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 8) ||
            (g_battle_class_status_immunity_table[(u32)second - 1u] & 8)) {
            result = 1;
        }
        return result;
    }
    case 8: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 4) ||
            (g_battle_class_status_immunity_table[(u32)second - 1u] & 4)) {
            result = 1;
        }
        return result;
    }
    case 4: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 2) ||
            (g_battle_class_status_immunity_table[(u32)second - 1u] & 2)) {
            result = 1;
        }
        return result;
    }
    case 16: {
        int result = 0;
        if ((g_battle_class_status_immunity_table[(u32)first - 1u] & 1) ||
            (g_battle_class_status_immunity_table[(u32)second - 1u] & 1)) {
            result = 1;
        }
        return result;
    }
    default:
        return 0;
    }
}

typedef struct {
    u8 key, value;
    u16 next_offset;
} LookupNode;

typedef struct {
    u8 key, value, secondary, field_03;
    u16 next_offset;
} LookupPairNode;

static inline s32 lookup_byte(u8 *table, u8 *input, s32 length) {
    LookupNode *node = (LookupNode *)table;
    u8 *base;
    s32 result;
    u32 index = 0;
    u8 key = node->key;
    result = 0;
    if (key != 0xFF) {
        base = table;
        do {
            if (key == input[index]) {
                if (node->value != 0) {
                    result = node->value;
                }
                index++;
                node = (LookupNode *)(base + node->next_offset);
                if (index >= length) {
                    break;
                }
            } else {
                node++;
            }
            key = node->key;
        } while (key != 0xFF);
    }
    return result;
}

s32 func_00210730(u8 *input, s32 length) {
    return lookup_byte(D_801D06D4, input, length);
}

s32 func_0021079C(u8 *input, s32 length, u8 *out) {
    LookupPairNode *node = (LookupPairNode *)D_801D06D8;
    u8 result;
    u8 secondary = 0;
    u32 index = 0;
    u8 key = node->key;
    result = 0xFF;
    if (key != 0xFF) {
        do {
            if (key == input[index]) {
                if (node->value != 0xFF) {
                    result = node->value;
                }
                if (node->secondary != 0xFF) {
                    secondary = node->secondary;
                }
                index++;
                node = (LookupPairNode *)(D_801D06D8 + node->next_offset);
                if (index >= length) {
                    break;
                }
            } else {
                node++;
            }
            key = node->key;
        } while (key != 0xFF);
    }
    if (out != 0) {
        *out = secondary;
    }
    return result;
}

s32 func_00210820(u8 *input, s32 length) {
    return lookup_byte(D_801D06DC, input, length);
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
