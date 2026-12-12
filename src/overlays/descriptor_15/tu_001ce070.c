#include "common/bcopy.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/boot_archive_record.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_15_animation.h"
#include "game/descriptor_15_image.h"
#include "game/descriptor_15_image_scene.h"
#include "game/descriptor_15_image_slots.h"
#include "game/descriptor_15_indexed_pixels.h"
#include "game/descriptor_15_slot_state.h"
#include "game/descriptor_15_texture.h"
#include "game/framebuffer_list.h"
#include "game/ovl03_curve.h"
#include "game/resource_arena.h"
#include "game/sound_channel.h"
#include "game/sound_channel_services.h"
#include "game/sound_channel_table.h"

typedef struct {
    u32 field00, count;
    Curve ***curves;
    u8 pad0C[0x0C];
    float **values;
} CurveInput;

typedef float f32;

typedef struct {
    f32 m[4][4];
    s32 pad;
} MtxCE;

typedef Descriptor10ResourceHeader Header;

typedef struct {
    s32 id;
    u8 unk04[4];
    void *p08;
    u8 unk0C[0xC];
    u32 count;
    u8 unk1C[0xC];
    void *p28;
    u8 unk2C[8];
    void **parts;
    void *p38;
    void *p3C;
    u8 unk40[0x18];
    void *p58;
} Ent1CE;

typedef struct {
    u16 a;
    s16 b;
    s16 c;
    u16 d;
    u16 e;
    u16 f;
    u16 sx;
    u16 sy;
} Key1CE;

typedef struct {
    s32 a;
    s32 b;
    s32 c;
    s32 d;
    s32 e;
    s32 f;
    f32 sx;
    f32 sy;
    u8 index;
} KeyOut1CE;

typedef struct {
    s16 v[9];
} Cfg1CE;

extern ResourceArchiveTemplate D_801B99A0;
extern s32 D_801B8090;
extern s32 D_801B8094;
extern s32 g_resource_state_word;
extern void *D_801B8080[2];
extern u8 *D_801B8088[2];
extern u8 D_800E7A0C;
extern u8 *D_801B808C;
extern void *D_801B8084;
extern u8 g_resource_state_byte_0;
extern u8 g_resource_state_byte_1;
extern u8 g_resource_state_byte_2;
extern void *D_800A8204[3];
extern void *D_800C4BB8;
extern void *D_800E8210;
extern u8 D_80186380[];
extern u8 D_801BA710[];
extern u8 D_80243DB0[];
extern u8 D_801B80B0[];
extern const double D_801B99B0;
extern const double D_801B99B8;
extern Ent1CE *D_801BA6F8;
extern u8 D_801B8098[];
extern s32 D_801B80C4[3];
extern s16 D_801B80D0[4];
extern s32 D_801BA530;
extern s32 D_801BA534;
extern s32 D_801BA538;
extern u32 D_801BA53C;
extern s32 D_801BA540;
extern u8 D_801BA544;
extern u8 D_801BA545;
extern u8 D_801BA6E1;
extern s32 D_801BA6EC;
extern s32 D_801BA6F0;
extern u16 D_800E8700;
extern u16 D_800E8100;
extern SoundChannel g_func_0015DF10_match;
extern SoundChannel g_bgm_sound_channel;
extern s32 D_800E9C0A;
extern SoundChannel *D_801B80D8[];
extern s32 D_80186FF0;
extern u8 g_item_inventory[];
extern u8 D_80193BC0_copy[];
extern u8 D_80195560_copy[];
extern u8 g_equipment_inventory[];
extern u8 g_character_roster_order[];
extern u8 D_80197168[];
extern u8 D_801951B0[];
extern u8 D_80196A38[];
extern Cfg1CE D_800E9C08;
extern Cfg1CE D_800ABD80;
extern u16 D_800C4B28;
extern u16 D_800E9BE4;
extern s32 D_801B80E0[];
extern u8 D_800E82C4;
extern u8 D_800E9C11;
extern u8 D_801BA533;
extern u8 D_801B8128[];
extern u8 D_801B812C[];
extern u8 D_801B8130[];
extern u8 D_801B8198[];
extern u8 D_801B8110[];

void *func_00001330(u32 size);
void *func_000016C4(void *allocation);
u32 D_8009DAF4(u32 id);
void *D_8009DBB8(void *destination, u32 handle);
u32 func_0000ABE0(const u8 *p);
u32 func_0000A510(u8 *dst, const u8 *src);
u8 func_00042c30(void);
void func_00019e10(void);
void boot_mode_message_select(s32 a);
void func_00019fc0(void);
void func_00025a10(u32 f);
void D_8016CD50(signed char a);
u8 D_8016CD30(void);
u32 osVirtualToPhysical(void *p);
void boot_resource_global_handle_release(void);
void D_801792BC(void);
void D_8017BF10(void);
void func_00003798(void);
void D_80179058(void);
void func_00001314(void);
void D_8009DAEC(void);
void D_80179060(void);
void D_8017BDC0(void);
void boot_resource_global_handle_slot_record_prepare(void);
void func_00022e90(float matrix[4][4], float x, float y, float z);
void guMtxCatF(float a[4][4], float b[4][4], float out[4][4]);
void bzero(void *destination, s32 bytes);
void *boot_resource_probe_dispatch_result_build(s32 id);
void D_800EA7E4(SoundChannel *, int);
void D_800EA8CC(s32 v);
void D_8016C900(void);
void D_80184D70(void);
s32 func_00046694(s32 mask);
s32 D_80170794(s32 flag);

u32 func_001CE070(s32 siz, u32 w) {
    if (siz == 3) {
        return ((w + 3) >> 2) << 4;
    }
    if (siz == 2) {
        return ((w + 3) >> 2) << 3;
    }
    if (siz == 1) {
        return ((w + 7) >> 3) << 3;
    }
    return ((w + 15) >> 4) << 3;
}

u32 func_001CE0C4(s32 siz, u32 w) {
    if (siz == 3) {
        return ((w + 3) >> 2) << 2;
    }
    if (siz == 2) {
        return ((w + 3) >> 2) << 2;
    }
    if (siz == 1) {
        return ((w + 7) >> 3) << 3;
    }
    return ((w + 15) >> 4) << 4;
}

u32 func_001CE114(s32 siz, u32 w, s32 h) {
    u32 r;
    if (siz == 3) {
        r = ((w + 3) >> 2) << 4;
    } else if (siz == 2) {
        r = ((w + 3) >> 2) << 3;
    } else if (siz == 1) {
        r = ((w + 7) >> 3) << 3;
    } else {
        r = ((w + 15) >> 4) << 3;
    }
    return r * h;
}

/* Same code as func_001FD56C apart from placement-relative jumps. */
#define FIELD COMBAT_DRAW_FIELD
#define PAIR COMBAT_DRAW_PAIR
#define LOAD_FLAGS (FIELD(7, 24, 3) | FIELD(cmt, 18, 2) | FIELD(maskt, 14, 4) | \
                    FIELD(shiftt, 10, 4) | FIELD(cms, 8, 2) | FIELD(masks, 4, 4) | FIELD(shifts, 0, 4))
#define RENDER_FLAGS (FIELD(tile, 24, 3) | FIELD(palette, 20, 4) | FIELD(cmt, 18, 2) | FIELD(maskt, 14, 4) | \
                    FIELD(shiftt, 10, 4) | FIELD(cms, 8, 2) | FIELD(masks, 4, 4) | FIELD(shifts, 0, 4))
#define COORD(x, y, shift, prefix) ((prefix) | FIELD((u32)(x) << (shift), 12, 12) | FIELD((u32)(y) << 2, 0, 12))
#define TEXTURE(imageWord, loadWord, renderWord, imageWidth, line, xshift) { \
    PAIR((imageWord) | (((imageWidth) - 1) & 0xFFF), (u32)image); \
    PAIR((loadWord) | (((line) & 0x1FF) << 9) | FIELD(textureMemory, 0, 9), LOAD_FLAGS); \
    PAIR(0xE6000000, 0); \
    PAIR(COORD(x0, y0, xshift, 0xF4000000), COORD(x1, y1, xshift, 0x07000000)); \
    PAIR(0xE7000000, 0); \
    PAIR((renderWord) | (((line) & 0x1FF) << 9) | FIELD(textureMemory, 0, 9), RENDER_FLAGS); \
    PAIR(COORD(x0, y0, 2, 0xF2000000), COORD(x1, y1, 2, FIELD(tile, 24, 3))); \
}

/* The height argument is an unused ABI slot. End coordinates are inclusive.
 * Signed shifts in the line calculations retain the original negative-input
 * rounding. Coordinate packing uses unsigned shifts before masking.
 * Plain compound command macros and prefix-first field packing preserve the
 * compiler's command scheduling. The do/while wrappers retain extra loop notes.
 */
