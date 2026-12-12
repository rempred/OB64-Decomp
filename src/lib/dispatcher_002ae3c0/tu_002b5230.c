#include "game/cutscene_scene.h"
#include "game/dispatch_ribbon.h"
#include "game/resource_dispatcher.h"
#include "common/types.h"
#include "game/loader_2447a0_vertex.h"
#include "game/combat_draw_commands.h"
#include "game/dispatch_path.h"
#include "game/loader_scene.h"

typedef struct {
    u8 unk0[0xF];
    u8 flag;
} Rec2B5;

typedef float f32;

typedef struct {
    u8 pad[0x818];
    f32 a;
    f32 b;
} Cam2B5;

typedef struct { s32 slot, x, y; } DispatchPoint;

typedef struct {
    s32 t;
    s32 n;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 unk10;
    s16 arg;
} Lerp2B5;

typedef struct {
    s32 t;
    s32 n;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 pad10;
    s16 z;
    u8 pad14;
    u8 layer;
} Fade2B5;

typedef struct {
    s32 current, limit;
    s16 bounds[4];
    s16 field10, field12;
    u8 mode, index;
    u8 pad[2];
} DispatchBounds;

extern u8 *g_cutscene_dispatch_state;
extern RibbonTipSizes D_80243D00;
extern u16 D_800E8100;
extern u8 D_8022A996;
extern u8 D_8022A9F0[];
extern u8 D_801969B0[];
extern const double D_80243D10;
extern const double D_80243D18;
extern const double D_80243D20;
extern u8 D_8022AB48[];
extern u8 D_8022A997;
extern const double D_80243D28;
extern const double D_80243D30;

void func_002B7D28(u8 *o);
void *func_000016C4(void *ptr);
void func_00019e10(void);
void * resource_alloc_tree_scan(u32);
u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);
u32 func_0000ABE0(const u8 *buffer);
unsigned int func_0000A510(unsigned char *, const unsigned char *);
void *resource_free(void *pointer);
void *resource_dma_read(void *buffer, u32 key);
u32 resource_read_header_size(u32 key);
u32 boot_lzss_decompress(u8 *destination, const u8 *source);
void *resource_alloc(u32 bytes);
float func_00020bf0(float radians);
void func_0029D468(u16 *vertex, s16 x, s16 y, s32 alpha);
float sinf(float radians);
void D_8022DC38(u16 *vertex, s16 x, s16 y, s32 alpha);
void func_002B3D9C(void);
void func_002B47D0(void);
void func_002B3D30(void);
void func_002B461C(void);
void func_002B3F08(void);
void func_002A1EC4(float *out_x, float *out_y, s16 samples, s16 count, float *x, float *y);
float func_0002d3e0(float, float);
s32 D_8022AF94(u8 id, s32 a, s32 b, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h);
void *func_0002CD70(void *, int, unsigned int);
s32 func_002A13EC(s32 a, s32 b, s32 c, s32 d);
void bzero(void *p, s32 n);
s32 func_002a3198(s32 bank, s32 state, s32 cursor, s32 variant,
                         u8 *value0, u8 *value1, u8 *value2);

void func_002B56A8(s32 k, s32 keep);

inline s32 func_002B5230(u8 *o, s32 k) {
    Rec2B5 *e = ((Rec2B5 **)o)[k];
    u8 n = o[0x86];
    Rec2B5 *end;
    if (n != 0) {
        end = e + (s32)((*(u32 *)((u8 *)(o) + (0xC))) >> 4) / 30 * n;
    loop:
        if (e < end) {
            (e++)->flag = 0;
            (e++)->flag = 0;
            goto loop;
        }
    }
    return 0;
}

