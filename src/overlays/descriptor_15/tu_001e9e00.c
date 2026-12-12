#include "common/types.h"
#include "game/boot_memory_copy.h"
#include "game/combat_draw.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_10_resource_header.h"

typedef struct ImageRecord {
    Descriptor10ResourceHeader header;
    u32 field08;
    struct ImageRecord *next;
} ImageRecord;

typedef float f32;

static s32 *D_801BA6B0;
static s16 *D_801BA6B4;
static u8 *D_801BA6B8;
static u8 *D_801BA6BC;

extern u8 D_801BA70D;

extern void func_00023780(void *, unsigned int);
u32 func_001CE070(s32 size, u32 width);
void *resource_alloc(u32 bytes);
void *resource_free(void *allocation);
u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *destination, u32 handle);
void *func_00001330(u32 size);
void *func_000016C4(void *allocation);

/* Same code as func_002103EC apart from placement-relative jumps. */
void func_001E9E00(CombatDrawVertex *vertex, int xInput, int yInput, int uInput, int vInput)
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

/* Keep the width loads in each format branch for the retail call schedule. */
#define MEASURE_RECORD(out, type, item) { \
    if ((type) == 1) { \
        (out) = (int)func_001CE070(2, (item)->header.width) * (item)->header.height; \
    } else if ((type) == 3) { \
        (out) = (int)func_001CE070(3, (item)->header.width) * (item)->header.height; \
    } else { \
        (out) = (int)(func_001CE070(2, (item)->header.width) + \
                      func_001CE070(1, (item)->header.width)) * (item)->header.height; \
    } \
}

void *func_001E9E78(void *input)
{
    Descriptor10ResourceHeader *header = input;
    ImageRecord *record, **link;
    int payload, bytes;
    unsigned int index;
    void *copy;

    if (*(u16 *)header == 0x4235) {
        record = (ImageRecord *)(header + 1);
        MEASURE_RECORD(payload, header->field_02, record);
        bytes = payload + 24;
        copy = resource_alloc(bytes);
        memcpy_aligned(copy, header, bytes);
        link = &((ImageRecord *)((u8 *)copy + 8))->next;
        *link = 0;
        for (index = 1; index < header->flags; index++) {
            record = (ImageRecord *)((u8 *)record + (payload + 16));
            MEASURE_RECORD(payload, header->field_02, record);
            bytes = payload + 16;
            *link = resource_alloc(bytes);
            memcpy_aligned(*link, record, bytes);
            link = &(*link)->next;
            *link = 0;
        }
        resource_free(header);
        return copy;
    }
    {
        Descriptor10ResourceHeader *image = input;
        void *single;
        payload = 8 + (int)func_001CE070(image->flags, image->width) * image->height;
        single = resource_alloc(payload);
        memcpy_aligned(single, input, payload);
        resource_free(input);
        return single;
    }
}

void func_001EA0B8(void) {
    u8 *p = func_00001330(D_8009DAF4(0x315736));
    s32 a;
    s32 b;
    s32 c;
    D_8009DBB8(p, 0x315736);
    a = (*(u16 *)((u8 *)(p) + (0xC)));
    b = (*(u16 *)((u8 *)(p) + (0x12)));
    c = (*(u16 *)((u8 *)(p) + (0x14)));
    D_801BA6B0 = (s32 *)p;
    D_801BA6BC = (u8 *)((s32)p + a);
    D_801BA6B4 = (s16 *)((s32)p + b);
    D_801BA6B8 = (u8 *)((s32)p + c);
}

void func_001EA134(void) {
    func_000016C4(D_801BA6B0);
}

s16 func_001EA158(s32 sequence, s32 index, s32 *out1, s32 *out2, s32 *out3,
                  s32 *out4, s32 *out5)
{
    s16 *record = (s16 *)((u8 *)D_801BA6B4 + D_801BA6B4[sequence]);
    record += index * 11;

    if (record[0] != -1) {
        if (out1) *out1 = record[1];
        if (out2) *out2 = record[2];
        if (out3) *out3 = record[3];
        if (out4) *out4 = record[4];
        if (out5) *out5 = record[5];
    }
    return record[0];
}

s32 func_001EA1FC(s32 k, s32 j, s32 *a, s32 *b, s32 *c, s32 *d, s32 *e, s32 *f, s32 *g, s32 *h) {
    s16 *t;
    t = (s16 *)(D_801BA6B8 + ((s16 *)D_801BA6B8)[k]);
    t += j * 13;
    if (t[0] != -1) {
        if (a != ((void *)0)) {
            *a = t[1];
        }
        if (b != ((void *)0)) {
            *b = t[2];
        }
        if (c != ((void *)0)) {
            *c = t[3];
        }
        if (d != ((void *)0)) {
            if ((u16)t[4] == 0x8000) {
                *d = 0x80000000;
            } else {
                *d = t[4];
            }
        }
        if (e != ((void *)0)) {
            *e = t[5];
        }
        if (f != ((void *)0)) {
            *f = t[6];
        }
        if (g != ((void *)0)) {
            *g = t[7];
        }
        if (h != ((void *)0)) {
            *h = t[8];
        }
    }
    return t[0];
}

