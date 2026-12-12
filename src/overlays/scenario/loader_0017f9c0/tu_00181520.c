#include "game/scenario_17f9c0.h"
#include "common/matrix_float.h"
#include "game/sound_channel_services.h"

typedef struct {
    s16 x, y, start;
} TileVector;

typedef float f32;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx181;

typedef struct {
    void *p0;
    void *p1;
    u8 (*mtx)[0x40];
} FbSet181;

typedef signed long long s64;

typedef union {
    s32 m[4][4];
    s64 force_structure_alignment;
} Mtx;

typedef Gfx181 Gfx;

typedef struct {
    u16 flags;
    u8 flags2;
    u8 flags3;
    u8 unk04[2];
    s16 x;
    s16 y;
    s16 x2;
    s16 y2;
    u16 unk0E;
    void *owner;
    u8 unk14[0x14];
    s16 unk28;
    s16 unk2A;
    u8 unk2C[0xC];
    void *slotsA[10];
    void *slotsB[10];
    u8 unk88;
    u8 unk89;
    u8 unk8A;
    u8 unk8B;
    u8 unk8C;
    u8 unk8D;
    u8 unk8E;
    u8 unk8F;
    u8 unk90[4];
    u8 unk94;
    u8 unk95;
    u8 unk96;
    u8 unk97;
    u8 unk98[0xA];
    s16 parent;
    u8 unkA4[4];
} Scene;

extern const double D_8021E100;
extern const double D_8021E108;
extern const double D_8021E110;
extern const double D_8021E118;
extern TileVector D_8021AC58[];
extern TileVector D_8021AD50[];
extern Gfx181 *gTitleCardDisplayListCursor;
extern FbSet181 *g_active_frame_buffers;
extern u16 gCardMatrixCount;
extern u16 D_800C4C24;
extern u16 D_800E7A0E;
extern u8 D_8021ABC0[];
extern u8 D_8021ABE8[];

/* D_8021AE48 starts four bytes before the first owned row. */
static u8 tileIndexTail[136] = {
    10, 0, 1, 6, 0, 5, 6, 10, 11, 5, 10, 15,
    15, 20, 25, 20, 21, 25, 26, 25, 30, 35, 35, 36,
    26, 30, 31, 35, 36, 26, 31, 21, 26, 27, 31, 32,
    31, 32, 36, 37, 32, 37, 38, 28, 33, 34, 38, 39,
    29, 34, 39, 19, 24, 29, 34, 23, 28, 33, 27, 28,
    32, 33, 37, 38, 21, 22, 26, 27, 18, 22, 23, 11,
    15, 16, 21, 10, 16, 21, 11, 12, 16, 17, 21, 22,
    1, 2, 6, 7, 11, 12, 16, 1, 2, 6, 2, 3,
    7, 8, 12, 2, 3, 3, 8, 13, 7, 8, 12, 13,
    12, 12, 13, 17, 17, 18, 13, 18, 18, 19, 23, 24,
    19, 24, 29, 9, 14, 19, 8, 9, 13, 14, 18, 19,
    4, 9, 3, 4,
};
static u8 D_8021AED4[41] = {
    2, 3, 3, 5, 3, 3, 4, 3, 2, 5, 2, 1,
    4, 4, 3, 5, 3, 4, 3, 6, 4, 3, 5, 2,
    6, 7, 3, 5, 2, 3, 4, 1, 3, 2, 2, 4,
    3, 3, 6, 2, 2,
};
static Ovl17F9C0Ctx *sceneContext = 0;
static u8 sceneState = 0;
static u8 padAF08[8] = { 0 };

extern u8 D_8021AE48[];
extern Gfx *D_8021DE98[];
extern SoundChannel D_800EB290;
extern Scene g_state_slot_records[];
extern SoundChannel g_func_0015DF10_default;
extern u8 D_801F365D;
extern u8 g_scenario_resource_containers[];
extern s32 D_801F3620;