void func_001CE174(void *image, u32 textureMemory, u32 tile,
                   int type, int format, int width, int height,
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
    case 2:
        switch (format) {
        case 0:
            TEXTURE(0xFD480000, 0xF5480000, 0xF5400000, width >> 1,
                    (((int)((u32)x1 - (u32)x0 + 1) >> 1) + 7) >> 3, 1);
            return;
        case 1:
            TEXTURE(0xFD480000, 0xF5480000, 0xF5480000, width,
                    (int)((u32)x1 - (u32)x0 + 8) >> 3, 2);
            return;
        }
        return;
    }
}

void *func_001CEAD0(s32 id) {
    s32 size = D_8009DAF4(id);
    u8 *raw = func_00001330(size);
    void *out;
    D_8009DBB8(raw, id);
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_801B99A0.input;
        ResourceArchiveRequest req = D_801B99A0.request;
        arc.buffer = raw;
        arc.size = size;
        boot_resource_archive_load_many(&arc, &req, 1);
        out = req.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

void *func_001CEBE0(s32 id, s32 k, s32 *outSize) {
    s32 *index = func_00001330(D_8009DAF4(id));
    s32 size;
    u8 *raw;
    void *out;
    raw = (u8 *)index;
    D_8009DBB8(raw, id);
    {
        s32 e = index[k];
        func_000016C4(raw);
        size = D_8009DAF4(e);
        raw = func_00001330(size);
        D_8009DBB8(raw, e);
    }
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveInput arc = D_801B99A0.input;
        ResourceArchiveRequest req = D_801B99A0.request;
        arc.buffer = raw;
        arc.size = size;
        boot_resource_archive_load_many(&arc, &req, 1);
        out = req.buffer;
        size = req.size;
    } else {
        size = func_0000ABE0(raw);
        out = func_00001330(size);
        func_0000A510(out, raw);
    }
    if (outSize != ((void *)0)) {
        *outSize = size;
    }
    func_000016C4(raw);
    return out;
}

static inline void ArcInit1CE(ResourceArchiveTemplate *a) {
    *a = D_801B99A0;
}

void *func_001CED40(s32 id, s32 k) {
    s32 *index = func_00001330(D_8009DAF4(id));
    s32 size;
    u8 *raw;
    void *out;
    raw = (u8 *)index;
    D_8009DBB8(raw, id);
    {
        s32 e = index[k];
        func_000016C4(raw);
        size = D_8009DAF4(e);
        raw = func_00001330(size);
        D_8009DBB8(raw, e);
    }
    if (raw[2] == '-' && raw[3] == 'l' && raw[4] == 'h') {
        ResourceArchiveTemplate arc;
        ResourceArchiveTemplate req;
        ArcInit1CE(&arc);
        ArcInit1CE(&req);
        arc.input.buffer = raw;
        arc.input.size = size;
        boot_resource_archive_load_many(&arc.input, &req.request, 1);
        out = req.request.buffer;
    } else {
        out = func_00001330(func_0000ABE0(raw));
        func_0000A510(out, raw);
    }
    func_000016C4(raw);
    return out;
}

static inline u32 row_bytes(s32 size, u32 width)
{
    if (size == 3) {
        return ((width + 3) >> 2) << 4;
    }
    if (size == 2) {
        return ((width + 3) >> 2) << 3;
    }
    if (size == 1) {
        return ((width + 7) >> 3) << 3;
    }
    return ((width + 15) >> 4) << 3;
}

static inline u32 tile_width(s32 size, u32 width)
{
    if (size == 3) {
        return ((width + 3) >> 2) << 2;
    }
    if (size == 2) {
        return ((width + 3) >> 2) << 2;
    }
    if (size == 1) {
        return ((width + 7) >> 3) << 3;
    }
    return ((width + 15) >> 4) << 4;
}

#define EMIT COMBAT_DRAW_PAIR
#define SYNC() EMIT(0xE7000000, 0)
#define SCALED(pixel) ((s32)((u32)(pixel) << coord_shift))
#define NONNEGATIVE(value) ((value) > 0 ? (value) : 0)
#define NONPOSITIVE(value) ((value) < 0 ? (value) : 0)
#define CLIPPED(pixel) ((u32)NONNEGATIVE((s16)SCALED(pixel)) & 0xFFF)
#define DELTA (1 << step_shift)

/* Clipping advances the texture origin in units of 1/32 texel. */
#define ADJUST(pixel, delta) (((s16)SCALED(pixel) * (s16)(delta)) >> 7)
#define CORRECTION(pixel, delta) \
    ((s16)(delta) < 0 ? NONNEGATIVE(ADJUST(pixel, delta)) : NONPOSITIVE(ADJUST(pixel, delta)))

/* The texture S test uses a signed halfword. The T test uses the full shifted coordinate. */
#define START_S(pixel, texel) \
    ((s16)SCALED(pixel) < 0 ? (u16)((texel) - CORRECTION(pixel, DELTA)) : (u16)(texel))
#define START_T(pixel, texel) \
    ((u16)((texel) - (SCALED(pixel) < 0 ? CORRECTION(pixel, DELTA) : 0)))
#define DRAW_RECT(left, top, right, bottom, texture_s, texture_t) { \
    SYNC(); \
    EMIT(0xE4000000 | (CLIPPED(right) << 12) | CLIPPED(bottom), \
         (CLIPPED(left) << 12) | CLIPPED(top)); \
    EMIT(0xE1000000, ((u32)START_S(left, texture_s) << 16) | START_T(top, texture_t)); \
    EMIT(0xF1000000, ((u32)(u16)DELTA << 16) | (u16)DELTA); \
    SYNC(); \
}

void func_001CEE8C(SizeCE *image, s32 left, s32 top, s32 width, s32 height, s32 x, s32 y)
{
    s32 coord_shift = (func_00042c30() ? 3 : 0) | 2;
    s32 step_shift = func_00042c30() ? 9 : 10;
    s32 stride = row_bytes(image->unk0[3], width);
    s32 row;
    s32 rows = 0x1000 / stride;
    if (image->unk0[2] == 2) rows = 0x800 / stride;
    for (row = 0; row < height; row += rows) {
        s32 size = rows;
        if (height - row < size) size = height - row;
        func_001CE174(image + 1, 0, 0, image->unk0[2], image->unk0[3],
                      tile_width(image->unk0[3], image->w), image->h, left, top + row,
                      left + tile_width(image->unk0[3], width) - 1, top + row + size - 1,
                      0, 0, 0, 0, 0, 0, 0);
        DRAW_RECT(x, y + row, x + width, y + row + size, (u32)left << 5, (u32)(top + row) << 5);
    }
    EMIT(0xE0000000, 0);
    SYNC();
}

void func_001CF3AC(SizeCE *s, s32 a, s32 b) {
    func_001CEE8C(s, 0, 0, s->w, s->h, a, b);
}

static void func_001CF3E0(void) {
    D_801B8090 = 0;
}

void func_001CF3EC(void) {
    u8 **raw = D_801B8088;
    void **fb;
    u8 *r0;
    u8 *r1;
    u32 mask;
    raw[0] = func_00001330(0x9603F);
    r1 = D_801B8088[1] = func_00001330(0x9603F);
    r0 = raw[0];
    mask = ~0x3F;
    fb = D_801B8080;
    D_801B8080[1] = (void *)(((u32)r1 + 0x3F) & mask);
    g_resource_state_word = 0;
    D_801B8094 = 0;
    fb[0] = (void *)(((u32)r0 + 0x3F) & mask);
    func_00019e10();
    boot_mode_message_select(9);
    func_00019fc0();
    func_00019eb0(fb, 2);
    func_00025a10(0x9A);
    D_800E7A0C = 0;
    D_8016CD50(1);
    D_801B8090 = 1;
}

/* Inlining scalar slot accesses keeps KMC's separate symbol references. */
static __inline__ void store_raw_slot(u8 **slot, u8 *value)
{
    *slot = value;
}

static __inline__ u8 *load_raw_slot(u8 **slot)
{
    return *slot;
}

static __inline__ void store_aligned_slot(void **slot, void *value)
{
    *slot = value;
}

void func_001CF4B4(void) {
    u8 *r0;
    u8 *r1;
    u32 mask;
    store_raw_slot(D_801B8088, func_00001330(0x9603F));
    r1 = D_801B808C = func_00001330(0x9603F);
    r0 = load_raw_slot(D_801B8088);
    mask = ~0x3F;
    D_801B8084 = (void *)(((u32)r1 + 0x3F) & mask);
    g_resource_state_word = 0;
    D_801B8094 = 0;
    store_aligned_slot(D_801B8080, (void *)(((u32)r0 + 0x3F) & mask));
    func_00019e10();
    boot_mode_message_select(9);
    func_00019fc0();
    func_00019eb0(D_801B8080, 2);
    func_00025a10(0x9A);
    D_800E7A0C = 0;
    D_8016CD50(1);
    D_801B8090 = 1;
    D_801B8094 = (s32)func_00001330(0x9603F);
}

