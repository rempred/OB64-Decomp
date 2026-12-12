#include "common/bcopy.h"
#include "common/types.h"
#include "game/boot_archive_record.h"
#include "game/combat_draw.h"
#include "game/image_pixel_write.h"

typedef float f32;

typedef struct {
    u8 header[4];
    u16 width, height;
} Image;

typedef struct {
    Image *image;
    u8 reserved[0x10];
    s16 x, y;
} Layer;

typedef struct {
    Image *img;
    u8 unk1C[4];
    f32 mf[4][4];
    u16 flags;
    s16 extent;
    s16 angle;
    s16 id;
} Panel;

typedef struct {
    s32 (*draw)(u8 *o);
    s32 sx;
    s32 sy;
    s32 sz;
    u8 unk10[8];
    Panel panel;
} Ent23;

typedef struct {
    Ent23 ent[4];
    u8 *logo;
    u8 unk1A4[8];
    Layer layers[6];
    u16 unk23C;
    u8 unk23E[0x10E];
    u8 *backdrop;
    u8 unk350[0x10];
    s32 backdropSize;
    u8 unk364[8];
    u8 unk36C[4];
    s16 x0;
    s16 x1;
    s16 y0;
    s16 y1;
    u8 unk378[0x24C];
    u8 *img5C4;
    u8 *img5C8;
    u8 unk5CC[0x40];
    u8 *img60C;
    s16 unk610;
    s16 unk612;
    u8 unk614[0x3C];
    u16 flags;
    s16 h652;
    u8 unk654[2];
    s16 fade;
} Ctx23;

typedef struct {
    s32 w0;
    s32 w4;
    s16 h8;
    s16 hA;
    s32 w[16];
    void *owner;
} Spr23;

typedef struct {
    u16 x;
    u16 y;
} Pos23;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} Rect23;

typedef struct {
    u16 x, y;
    u8 vertical, tile, count, reserved;
} TileRun;

typedef struct {
    u8 magic[2], format, size;
    u16 width, height;
} ImageHeader;

extern ResourceArchiveTemplate D_801F0490;
extern Ctx23 *D_801EFE48;
extern Pos23 D_801EFFF8[];
extern Pos23 D_801F0010[];
extern Gfx *gTitleCardDisplayListCursor;
extern Gfx D_801F0028[];
extern CombatDrawVertex *D_80197178;
static const double D_801F04A0;
static const double D_801F04A8;
static const double D_801F04B0;
static const double D_801F04B8;
static const double D_801F04C0;
static const double D_801F04C8;
extern u8 *D_801969B0;
extern Gfx D_801F0090[];
extern void *D_801EFE4C;
extern TileRun D_801F0170[];
extern Rect23 D_801F00F0[];
extern Rect23 D_801F01C0;
extern Rect23 D_801F01B0;

u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);
u32 func_0000ABE0(const u8 *p);
void *func_00001330(unsigned int);
void *func_000016C4(void *ptr);
unsigned int func_0000A510(unsigned char *, const unsigned char *);
void D_801EFB24(u8 *data, s32 a, s32 b);
void *D_801EFC78(void);
void D_801AD9D4(Spr23 *s, s32 a);
void D_801ADD88(Spr23 *s, s32 x, s32 y, s32 a, s32 b);
s32 D_801C49A0(s32 x, s32 y, s16 h, s32 a, s32 b, u16 c, void *out);
s32 D_801C8B68(u8 *u);
s32 D_801C8BA4(u8 *u);
u16 D_801C8FB8(u8 *u);
void *D_801C8FE8(unsigned int);
u32 func_00201E38(s32, u32);
void *D_801CC234(s32, s32);
s32 D_801C8C90(u8 *u);
s32 D_801C8C74(u8 *u);
void D_801B5CAC(s32 a, s32 b, s32 c);
float sinf(float);
float func_00020bf0(float);
int __builtin_abs(int);
void bzero(void *destination, int length);
void D_801BA0DC(void *timg, s32 a, s32 b, s32 fmt, s32 siz, s32 stride, s32 height, s32 uls, s32 ult,
    s32 lrs, s32 lrt, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i);
void guMtxF2L(void *mf, void *m);
void guMtxIdentF(void *m);
void D_801ADADC(void *o);
u32 D_801BF59C(u8 *img, u8 *pal, u32 fmt, u32 siz, u32 w, u32 h, u32 x, u32 y);
void *resource_alloc(u32);
void *resource_free(void *);
void func_00241494(u8 *, s32, s32, u8 *, Rect23);