void func_002B529C(void) {
    RibbonTipSizes t = D_80243D00;
    s32 i;
    if (g_cutscene_dispatch_state == ((void *)0)) {
        return;
    }
    if ((*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))) > 0) {
        if (g_cutscene_dispatch_state[0x83B] == 0) {
            for (i = 0; i < (*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))); i++) {
                if (i >= (*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))) - 3) {
                    s32 k = i - i / 3 * 3;
                    if ((*(s32 *)((u8 *)(g_cutscene_dispatch_state + k * 4) + (0x40))) != 0 && (g_cutscene_dispatch_state + k)[0x820] > 20) {
                        (g_cutscene_dispatch_state + k)[0x820] -= 20;
                    }
                }
            }
        }
        if ((*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))) > 0 && g_cutscene_dispatch_state[0x83B] != 0) {
            for (i = (*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))); i >= 0; i--) {
                s32 k;
                if (i == (*(s32 *)((u8 *)(g_cutscene_dispatch_state) + (0x824))) - 4) {
                    break;
                }
                k = i - i / 3 * 3;
                if ((*(s32 *)((u8 *)(g_cutscene_dispatch_state + k * 4) + (0x40))) != 0 && (g_cutscene_dispatch_state + k)[0x820] > 20) {
                    (g_cutscene_dispatch_state + k)[0x820] -= 20;
                }
            }
        }
    }
    for (i = 0; i < 20; i++) {
        u8 *o = (u8 *)(&g_cutscene_scene_manager->scores)[i];
        s32 lim;
        s32 cur;
        u8 e;
        if (o == ((void *)0)) {
            continue;
        }
        func_002B7D28(o);
        lim = (*(s32 *)((u8 *)(o) + (0x58))) * 2 - 2;
        e = o[0x82] - 1;
        cur = (*(s32 *)((u8 *)(o) + (0x68))) * 2;
        if ((*(s32 *)((u8 *)(o) + (0x54))) != -1) {
            lim = (*(s32 *)((u8 *)(o + (*(s32 *)((u8 *)(o) + (0x54))) * 4) + (0x10))) * 2 - 2;
        } else if ((*(s32 *)((u8 *)(o) + (0x50))) != -1) {
            lim = lim * (*(s32 *)((u8 *)(o) + (0x50))) / 100;
        }
        if (cur + t.count[e] * 2 < lim) {
            (*(s32 *)((u8 *)(o) + (0x68))) += 2;
        } else {
            o[0x85] = 0;
        }
        if (o[0x86] != 0) {
            if (++o[0x86] == 30) {
                func_002B56A8(i, 0);
            }
        }
    }
    if (g_cutscene_dispatch_state[0x840] == 1 && (D_800E8100 & 0x1000)) {
        g_cutscene_dispatch_state[0x840] = 2;
    }
}

void func_002B555C(void) {
    s32 i;
    for (i = 0; i < 20; i++) {
        u8 *o = (u8 *)(&g_cutscene_scene_manager->scores)[i];
        if (o != ((void *)0)) {
            CombatDrawCommand *g = g_display_list_cursor;
            g->first = 0xDE000000;
            g->second = (u32)D_8022A9F0;
            g_display_list_cursor = g + 1;
            func_002B8394((DispatchRibbon *)o, &g_display_list_cursor, (RibbonMatrix **)D_801969B0, D_8022A996, ((Cam2B5 *)g_cutscene_dispatch_state)->a,
                                     ((Cam2B5 *)g_cutscene_dispatch_state)->b);
            { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)(D_8022A9F0); };
            func_002B5230(o, D_8022A996);
        }
    }
}

void func_002B56A8(s32 k, s32 keep) {
    s32 i;
    s32 end;
    u8 *o;
    if (k == -1) {
        k = 0;
        end = 20;
    } else {
        end = k + 1;
    }
    for (i = k; i < end; i++) {
        o = (u8 *)(&g_cutscene_scene_manager->scores)[i];
        if (o != ((void *)0)) {
            if (keep == 1) {
                o[0x86] = 1;
            } else {
                func_00019e10();
                func_000016C4((*(void * *)((u8 *)(o) + (0))));
                func_000016C4((*(void * *)((u8 *)(o) + (4))));
                func_000016C4((*(void * *)((u8 *)(o) + (8))));
                func_000016C4(o);
                (&g_cutscene_scene_manager->scores)[i] = ((void *)0);
            }
        }
    }
}

void func_002B578C(s32 i, s32 a, s32 b) {
    u8 *u = (u8 *)(&g_cutscene_scene_manager->scores)[i];
    if (b != -1) {
        (*(s32 *)((u8 *)(u) + (0x54))) = b;
    } else if (a != -1) {
        (*(s32 *)((u8 *)(u) + (0x50))) = a;
    }
}

s32 func_002B57C4(s32 slot)
{
    u8 *record = (u8 *)(&g_cutscene_scene_manager->scores)[slot];
    return record[0x85];
}