void func_001CF588(void) {
    u8 **raw;
    func_00019e10();
    boot_mode_message_select(2);
    func_00019fc0();
    func_00019eb0(D_800A8204, 3);
    D_800E7A0C = 1;
    D_800C4BB8 = D_800A8204[0];
    D_8016CD50(0);
    raw = D_801B8088;
    D_801B8090 = 1;
    func_000016C4(raw[0]);
    raw[0] = ((void *)0);
    func_000016C4(D_801B808C);
    D_801B808C = ((void *)0);
    if (D_801B8094 != 0) {
        func_000016C4((void *)D_801B8094);
        g_resource_state_word = 0;
        D_801B8094 = 0;
        g_resource_state_byte_2 = 0;
        g_resource_state_byte_1 = 0;
        g_resource_state_byte_0 = 0;
    }
}

void func_001CF65C(void) {
    if (D_8016CD30()) {
        func_00025a10(0x9A);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE3000A01, 0x300000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE200001C, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0xA00780);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        if (g_resource_state_word != 0) {
            COMBAT_DRAW_PAIR(0xFE000000, g_resource_state_word - 0x80000000);
            COMBAT_DRAW_PAIR(0xFF10027F, g_resource_state_word - 0x80000000);
            COMBAT_DRAW_PAIR(0xF7000000, 0xFFFCFFFC);
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80186380);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
        COMBAT_DRAW_PAIR(0xFF10027F, osVirtualToPhysical(D_800E8210));
        if (D_801B8090 != 0) {
            COMBAT_DRAW_PAIR(0xF7000000, 0x10001);
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80186380);
        }
        D_801B8090 = 1;
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE3000A01, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

void func_001CF8F0(void) {
    if (D_8016CD30()) {
        g_resource_state_byte_2 = 1;
        g_resource_state_byte_1 = 1;
        g_resource_state_byte_0 = 1;
        if (g_resource_state_word == 0) {
            g_resource_state_word = (D_801B8094 + 0x3F) & ~0x3F;
        }
        func_001CF65C();
    }
}

void func_001CF960(void) {
    boot_resource_global_handle_release();
    D_801792BC();
    D_8017BF10();
    func_00003798();
    D_80179058();
    func_00001314();
    resource_arena_init(D_801BA710, 0x80400000U - (u32)D_801BA710);
    D_8009DAEC();
}

void func_001CF9C0(void) {
    func_00003798();
    func_00001314();
    resource_arena_init(D_80243DB0, 0x80400000U - (u32)D_80243DB0);
    D_8009DAEC();
    D_80179060();
    D_8017BDC0();
    boot_resource_global_handle_slot_record_prepare();
}

static void func_001CFA18(void)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_801B80B0);
}

float func_001CFA60(Curve *curve, float time)
{
    CurveKey *left, *right;
    int low, high, middle;
    float firstTime, lastTime, period, leftTangent, rightTangent;
    float span, slope, leftValue, rightValue, leftTime, rightTime;
    float squared, inverse, inverseSquared;
    float cubic, quadratic, tangent, twiceCubic, threeSquared;

    CurveKey *before, *after;
    if (!curve || !curve->n) return 0.0f;
    before = curve->keys;
    if (time < before[0].t) {
        switch (curve->pre) {
        case 1:
            if (curve->n == 1) return before[0].v;
            left = before;
            span = left[1].t - left->t;
            if (curve->slopeMode == 1 && span != 0.0) {
                slope = (left[1].v - left->v) / span;
            } else {
                slope = left->in;
            }
            return left->v - (left->t - time) * slope;
        case 0:
            return before[0].v;
        case 2:
            if (curve->n == 1) return before[0].v;
            span = before[0].t;
            lastTime = before[curve->n - 1].t;
            period = lastTime - span;
            while (time < span) time += period;
            break;
        default:
            return 0.0f;
        }
    }
    after = curve->keys;
    if (time >= after[curve->n - 1].t) {
        switch (curve->post) {
        case 0:
            return after[curve->n - 1].v;
        case 1:
            if (curve->n == 1) return after[0].v;
            left = &after[curve->n - 2];
            right = &after[curve->n - 1];
            span = right->t - left->t;
            if (curve->slopeMode == 1 && span != 0.0) {
                slope = (right->v - left->v) / span;
            } else {
                slope = right->out;
            }
            return right->v + (time - right->t) * slope;
        case 2:
            if (curve->n == 1) return after[0].v;
            span = after[curve->n - 1].t;
            firstTime = after[0].t;
            period = span - firstTime;
            while (time > span) time -= period;
            break;
        default:
            return 0.0f;
        }
    }
    low = 1;
    high = curve->n - 1;
    while (low < high) {
        middle = (low + high) / 2;
        left = &curve->keys[middle];
        if (time < left->t) high = middle;
        else low = middle + 1;
    }
    left = &curve->keys[low];
    rightTime = left->t;
    if (time == rightTime) return left->v;
    rightValue = left->v;
    rightTangent = left->in;
    left--;
    leftTime = left->t;
    leftValue = left->v;
    leftTangent = left->out;
    switch (left->interp) {
    case 0:
        return leftValue;
    case 1:
        return leftValue + (rightValue - leftValue) * (time - leftTime) / (rightTime - leftTime);
    case 2:
        span = time - leftTime;
        squared = span * span;
        inverse = D_801B99B0 / (rightTime - leftTime);
        inverseSquared = inverse * inverse;
        cubic = squared * span * inverseSquared;
        quadratic = squared * inverse;
        tangent = cubic - quadratic;
        twiceCubic = 2.0 * cubic * inverse;
        threeSquared = squared * D_801B99B8 * inverseSquared;
        return (twiceCubic - threeSquared) * leftValue + leftValue
             + rightValue * (-twiceCubic + threeSquared)
             + leftTangent * (tangent - quadratic + span)
             + rightTangent * tangent;
    }
    return 0.0f;
}

static inline void apply_values(float *values, float matrix[4][4])
{
    func_00022e90(matrix, values[3], values[4], values[5]);
    matrix[0][0] *= values[0];
    matrix[0][1] *= values[0];
    matrix[0][2] *= values[0];
    matrix[1][0] *= values[1];
    matrix[1][1] *= values[1];
    matrix[1][2] *= values[1];
    matrix[2][0] *= values[2];
    matrix[2][1] *= values[2];
    matrix[2][2] *= values[2];
    matrix[3][0] = values[6];
    matrix[3][1] = values[7];
    matrix[3][2] = values[8];
}

static inline void apply_curves(float value, Curve **curves,
                   Descriptor15Transform *output, float *values)
{
    s32 i;
    for (i = 0; i < 10; i++) {
        if (curves[i] != 0) {
            values[i] = func_001CFA60(curves[i], value);
        }
    }
    apply_values(values, output->matrix);
    output->scale = values[9];
}

static void func_001CFE68(s32 argument, CurveInput *input, Descriptor15Transform *output)
{
    float values[10];
    float value = (float)argument / 30.0f;
    u32 item;
    u32 component;
    for (item = 0; item < input->count; item++) {
        for (component = 0; component < 9; component++) {
            values[component] = input->values[item][component];
        }
        values[9] = 1.0f;
        if (input->curves[item] != 0) {
            apply_curves(value, input->curves[item], &output[item], values);
        } else {
            apply_values(values, output[item].matrix);
            output[item].scale = 1.0f;
        }
    }
}

void func_001D013C(void *root, SkelCE *s, MtxCE *out) {
    void *m[32];
    u32 i;
    MtxCE *dst;
    void **pm;
    m[0] = root;
    for (i = 0; i < s->n; i++) {
        dst = &out[s->links[i][0]];
        pm = (void **)(s->links[i][1] * 4 + (s32)m);
        guMtxCatF(dst->m, *pm, dst->m);
        pm[1] = dst;
    }
}

void func_001D01F0(void *mv) {
    u8 *m = mv;
    u32 i;
    u32 k;
    u32 *p;
    u32 *q;
    (*(u32 *)((u8 *)(m) + (0x8))) += (u32)m;
    (*(u32 *)((u8 *)(m) + (0xC))) += (u32)m;
    (*(u32 *)((u8 *)(m) + (0x10))) += (u32)m;
    if ((*(u32 *)((u8 *)(m) + (0x14))) != 0) {
        (*(u32 *)((u8 *)(m) + (0x14))) += (u32)m;
    }
    (*(u32 *)((u8 *)(m) + (0x18))) += (u32)m;
    for (i = 0; i < (*(u32 *)((u8 *)(m) + (4))); i++) {
        p = (u32 *)(i * 4 + (u32)(*(u32 * *)((u8 *)(m) + (8))));
        if (*p != 0) {
            *p += (u32)m;
            q = (u32 *)(*(u32 * *)((u8 *)(m) + (8)))[i];
            for (k = 0; k < 10; k++, q++) {
                if (*q != 0) {
                    *q += (u32)m;
                    *(u32 *)*q += (u32)m;
                }
            }
        }
    }
    for (i = 0; i < (*(u32 *)((u8 *)(m) + (4))); i++) {
        u16 f = *(u16 *)((*(u8 * *)((u8 *)(m) + (0xC))) + i * 10 + 2);
        if (f & 0x8000) {
            k = f & 0x7FFF;
            (*(u32 * *)((u8 *)(m) + (0x14)))[k] += (u32)m;
        }
    }
    for (i = 0; i < (*(u32 *)((u8 *)(m) + (4))); i++) {
        p = (u32 *)(i * 4 + (u32)(*(u32 * *)((u8 *)(m) + (0x18))));
        if (*p != 0) {
            *p += (u32)m;
        }
    }
}