void *func_0023D090(s32 id) {
    s32 size = D_8009DAF4(id);
    u8 *raw = func_00001330(size);
    void *out;
    D_8009DBB8(raw, id);
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_801F0490.input;
        ResourceArchiveRequest req = D_801F0490.request;
        arc.size = size;
        arc.buffer = raw;
        boot_resource_archive_load_many(&arc, &req, 1);
        func_000016C4(raw);
        out = req.buffer;
    } else if (raw[0] == 'H' && raw[1] == 'U') {
        D_801EFB24(raw, 1, 0);
        out = D_801EFC78();
    } else if (raw[0] == 'B' && raw[1] == '5') {
        D_801EFB24(raw, 1, 0);
        out = D_801EFC78();
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
        func_000016C4(raw);
    }
    return out;
}

static void func_0023D200(s32 i, s32 k) {
    u8 *e = (u8 *)D_801EFE48 + (i * 0x18 + 0x1AC);
    u8 *u = D_801C8FE8(1);
    s32 *xy;
    Spr23 s;
    xy = (s32 *)(e + 4);
    s = *(Spr23 *)(((u8 **)u)[i] + 0x44);
    s.w0 = (*(s32 *)((u8 *)(u) + (0x50)));
    s.owner = ((u8 **)u)[i];
    D_801AD9D4(&s, 0);
    D_801ADD88(&s, (*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), D_801C8B68(u), D_801C8BA4(u));
    (*(s32 *)((u8 *)(e) + (0))) = D_801C49A0((*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), s.hA, D_801C8B68(u),
                                     D_801C8BA4(u), D_801C8FB8(u), xy);
    (*(u16 *)((u8 *)(e) + (0x14))) = D_801EFFF8[k].x + 0x5A;
    (*(u16 *)((u8 *)(e) + (0x16))) = D_801EFFF8[k].y + 0x40;
    (*(u16 *)((u8 *)(e) + (0x14))) += (*(s32 *)((u8 *)(e) + (4)));
    (*(u16 *)((u8 *)(e) + (0x16))) += (*(s32 *)((u8 *)(e) + (8)));
}

static void func_0023D3A0(s32 i, s32 k) {
    u8 *e = (u8 *)D_801EFE48 + (i * 0x18 + 0x1AC);
    u8 *u = D_801C8FE8(2);
    s32 j = i - 3;
    s32 *xy;
    Spr23 s;
    xy = (s32 *)(e + 4);
    s = *(Spr23 *)(((u8 **)u)[j] + 0x44);
    s.w0 = (*(s32 *)((u8 *)(u) + (0x50)));
    s.owner = ((u8 **)u)[j];
    D_801AD9D4(&s, 0);
    D_801ADD88(&s, (*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), D_801C8B68(u), D_801C8BA4(u));
    (*(s32 *)((u8 *)(e) + (0))) = D_801C49A0((*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), s.hA, D_801C8B68(u),
                                     D_801C8BA4(u), D_801C8FB8(u), xy);
    (*(u16 *)((u8 *)(e) + (0x14))) = D_801F0010[k].x + 0x38;
    (*(u16 *)((u8 *)(e) + (0x16))) = D_801F0010[k].y + 0x44;
    (*(u16 *)((u8 *)(e) + (0x14))) += (*(s32 *)((u8 *)(e) + (4)));
    (*(u16 *)((u8 *)(e) + (0x16))) += (*(s32 *)((u8 *)(e) + (8)));
}

#define RED(p) (((p) >> 8) & 0xF8)
#define GREEN(p) (((p) >> 3) & 0xF8)
#define BLUE(p) (((p) << 2) & 0xF8)

static inline void blend_pixel(u32 input, u16 *previous, u32 alpha)
{
    u32 color, brightness, r, g, b;
    color = input;
    r = RED(color);
    g = GREEN(color);
    b = BLUE(color);
    brightness = (30 * r + 59 * g + 11 * b) / 300;
    r = brightness * 220 / 100;
    g = brightness * 180 / 100;
    b = brightness * 120 / 100;
    color = *previous;
    r = (RED(color) * (255 - alpha) + r * alpha) / 255;
    g = (GREEN(color) * (255 - alpha) + g * alpha) / 255;
    b = (BLUE(color) * (255 - alpha) + b * alpha) / 255;
    *previous = ((r & 0xF8) << 8) + ((g & 0xF8) << 3) + ((b & 0xF8) >> 2);
}