s32 func_002B57E0(s32 i, s32 j, void **out) {
    u32 *t;
    u32 h;
    s32 n;
    t = resource_alloc_tree_scan(D_8009DAF4(0x1A8D7A6));
    D_8009DBB8(t, 0x1A8D7A6);
    h = t[i];
    func_000016C4(t);
    t = resource_alloc_tree_scan(D_8009DAF4(h));
    D_8009DBB8(t, h);
    h = t[j];
    func_000016C4(t);
    t = resource_alloc_tree_scan(D_8009DAF4(h));
    D_8009DBB8(t, h);
    n = func_0000ABE0((u8 *)t);
    func_0000A510(*out = resource_alloc_tree_scan(n), (const u8 *)t);
    func_000016C4(t);
    return n;
}

static __inline__ s32 read_point_table(s32 group, s32 entry, DispatchPoint **output)
{
    u32 *table;
    u32 key;
    s32 size;
    table = resource_alloc_tree_scan(resource_read_header_size(0x1A8D7A6));
    resource_dma_read(table, 0x1A8D7A6);
    key = table[group];
    resource_free(table);
    table = resource_alloc_tree_scan(resource_read_header_size(key));
    resource_dma_read(table, key);
    key = table[entry];
    resource_free(table);
    table = resource_alloc_tree_scan(resource_read_header_size(key));
    resource_dma_read(table, key);
    size = func_0000ABE0((u8 *)table);
    *output = resource_alloc_tree_scan(size);
    boot_lzss_decompress((u8 *)*output, (const u8 *)table);
    resource_free(table);
    return size;
}

s32 func_002B58E0(float **point_x, float **point_y, s32 group, s32 entry)
{
    struct { float *x, *y; } outputs;
    DispatchPoint *points;
    s32 count, size;
    s32 index;
    outputs.x = *point_x;
    outputs.y = *point_y;
    size = read_point_table(group, entry, &points);
    count = size;
    count /= 12;
    for (index = 0; index < count; index++) {
        if (points[index].slot == -1) {
            outputs.x[index] = points[index].x;
            outputs.y[index] = points[index].y;
        } else {
            u8 *record = (u8 *)g_cutscene_scene_manager->edge_records[points[index].slot];
            if (record) {
                outputs.x[index] = *(s32 *)(record + 0x24);
                outputs.y[index] = *(s32 *)(record + 0x28);
            }
        }
    }
    resource_free(points);
    return count;
}

void func_002B5AA8(s32 slot, s32 group, s32 entry, s32 percent, s32 selected,
                   s32 tip, s32 color, s32 extended, s32 shade)
{
    struct {float *x, *y;} points;
    DispatchRibbon *ribbon;
    s32 count, limit;
    points.x = resource_alloc_tree_scan(80);
    points.y = resource_alloc_tree_scan(80);
    if ((&g_cutscene_scene_manager->scores)[slot]) {
        ribbon = (DispatchRibbon *)(&g_cutscene_scene_manager->scores)[slot];
        func_00019e10();
        resource_free(ribbon->vertices[0]);
        resource_free(ribbon->vertices[1]);
        resource_free(ribbon->base);
        resource_free(ribbon);
    }
    ribbon = resource_alloc(sizeof(*ribbon));
    (&g_cutscene_scene_manager->scores)[slot] = ribbon;
    memset_00023780(ribbon, sizeof(*ribbon));
    count = func_002B58E0(&points.x, &points.y, group, entry);
    ribbon->first_x = points.x[0]; ribbon->first_y = points.y[0];
    ribbon->last_x = points.x[count - 1]; ribbon->last_y = points.y[count - 1];
    ribbon->tip_style = tip; ribbon->color_style = color;
    ribbon->shade = shade;
    ribbon->percent = percent; ribbon->selected = selected;
    ribbon->growing = 1;
    func_002B7424(points.x, points.y, count, ribbon, tip + 3, 0);
    if (!extended) {
        ribbon->visible = 5;
    } else {
        RibbonTipSizes sizes;
        limit = ribbon->pairs * 2 - 2;
        sizes = D_80243D00;
        ribbon->visible = 0;
        if (ribbon->selected != -1)
            limit = ribbon->point_index[ribbon->selected] * 2 - 2;
        else if (ribbon->percent != -1)
            limit = limit * ribbon->percent / 100;
        while (1) {
            s32 end = (ribbon->visible + sizes.count[tip - 1]) * 2;
            if (end < limit) { ribbon->visible += 2; continue; }
            break;
        }
        ribbon->growing = 0;
    }
    resource_free(points.x); resource_free(points.y);
}