void func_001D0348(SkelCE *s, void **out) {
    u32 i;
    for (i = 0; i < s->n; i++) {
        if (s->recs[i].h6 != 0) {
            out[i] = func_00001330(0x24);
        } else {
            out[i] = ((void *)0);
        }
    }
}

u8 *func_001D03CC(u8 *t, u32 page) {
    u32 w;
    s32 h;
    u32 pix;
    u32 sub;
    u32 off;
    u32 i;
    u8 *e;
    u8 f;
    u8 g;
    if (t == ((void *)0)) {
        return ((void *)0);
    }
    f = t[3];
    w = *(u16 *)(t + 4);
    h = *(u16 *)(t + 6);
    if (f & 2) {
        pix = ((w + 3) >> 2 << 4) * h;
        sub = 0;
    } else if (f & 4) {
        pix = ((w + 7) >> 3 << 3) * h;
        if (f & 1) {
            sub = ((w + 15) >> 4 << 3) * h;
        } else {
            sub = pix;
        }
    } else {
        pix = ((w + 3) >> 2 << 3) * h;
        if (f & 1) {
            sub = ((w + 15) >> 4 << 3) * h;
        } else {
            sub = ((w + 7) >> 3 << 3) * h;
        }
    }
    off = 8;
    e = t + 8;
    for (i = 0; i < t[2]; i++) {
        if (i == page) {
            return e;
        }
        g = e[3];
        off += 8;
        if (g & 1) {
            off += pix;
        }
        if (g & 2) {
            off += sub;
        }
        if (g & 4) {
            off += 0x200;
        }
        e = t + off;
    }
    return ((void *)0);
}

u8 *func_001D04F0(u8 *t, u32 page) {
    u8 *e = func_001D03CC(t, page);
    u16 w;
    s32 h;
    s32 stride;
    if (e == ((void *)0)) {
        return ((void *)0);
    }
    w = *(u16 *)(t + 4);
    h = *(u16 *)(t + 6);
    if (e[3] & 2) {
        if (!(e[3] & 1)) {
            return e + 8;
        }
        if (t[3] & 2) {
            stride = ((u32)(w + 3) >> 2) << 4;
        } else if (t[3] & 4) {
            stride = ((u32)(w + 7) >> 3) << 3;
        } else {
            stride = ((u32)(w + 3) >> 2) << 3;
        }
        return e + (stride * h + 8);
    }
    return ((void *)0);
}

u8 *func_001D059C(u8 *desc, u32 index) {
    u32 w = *(u16 *)(desc + 4);
    u32 h = *(u16 *)(desc + 6);
    u8 *tex = func_001D03CC(desc, index);
    u32 off;
    if (tex == ((void *)0)) {
        return ((void *)0);
    }
    off = 8;
    if (tex[3] & 1) {
        if (desc[3] & 2) {
            off = h * (((w + 3) >> 2) << 4) + 8;
        } else if (desc[3] & 4) {
            off = h * (((w + 7) >> 3) << 3) + 8;
        } else {
            off = h * (((w + 3) >> 2) << 3) + 8;
        }
    }
    if (tex[3] & 2) {
        if (desc[3] & 1) {
            off += h * (((w + 15) >> 4) << 3);
        } else {
            off += h * (((w + 7) >> 3) << 3);
        }
    }
    if (tex[3] & 4) {
        return tex + off;
    }
    return ((void *)0);
}

static inline u32 subtract_nibbles(u8 previous, u8 delta, u32 highMask)
{
    u32 high = (previous & 0xF0) - (delta & 0xF0);
    u32 low;
    high &= highMask;
    low = (previous & 0x0F) - (delta & 0x0F);
    return (low & 0x0F) | high;
}

static inline u32 subtract_prefix_nibbles(u8 previous, u8 delta)
{
    u32 high;
    u32 low;
    /* The KMC barrier schedules the high-nibble mask before the two-byte prefix. */
    do {
        high = previous & 0xF0;
    } while (0);
    high -= delta & 0xF0;
    low = (previous & 0x0F) - (delta & 0x0F);
    return (low & 0x0F) | high;
}

static inline u32 image_bytes(s32 format, u32 width, s32 height)
{
    u32 stride;
    if (format == 3) {
        stride = ((width + 3) >> 2) << 4;
    } else if (format == 2) {
        stride = ((width + 3) >> 2) << 3;
    } else if (format == 1) {
        stride = ((width + 7) >> 3) << 3;
    } else {
        stride = ((width + 15) >> 4) << 3;
    }
    return stride * height;
}

