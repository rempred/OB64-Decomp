#include "common/types.h"
#include "game/ovl06_scene_calls.h"
#include "game/ovl06_texture.h"
#include "game/ovl06_tween.h"

typedef struct TweenFA5 {
    u16 state;
    u8 unk02[0x16];
    s16 t;
    s16 n;
    s16 cur[4];
    s16 from[4];
    s16 to[4];
    u8 unk34[4];
    void *bufA;
    void *bufB;
} TweenFA5;

typedef struct {
    u8 reserved[3], size;
    u16 width, height;
    u8 pixels[1];
} Image;

typedef struct { s16 left, right; } Span;

typedef float f32;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    void *p0;
    void *p1;
    u8 (*mtx)[0x40];
} FbSetFA5;

extern s32 D_801B48A4[];
extern Gfx *gTitleCardDisplayListCursor;
extern FbSetFA5 *g_active_frame_buffers;
extern u16 gCardMatrixCount;

void *func_000016C4(void *p);
void *resource_alloc(u32 bytes);
void *resource_free(void *allocation);
void memset_00023780(void *destination, int bytes);
void func_00028F60(f32 mf[4][4], f32 x, f32 y, f32 z);
void guMtxF2L(f32 mf[4][4], void *m);

void func_000fd610(u8 *p, s16 a, u16 *x, u16 *y) {
    s32 i;
    for (i = 0; i < 4; i++) {
        (*(u16 *)((u8 *)(p) + (0x24 + i * 2))) = *x++;
        (*(u16 *)((u8 *)(p) + (0x2C + i * 2))) = *y++;
    }
    (*(s16 *)((u8 *)(p) + (0x18))) = 0;
    (*(s16 *)((u8 *)(p) + (0x1A))) = a;
}

void func_000fd64c(TweenFA5 *tw) {
    s32 i;
    switch (tw->state) {
        case 0xFFFF:
            tw->state = 0xFFFE;
            return;
        case 0xFFFE:
            tw->state = 0xFFFD;
            return;
        case 0xFFFD:
            func_000016C4(tw->bufA);
            func_000016C4(tw->bufB);
            tw->state = 0;
            return;
        case 0:
            return;
        default:
            if (tw->t < tw->n) {
                for (i = 0; i < 4; i++) {
                    tw->cur[i] = tw->from[i] + (tw->to[i] - tw->from[i]) * tw->t / tw->n;
                }
                tw->t++;
            } else {
                for (i = 0; i < 4; i++) {
                    tw->cur[i] = tw->to[i];
                }
            }
            break;
    }
}

#define MARK_ROWS(horizontal, vertical) { \
    Span *bottom, *top; \
    coordinate = center_y + (vertical); \
    if (coordinate >= source->height) coordinate = source->height - 1; \
    bottom = (Span *)((u32)coordinate * sizeof(Span) + (u32)spans); \
    coordinate = center_y - (vertical); \
    if (coordinate < 0) coordinate = 0; \
    top = (Span *)((u32)coordinate * sizeof(Span) + (u32)spans); \
    bottom->right = center_x + (horizontal); \
    bottom->left = center_x - (horizontal); \
    top->right = center_x + (horizontal); \
    top->left = center_x - (horizontal); \
}

