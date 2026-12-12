#include "common/types.h"
#include "game/cold_boot_loader_79730.h"
#include "game/combat_draw_commands.h"

typedef struct { void *digits[10]; } DigitTable;

typedef struct { u8 values[4]; } LoaderFrameOrder;

typedef struct { u8 values[10]; } NodeList;

typedef struct { u8 values[4]; } FrameList;

extern u8 D_80196A32;
extern u8 D_80196A33;
extern u8 D_801A7887[];
extern u8 D_801A78D4[];
extern u8 *D_801A7894[];
extern const DigitTable D_801A81EC;
extern const LoaderFrameOrder D_801A8214;
extern const NodeList D_801A8218;
extern const FrameList D_801A8224;
extern u8 D_80196A86[];
extern u8 D_80196A93[];
extern u16 D_801A70B0[][14];
extern u8 D_80196A81[];

int __builtin_abs(int);
void func_00085684(s32 x, s32 y, u8 *text);
void func_0004ef34(void *text, s32 x, s32 y);
s32 func_0005148c(void *text);

#define COORD(v) ((short)((v) * 4))
#define CLAMPED(v) (COORD(v) > 0 ? COORD(v) : 0)
#define CORNER(x, y) (COMBAT_DRAW_FIELD(CLAMPED(x), 12, 12) | COMBAT_DRAW_FIELD(CLAMPED(y), 0, 12))
#define MIN_ZERO(v) ((v) < 0 ? (v) : 0)
#define CLIP_OFFSET(v) MIN_ZERO(((int)COORD(v) * 1024) >> 7)
#define QUARTER(v) ((s16)((v) * 4))
#define EDGE(v) ((u32)(QUARTER(v) > 0 ? QUARTER(v) : 0) & 0xFFF)
#define STEP(v) (((s32)QUARTER(v) * 1024) >> 7)
#define NEGATIVE(v) ((v) < 0 ? (v) : 0)
#define LABEL (D_801A7510[D_80197AF8->nodes[1 + D_80197AF8->pathIndex] - 1].text)
#define TILE_COORD(p) (((u32)(p) * 4) & 0xFFF)
#define ST(tile) (((u32)(tile)->s << 21) | (((u32)(tile)->t << 5) & 0xFFFF))
#define IMAGE(n) ((u32)(D_80197AF8->buffer04 + ((n) * 0xC00 + 0x1888)))

void func_000810dc(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; index++) {
        digit = number % 10;
        if ((suppress && number == 0) && index != 0) goto advance;
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((digit * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD(0 -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
advance:
        number /= 10;
        x -= 7;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00081380(s32 x, s32 y)
{
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    func_0007e4f0(D_80197AF8->buffer04 + 0x200, D_80197AF8->buffer04 + 0x11C8, 0x90, 0x18, 0);
    func_0007e7ac(x, y, 12);
    func_00085684(x + D_801A7887[D_80196A32], y + 3, D_801A7894[D_80196A32]);
    func_0007e4f0(D_801A78D4, D_80197AF8->buffer28, 0x50, 0x11, 0);
    func_000810dc(x + 112, y + 6, D_80196A33, -2);
}

void func_00081474(s32 left, s32 y, s32 value, s32 digits)
{
    DigitTable table = D_801A81EC;
    s32 suppress = 0;
    s32 i, digit, remaining, x, width;

    value = __builtin_abs(value);
    if (digits == 0) {
        width = value < 10 ? 1 : value < 100 ? 2 : 3;
    } else if (digits < 0) {
        width = -digits;
        suppress = 1;
    } else width = digits;
    remaining = value;
    x = left + (width - 1) * 12;
    for (i = 0; i < width; i++) {
        digit = remaining % 10;
        if ((suppress && remaining == 0) && i != 0) goto advance;
        func_0004ef34(table.digits[digit], x, y);
advance:
        remaining /= 10;
        x -= 12;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00081630(s32 x, s32 y)
{
    s32 right;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80197AF8->buffer04);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)(D_80197AF8->buffer04 + 0x6F0));
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000260);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x072DF100);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5481000, 0x260);
    COMBAT_DRAW_PAIR(0xF2000000, 0xFC058);
    right = x + func_0005148c(LABEL);
    func_0007e7ac(x, y, 7);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE4000000 | (EDGE(right) << 12) | EDGE(y + 23), (EDGE(x + 24) << 12) | EDGE(y));
    COMBAT_DRAW_PAIR(0xE1000000,
        ((u32)(0x7E0 - (QUARTER(x + 24) < 0 ? NEGATIVE(STEP(x + 24)) : 0)) << 16) |
        ((0 - (y * 4 < 0 ? NEGATIVE(STEP(y)) : 0)) & 0xFFFF));
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0007e7ac(right, y, 8);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0004ef34(LABEL, x + 12, y + 4);
}