void func_001EA2F4(u8 *o, f32 *r, f32 *g, f32 *b) {
    s32 y = (*(s16 *)((u8 *)(o) + (0x16)));
    s32 h = (*(s16 *)((u8 *)(o) + (0x1A)));
    f32 t = h + y + 190;
    u8 *c = D_801BA6BC + D_801BA70D * 6;
    f32 k;
    if (t < 0.0f) {
        t = 0.0f;
    } else if (380.0f < t) {
        t = 380.0f;
    }
    k = 380.0f - t;
    *r = k * ((f32)c[3] - (f32)c[0]) / 380.0f + (f32)c[0];
    *g = k * ((f32)c[4] - (f32)c[1]) / 380.0f + (f32)c[1];
    *b = k * ((f32)c[5] - (f32)c[2]) / 380.0f + (f32)c[2];
}

/* Same code as func_001FCB28 apart from placement-relative jumps. */
#define FIELD COMBAT_DRAW_FIELD
#define PAIR COMBAT_DRAW_PAIR
#define LOAD_FLAGS (FIELD(7, 24, 3) | FIELD(cmt, 18, 2) | FIELD(maskt, 14, 4) | \
                    FIELD(shiftt, 10, 4) | FIELD(cms, 8, 2) | FIELD(masks, 4, 4) | FIELD(shifts, 0, 4))
#define RENDER_FLAGS (FIELD(palette, 20, 4) | FIELD(cmt, 18, 2) | FIELD(maskt, 14, 4) | \
                    FIELD(shiftt, 10, 4) | FIELD(cms, 8, 2) | FIELD(masks, 4, 4) | FIELD(shifts, 0, 4))
#define COORD(x, y, shift, prefix) ((prefix) | FIELD((u32)(x) << (shift), 12, 12) | FIELD((u32)(y) << 2, 0, 12))
#define TEXTURE(imageWord, loadWord, renderWord, imageWidth, line, xshift) { \
    PAIR((imageWord) | (((imageWidth) - 1) & 0xFFF), (u32)image); \
    PAIR((loadWord) | (((line) & 0x1FF) << 9), LOAD_FLAGS); \
    PAIR(0xE6000000, 0); \
    PAIR(COORD(x0, y0, xshift, 0xF4000000), COORD(x1, y1, xshift, 0x07000000)); \
    PAIR(0xE7000000, 0); \
    PAIR((renderWord) | (((line) & 0x1FF) << 9), RENDER_FLAGS); \
    PAIR(COORD(x0, y0, 2, 0xF2000000), COORD(x1, y1, 2, 0)); \
}

/* The height argument is an unused ABI slot. End coordinates are inclusive.
 * Signed shifts in the line calculations retain the original negative-input
 * rounding. Coordinate packing uses unsigned shifts before masking.
 * Plain compound command macros and prefix-first field packing preserve the
 * compiler's command scheduling. The do/while wrappers retain extra loop notes.
 */
void func_001EA40C(void *image, int type, int format, int width, int height,
                   int x0, int y0, int x1, int y1, u32 palette,
                   u32 cms, u32 cmt, u32 masks, u32 maskt,
                   u32 shifts, u32 shiftt)
{
    switch (type) {
    case 0:
        switch (format) {
        case 2:
            TEXTURE(0xFD100000, 0xF5100000, 0xF5100000, width,
                    (int)(((u32)x1 - (u32)x0) * 2 + 9) >> 3, 2);
            return;
        case 3:
            TEXTURE(0xFD180000, 0xF5180000, 0xF5180000, width,
                    (int)(((u32)x1 - (u32)x0) * 2 + 9) >> 3, 2);
            return;
        }
        return;
    case 3:
        switch (format) {
        case 0:
            TEXTURE(0xFD680000, 0xF5680000, 0xF5600000, width >> 1,
                    (((int)((u32)x1 - (u32)x0 + 1) >> 1) + 7) >> 3, 1);
            return;
        case 1:
            TEXTURE(0xFD680000, 0xF5680000, 0xF5680000, width,
                    (int)((u32)x1 - (u32)x0 + 8) >> 3, 2);
            return;
        case 2:
            TEXTURE(0xFD700000, 0xF5700000, 0xF5700000, width,
                    (int)(((u32)x1 - (u32)x0) * 2 + 9) >> 3, 2);
            return;
        }
        return;
    case 4:
        switch (format) {
        case 0:
            TEXTURE(0xFD880000, 0xF5880000, 0xF5800000, width >> 1,
                    (((int)((u32)x1 - (u32)x0 + 1) >> 1) + 7) >> 3, 1);
            return;
        case 1:
            TEXTURE(0xFD880000, 0xF5880000, 0xF5880000, width,
                    (int)((u32)x1 - (u32)x0 + 8) >> 3, 2);
            return;
        }
        return;
    }
}