static void func_000FD77C(void *image, void *output, int radius, int center_x, int center_y)
{
    Image *source = image;
    s32 x, y, decision, row, coordinate;
    Span *spans;
    u8 *src_pixels, *dst_pixels;
    s32 span_bytes, bits;

    bits = source->width * source->height * D_801B48A4[source->size];
    bits /= 8;
    dst_pixels = ((Image *)output)->pixels;
    memset_00023780(dst_pixels, bits);
    if (radius == 0)
        return;
    span_bytes = source->height * sizeof(Span);
    spans = resource_alloc(span_bytes);
    memset_00023780(spans, span_bytes);
    x = 0;
    y = radius;
    decision = 3 - 2 * y;
    while (x <= y) {
        MARK_ROWS(x, y);
        MARK_ROWS(y, x);
        if (decision < 0)
            decision = decision + 4 * x + 6;
        else {
            decision = decision + 4 * (x - y) + 10;
            y--;
        }
        x++;
    }
    for (row = 0; row < source->height; row++) {
        if (spans[row].left < 0)
            spans[row].left = 0;
        if (spans[row].right >= source->width)
            spans[row].right = source->width - 1;
    }
    {
        s32 scanline;
    scanline = 0;
    src_pixels = source->pixels;
    dst_pixels = ((Image *)output)->pixels;
    for (; scanline < source->height; scanline++) {
        s32 offset;
        coordinate = spans[scanline].left;
        offset = scanline * source->width + coordinate;
        for (; coordinate <= spans[scanline].right; offset++, coordinate++)
            dst_pixels[offset] = src_pixels[offset];
    }
    }
    resource_free(spans);
}

#undef MARK_ROWS

void func_000FD9F8(TweenFA5 *tw) {
    f32 mf[4][4];
    switch (tw->state) {
        case 0:
        case 0xFFFD:
        case 0xFFFE:
        case 0xFFFF:
            return;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xE200001C;
        _g->w1 = 0x4041C8;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xFC119623;
        _g->w1 = 0xFF2FFFFF;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xFA000000;
        _g->w1 = ((u8)tw->cur[0] << 24) | ((u8)tw->cur[1] << 16) | ((u8)tw->cur[2] << 8) | (u8)tw->cur[3];
    }
    func_00028F60(mf, (*(f32 *)((u8 *)(tw) + (0x10))), (*(f32 *)((u8 *)(tw) + (0x14))), 1.0f);
    mf[3][0] = (*(f32 *)((u8 *)(tw) + (8)));
    mf[3][1] = (*(f32 *)((u8 *)(tw) + (0xC)));
    mf[3][2] = 0.0f;
    guMtxF2L(mf, g_active_frame_buffers->mtx[gCardMatrixCount]);
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDA380000;
        _g->w1 = (u32)g_active_frame_buffers->mtx[gCardMatrixCount++];
    }
    switch (tw->state) {
        case 1:
            func_000fcd70((*(void * *)((u8 *)(tw) + (4))), 0, 0);
            break;
        case 2:
            func_000FD77C((*(void * *)((u8 *)(tw) + (4))), (*(void * *)((u8 *)(tw) + (0x38 + (*(s32 *)((u8 *)(tw) + (0x34))) * 4))),
                                     (*(s32 *)((u8 *)(tw) + (0x40))), (*(s32 *)((u8 *)(tw) + (0x44))), (*(s32 *)((u8 *)(tw) + (0x48))));
            func_000fcd70((*(void * *)((u8 *)(tw) + (0x38 + (*(s32 *)((u8 *)(tw) + (0x34))) * 4))), 0, 0);
            (*(s32 *)((u8 *)(tw) + (0x34))) ^= 1;
            break;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xD8380002;
        _g->w1 = 0x40;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
}

void func_000FDC4C(void *arg0, void *image, float x, float y, s16 alpha) {
    *(void **)((unsigned char *)arg0 + 0xC) = image;
    *(float *)((unsigned char *)arg0 + 4) = x;
    *(float *)((unsigned char *)arg0 + 8) = y;
    (*(signed short *)((signed char *)(arg0) + (0x16))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0x14))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0x12))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0))) = 1;
    (*(unsigned short *)((signed char *)(arg0) + (0x18))) = alpha;
    (*(unsigned short *)((signed char *)(arg0) + (0x10))) = alpha;
}

void func_000FDC7C(void *arg0, signed short arg1, signed short arg2, signed short arg3) {
    (*(signed short *)((signed char *)(arg0) + (0x12))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0x14))) = arg1;
    (*(signed short *)((signed char *)(arg0) + (0x16))) = arg2;
    (*(signed short *)((signed char *)(arg0) + (0x18))) = arg3;
}