Header *func_001D0694(Header *header, u32 index)
{
    u32 width = header->width;
    u32 height = header->height;
    s32 primaryStride, alphaStride;
    s32 primaryBytes, alphaBytes;
    Header *record;
    Header *result;
    Header *previous;
    Header *resultRecord;
    if (header->flags & 2) {
        primaryStride = ((width + 3) >> 2) * 16;
        alphaStride = 0;
    } else if (header->flags & 4) {
        primaryStride = ((width + 7) >> 3) * 8;
        if (header->flags & 1) alphaStride = ((width + 15) >> 4) * 8;
        else alphaStride = primaryStride;
    } else {
        primaryStride = ((width + 3) >> 2) * 8;
        if (header->flags & 1) alphaStride = ((width + 15) >> 4) * 8;
        else alphaStride = ((width + 7) >> 3) * 8;
    }
    primaryBytes = primaryStride * (s32)height;
    alphaBytes = alphaStride * (s32)height;
    record = (Header *)func_001D03CC((u8 *)header, index);
    if (index == record->field_02) {
        u32 size = 16;
        if (record->flags & 1) size += primaryBytes;
        if (record->flags & 2) size += alphaBytes;
        if (record->flags & 4) size += 512;
        result = resource_alloc_tree_scan(size);
        memcpy(header, result, 8);
        result->field_02 = 1;
        memcpy(record, result + 1, size - 8);
        ((Header *)(result + 1))->field_02 = 0;
        return result;
    } else {
        u32 size;
        previous = func_001D0694(header, record->field_02);
        size = 16;
        if (record->flags & 1) size += primaryBytes;
        if (record->flags & 2) size += alphaBytes;
        if (record->flags & 4) size += 512;
        result = resource_alloc_tree_scan(size);
        memcpy(header, result, 8);
        resultRecord = result + 1;
        result->field_02 = 1;
        memcpy(record, resultRecord, 8);
        resultRecord->field_02 = 0;
        if (header->flags & 2) {
            u32 *deltaData = (u32 *)primary_data(header, index);
            u32 *previousData = (u32 *)primary_data(previous, 0);
            u32 *outputData = (u32 *)primary_data(result, 0);
            s32 count = (image_bytes(3, width, height)) >> 2;
            while (count--) {
                *outputData++ = *previousData++ ^ *deltaData++;
            }
        } else if (header->flags & 4) {
            u8 *deltaData = primary_data(header, index);
            u8 *deltaAlpha = func_001D04F0((u8 *)header, index);
            u8 *previousData = primary_data(previous, 0);
            u8 *previousAlpha = func_001D04F0((u8 *)previous, 0);
            u8 *outputData = primary_data(result, 0);
            u8 *outputAlpha = func_001D04F0((u8 *)result, 0);
            if (resultRecord->flags & 1) {
                if (resultRecord->flags & 8) {
                    memcpy(deltaData, outputData, image_bytes(1, width, height));
                } else {
                    u32 size = image_bytes(1, width, height);
                    if (size & 1) {
                        u8 deltaValue = *deltaData++;
                        u8 previousValue = *previousData++;
                        size -= 1;
                        *outputData++ = previousValue - deltaValue;
                    }
                    if (size & 2) {
                        {
                            u8 deltaValue = *deltaData++;
                            u8 previousValue = *previousData++;
                            size -= 2;
                            *outputData++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousData;
                            u8 deltaValue = *deltaData++;
                            previousData++;
                            *outputData++ = previousValue - deltaValue;
                        }
                    }
                    while (size) {
                        {
                            u8 deltaValue = *deltaData++;
                            u8 previousValue = *previousData++;
                            size -= 4;
                            *outputData++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousData;
                            u8 deltaValue = *deltaData++;
                            previousData++;
                            *outputData++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousData;
                            u8 deltaValue = *deltaData++;
                            previousData++;
                            *outputData++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousData;
                            u8 deltaValue = *deltaData++;
                            previousData++;
                            *outputData++ = previousValue - deltaValue;
                        }
                    }
                }
            }
            if (resultRecord->flags & 2) {
                if (header->flags & 1) {
                    u32 size = image_bytes(0, width, height);
                    if (size & 1) {
                        u8 deltaValue = *deltaAlpha++;
                        u8 previousValue = *previousAlpha++;
                        size -= 1;
                        *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, ~0U);
                    }
                    if (size & 2) {
                        u32 highMask = ~0x0Fu;
                        {
                            u8 deltaValue = *deltaAlpha++;
                            u8 previousValue = *previousAlpha++;
                            size -= 2;
                            *outputAlpha++ = subtract_prefix_nibbles(previousValue, deltaValue);
                        }
                        {
                            u8 deltaValue = *deltaAlpha++;
                            u8 previousValue = *previousAlpha++;
                            *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, highMask);
                        }
                    }
                    while (size) {
                        u32 highMask = ~0x0Fu;
                        {
                            u8 deltaValue = *deltaAlpha++;
                            u8 previousValue = *previousAlpha++;
                            size -= 4;
                            *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, highMask);
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, highMask);
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, highMask);
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, highMask);
                        }
                    }
                } else {
                    u32 size = image_bytes(1, width, height);
                    if (size & 1) {
                        u8 deltaValue = *deltaAlpha++;
                        u8 previousValue = *previousAlpha++;
                        size -= 1;
                        *outputAlpha++ = previousValue - deltaValue;
                    }
                    if (size & 2) {
                        {
                            u8 deltaValue = *deltaAlpha++;
                            u8 previousValue = *previousAlpha++;
                            size -= 2;
                            *outputAlpha++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = previousValue - deltaValue;
                        }
                    }
                    while (size) {
                        {
                            {
                                u8 deltaValue = *deltaAlpha++;
                                u8 previousValue = *previousAlpha++;
                                size -= 4;
                                *outputAlpha++ = previousValue - deltaValue;
                            }
                            {
                                u8 previousValue = *previousAlpha;
                                u8 deltaValue = *deltaAlpha++;
                                previousAlpha++;
                                *outputAlpha++ = previousValue - deltaValue;
                            }
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = previousValue - deltaValue;
                        }
                        {
                            u8 previousValue = *previousAlpha;
                            u8 deltaValue = *deltaAlpha++;
                            previousAlpha++;
                            *outputAlpha++ = previousValue - deltaValue;
                        }
                    }
                }
            }
            if (resultRecord->flags & 4) {
                void *palette = func_001D059C((u8 *)header, index);
                void *outputPalette = func_001D059C((u8 *)result, 0);
                memcpy(palette, outputPalette, 512);
            }
        } else if (!(header->flags & 6)) {
            u16 *deltaData = (u16 *)primary_data(header, index);
            u8 *deltaAlpha = func_001D04F0((u8 *)header, index);
            u16 *previousData = (u16 *)primary_data(previous, 0);
            u8 *previousAlpha = func_001D04F0((u8 *)previous, 0);
            u16 *outputData = (u16 *)primary_data(result, 0);
            u8 *outputAlpha = func_001D04F0((u8 *)result, 0);
            if (resultRecord->flags & 1) {
                if (resultRecord->flags & 8) {
                    memcpy(deltaData, outputData, image_bytes(2, width, height));
                } else {
                    s32 count = (image_bytes(2, width, height)) >> 1;
                    while (count--) {
                        *outputData++ = *previousData++ - *deltaData++;
                    }
                }
            }
            if (resultRecord->flags & 2) {
                if (header->flags & 1) {
                    s32 count = image_bytes(0, width, height);
                    while (count--) {
                        u8 previousValue = *previousAlpha++;
                        u8 deltaValue = *deltaAlpha++;
                        *outputAlpha++ = subtract_nibbles(previousValue, deltaValue, ~0x0F);
                    }
                } else {
                    s32 count = image_bytes(1, width, height);
                    while (count--) {
                        *outputAlpha++ = *previousAlpha++ - *deltaAlpha++;
                    }
                }
            }
        }
        resource_free(previous);
        return result;
    }
}

void *func_001D10A4(Header *input, u32 page, u16 *table, u8 *valueOut)
{
    Header *source = func_001D0694(input, page);
    Header *result;
    Header *secondary;
    u32 width;
    u32 height;
    u8 flags;
    s32 secondaryBytes;
    s32 sourceStride;
    s32 secondaryStride;
    s32 primaryBytes;
    s32 destinationStride;
    u8 *secondaryDestination;
    u16 *destination;
    u8 *indices;
    u8 *primary;
    u8 *auxiliary;
    u32 y;

    if (source == 0) return 0;
    if (valueOut != 0) *valueOut = ((u8 *)source)[12];
    width = source->width;
    height = source->height;
    destinationStride = ((width + 3) >> 2) * 8;
    primaryBytes = destinationStride * (s32)height;
    if (source->flags & 4) {
        sourceStride = ((width + 7) >> 3) * 8;
        if (source->flags & 1) secondaryStride = ((width + 15) >> 4) * 8;
        else secondaryStride = sourceStride;
    } else {
        sourceStride = destinationStride;
        if (source->flags & 1) secondaryStride = ((width + 15) >> 4) * 8;
        else secondaryStride = ((width + 7) >> 3) * 8;
    }
    secondaryBytes = secondaryStride * (s32)height;
    {
        s32 allocationBytes = secondaryBytes + 16;
        result = resource_alloc(primaryBytes + allocationBytes);
    }
    secondary = (Header *)((u8 *)result + (primaryBytes + 8));
    result->magic0 = 0x36;
    result->magic1 = 0x34;
    result->field_02 = 0;
    result->flags = 2;
    result->width = width;
    result->height = height;
    secondary->magic0 = 0x36;
    secondary->magic1 = 0x34;
    secondary->field_02 = 4;
    flags = source->flags;
    secondary->width = width;
    secondary->height = height;
    secondary->flags = (flags ^ 1) & 1;
    destination = (u16 *)(result + 1);
    secondaryDestination = (u8 *)(secondary + 1);
    if (source->flags & 4) {
        indices = primary_data(source, 0);
        memcpy(func_001D04F0((u8 *)source, 0), secondaryDestination, secondaryBytes);
        for (y = 0; y < height; y++) {
            u32 remaining = width;
            u16 *destinationRow = destination;
            u8 *sourceRow = indices;
            if (remaining & 1) {
                *destination++ = table[*indices++];
                remaining--;
            }
            if (remaining & 2) {
                *destination++ = table[*indices++];
                *destination++ = table[*indices++];
                remaining -= 2;
            }
            while (remaining != 0) {
                *destination++ = table[*indices++];
                *destination++ = table[*indices++];
                *destination++ = table[*indices++];
                *destination++ = table[*indices++];
                remaining -= 4;
            }
            destination = (u16 *)((u8 *)destinationRow + destinationStride);
            indices = sourceRow + sourceStride;
        }
    } else {
        primary = primary_data(source, 0);
        auxiliary = func_001D04F0((u8 *)source, 0);
        memcpy(primary, destination, primaryBytes);
        memcpy(auxiliary, secondaryDestination, secondaryBytes);
    }
    resource_free(source);
    return result;
}

void func_001D140C(void) {
    void *p = func_00001330(0x398);
    D_801BA6F8 = p;
    bzero(p, 0x398);
}

void func_001D143C(void) {
    u32 i, j;
    if (D_801BA6F8 != ((void *)0)) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < D_801BA6F8[i].count; j++) {
                if (D_801BA6F8[i].parts[j] != ((void *)0)) {
                    func_000016C4(D_801BA6F8[i].parts[j]);
                }
            }
            func_000016C4(D_801BA6F8[i].p08);
            func_000016C4(D_801BA6F8[i].p3C);
            func_000016C4(D_801BA6F8[i].p38);
            func_000016C4(D_801BA6F8[i].p58);
            func_000016C4(D_801BA6F8[i].p28);
        }
        func_000016C4(D_801BA6F8);
        D_801BA6F8 = ((void *)0);
    }
}