void guScaleF(float matrix[4][4], float x, float y, float z);
void guMtxCatF(float first[4][4], float second[4][4], float output[4][4]);
void guTranslateF(float matrix[4][4], float x, float y, float z);
void func_000225d0(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void func_000210c0(void *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
void guMtxF2L(f32 mf[4][4], Mtx *m);
void *resource_alloc(u32 bytes);
void *resource_free(void *pointer);
void *func_00001330(unsigned int size);
void *func_000016C4(void *p);
void D_801DFF50(void);
void D_801DFF80(void);
void D_8017BED4(void);

s32 func_00181520(void) {
    s16 *p = sceneContext->alphaPtr;
    s16 target = sceneContext->unk10;
    s32 frames = sceneContext->unk14;
    s16 d;
    s16 step;
    if (p == ((void *)0)) {
        return 0;
    }
    d = target - *p;
    if (d == 0) {
        return 1;
    }
    if (d > 0) {
        step = target / frames;
    } else {
        step = -((255 - target) / frames);
    }
    *p += step;
    if (step < 0) {
        if (*p <= target) {
            *p = target;
            return 1;
        }
    } else if (*p >= target) {
        *p = target;
        return 1;
    }
    return 0;
}

void func_00181648(float matrix[4][4], int index)
{
    float translation[4][4], rotation[4][4], scale[4][4];
    s16 tile = index;
    s16 elapsed, angle;
    int horizontal, vertical;
    float magnitude;
    float factor, distance;

    if (sceneState == 4) {
        elapsed = sceneContext->timer - D_8021AD50[tile].start;
        if (elapsed >= 0) {
            factor = D_8021E108 - elapsed * D_8021E100;
            guScaleF(scale, factor, factor, factor);
            angle = elapsed;
            if (angle > 90) {
                angle %= 90;
            }
            vertical = D_8021AD50[tile].y;
            horizontal = D_8021AD50[tile].x;
            if (vertical < 0) {
                vertical = -vertical;
            }
            if (horizontal < 0) {
                magnitude = vertical - horizontal;
            } else {
                magnitude = vertical + horizontal;
            }
            func_00028900(rotation, angle * (magnitude + 4.0f), D_8021AD50[tile].y, -D_8021AD50[tile].x, elapsed * D_8021E110);
            guMtxCatF(scale, rotation, rotation);
            distance = (float)elapsed * ((float)elapsed * D_8021E118);
            guTranslateF(translation, D_8021AC58[tile].x + D_8021AD50[tile].x * distance,
                         D_8021AC58[tile].y + D_8021AD50[tile].y * distance + 1.0f, -100.0f);
            guMtxCatF(rotation, translation, matrix);
        } else {
            guTranslateF(matrix, D_8021AC58[tile].x, D_8021AC58[tile].y + 1, -100.0f);
        }
    }
}

void func_0018197C(void) {
    (((f32 *)D_8018F58C->data)[5]) = 160.0f;
    (((f32 *)D_8018F58C->data)[6]) = 120.0f;
    (((f32 *)D_8018F58C->data)[7]) = 60.0f;
    (((f32 *)D_8018F58C->data)[8]) = 160.0f;
    (((f32 *)D_8018F58C->data)[9]) = 120.0f;
    (((f32 *)D_8018F58C->data)[10]) = 0.0f;
    (((f32 *)D_8018F58C->data)[11]) = 0.0f;
    (((f32 *)D_8018F58C->data)[12]) = 1.0f;
    (((f32 *)D_8018F58C->data)[13]) = 0.0f;
    D_800E7A0E = gCardMatrixCount;
    func_000225d0(g_active_frame_buffers->mtx[gCardMatrixCount], -160.0f, 160.0f, -120.0f, 120.0f, 1.0f, 2000.0f, 1.0f);
    {
        Gfx181 *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDA380007;
        _g->w1 = (u32)g_active_frame_buffers->mtx[gCardMatrixCount] - 0x80000000;
    }
    D_800C4C24 = ++gCardMatrixCount;
    func_000210c0(g_active_frame_buffers->mtx[D_800C4C24], (((f32 *)D_8018F58C->data)[5]), (((f32 *)D_8018F58C->data)[6]), (((f32 *)D_8018F58C->data)[7]), (((f32 *)D_8018F58C->data)[8]), (((f32 *)D_8018F58C->data)[9]), (((f32 *)D_8018F58C->data)[10]), (((f32 *)D_8018F58C->data)[11]), (((f32 *)D_8018F58C->data)[12]),
             (((f32 *)D_8018F58C->data)[13]));
    {
        Gfx181 *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDA380005;
        _g->w1 = (u32)g_active_frame_buffers->mtx[gCardMatrixCount++] - 0x80000000;
    }
    {
        Gfx181 *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xDE000000;
        _g->w1 = (u32)D_8021ABC0;
    }
}

void func_00181B54(void) {
    f32 mf[4][4];
    s16 i;
    s16 j;
    s16 n = 0;
    u8 k;
    s32 col;
    s32 row;
    u16 uls;
    u16 ult;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_8021ABE8); };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFB) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0xFF) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(sceneContext->alpha) & ((0x01 << (8)) - 1)) << (0))))); };
    for (i = 0; i < 41; i++) {
        func_00181648(mf, i);
        guMtxF2L(mf, (Mtx *)g_active_frame_buffers->mtx[gCardMatrixCount]);
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = 0xDA380003;
            _g->w1 = (u32)g_active_frame_buffers->mtx[gCardMatrixCount++] - 0x80000000;
        }
        for (j = 0; j < D_8021AED4[i]; j++) {
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
            k = D_8021AE48[n];
            col = k % 5;
            row = k / 5;
            uls = col * 64;
            ult = row * 32;
            { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((320) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(sceneContext->arg); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((((uls + 63) - (uls) + 1) * 2) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(5) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(6) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((uls) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((ult) << 2) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((uls + 63) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((ult + 31) << 2) & ((0x01 << (12)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((((uls + 63) - (uls) + 1) * 2) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(5) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(6) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((uls) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((ult) << 2) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((uls + 63) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((ult + 31) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(63 << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(31 << 2) & ((0x01 << (12)) - 1)) << (0))); };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_8021DE98[n++]); };
        }
    }
}

void func_00181EB4(s32 argument)
{
    sceneContext = resource_alloc(sizeof(*sceneContext));
    sceneContext->arg = argument;
    sceneContext->saved = resource_alloc(sizeof(Camera));
    *sceneContext->saved = *D_8018F58C;
    sceneContext->timer = 0;
    sceneContext->alpha = 255;
}

void func_00181F5C(void)
{
    *D_8018F58C = *sceneContext->saved;
    resource_free(sceneContext->saved);
    resource_free(sceneContext);
    sceneContext = 0;
    sceneState = 0;
}

void func_00181FF0(void)
{
    Ovl17F9C0Ctx *state = sceneContext;
    if (state->timer == 0) {
        func_0003fb94(&D_800EB290, 0x288);
    }
    sceneContext->timer++;
    state->alphaPtr = &sceneContext->alpha;
    state->unk10 = 0;
    state->unk14 = 38;
    func_00181520();
    if (sceneContext->timer >= 50) {
        sceneState = 1;
    } else {
        sceneState = 4;
    }
}

void func_00182080(void)
{
    func_0018197C();
    func_00181B54();
}

unsigned char func_001820A4(void)
{
    return *(unsigned char *)0x8021AF04;
}

static inline void func_80217474_ovl_17F9C0(s32 arg) {
    sceneContext = func_00001330(sizeof(Ovl17F9C0Ctx));
    sceneContext->arg = arg;
    sceneContext->saved = func_00001330(sizeof(Camera));
    *sceneContext->saved = *D_8018F58C;
    sceneContext->timer = 0;
    sceneContext->alpha = 0xFF;
}

static inline void func_8021751C_ovl_17F9C0(void) {
    *D_8018F58C = *sceneContext->saved;
    func_000016C4(sceneContext->saved);
    func_000016C4(sceneContext);
    sceneContext = ((void *)0);
    sceneState = 0;
}

static inline void func_802175B0_ovl_17F9C0(void) {
    Ovl17F9C0Ctx *ctx = sceneContext;
    if (ctx->timer == 0) {
        D_800EA604(&g_func_0015DF10_default, 0x288);
    }
    sceneContext->timer++;
    ctx->alphaPtr = &sceneContext->alpha;
    ctx->unk10 = 0;
    ctx->unk14 = 0x26;
    func_00181520();
    if (sceneContext->timer < 50) {
        sceneState = 4;
    } else {
        sceneState = 1;
    }
}

s32 func_001820B0(void) {
    s32 ret = 0;
    D_801F365D |= 1;
    g_state_slot_records[g_scenario_resource_containers[0x29]].unk8B |= 4;
    if (sceneState == 0) {
        D_801DFF50();
        D_8017BED4();
        func_80217474_ovl_17F9C0(D_801F3620);
    }
    func_802175B0_ovl_17F9C0();
    if (sceneState == 1) {
        func_8021751C_ovl_17F9C0();
        ret = 1;
        D_801DFF80();
    }
    return ret;
}