s32 func_002B5D58(void) {
    s32 *p = (s32 *)g_cutscene_scene_manager->field_1A44;
    if (p != ((void *)0)) {
        return p[0] <= p[1];
    }
    return 0;
}

static void func_002B5D8C(s32 radiusX, s32 radiusY, s32 centerX, s32 centerY, s32 alpha)
{
    s16 x[4], y[4];
    s32 degrees;
    Loader244Vertex *first = D_80197178;
    for (degrees = 0; degrees <= 360; degrees += 12) {
        float angle = degrees * D_80243D18 / D_80243D20;
        float cosine = func_00020bf0(angle);
        float sine = sinf(angle);
        x[0] = (s16)radiusX * cosine;
        y[0] = (s16)radiusY * sine;
        x[1] = ((s16)radiusX * cosine) * D_80243D10;
        y[1] = ((s16)radiusY * sine) * D_80243D10;
        x[2] = (320.0f * cosine) * 2.0f;
        y[2] = (240.0f * sine) * 2.0f;
        func_0029D468((u16 *)D_80197178++, x[0] + centerX, y[0] + centerY, 0);
        func_0029D468((u16 *)D_80197178++, x[1] + centerX, y[1] + centerY, alpha);
        func_0029D468((u16 *)D_80197178++, x[2] + centerX, y[2] + centerY, alpha);
    }
    for (degrees = 0; degrees < 360; degrees += 12) {
        COMBAT_DRAW_PAIR(0x0100600C, (u32)first);
        COMBAT_DRAW_PAIR(0x06000208, 0x00080600);
        COMBAT_DRAW_PAIR(0x06020408, 0x00040A08);
        first += 3;
    }
}

void func_002B6030(Lerp2B5 *l) {
    s32 r = l->n - l->t;
    func_002B5D8C(l->x0 * r / l->n, l->y0 * r / l->n, l->x1 * l->t / l->n, l->y1 * l->t / l->n, l->arg);
}

void func_002B616C(s32 k) {
    Fade2B5 *f = (Fade2B5 *)g_cutscene_scene_manager->field_1A44;
    s32 t;
    s32 n;
    if (f == ((void *)0) || k != f->layer) {
        return;
    }
    {
        CombatDrawCommand *g = g_display_list_cursor;
        g->first = 0xDE000000;
        g->second = (u32)D_8022AB48;
        t = f->t;
        n = f->n;
        g_display_list_cursor = g + 1;
    }
    if (t < n) {
        func_002B5D8C(f->x0 * (n - t) / n, f->y0 * (n - t) / n,
                                 f->x1 * t / n, f->y1 * t / n, f->z);
    } else {
        Loader244Vertex *v = D_80197178;
        D_8022DC38((u16 *)D_80197178++, -0x140, -0xF0, f->z);
        D_8022DC38((u16 *)D_80197178++, -0x140, 0xF0, f->z);
        D_8022DC38((u16 *)D_80197178++, 0x140, 0xF0, f->z);
        D_8022DC38((u16 *)D_80197178++, 0x140, -0xF0, f->z);
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0x01) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((4)) & ((0x01 << (8)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((0) + (4)) & ((0x01 << (7)) - 1)) << (1))); _g->second = (unsigned int)(v); };
        { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0x06) & ((0x01 << (8)) - 1)) << (24))) | (((unsigned int)(((unsigned int)((0) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((3) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((1) * 2) & ((0x01 << (8)) - 1)) << (0)))); _g->second = (((unsigned int)(((unsigned int)((3) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((2) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((1) * 2) & ((0x01 << (8)) - 1)) << (0)))); };
    }
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)(D_8022A9F0); };
}

void func_002B6410(void) {
    s32 *p = (s32 *)g_cutscene_scene_manager->field_1A44;
    if (p != ((void *)0)) {
        if (((u8 *)p)[0x14] == 0) {
            if (p[0] > p[1]) {
                return;
            }
            if (p[0] == p[1]) {
                func_002B3D9C();
            }
            p[0]++;
        } else {
            if (p[0] == 0) {
                func_002B47D0();
                func_000016C4(p);
                g_cutscene_scene_manager->field_1A44 = ((void *)0);
                return;
            }
            p[0]--;
        }
    }
}