static s32 func_001D1554(s32 id, s32 anim, u32 k, KeyOut1CE *out) {
    Ent1CE *e = D_801BA6F8;
    s32 n = 9;
    u8 *tab;
    u16 *a;
    Key1CE *key;
    do {
        if (e->id != 0 && e->id == id) {
            tab = e->p3C;
            goto found;
        }
        e++;
    } while (n--);
    tab = ((void *)0);
found:
    if (tab != ((void *)0)) {
        a = (u16 *)(tab + ((s32 *)tab)[anim]);
    } else {
        a = ((void *)0);
    }
    if (k < *a++) {
        a = (u16 *)((Key1CE *)a + k);
        key = (Key1CE *)a;
        out->index = k;
        out->a = key->a;
        out->b = key->b;
        out->c = key->c;
        out->d = key->d;
        out->e = key->e;
        out->f = key->f;
        out->sx = (key->sx >> 10) + (key->sx & 0x3FF) / 1024.0f;
        out->sy = (key->sy >> 10) + (key->sy & 0x3FF) / 1024.0f;
        return 1;
    }
    return 0;
}

u8 func_001D1678(s32 id, s32 anim, u32 n, u8 *p1, u8 *p2, u8 *p3) {
    Ent1CE *e = D_801BA6F8;
    s32 k = 9;
    u8 *tab;
    u8 *c;
    u32 count;
    u32 i;
    do {
        if (e->id != 0 && e->id == id) {
            tab = e->p38;
            goto found;
        }
        e++;
    } while (k--);
    tab = ((void *)0);
found:
    if (tab != ((void *)0)) {
        c = (u8 *)(((s32 *)tab)[anim] + (s32)tab);
    } else {
        c = ((void *)0);
    }
    count = *c++;
    for (i = 0; i < count; i++) {
        if (i == n) {
            switch (D_801B8098[c[0]]) {
                case 2:
                    if (p1 != ((void *)0)) {
                        *p1 = c[1];
                    }
                    break;
                case 3:
                    if (p1 != ((void *)0)) {
                        *p1 = c[1];
                    }
                    if (p2 != ((void *)0)) {
                        *p2 = c[2];
                    }
                    break;
                case 4:
                    if (p1 != ((void *)0)) {
                        *p1 = c[1];
                    }
                    if (p2 != ((void *)0)) {
                        *p2 = c[2];
                    }
                    if (p3 != ((void *)0)) {
                        *p3 = c[3];
                    }
                    break;
            }
            return c[0];
        }
        c += D_801B8098[c[0]];
    }
    return 0;
}

static inline void load_slot(Descriptor15SceneSlot *slot, s32 archive, s32 index)
{
    if (index == -1) slot->data = func_001CEAD0(archive);
    else slot->data = func_001CED40(archive, index);
}

static inline s32 count_available(const s32 *ids)
{
    s32 i = 0;
    s32 available = 0;
    for (; i < 3; i++) {
        void *resource = boot_resource_probe_dispatch_result_build(ids[i]);
        if (resource != 0) {
            resource_free(resource);
            available++;
        }
    }
    return available;
}

static inline void init_selection(Descriptor15SlotState *state)
{
    state->row.mode = (count_available(D_801B80C4) != 0 ? 3 : 0) | 2;
    state->row.x = 110;
    state->row.y = state->row.mode == 2 ? 140 : 154;
}

void func_001D17E0(void)
{
    s32 i;
    Descriptor15SlotState *state;

    func_001CF960();
    D_801B80C0 = resource_alloc(17 * sizeof(Descriptor15SceneSlot));
    bzero(D_801B80C0, 17 * sizeof(Descriptor15SceneSlot));
    for (i = 0; i < 4; i++) load_slot(&D_801B80C0[i], 0x32E9FE, i);
    for (i = 0; i < 3; i++) load_slot(&D_801B80C0[i + 4], 0x35AAF4, i);
    for (i = 0; i < 2; i++) load_slot(&D_801B80C0[i + 7], 0x35B51A, i);
    load_slot(&D_801B80C0[9], 0x35B51A, 0);
    load_slot(&D_801B80C0[10], 0x35C16E, -1);
    load_slot(&D_801B80C0[11], 0x362C1C, -1);
    load_slot(&D_801B80C0[12], 0x3699A2, -1);
    load_slot(&D_801B80C0[16], 0x01A904C2, -1);
    load_slot(&D_801B80C0[13], 0x369B14, -1);
    load_slot(&D_801B80C0[14], 0x369DA2, -1);
    load_slot(&D_801B80C0[15], 0x369FE8, -1);
    for (i = 0; i < 4; i++) {
        D_801B80C0[i].state.row.x = 0;
        D_801B80C0[i].state.row.y = D_801B80D0[i];
    }
    for (i = 0; i < 2; i++) {
        state = &D_801B80C0[i + 7].state;
        state->motion.x = 0;
        state->motion.y = i == 0 ? 16 : 176;
        state->motion.rate = i == 0 ? 0.5f : 1.0f;
        state->motion.field0C = 0;
        state->motion.field10 = 0;
    }
    {
        Descriptor15SceneSlot *slots = D_801B80C0;
        state = &slots[9].state;
        state->motion.x = 0;
        state->motion.y = 64;
        state->motion.rate = 0.75f;
        state->motion.field0C = 0;
        state->motion.field10 = 0;
        slots[13].state.bytes[0] = 0;
        slots[13].state.row.y = 0;
    }
    D_801B80C0[14].state.bytes[0] = 0;
    init_selection(&D_801B80C0[15].state);
    D_801BA530 = 255;
    D_801BA538 = 0;
    D_801BA534 = 0;
    D_801BA53C = 0;
    D_801BA540 = 0;
    D_801BA544 = 0;
    D_801BA545 = 0;
    D_801BA6EC = 0;
    D_801BA6E1 = 0;
    D_801BA6F0 = 0;
    func_00003564(0, 1, 1, 1, 1, 1, 0x2000);
}

static inline void free_slot(Descriptor15SceneSlot *slot)
{
    if (slot->data != 0) {
        resource_free(slot->data);
        slot->data = 0;
    }
}

void func_001D1BD8(void)
{
    s32 index;
    for (index = 0; index < 4; index++) {
        free_slot(&D_801B80C0[index]);
    }
    for (index = 0; index < 3; index++) {
        free_slot(&D_801B80C0[index + 4]);
    }
    for (index = 0; index < 3; index++) {
        free_slot(&D_801B80C0[index + 7]);
    }
    free_slot(&D_801B80C0[10]);
    free_slot(&D_801B80C0[11]);
    free_slot(&D_801B80C0[12]);
    free_slot(&D_801B80C0[16]);
    free_slot(&D_801B80C0[13]);
    free_slot(&D_801B80C0[14]);
    free_slot(&D_801B80C0[15]);
    resource_free(D_801B80C0);
    D_801B80C0 = 0;
    func_001CF9C0();
}

static void func_001D1DAC(void) {
    Descriptor15SceneSlot *t = D_801B80C0;
    s16 *mode = (s16 *)((u8 *)t + 0x220);
    u8 *flags = t[14].state.bytes;
    u8 *opt;
    s32 i;
    if (D_800E8700 & 0x800) {
        mode[1] -= 14;
        if (mode[1] < 0x8C) {
            mode[1] = mode[2] * 14 + 0x8C;
        }
        D_800EA604(D_801B80D8[D_801BA53C], 6);
        D_801BA53C++;
        if (D_801BA53C >= 2) {
            D_801BA53C = 0;
        }
        D_801BA6F0 = 0;
    }
    if (D_800E8700 & 0x400) {
        mode[1] += 14;
        if (mode[1] > mode[2] * 14 + 0x8C) {
            mode[1] = 0x8C;
        }
        D_800EA604(D_801B80D8[D_801BA53C], 6);
        D_801BA53C++;
        if (D_801BA53C >= 2) {
            D_801BA53C = 0;
        }
        D_801BA6F0 = 0;
    }
    *flags = 1 << ((mode[1] - 0x8C) / 14);
    if (*flags >> mode[2]) {
        if (D_800E8700 & 0x8300) {
            opt = (u8 *)&D_800E9C0A + 7;
            *opt ^= 1;
            D_800EA8CC(*opt == 0);
            D_800EA604(D_801B80D8[D_801BA53C], 6);
            D_801BA53C++;
            if (D_801BA53C >= 2) {
                D_801BA53C = 0;
            }
        }
    } else if (D_800E8100 & 0x9000) {
        D_800EA604(&g_func_0015DF10_match, 0);
        D_800EA7E4(&g_bgm_sound_channel, 0x1E);
        for (i = 0; i < 3; i++) {
            if ((*flags >> i) & 1) {
                break;
            }
        }
        D_801BA545 = i + 1;
        if (mode[2] == 2 && D_801BA545 == mode[2]) {
            D_801BA545 = 3;
        }
        D_801BA6F0 = 0;
        D_801BA6EC++;
    }
}