static void func_0023D544(s32 layer_index, s32 entity_index)
{
    Layer *layer = &D_801EFE48->layers[layer_index];
    Ent23 *entity = &D_801EFE48->ent[entity_index];
    Image *source = layer->image;
    s32 x = layer->x;
    Image *destination = entity->panel.img;
    s32 y = layer->y;
    s32 source_stride = func_00201E38(2, source->width);
    s32 destination_stride = func_00201E38(2, destination->width);
    Image *mask = (Image *)((u8 *)source + source_stride * source->height);
    s32 mask_stride = func_00201E38(1, (mask + 1)->width);
    u8 *source_row = (u8 *)(layer->image + 1);
    u8 *mask_row = (u8 *)(mask + 2);
    u16 *pixels = (u16 *)(entity->panel.img + 1);
    s32 row, col;
    for (row = 0; row < source->height; row++) {
        if (y + row >= 0 && y + row < destination->height) {
            for (col = 0; col < source->width; col++) {
                s32 alpha;
                u16 *out;
                if (col + x < 0 || col + x >= destination->width) continue;
                alpha = mask_row[col];
                if (!alpha) continue;
                out = (u16 *)((u32)(((y + row) * destination_stride / 2 + x + col) * sizeof(u16)) + (u32)pixels);
                blend_pixel(((u16 *)source_row)[col], out, alpha);
            }
            source_row += source_stride;
            mask_row += mask_stride;
        }
    }
}

void func_0023D888(void) {
    {
        u8 *u = D_801C8FE8(1);
        s32 n, k, i;
        u8 *img;
        Ctx23 *s;
        void **pp;
        if (D_801C8C74(u)) {
            n = 3;
            k = 1;
        } else if (D_801C8C90(u)) {
            n = 2;
            k = 4;
        } else {
            n = 1;
            k = 0;
        }
        s = D_801EFE48;
        img = D_801CC234(0x36EA02, 0);
        bcopy(img + 8, (*(u8 * *)((u8 *)(s) + (0x150))) + 8, D_801BE978(2, (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(s) + (0x150)))) + (4))), (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(s) + (0x150)))) + (6)))));
        func_000016C4(img);
        for (i = 0; i < n; i++) {
            func_0023D200(i, k);
            func_0023D544(i, 3);
            pp = &(*(void * *)((u8 *)(D_801EFE48) + (0x1AC + i * 0x18)));
            k++;
            if (*pp != ((void *)0)) {
                func_000016C4(*pp);
                *pp = ((void *)0);
            }
        }
    }
    {
        u8 *u = D_801C8FE8(2);
        s32 n, k, i;
        u8 *img;
        Ctx23 *s;
        void **pp;
        if (D_801C8C74(u)) {
            n = 3;
            k = 1;
        } else if (D_801C8C90(u)) {
            n = 2;
            k = 4;
        } else {
            n = 1;
            k = 0;
        }
        s = D_801EFE48;
        img = D_801CC234(0x36EA02, 1);
        bcopy(img + 8, (*(u8 * *)((u8 *)(s) + (0xE8))) + 8, D_801BE978(2, (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(s) + (0xE8)))) + (4))), (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(s) + (0xE8)))) + (6)))));
        func_000016C4(img);
        for (i = 3; i < n + 3; i++) {
            func_0023D3A0(i, k);
            func_0023D544(i, 2);
            pp = &(*(void * *)((u8 *)(D_801EFE48) + (0x1AC + i * 0x18)));
            k++;
            if (*pp != ((void *)0)) {
                func_000016C4(*pp);
                *pp = ((void *)0);
            }
        }
    }
}