void func_000819ec(s32 x, s32 y)
{
    LoaderFrameOrder order = D_801A8214;
    s32 tile = D_80197AF8->direction * 3 + order.values[(D_80197AF8->frame / 6) % 4];

    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xFD180000, (u32)(D_80197AF8->buffer04 + 0x1068));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07000130);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07057200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5180400, 0x130);
    COMBAT_DRAW_PAIR(0xF2000000, 0x1C028);
    func_0007e7ac(x - 8, y, 11);
    COMBAT_DRAW_PAIR(0xFD180000, (u32)((u8 *)D_80197AF8->buffer34 + (tile << 12)));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C07C);
    func_0007e7ac(x - 16, y - 24, 10);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
}

static inline void draw_node(s32 x, s32 y, s32 height)
{
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE4000000 | (EDGE(x + 16) << 12) | EDGE(y + height), (EDGE(x) << 12) | EDGE(y));
    COMBAT_DRAW_PAIR(0xE1000000,
        ((u32)(0 - (QUARTER(x) < 0 ? NEGATIVE(STEP(x)) : 0)) << 16) |
        ((0 - (y * 4 < 0 ? NEGATIVE(STEP(y)) : 0)) & 0xFFFF));
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00081cf4(s32 left, s32 top)
{
    NodeList list = D_801A8218;
    FrameList frames = D_801A8224;
    s32 i, j, x, y;
    u8 kind;
    s32 listed;
    u8 *image, *palette;
    for (i = 0; i < 40; i++) {
        if (D_801A7510[i].x) {
            listed = 0;
            for (j = 0; j < 10; j++) {
                if (list.values[j] - 1 == i) {
                    listed++;
                    break;
                }
            }
            x = left + D_801A7510[i].x - 4;
            y = top + D_801A7510[i].y - 8;
            COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
            COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
            switch (kind = (D_80196A86[i / 4] >> ((i & 3) * 2)) & 3) {
            case 0: break;
            case 1:
                if (listed) {
                    palette = D_80197AF8->buffer04 + 0x140;
                    image = D_80197AF8->buffer04 + 0xF68;
                } else {
                    palette = D_80197AF8->buffer04 + 0x100;
                    image = D_80197AF8->buffer04 + (0xCB0 + ((i + D_80197AF8->frame / 6) % 3) * 128);
                }
                func_0007e4f0(palette, image, 16, 16, 0);
                draw_node(x, y, 16);
                break;
            case 2:
                {
                    s32 height = 16;
                    if (listed) {
                        palette = D_80197AF8->buffer04 + 0x160;
                        image = D_80197AF8->buffer04 + 0xFE8;
                    } else {
                        u32 phase;
                        palette = D_80197AF8->buffer04 + 0x120;
                        image = D_80197AF8->buffer04 + 0xE30;
                        phase = D_80197AF8->frame;
                        phase %= 90;
                        if (phase < 4) image += frames.values[phase] * 104;
                        height = 13;
                    }
                    func_0007e4f0(palette, image, 16, height, 0);
                    draw_node(x, y, height);
                }
                break;
            }
            if (kind != 3 && ((D_80196A93[i / 8] >> (i & 7)) & 1)) {
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE3001001, 0);
                COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
                COMBAT_DRAW_PAIR(0xFD180000, (u32)(D_80197AF8->buffer04 + 0x4888));
                COMBAT_DRAW_PAIR(0xF5180000, 0x07000100);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                COMBAT_DRAW_PAIR(0xF3000000, 0x0727F080);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5181000, 0x100);
                COMBAT_DRAW_PAIR(0xF2000000, 0x7C04C);
                if (listed) func_0007e7ac(x + 10, y + 4, 21);
                else if (kind == 1) func_0007e7ac(x + 8, y + 4, 21);
                else func_0007e7ac(x + 8, y, 21);
            }
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
    }
}