static void func_001D207C(void) {
    u8 keep;
    bzero(D_80193BC0_copy, 0x15E0);
    bzero(D_80195560_copy, 0x1450);
    bzero(g_squad_records, 0x4E2);
    bzero(g_legion_records, 0x6E);
    bzero(&g_player_soldier_pool, 0x16C);
    bzero(&g_scenario_soldier_pool, 0x16C);
    bzero(g_item_inventory, 0xA0);
    bzero(g_equipment_inventory, 0x458);
    bzero(g_character_roster_order, 0x64);
    bzero(g_army_squad_order, 0x32);
    bzero(g_army_legion_order, 0xA);
    bzero(D_80196A38, 0x20);
    bzero(D_80197168, 0x10);
    bzero(D_801951B0, 0x240);
    D_80186FF0 = 0;
    D_80184D70();
    D_8016C900();
    keep = ((u8 *)&D_800E9C08)[9];
    D_800E9C08 = D_800ABD80;
    ((u8 *)&D_800E9C08)[9] = keep;
}

static inline void skip_phase(void)
{
    if (D_801BA530) D_801BA530 = 0;
    D_801BA6F0 = 0;
    D_801BA6EC = 14;
}

static inline void wait_phase(s32 duration)
{
    if (++D_801BA6F0 >= duration) {
        D_801BA6F0 = 0;
        D_801BA6EC++;
    }
}

static inline s32 cycle_index(s32 old)
{
    if (old == 2) return 0;
    return old + 1;
}

s32 func_001D21EC(void)
{
    s32 i;
    s32 phase;
    if (++D_801BA534 == 6) {
        D_801BA538 = cycle_index(D_801BA538);
        D_801BA534 = 0;
    }
    for (i = 0; i < 3; i++) {
        s32 offset;
        Descriptor15SceneSlot *slot;
        /* Keep the byte offset as the loop induction variable. */
        do {
            offset = (i + 7) * sizeof(Descriptor15SceneSlot);
        } while (0);
        slot = (Descriptor15SceneSlot *)((u8 *)D_801B80C0 + offset);
        slot->state.motion.x -= slot->state.motion.rate;
        if (slot->state.motion.x <= -slot->data->w) slot->state.motion.x = 0;
    }
    phase = D_801BA6EC;
    if ((u32)(phase - 2) < 15) {
        if (!D_801BA544) {
            u32 keys;
            if (func_00046694(32)) {
                keys = D_800C4B28;
            } else {
                keys = D_800C4B28 & 0x1000;
            }
            if (keys) {
                D_801BA544 = 1;
                skip_phase();
                return 0;
            }
        } else if (phase >= 15 && !D_801BA545 && D_800E9BE4) {
            skip_phase();
            return 0;
        }
    }
    switch (D_801BA6EC) {
    case 0:
        D_801BA6E1 = 1;
        D_801BA6EC++;
        break;
    case 1:
        if (!D_801BA6F0) func_800EA6B0(&g_bgm_sound_channel, 0, 10);
        D_801BA530 = 255 - ++D_801BA6F0 * 255 / 10;
        if (D_801BA6F0 >= 10) {
            D_801BA6F0 = 0;
            D_801BA530 = 0;
            D_801BA6EC++;
        }
        break;
    case 2: wait_phase(240); break;
    case 9: case 11: wait_phase(120); break;
    case 3: case 4: case 5: case 6: case 7: case 8: case 10: case 12:
        wait_phase(80);
        break;
    case 13: {
        u8 *record = (u8 *)D_801B80C0 + 0x1D8;
        s16 *counter = (s16 *)(record + 2);
        s16 ticks = *counter;
        *counter = ticks + 1;
        if (ticks == 20) {
            *counter = 0;
            record[0] ^= 1;
        }
        break;
    }
    case 14:
        func_001D1DAC();
        if (D_801BA540 >= 2000) {
            D_801BA540 = 2001;
            if (D_801BA6F0++ >= 201) {
                D_801BA6F0 = 0;
                D_801BA6EC = 15;
            }
        }
        break;
    case 15: case 16:
        D_801BA530 = ++D_801BA6F0 * 255 / 10;
        if (D_801BA6F0 >= 10) {
            D_801BA530 = 255;
            D_801BA6F0 = 0;
            D_801BA6EC = 17;
        }
        break;
    case 17:
        if (++D_801BA6F0 != 1) {
            D_801BA6E1 = 0;
            D_801BA6F0 = 0;
            D_801BA6EC = 18;
        }
        break;
    case 18:
        if (++D_801BA6F0 == 4) {
            if (D_801BA545 == 1) func_001D207C();
            return D_801BA545 ? D_801BA545 : 4;
        }
        break;
    }
    if (++D_801BA540 == 2001) D_801BA6EC = 16;
    return 0;
}

/* Clipping advances the texture origin in units of 1/32 texel. */
#define MIRRORED_DELTA ((s32)(~0u << step_shift))
#define CLIPPED_TEXEL(origin, pixel, step) \
    ((s16)(step) < 0 ? (origin) - NONNEGATIVE(ADJUST(pixel, step)) \
                     : (origin) - NONPOSITIVE(ADJUST(pixel, step)))

void func_001D2668(SizeCE *image, s32 left, s32 top, s32 width, s32 height, s32 x, s32 y)
{
    if (!image) return;
    {
        s32 coord_shift = (func_00042c30() ? 3 : 0) | 2;
        s32 step_shift = func_00042c30() ? 9 : 10;
        s32 stride = func_001CE070(image->unk0[3], width);
        s32 rows = 0x1000 / stride;
        s32 row;
        if (image->unk0[2] == 2) rows = 0x800 / stride;
        for (row = 0; row < height; row += rows) {
            s32 size = rows;
            s32 source_row;
            if (height - row < size) size = height - row;
            source_row = top + row;
            func_001CE174(image + 1, 0, 0, image->unk0[2], image->unk0[3],
                          func_001CE0C4(image->unk0[3], image->w), image->h, left, source_row,
                          left + func_001CE0C4(image->unk0[3], width) - 1, source_row + size - 1,
                          0, 0, 0, 0, 0, 0, 0);
            SYNC();
            EMIT(0xE4000000 | (CLIPPED(x + width) << 12) | CLIPPED(y + row + size),
                 (CLIPPED(x) << 12) | CLIPPED(y + row));
            {
                u32 preceding, end_texel;
                s32 tile_width, s_start;
                CombatDrawCommand *command;
                u32 t_start;

                command = g_display_list_cursor++;
                command->first = 0xE1000000;
                tile_width = func_001CE0C4(image->unk0[3], image->w);
                preceding = (u32)left - 1;
                end_texel = preceding + tile_width;
                s_start = (u32)end_texel << 5;
                t_start = (u32)source_row << 5;
                command->second =
                    ((s16)SCALED(x) < 0 ? (u32)(u16)CLIPPED_TEXEL(s_start, x, MIRRORED_DELTA) << 16
                                        : (u32)(u16)s_start << 16) |
                    (SCALED(y + row) < 0 ? (u32)CLIPPED_TEXEL(t_start, y + row, DELTA) & 0xFFFF
                                         : t_start & 0xFFFF);
            }
            EMIT(0xF1000000, ((u32)(u16)MIRRORED_DELTA << 16) | (u16)DELTA);
            SYNC();
        }
        EMIT(0xE0000000, 0);
    }
}

#undef CLIPPED
#define CLIPPED(pixel) ((u32)NONNEGATIVE((s16)(pixel)) & 0xFFF)
#undef ADJUST
#define ADJUST(pixel, delta) (((s16)(pixel) * (s16)(delta)) >> 7)
#undef CORRECTION
#define CORRECTION(pixel, delta) ((s16)(delta) < 0 ? NONNEGATIVE(ADJUST(pixel, delta)) : NONPOSITIVE(ADJUST(pixel, delta)))

/* Clipping tests S as a halfword and T as a full shifted coordinate. */
#undef DRAW_RECT
#define DRAW_RECT(left, top, right, bottom, texture_s, texture_t) { \
    SYNC(); \
    EMIT(0xE4000000 | (CLIPPED(right) << 12) | CLIPPED(bottom), \
         (CLIPPED(left) << 12) | CLIPPED(top)); \
    EMIT(0xE1000000, \
         ((u32)(((s16)(left) < 0) ? (u16)((texture_s) - CORRECTION(left, DELTA)) : (u16)(texture_s)) << 16) | \
         (u16)((texture_t) - ((s32)(top) < 0 ? CORRECTION(top, DELTA) : 0))); \
    EMIT(0xF1000000, (((u32)DELTA & 0xFFFF) << 16) | ((u32)DELTA & 0xFFFF)); \
    SYNC(); \
}

