#include "game/dispatch_ribbon.h"

float func_0002d3e0(float y, float x);
float func_00020bf0(float radians);
float sinf(float radians);
extern const double D_80243D88, D_80243D90;

extern RibbonTipSizes D_80243D78;

static inline u32 align_down(u32 bytes, unsigned shift)
{
    bytes >>= shift;
    bytes <<= shift;
    return bytes;
}

void func_002B7EDC(DispatchRibbon *ribbon, s32 buffer)
{
    RibbonTipSizes sizes;
    u32 style;
    s32 visible_vertices;
    s32 index;
    u32 vertex_index;
    float left_x, left_y, right_x, right_y, direction, direction_x;
    float center_x, center_y;
    RibbonVertex *dst, *src;
    s32 final_x, final_y;
    u8 *alpha;
    u32 limit;

    style = ribbon->tip_style - 1;
    sizes = D_80243D78;
    visible_vertices = ribbon->visible * 2;
    center_x = 0.0f;
    center_y = 0.0f;
    vertex_index = buffer;
    dst = ribbon->vertices[vertex_index];
    src = ribbon->base;
    for (index = 0; index < visible_vertices; index++, dst++, src++) {
        dst->x = src->x;
        dst->y = src->y;
    }
    dst -= 2;
    left_x = src->x;
    left_y = src->y;
    src++;
    right_x = src->x;
    right_y = src->y;
    dst->x = left_x;
    dst->y = left_y;
    dst++;
    dst->x = right_x;
    dst->y = right_y;
    dst++;

    direction = func_0002d3e0(left_y - right_y, left_x - right_x) + D_80243D88;
    {
        double step = D_80243D90;
        direction_x = func_00020bf0(direction) * step;
        direction = sinf(direction) * step;
    }
    for (index = 0; index < sizes.count[(u8)style]; index++) {
        float left, top, right, bottom, scale;
        float shift_x, shift_y;
        s32 next_pair;
        next_pair = index + 1;
        shift_x = direction_x * index;
        left = left_x + shift_x;
        right = right_x + shift_x;
        center_x = (left + right) / 2.0f;
        shift_y = direction * index;
        top = left_y + shift_y;
        bottom = right_y + shift_y;
        center_y = (top + bottom) / 2.0f;
        scale = sizes.count[(u8)style] - 1;
        scale = (2.0f / scale) * (sizes.count[(u8)style] - next_pair);
        if (index != (sizes.count[(u8)style] - 1)) {
            left = (left - center_x) * scale + center_x;
            top = (top - center_y) * scale + center_y;
            right = (right - center_x) * scale + center_x;
            bottom = (bottom - center_y) * scale + center_y;
        } else {
            left = center_x;
            right = center_x;
            top = center_y;
            bottom = center_y;
        }
        dst->x = func_00011170(left);
        dst->y = func_00011170(top);
        dst++;
        dst->x = func_00011170(right);
        dst->y = func_00011170(bottom);
        dst++;
    }
    final_x = (s32)center_x;
    final_y = (s32)center_y;

    /* Stage the 16-byte alignment so KMC keeps the 184-byte frame and both
     * spill offsets. The four stages fold into the vertex count shift. */
    limit = align_down(ribbon->vertex_bytes, 1);
    limit = align_down(limit, 2);
    limit = align_down(limit, 3);
    limit = align_down(limit, 4);
    vertex_index = limit / sizeof(RibbonVertex);
    src = ribbon->vertices[buffer] + vertex_index;
    alpha = (u8 *)dst + (sizeof(RibbonVertex) - 1);
fill_remaining:
    if (dst < src) {
        dst->x = final_x;
        ((RibbonVertex *)(alpha - (sizeof(RibbonVertex) - 1)))->y = final_y;
        *alpha = 0;
        alpha += sizeof(RibbonVertex);
        dst++;
        goto fill_remaining;
    }
}