void func_0023DAA4(void) {
    Ctx23 *s = D_801EFE48;
    Gfx *g;
    if (s->flags & 1) {
        g = gTitleCardDisplayListCursor++;
        g->w0 = 0xDE000000;
        g->w1 = (u32)D_801F0028;
        D_801B5CAC((*(s32 *)((u8 *)(s) + (0x1A0))), 0, 0);
        g = gTitleCardDisplayListCursor++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
}

static void func_0023DB24(s32 id) {
    Ent23 *e = &D_801EFE48->ent[id];
    u8 *m = (u8 *)e + 0x18;
    if (e->panel.flags & 0x20) {
        e->panel.angle -= 3;
        if (e->panel.angle == 0x42) {
            e->sx -= 1000;
            e->sy -= 1000;
            e->sz -= 1000;
        }
        if (e->panel.angle < -0x56) {
            e->panel.angle = -0x57;
            e->panel.flags = (e->panel.flags & ~0x20) | 0x10;
            if (!(id & 1)) {
                Ent23 *o = D_801EFE48->ent;
                if (id / 2 == 0) {
                    o += 2;
                }
                o->panel.angle = 90;
                o->sx = o->sy = o->sz = -11500;
                e->sx = e->sy = e->sz = -13000;
            } else {
                Ent23 *o;
                if ((id - 1) / 2 != 0) {
                    o = &D_801EFE48->ent[1];
                } else {
                    o = &D_801EFE48->ent[3];
                }
                o->panel.angle = 90;
                (*(s16 *)((u8 *)(m) + (0x4C))) = 90;
                o->sx = o->sy = o->sz = -10000;
                e->sx = e->sy = e->sz = -12000;
            }
        }
    }
}

void func_0023DC6C(void) {
    s32 i;
    for (i = 0; i < 4; i++) {
        func_0023DB24(D_801EFE48->ent[i].panel.id);
    }
}

#define SLICE_ANGLE(slice, degrees, radians) ((((slice) / 4) / (degrees)) * (radians))

static inline void set_end(s16 index)
{
    D_80197178[index].x = D_80197178[index + 1].x = 0;
    D_80197178[index].y = D_80197178[index + 1].y = -5;
}

static void func_0023DCC0(s32 id)
{
    Panel *panel = &D_801EFE48->ent[id].panel;
    float angle = (panel->angle / D_801F04A0) * D_801F04A8;
    s16 radius, index;
    float clamp_angle = 1.518436431884765625f;

    if (panel->flags & 2) {
        index = 0;
        radius = __builtin_abs((s32)panel->extent);
        for (; index < 62; index += 2) {
            if (index > 0)
                radius -= 4;
            {
                double base_angle = angle;
                s32 slice = index;
                float scale = radius;
                float pair_angle = base_angle - SLICE_ANGLE(slice, D_801F04B0, D_801F04B8);
                s16 x = scale * sinf(pair_angle);
                s16 y = scale * func_00020bf0(pair_angle);
                D_80197178[index].x = x;
                D_80197178[index + 1].x = x;
                D_80197178[index].y = y;
                D_80197178[index + 1].y = y;
                if (panel->angle < 0) {
                    pair_angle = (double)clamp_angle - SLICE_ANGLE(slice, D_801F04B0, D_801F04B8);
                    y = scale * func_00020bf0(pair_angle);
                    if (D_80197178[index].y < y) {
                        D_80197178[index].y = y;
                        D_80197178[index + 1].y = y;
                    }
                }
            }
        }
        set_end(index);
    } else if (panel->flags & 1) {
        radius = 0;
        set_end(0);
        for (index = 2; index < 64; index += 2) {
            radius += 4;
            {
                double base_angle = angle;
                s32 slice = 64 - index;
                float scale = radius;
                float pair_angle = base_angle - SLICE_ANGLE(slice, D_801F04C0, D_801F04C8);
                s16 x = scale * sinf(pair_angle);
                s16 y = scale * func_00020bf0(pair_angle);
                D_80197178[index].x = x;
                D_80197178[index + 1].x = x;
                D_80197178[index].y = y;
                D_80197178[index + 1].y = y;
                if (panel->angle < 0) {
                    pair_angle = (double)clamp_angle - SLICE_ANGLE(slice, D_801F04C0, D_801F04C8);
                    y = scale * func_00020bf0(pair_angle);
                    if (D_80197178[index].y < y) {
                        D_80197178[index].y = y;
                        D_80197178[index + 1].y = y;
                    }
                }
            }
        }
    }
}

static void func_0023E06C(s32 id, u8 *img) {
    if (D_801EFE48->flags & 1) {
        CombatDrawVertex *v = D_80197178;
        s32 h;
        s32 w;
        s32 i;
        s32 s;
        bzero(v, 0x400);
        h = (*(u16 *)((u8 *)(img) + (6)));
        w = (*(u16 *)((u8 *)(img) + (4)));
        D_80197178[0].field_04 = -h / 2;
        D_80197178[1].field_04 = (u32)h / 2;
        for (i = 2; i < 64; i += 2) {
            D_80197178[i].field_04 = (u32)h / 2;
            D_80197178[i + 1].field_04 = -h / 2;
        }
        func_0023DCC0(id);
        for (i = 0, s = 4; i < 64; i++) {
            if (i == 0 || i == 1) {
                D_80197178[i].u = 0;
                if (i & 1) {
                    D_80197178[i].v = h << 6;
                } else {
                    D_80197178[i].v = 0;
                }
            } else {
                D_80197178[i].u = s << 6;
                if (!(i & 1)) {
                    D_80197178[i].v = h << 6;
                } else {
                    D_80197178[i].v = 0;
                }
                if (i & 1) {
                    s += 4;
                }
            }
            D_80197178[i].field_06 = 0;
            D_80197178[i].field_0C[0] = 0;
            D_80197178[i].field_0C[1] = 0;
            D_80197178[i].field_0C[2] = 0;
            D_80197178[i].field_0C[3] = 0xFF;
        }
        D_80197178 += 64;
        D_801BA0DC(img + 8, 0, 0, 0, 2, w, h, 0, 0, 4, h - 1, 0, 0, 0, 0, 0, 0, 0);
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0x01) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((4)) & ((0x01 << (8)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((0) + (4)) & ((0x01 << (7)) - 1)) << (1))); _g->w1 = (unsigned int)(v); };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0x06) & ((0x01 << (8)) - 1)) << (24))) | (((unsigned int)(((unsigned int)((0) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) * 2) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)((0) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((2) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((3) * 2) & ((0x01 << (8)) - 1)) << (0)))); };
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        s = 4;
        for (i = 2; i < 62; i += 2) {
            D_801BA0DC(img + 8, 0, 0, 0, 2, w, h, s, 0, s + 4, h - 1, 0, 0, 0, 0, 0, 0, 0);
            s += 4;
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0x01) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((4)) & ((0x01 << (8)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((0) + (4)) & ((0x01 << (7)) - 1)) << (1))); _g->w1 = (unsigned int)(&v[i]); };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0x06) & ((0x01 << (8)) - 1)) << (24))) | (((unsigned int)(((unsigned int)((1) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) * 2) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)((1) * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((2) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((3) * 2) & ((0x01 << (8)) - 1)) << (0)))); };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        }
    }
}