void func_002B64AC(s32 left, s32 top, s32 right, s32 bottom, s32 field10, s32 field12,
                   s32 limit, s32 mode, s32 unused)
{
    DispatchBounds *bounds;
    if (g_cutscene_scene_manager->field_1A44 == 0) {
        bounds = resource_alloc(sizeof(*bounds));
        g_cutscene_scene_manager->field_1A44 = bounds;
    } else {
        bounds = (DispatchBounds *)g_cutscene_scene_manager->field_1A44;
    }
    bounds->bounds[0] = left;
    bounds->bounds[1] = top;
    bounds->bounds[2] = right;
    bounds->bounds[3] = bottom;
    if (mode == 0) {
        bounds->current = 0;
        bounds->limit = limit;
    } else {
        bounds->current = limit;
        bounds->limit = limit;
    }
    bounds->mode = mode;
    bounds->field10 = field10;
    bounds->field12 = field12;
    bounds->index = D_8022A997 - 2;
    if (mode == 0) {
        func_002B3D30();
        func_002B461C();
    }
    if (mode == 1) func_002B3F08();
}

void func_002B65B8(s32 *record, float *point_x, float *point_y, s32 count,
                   s32 anchor_count, float *anchor_x, float *anchor_y)
{
    s32 index;
    record[8] = 0;
    ((s32 *)((u32)record + (anchor_count << 2)))[7] = count - 1;
    for (index = 1; index < anchor_count - 1; index++) {
        record[8 + index] = func_002B6F40(anchor_x[index], anchor_y[index],
                                        point_x, point_y, count);
    }
}

void func_002B669C(float *x, float *y, s32 count, DispatchPath *path)
{
    float *samples_x = resource_alloc_tree_scan(400 * sizeof(float));
    float *samples_y = resource_alloc_tree_scan(400 * sizeof(float));
    s32 half, index, samples;
    float length, angle;
    func_002A1EC4(samples_x, samples_y, 400, count, x, y);
    length = func_002B6FE4(samples_x, samples_y, 400);
    half = (s32)length / 2;
    path->length = length;
    resource_free(samples_x);
    resource_free(samples_y);
    samples = half * 2;
    path->x = resource_alloc(samples * sizeof(float));
    path->y = resource_alloc(samples * sizeof(float));
    func_002A1EC4(path->x, path->y, samples, count, x, y);
    path->anchors[0] = 0;
    path->anchors[count - 1] = samples - 1;
    for (index = 1; index < count - 1; index++) {
        path->anchors[index] = func_002B6F40(x[index], y[index], samples_x, samples_y, samples);
    }
    angle = func_0002d3e0(path->x[2] - path->x[0], path->y[2] - path->y[0]) * D_80243D28 / D_80243D30;
    path->count = half * 2;
    path->angle = angle;
}

inline void func_002B68B4(s32 s) {
    s32 i;
    s32 end;
    if (s == -1) {
        s = 0;
        end = 20;
    } else {
        end = s + 1;
    }
    for (i = s; i < end; i++) {
        u8 *e = (u8 *)g_cutscene_scene_manager->field_1B38[i];
        if (e != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)(e) + (0x68))));
            func_000016C4((*(void * *)((u8 *)(e) + (0x6C))));
            func_000016C4(e);
            g_cutscene_scene_manager->field_1B38[i] = ((void *)0);
        }
    }
}

static __inline__ u32 read_key(u32 key, s32 index)
{
    u32 *table = resource_alloc_tree_scan(resource_read_header_size(key));
    resource_dma_read(table, key);
    key = table[index];
    resource_free(table);
    return key;
}

static __inline__ s32 read_selected_point_table(s32 group, s32 entry, DispatchPoint **output)
{
    u32 *table;
    u32 key;
    s32 size;
    key = read_key(0x1A8D7A6, group);
    key = read_key(key, entry);
    table = resource_alloc_tree_scan(resource_read_header_size(key));
    resource_dma_read(table, key);
    size = func_0000ABE0((u8 *)table);
    *output = resource_alloc_tree_scan(size);
    boot_lzss_decompress((u8 *)*output, (const u8 *)table);
    resource_free(table);
    return size;
}

static __inline__ void release_paths(s32 slot)
{
    u8 *record;
    s32 range_start, range_end, i;
    if (slot == -1) { range_start = 0; range_end = 20; }
    else { range_start = slot; range_end = slot + 1; }
    for (i = range_start; i < range_end; i++) {
        record = (u8 *)g_cutscene_scene_manager->field_1B38[i];
        if (record) {
            resource_free(*(float **)(record + 0x68));
            resource_free(*(float **)(record + 0x6C));
            resource_free(record);
            g_cutscene_scene_manager->field_1B38[i] = 0;
        }
    }
}