void func_0008240c(s32 x, s32 y)
{
    s32 pair, i, end;
    s32 start;
    u16 *points;
    func_0007e4f0(D_80197AF8->buffer04 + 0xA0, D_80197AF8->buffer04 + 0x4C0, 16, 6, 0);
    for (pair = 0; pair < 40; pair++) {
        Loader79730Path *path;
        points = D_801A70B0[pair];
        if (D_80197AF8->path.active && D_80197AF8->path.pair - 1 == pair) {
            path = &D_80197AF8->path;
            if (path->reverse) {
                while (!points[path->step * 2]) path->step--;
                if (path->visible) { start = path->step; end = 6; }
                else { start = 0; end = path->step; }
            } else {
                while (!points[path->step * 2] && path->step != 6) path->step++;
                if (path->visible) { start = 0; end = path->step; }
                else { start = path->step + 1; end = 6; }
            }
            i = start;
            points += i * 2;
            for (; i <= end; i++) {
                s16 dx = *points++;
                s16 dy = *points++;
                if (!dx) break;
                func_0007e7ac(dx + x, dy + y, 5);
            }
        } else if ((D_80196A81[pair / 8] >> (pair & 7)) & 1) {
            for (i = 0; i < 7; i++) {
                s16 dx = *points++;
                s16 dy = *points++;
                if (!dx) break;
                func_0007e7ac(dx + x, dy + y, 5);
            }
        }
    }
}

void func_0008265c(int left, int y, int number, int digits)
{
    int suppress = 0;
    int magnitude;
    int index, digit, column, x;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) digits = 1;
        else if (magnitude < 100) digits = 2;
        else digits = 3;
    } else if (digits < 0) {
        digits = -digits;
        suppress = 1;
    }
    number = magnitude;
    x = left + (digits - 1) * 7;
    for (index = 0; index < digits; index++) {
        digit = number % 10;
        column = digit;
        if (digit != 0) --column;
        if ((suppress && number == 0) && index != 0) goto advance;
        {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR((0xE4000000 | COMBAT_DRAW_FIELD(CLAMPED(x + 7), 12, 12)) | COMBAT_DRAW_FIELD(CLAMPED(y + 9), 0, 12), CORNER(x, y));
            COMBAT_DRAW_PAIR(0xE1000000,
                COMBAT_DRAW_FIELD((column * 224) -
                    (COORD(x) < 0 ? CLIP_OFFSET(x) : 0), 16, 16) |
                COMBAT_DRAW_FIELD((digit ? 0x200 : 0x340) -
                    (y * 4 < 0 ? CLIP_OFFSET(y) : 0), 0, 16));
            COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
        }
advance:
        number /= 10;
        x -= 7;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_flipped(s32 index, s32 x, s32 y)
{
    Loader79730Tile *rect = &D_801A6FB8[index];

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE5000000 | (TILE_COORD((s16)rect->height + x) << 12) | TILE_COORD((s16)rect->width + y),
                     (TILE_COORD(x) << 12) | TILE_COORD(y));
    COMBAT_DRAW_PAIR(0xE1000000, ST(rect));
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00082924(void)
{
    SpriteSequence *animation;
    s32 alpha;
    s32 frame;
    s32 tile;

    alpha = D_80197AF8->alpha;
    alpha += D_80197AF8->alphaStep;
    if (alpha >= 255) {
        alpha = 255;
        D_80197AF8->alphaStep = 0;
    } else if (alpha <= 0) {
        alpha = 0;
        D_80197AF8->alphaStep = 0;
    }
    D_80197AF8->alpha = alpha;
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xFC119623, 0xFF2FFFFF);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFF00 | alpha);
    animation = &D_80197AF8->frames[0];
    func_0006e660(animation);
    frame = animation->frame >> 1;
    COMBAT_DRAW_PAIR(0xFD180000, IMAGE(frame));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07040000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x072FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0x40000);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C05C);
    func_0007e7ac(152, 33, (animation->frame & 1) + 13);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD180000, IMAGE(frame + 2));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x072FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C05C);
    func_0007e7ac(152, 179, (animation->frame & 1) + 13);
    animation = &D_80197AF8->frames[1];
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_0006e660(animation);
    frame = animation->frame >> 1;
    COMBAT_DRAW_PAIR(0xFD180000, IMAGE(frame));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07040000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x072FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0x40000);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C05C);
    draw_flipped((animation->frame & 1) + 15, 33, 108);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD180000, IMAGE(frame + 2));
    COMBAT_DRAW_PAIR(0xF5180000, 0x07040000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x072FF080);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5181000, 0x40000);
    COMBAT_DRAW_PAIR(0xF2000000, 0x7C05C);
    draw_flipped((animation->frame & 1) + 15, 263, 108);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFA000000, -1);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A7008);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}