s32 func_0023E3C8(u8 *o) {
    Ent23 *e = (Ent23 *)o;
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDE000000;
        _g->w1 = (u32)D_801F0090;
    }
    guMtxF2L(e->panel.mf, D_801969B0);
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDA380000;
        _g->w1 = (u32)D_801969B0;
    }
    func_0023E06C(e->panel.id, (u8 *)e->panel.img);
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xD8380002;
        _g->w1 = 0x40;
    }
    D_801969B0 += 0x40;
    return 0;
}

void func_0023E494(void) {
    s32 img = 0;
    s32 i;
    Ent23 *e;
    D_801EFE4C = D_801CC234(0x36EA02, 2);
    for (i = 0; i < 4; i++) {
        e = &D_801EFE48->ent[i];
        e->draw = func_0023E3C8;
        e->panel.id = i;
        e->panel.extent = 0x7C;
        guMtxIdentF(e->panel.mf);
        e->panel.mf[3][0] = -100.0f;
        e->panel.flags |= 0x10;
        e->panel.mf[3][2] = 10.0f;
        switch (i) {
            case 0:
                img = 2;
                e->sx = e->sy = e->sz = -13000;
                e->panel.angle = -0x57;
                e->panel.flags |= 2;
                break;
            case 1:
                img = 2;
                e->sx = e->sy = e->sz = -10000;
                e->panel.angle = 0x5A;
                e->panel.flags |= 1;
                break;
            case 2:
                img = 1;
                e->sx = e->sy = e->sz = -11500;
                e->panel.angle = 0x5A;
                e->panel.flags |= 2;
                break;
            case 3:
                img = 0;
                e->sx = e->sy = e->sz = -12000;
                e->panel.angle = 0x5A;
                e->panel.flags |= 1;
                break;
        }
        if (i == 2 || i == 3) {
            e->panel.img = D_801CC234(0x36EA02, img);
        } else {
            e->panel.img = D_801EFE4C;
        }
        D_801ADADC(e);
    }
}