static void func_002B6964(s32 slot, s32 group, s32 entry, s32 percent, s32 selected)
{
    struct {float *x, *y;} outputs;
    DispatchPoint *points;
    u8 *record;
    s32 i, count;
    outputs.x = resource_alloc_tree_scan(80);
    outputs.y = resource_alloc_tree_scan(80);
    if (g_cutscene_scene_manager->field_1B38[slot]) {
        release_paths(slot);
    }
    record = resource_alloc(0x70);
    g_cutscene_scene_manager->field_1B38[slot] = record;
    memset_00023780(record, 0x70);
    count = read_selected_point_table(group, entry, &points);
    count /= 12;

    for (i = 0; i < count; i++) {
        if (points[i].slot == -1) {
            outputs.x[i] = points[i].x;
            outputs.y[i] = points[i].y;
        } else {
            u8 *record = (u8 *)g_cutscene_scene_manager->edge_records[points[i].slot];
            if (record) {
                outputs.x[i] = *(s32 *)(record + 0x24);
                outputs.y[i] = *(s32 *)(record + 0x28);
            }
        }
    }
    *(s16 *)(record + 0) = outputs.x[0];
    *(s16 *)(record + 2) = outputs.y[0];
    *(s16 *)(record + 4) = outputs.x[count - 1];
    *(s16 *)(record + 6) = outputs.y[count - 1];
    *(s32 *)(record + 0x60) = percent;
    *(s32 *)(record + 0x64) = selected;
    record[0x1D] = 1;
    func_002B669C(outputs.x, outputs.y, count, (DispatchPath *)record);
    resource_free(outputs.x);
    resource_free(outputs.y);
    resource_free(points);
}

void func_002B6CD0(u8 id, s32 a, s32 b, s32 c, s32 d, s32 e, s32 h, s32 sel, s32 slot, s32 flag) {
    u8 *o;
    if (flag == -1) {
        D_8022AF94(id, a, b, 0, d, e, 1, 100, c);
    }
    o = (u8 *)g_cutscene_scene_manager->edge_records[id];
    if (slot == -1) {
        (*(s16 *)((u8 *)(o) + (0x40))) = h;
        return;
    }
    if (sel == -1 && (&g_cutscene_scene_manager->scores)[slot] != ((void *)0)) {
        (*(u16 *)((u8 *)(o) + (0x40))) = (*(u16 *)((u8 *)((&g_cutscene_scene_manager->scores)[slot]) + (0x74)));
        return;
    }
    func_002B6964(0x13, sel, slot, 100, -1);
    (*(u16 *)((u8 *)(o) + (0x40))) = (*(u16 *)((u8 *)(g_cutscene_scene_manager->field_1B38[0x13]) + (8)));
    func_002B68B4(0x13);
}

void func_002B6E30(u8 i, s32 a, s32 b, s32 c) {
    u8 *u = (u8 *)g_cutscene_scene_manager->edge_records[i];
    (*(s32 *)((u8 *)(u) + (0x2C))) = i;
    if (a != -1) {
        (*(s32 *)((u8 *)(u) + (0x30))) = a;
    }
    if (b != -1) {
        (*(s16 *)((u8 *)(u) + (0x44))) = b;
    }
    (*(s16 *)((u8 *)(u) + (0x42))) = func_002A13EC((*(s32 *)((u8 *)(u) + (0x30))), (*(s16 *)((u8 *)(u) + (0x44))), 0, 0);
    u[0x4C] = c;
    (*(s32 *)((u8 *)(u) + (0x38))) = 0;
    (*(s32 *)((u8 *)(u) + (0x3C))) = 0;
    (*(s32 *)((u8 *)(u) + (0x34))) = -1;
    func_0002CD70(u, 0xFF, 0x10);
    bzero(u + 0x10, 0x10);
    D_8022EFB0(u);
}

s32 func_002B6EDC(s32 slot)
{
    u8 *record = (u8 *)g_cutscene_scene_manager->edge_records[slot];
    u8 value0, value1, value2;

    return (u8)func_002a3198(*(s32 *)(record + 0x30), *(s16 *)(record + 0x42),
                             *(s32 *)(record + 0x34), record[0x4C],
                             &value0, &value1, &value2);
}