static inline void draw_scan_line(s32 screen_x, s32 scan, s32 coord_shift, s32 width,
                                  SizeCE *image, s32 step_shift, s32 y)
{
    s32 source_row, size, rows, row, stride;

    stride = func_001CE070(image->unk0[3], width);
    rows = 4096 / stride;
    if (image->unk0[2] == 2) {
        rows = 2048 / stride;
    }
    for (row = 0; row < 1; row += rows) {
        size = rows;
        if (1 - row < size) {
            size = 1 - row;
        }
        source_row = scan + row;
        func_001CE174(image + 1, 0, 0, image->unk0[2], image->unk0[3],
                      func_001CE0C4(image->unk0[3], image->w), image->h, 0, source_row,
                      func_001CE0C4(image->unk0[3], width) - 1, source_row + size - 1,
                      0, 0, 0, 0, 0, 0, 0);
        DRAW_RECT(screen_x, SCALED(y + row), SCALED(width) + screen_x, SCALED(y + row + size),
                  0, (u32)source_row << 5);
    }
}

static void func_001D2AB4(s32 index)
{
    Descriptor15SceneSlot *slot;
    Descriptor15SlotState *state;
    s32 step_shift, column, x;
    SizeCE *image;
    s32 coord_shift;

    slot = D_801B80C0 + (index + 7);
    image = slot->data;
    state = &slot->state;
    coord_shift = (func_00042c30() ? 3 : 0) | 2;
    step_shift = func_00042c30() ? 9 : 10;
    x = (s32)slot->state.motion.x;
    if (index == 1) {
        s32 limit = D_801B80E0[state->motion.field0C];

        if (state->motion.field10 < limit) {
            state->motion.field10 += 2;
        } else if (state->motion.field10 > limit) {
            state->motion.field10 -= 2;
        } else if ((u32)++state->motion.field0C >= 12) {
            state->motion.field0C = 0;
        }

        column = 0;
        do {
            s32 scan;
            for (scan = 0; scan < image->h; ++scan) {
                s32 source_line, y;
                u32 width;
                s32 height, screen_x, offset, half_height;

                height = image->h;
                source_line = scan;
                half_height = height / 2;
                offset = state->motion.field10 * (source_line - half_height) / half_height * 2;
                width = image->w;
                screen_x = SCALED(x + column * width) + offset;
                y = (s32)(state->motion.y + (float)scan);
                draw_scan_line(screen_x, source_line, coord_shift, width, image, step_shift, y);
            }
            EMIT(0xE0000000, 0);
        } while (++column < 7);
    } else {
        for (column = 0; column < 6; column++) {
            if (index == 2) {
                s32 width = image->w;
                s32 screen_x = x + column * width;
                s32 y = (s32)state->motion.y;
                func_001D2668(image, 0, 0, width, image->h, screen_x, y);
            } else {
                s32 width = image->w;
                func_001CF3AC(image, x + column * width, (s32)state->motion.y);
            }
        }
    }
}

#define LOAD_SLOT_PALETTE(img) { \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)(img) + (func_001CE114(0, (img)->w, (img)->h) + 8))); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

static void func_001D30B8(s32 opacity) {
    SizeCE *s = D_801B80C0[12].data;
    SizeCE *t;
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    LOAD_SLOT_PALETTE(s);
    if (D_80170794(1)) {
        func_001CEE8C(s, 0, 11, s->w, 11, 0x80, 200);
    } else {
        func_001CEE8C(s, 0, 0, s->w, 11, 0x50, 200);
        func_001CEE8C(s, 0, 11, s->w, 11, 0xB0, 200);
    }
    t = D_801B80C0[16].data;
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    LOAD_SLOT_PALETTE(t);
    if (!D_80170794(1)) {
        func_001CEE8C(t, 0, 0, t->w, 11, 0x40, 0xD4);
    }
}

static void func_001D338C(void) {
    Descriptor15SceneSlot *t = D_801B80C0;
    SizeCE *s;
    if (t[13].state.bytes[0] == 0) {
        return;
    }
    s = t[13].data;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    LOAD_SLOT_PALETTE(s);
    func_001CEE8C(s, 0, (D_800E82C4 & 1) ? 0 : s->h / 3, s->w,
                             (D_800E82C4 & 1) ? s->h / 3 : s->h * 2 / 3, 0x5D, 0x90);
}

static inline void draw_rows(SizeCE *image, u8 *flags, const Descriptor15SlotState *state)
{
    s32 visible_row = 0;
    s32 row = 0;
    s32 y = 142;
    for (; row < 4; row++) {
        u32 red, green, blue;
        u16 height;
        if ((state->row.mode == 2) & (row == 1)) {
            continue;
        }
        if (row == 3 && D_800E9C11 != 0) {
            row = 4;
        }
        if (((*flags) >> visible_row) & 1) {
            red = green = blue = 255;
        } else {
            red = green = blue = 128;
        }
        COMBAT_DRAW_PAIR(0xFA000000, (red << 24) | (green << 16) | (blue << 8) | 255);
        height = image->h / 5;
        func_001CEE8C(image, 0, row * height, image->w, height, 130, y);
        visible_row++;
        y += 14;
    }
}

static void func_001D359C(void)
{
    Descriptor15SceneSlot *slots = D_801B80C0;
    SizeCE *image = slots[14].data;
    u8 *flags = slots[14].state.bytes;
    const Descriptor15SlotState *state = &slots[15].state;

    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    LOAD_SLOT_PALETTE(image);
    draw_rows(image, flags, state);
}

static void func_001D37EC(void)
{
    Descriptor15SceneSlot *slots = D_801B80C0;
    SizeCE *image = slots[15].data;

    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
    LOAD_SLOT_PALETTE(image);
    func_001CF3AC(image, slots[15].state.row.x, slots[15].state.row.y);
}

static void func_001D3938(u8 alpha)
{
    if (alpha != 0) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE3001001, 0);
        COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
        COMBAT_DRAW_PAIR(0xFA000000, alpha);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE44FC3BC, 0);
        COMBAT_DRAW_PAIR(0xE1000000, 0);
        COMBAT_DRAW_PAIR(0xF1000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

static inline void draw_layer(s32 slot, s32 opacity)
{
    s32 src_y = D_801B8128[slot];
    s32 dst_y = D_801B812C[slot] + 32;
    SizeCE *image = D_801B80C0[10].data;
    s32 i;
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)opacity);
    for (i = 0; i < 4; i++) {
        func_001CEE8C(image, 0, src_y, image->w, 6, 32, dst_y);
        src_y += 6;
        dst_y += 6;
    }
}

static inline void draw_scene_slot(s32 index)
{
    Descriptor15SceneSlot *slot = &D_801B80C0[index];
    func_001CF3AC(slot->data, slot->state.row.x, slot->state.row.y);
}

void func_001D3A48(void)
{
    s32 layer;
    if (!D_801BA6E1) return;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_801B8198);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8130);
    draw_scene_slot(0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFF73B9);
    func_001D2AB4(0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
    draw_scene_slot(1);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFF73B9);
    func_001D2AB4(2);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
    draw_scene_slot(2);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFF73B9);
    func_001D2AB4(1);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8110);
    COMBAT_DRAW_PAIR(0xFA000000, 0);
    func_001CF3AC(D_801B80C0[D_801BA538 + 4].data, 22, 127);
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8130);
    draw_scene_slot(3);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    switch (D_801BA6EC) {
    case 3: case 4: case 5: case 6: case 7:
        for (layer = 0; layer < D_801BA6EC - 3; layer++) draw_layer(layer, 255);
        draw_layer(layer, D_801BA6F0 * 255 / 80);
        break;
    case 8: case 9:
        draw_layer(0, 255);
        draw_layer(1, 255);
        draw_layer(2, 255);
        draw_layer(3, 255);
        draw_layer(4, 255);
        break;
    case 10:
        draw_layer(0, 255 - D_801BA6F0 * 255 / 80);
        draw_layer(1, 255 - D_801BA6F0 * 255 / 80);
        draw_layer(2, 255 - D_801BA6F0 * 255 / 80);
        draw_layer(3, 255 - D_801BA6F0 * 255 / 80);
        draw_layer(4, 255 - D_801BA6F0 * 255 / 80);
        break;
    case 12:
        COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | (u8)(D_801BA6F0 * 255 / 80));
        func_001CF3AC(D_801B80C0[11].data, 30, 40);
        func_001D30B8(D_801BA6F0 * 255 / 80);
        break;
    case 13: case 16:
        {
            Descriptor15SceneSlot *slots = D_801B80C0;
            COMBAT_DRAW_PAIR(0xFA000000, -1);
            func_001CF3AC(slots[11].data, 30, 40);
        }
        func_001D30B8(255);
        if (!D_801BA544) {
            func_001D338C();
            break;
        }
        goto draw_last;
    case 14: case 15:
        {
            Descriptor15SceneSlot *slots = D_801B80C0;
            COMBAT_DRAW_PAIR(0xFA000000, -1);
            func_001CF3AC(slots[11].data, 30, 40);
        }
        func_001D30B8(255);
draw_last:
        func_001D359C();
        func_001D37EC();
        break;
    }
    func_001D3938(D_801BA533);
    COMBAT_DRAW_PAIR(0xD7000000, 0);
}