void func_0023E674(void) {
    Ctx23 *s = D_801EFE48;
    s32 i;
    s32 m;
    i = 0;
    m = ~0x10;
    for (; i < 4; i++) {
        if ((*(u16 *)((u8 *)(s) + (0x23C))) & 1) {
            /* Not || or &&: retail ORs the two equality results (sltiu, or) and
             * tests the sum, and KMC turns either logical form into an AND of !=. */
            if (((s->ent[i].panel.id == 0) | (s->ent[i].panel.id == 3)) == 0) {
                continue;
            }
            goto set;
        } else if ((u16)(s->ent[i].panel.id - 1) < 2) {
        set:
            if (s->ent[i].panel.flags & 0x10) {
                s->ent[i].panel.flags = (s->ent[i].panel.flags & m) | 0x20;
            }
        }
    }
    (*(u16 *)((u8 *)(s) + (0x23C)))++;
}

s32 func_0023E708(void) {
    s32 n = 0;
    s32 i;
    Ent23 *e = D_801EFE48->ent;
    for (i = 0; i < 4; i++) {
        if (e[i].panel.flags & 0x10) {
            n++;
        }
    }
    return n == 4;
}

static inline void BlitRect23(u8 *dst, s32 dx, s32 dy, u8 *src, Rect23 r) {
    u8 *sImg = src + 8;
    u8 *dImg = dst + 8;
    u8 *sPal = sImg + D_801BE978(src[3], (*(u16 *)((u8 *)(src) + (4))), (*(u16 *)((u8 *)(src) + (6))));
    u8 *dPal = dImg + D_801BE978(dst[3], (*(u16 *)((u8 *)(dst) + (4))), (*(u16 *)((u8 *)(dst) + (6))));
    s32 i, j;
    for (j = 0; j < r.y1 - r.y0; j++) {
        for (i = 0; i < r.x1 - r.x0; i++) {
            D_801BEF14(dImg, (u16 *)dPal, dst[2], dst[3], (*(u16 *)((u8 *)(dst) + (4))), (*(u16 *)((u8 *)(dst) + (6))), dx + i, dy + j,
                          D_801BF59C(sImg, sPal, src[2], src[3], (*(u16 *)((u8 *)(src) + (4))), (*(u16 *)((u8 *)(src) + (6))),
                                        r.x0 + i, r.y0 + j));
        }
    }
}

static void func_0023E744(Rect23 a, Rect23 b, u8 *dst, u8 *src) {
    s32 x;
    s32 y;
    s32 w = a.x1 - a.x0;
    s32 h = a.y1 - a.y0;
    for (y = 0; y < h; y += b.y1 - b.y0) {
        Rect23 r = b;
        if (h < y + r.y1 - r.y0) {
            r.y1 = r.y0 + h - y;
        }
        for (x = 0; x < w; x += b.x1 - b.x0) {
            if (w < x + r.x1 - r.x0) {
                r.x1 = r.x0 + w - x;
            }
            BlitRect23(dst, a.x0 + x, a.y0 + y, src, r);
        }
    }
}

static inline void draw_run(ImageHeader *destination, u8 *source, TileRun *table, s32 index)
{
    s32 repeat;
    s32 x = table[index].x, y = table[index].y;
    for (repeat = 0; repeat < table[index].count; repeat++) {
        s32 tile = table[index].tile;
        func_00241494((u8 *)destination, x, y, source, D_801F00F0[tile]);
        if (table[index].vertical)
            y += D_801F00F0[tile].y1 - D_801F00F0[tile].y0;
        else
            x += D_801F00F0[tile].x1 - D_801F00F0[tile].x0;
    }
}

void func_0023E9E0(u8 **image)
{
    u8 *source;
    ImageHeader *destination;
    s32 index;
    destination = resource_alloc(func_00201E08(2, 280, 60) + 8);
    bzero(destination, func_00201E08(2, 280, 60) + 8);
    destination->magic[0] = '6';
    destination->magic[1] = '4';
    destination->format = 0;
    destination->size = 2;
    destination->width = 280;
    destination->height = 60;
    *image = (u8 *)destination;
    source = func_0023D090(0x36A9A0);
    destination = (ImageHeader *)*image;
    for (index = 0; index < 8; index++)
        draw_run(destination, source, D_801F0170, index);
    func_0023E744(D_801F01C0, D_801F01B0, (u8 *)destination, source);
    resource_free(source);
}

/* Define these after their uses so KMC loads each double from its own address. */
static const double D_801F04A0 = 180.0;
static const double D_801F04A8 = 3.141592653589793;
static const double D_801F04B0 = 180.0;
static const double D_801F04B8 = 3.141592653589793;
static const double D_801F04C0 = 180.0;
static const double D_801F04C8 = 3.141592653589793;
