#include "game/combat_draw_commands.h"
#include "game/member_sprite_count.h"
#include "game/ovl16_callbacks.h"
#include "game/ovl16_list.h"
#include "game/ovl16_rectangle.h"
#include "game/ovl16_task.h"
#include "game/sound_channel_services.h"
#include "game/task27_object.h"

typedef struct {
    s32 cms;
    s32 cmt;
    s32 masks;
    s32 maskt;
} TexMode27;

typedef struct {
    u16 w;
    u16 h;
    s16 s;
    s16 t;
} Icon27A;

typedef struct {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 s;
    s16 t;
} Atlas27;

typedef struct {
    u8 unk0[3];
    u8 siz;
    u16 w;
    u16 h;
} Img27;

typedef struct Ovl16Label4 {
    char text[4];
} Ovl16Label4;

typedef struct Ovl16Label3 {
    char text[3];
} Ovl16Label3;

typedef struct {
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
} Rect27;

static u8 *D_8022D100;
static u8 *D_8022D104;
static void *D_8022D108;
static u8 *D_8022D10C;
static u8 *D_8022D110;
static u8 *D_8022D114;
static u8 *D_8022D118;
static void *D_8022D11C;

extern TexMode27 D_8022C918[];
extern Icon27A D_8022C8A0[];
extern Atlas27 D_8022CA38[];
extern u8 D_8022CA98[];
extern u8 D_80187C59[];
extern struct { u8 flags; u8 rest[5]; } D_8018ECE4[];
extern u16 D_800E9BE4[];
extern u8 D_800EB1F0[];
extern u16 D_800E8100;
extern s32 g_player_goth[];

static const Ovl16Label4 D_8022D090 = { "Yes" };
static const Ovl16Label3 D_8022D094 = { "No" };
static const Rect27 D_8022D098 = { 0, 0, 0, 0 };
static Rect27 D_8022D0A0 = { 30, 240, 0, 240 };
static u8 padD0A8[8] = { 0 };

extern u8 *D_8022D120;
extern u8 D_8022C9D8[][64];
extern u16 D_800E79B0;
extern s16 D_8022CB64[2][8];
extern BattleRosterRecord *D_8022D134[];
extern u8 D_8022CB84[];

int __builtin_abs(int value);
Img27 *D_801AD60C(s32 id);
s32 D_801BE9A8(s32 siz, s32 w);
int func_00043e18(int primary, int secondary);
void D_8017C384(struct Panel *);
void *D_8009DD38(unsigned int id);
void D_8017BDC0(void);
void *func_000016C4(void *p);
void D_8017BED4(void);
void D_80184130(void *w);
Panel *D_8017F334(u16 id);

void func_002803C0(Panel *panel, int selector);
void func_00280410(Panel *panel, int selector);
void func_00280460(Panel *panel, int selector);

#define LOAD_ICON(bank, index, stride, load, tile, mask, size) { \
    OVL16_GFX(0xFD100000, (u32)(bank + 0x200)); \
    OVL16_GFX(0xE8000000, 0); \
    OVL16_GFX(0xF5000100, 0x07000000); \
    OVL16_GFX(0xE6000000, 0); \
    OVL16_GFX(0xF0000000, 0x073FC000); \
    OVL16_GFX(0xE7000000, 0); \
    OVL16_GFX(0xFD500000, (u32)(bank + ((u8)(index) * (stride) + 0x400))); \
    OVL16_GFX(0xF5500000, 0x07000000 | mask); \
    OVL16_GFX(0xE6000000, 0); \
    OVL16_GFX(0xF3000000, load); \
    OVL16_GFX(0xE7000000, 0); \
    OVL16_GFX(tile, mask); \
    OVL16_GFX(0xF2000000, size); \
    OVL16_GFX(0xE7000000, 0); \
}

#define SUBPIXEL(value) ((u32)(s32)((value) * 4.0f) & 0xFFF)

void func_0027D050(void *pal, void *img, u16 w, u16 h, u16 mode) {
    TexMode27 *m = &D_8022C918[mode];
    { { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(pal); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->argument = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; } };
    { { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(img); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(m->cmt) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(m->maskt) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(m->cms) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(m->masks) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->argument = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((w) * (h) + 3) >> 2) - 1) < (2047) ? ((((w) * (h) + 3) >> 2) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((w) / 16)) ? (1) : (((w) / 16))) - 1) / ((1) > (((w) / 16)) ? (1) : (((w) / 16))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(((((w) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(m->cmt) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(m->maskt) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(m->cms) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(m->masks) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((w) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((h) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
}

void func_0027D30C(s32 x, s32 y, s32 k) {
    Icon27A *e = &D_8022C8A0[(u16)k];
    { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
    { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + e->w) << 2)) > (0) ? ((s16)((x + e->w) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->h) << 2)) > (0) ? ((s16)((y + e->h) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
}

static void func_0027D4AC(s32 x, s32 y, u16 id) {
    Atlas27 *a = &D_8022CA38[id];
    s32 pad;
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((a->x1 + x) << 2)) > (0) ? ((s16)((a->x1 + x) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((a->y1 + y) << 2)) > (0) ? ((s16)((a->y1 + y) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((a->x0 + x) << 2)) > (0) ? ((s16)((a->x0 + x) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + a->y0) << 2)) > (0) ? ((s16)((y + a->y0) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((a->s << 5) - (((s16)((a->x0 + x) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((a->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((a->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((a->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((a->x0 + x) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((a->t << 5) - ((((y + a->y0) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((y + a->y0) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((y + a->y0) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)((y + a->y0) << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)((y + a->y0) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_0027D68C(s32 x, s32 y, s32 number, s32 digits)
{
    s32 skipLeading = 0;
    s32 magnitude;
    s32 digitX;
    s32 column;
    magnitude = __builtin_abs(number);
    if (digits == 0) {
        if (magnitude < 10) {
            digits = 1;
        } else {
            digits = magnitude < 100 ? 2 : 3;
        }
    } else if (digits < 0) {
        digits = -digits;
        skipLeading = 1;
    }
    number = magnitude;
    digitX = x + (digits - 1) * 7;
    for (column = 0; column < digits; column++) {
        s32 digit = number % 10;
        if (((skipLeading != 0) & (number == 0)) && column != 0) {
            goto advance_column;
        }
        OVL16_GFX(0xE7000000, 0);
        OVL16_RECT(digitX, y, digitX + 7, y + 9, digit * 7 * 32, 0, 1024, 1024);
        OVL16_GFX(0xE7000000, 0);
advance_column:
        number /= 10;
        digitX -= 7;
    }
    OVL16_GFX(0xE7000000, 0);
}

void func_0027D930(s32 x, s32 y, s32 mode) {
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)(D_8022CAB8); };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xD7) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (11))) | ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((1)) & ((0x01 << (7)) - 1)) << (1)))); _g->second = (((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((0x8000)) & ((0x01 << (16)) - 1)) << (0)))); };
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(D_8022CA98); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->second = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; } };
    { { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->second = (unsigned int)(D_8022D108); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(7) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(5) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->second = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((32) * (128) + 3) >> 2) - 1) < (2047) ? ((((32) * (128) + 3) >> 2) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((32) / 16)) ? (1) : (((32) / 16))) - 1) / ((1) > (((32) / 16)) ? (1) : (((32) / 16))))) & ((0x01 << (12)) - 1)) << (0)))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(((((32) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(7) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(5) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((32) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((128) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
    if (mode == 2) {
        func_0027D4AC(x - 2, y + 12, 0);
    } else {
        func_0027D4AC(x - 3, y + 11, 0);
    }
}

void func_0027DB44(s32 x, s32 y, s16 icon) {
    Img27 *img;
    u8 *tex;
    s32 row;
    if (icon != -1) {
        img = D_801AD60C(0x321B8C);
        row = icon * 8;
        tex = (u8 *)img + (D_801BE9A8(img->siz, img->w) * row + 8);
        { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
        { { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)((u8 *)img + (D_801BE978(1, img->w, img->h) + 8)); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(256) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->argument = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((255)) & ((0x01 << (10)) - 1)) << (14))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; } };
        { { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->argument = (unsigned int)(tex); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->argument = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((((((img->w) * (8) + 1) >> 1) - 1) < (2047) ? ((((img->w) * (8) + 1) >> 1) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((img->w) * (1) / 8)) ? (1) : (((img->w) * (1) / 8))) - 1) / ((1) > (((img->w) * (1) / 8)) ? (1) : (((img->w) * (1) / 8))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((img->w) * 1) + 7) >> 3) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((img->w) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((8) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
        { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
        { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 0x38) << 2)) > (0) ? ((s16)((x + 0x38) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 8) << 2)) > (0) ? ((s16)((y + 8) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->argument = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
        { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->argument = 0; };
    }
}

void func_0027DF68(Ovl16ListEntry *entry, s32 x, s32 y, s16 mark)
{

    u8 primary, secondary;
    s32 firstClass, secondClass;
    u8 kind;
    s32 icon;
    u8 *bank;

    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xE200001C, 0x504240);
    OVL16_GFX(0xE3001001, 0);
    OVL16_GFX(0xFD180000, (u32)D_8022D118);
    OVL16_GFX(0xF5180000, 0x07054150);
    OVL16_GFX(0xE6000000, 0);
    OVL16_GFX(0xF3000000, 0x073FF080);
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xF5181000, 0x54150);
    OVL16_GFX(0xF2000000, 0x7C07C);
    OVL16_GFX(0xE7000000, 0);
    OVL16_RECT(x + 2, y - 3, x + 22, y + 29, 0, 0, 3072, 2048);
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xE7000000, 0);
    OVL16_GFX(0xDE000000, (u32)D_8022CAB8);

    firstClass = entry->primary_class_id.word;
    primary = firstClass;
    secondClass = entry->secondary_class_id.word;
    secondary = secondClass;
    if (D_80187C59[(u8)primary * 72] == (u8)secondary) {
        secondary = primary;
    }
    kind = class_get_unit_size((u8)firstClass, (u8)secondClass);
    icon = func_00043e18((u8)primary, (u8)secondary);
    switch ((u8)kind) {
    case 0:
        /* The texture index wraps to one byte after adding the sprite count minus one. */
        icon = (func_00040FF4(0, entry->member_index) + 255) + icon;
        /* Fall through to the 16-pixel icon. */
    case 1:
        bank = (D_8018ECE4[(u8)secondary].flags & 0x80) ? D_8022D114 : D_8022D10C;
        LOAD_ICON(bank, icon, 0x180, 0x070BF400, 0xF5480400, 0x80200, 0x3C05C);
        OVL16_RECT(x + 6, y, x + 22, y + 24, 0, 0, 1024, 1024);
        OVL16_GFX(0xE7000000, 0);
        break;
    case 2:
        LOAD_ICON(D_8022D110, icon, 0x380, 0x071BF200, 0xF5480800, 0, 0x7C06C);
        OVL16_RECT(x, y, x + 32, y + 28, 0, 0, 1024, 1024);
        OVL16_GFX(0xE7000000, 0);
        break;
    }
}

static s32 func_0027E8B0(void *record) {
    Obj27 *o = record;
    Ovl16List *l = (Ovl16List *)&o->w18;
    s16 d = 0;
    if (--(*(s16 *)((u8 *)(o) + (0x1C))) > 0) {
        return 0;
    }
    (*(s16 *)((u8 *)(o) + (0x1C))) = 0;
    if (D_800E8100 & 0x8000) {
        return ((u32)g_player_goth[0] < func_0027A0BC((*(s16 *)((u8 *)(o) + (0x10))))) ? 3 : 1;
    }
    if (D_800E8100 & 0x4000) {
        return 2;
    }
    while (1) {
        if (D_800E9BE4[0] & 0x800) {
            d--;
            l->delay = 5;
            if ((*(s16 *)((u8 *)(o) + (0x10))) + d < 0) {
                break;
            }
        } else if (D_800E9BE4[0] & 0x400) {
            d++;
            l->delay = 5;
            if ((*(s16 *)((u8 *)(o) + (0x10))) + d >= 5) {
                break;
            }
        } else {
            break;
        }
        if (ovl16_entry_mark(l, l->entries[(*(s16 *)((u8 *)(o) + (0x10))) + d]) != 0) {
            (*(s16 *)((u8 *)(o) + (0x10))) += d;
            D_800EA604((SoundChannel *)D_800EB1F0, 2);
            break;
        }
    }
    return 0;
}

void func_0027EA38(Obj27 *object)
{
    Ovl16Label4 yes = D_8022D090;
    Ovl16Label3 no = D_8022D094;
    Panel *panel = object->w24;
    s32 x = panel->field2C;
    s32 y = panel->field30;

    ovl16_emit(0xDE000000, (u32)D_8022CAB8);
    func_0004ef34(yes.text, x + 26, y + 1);
    func_0004ef34(no.text, x + 26, y + 19);
    ovl16_draw_cursor(x, y + 2 + (1 - D_8022CB2A) * 18, 2);
}

void func_0027EC18(Obj27 *object)
{
    s32 funds;
    Panel *panel;
    s32 x;
    s32 y;

    funds = g_player_goth[0];
    OVL16_GFX(0xDE000000, (u32)D_8022CAB8);
    panel = object->w20;
    x = panel->field2C;
    y = panel->field30;
    if (panel->field18 != 0) {
        func_0027D050(D_8022C9D8, D_8022D120, 80, 17, 2);
        func_0027D68C(x + 8, y + 8, funds, 7);
        OVL16_GFX(0xFD100000, (u32)(D_8022D104 + 0x320));
        OVL16_GFX(0xE8000000, 0);
        OVL16_GFX(0xF5000100, 0x07000000);
        OVL16_GFX(0xE6000000, 0);
        OVL16_GFX(0xF0000000, 0x0703C000);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xFD500000, (u32)(D_8022D100 + 0x2828));
        OVL16_GFX(0xF5500000, 0x07000000);
        OVL16_GFX(0xE6000000, 0);
        OVL16_GFX(0xF3000000, 0x0717F2AB);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xF5400600, 0);
        OVL16_GFX(0xF2000000, 0x000BC07C);
        func_0027D30C(x + 60, y + 10, 12);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xED000000, 0x004FC3BC);
        OVL16_GFX(0xE7000000, 0);
        if (object->w20->field18 > 64) {
            func_0027D30C(x + 8, y - 6, 13);
            func_0027D30C(x + 32, y - 6, 14);
        }
    }
}

void func_0027EEE0(Obj27 *object)
{
    Panel *panel = object->win;
    Ovl16List *list = (Ovl16List *)&object->w18;
    s16 x = panel->field2C;
    s16 y = panel->field30;
    s16 width = object->w;
    s32 right;
    s16 slot;

    ovl16_emit(0xDE000000, (u32)D_8022CAB8);
    y += 3;
    right = x + width;

    for (slot = 0; slot < 5; slot++) {
        Ovl16ListEntry *entry = list->entries[slot];
        s16 mark = ovl16_entry_mark(list, entry);
        if (mark != 0) {
            s16 baseY = y;
            s32 offset = class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low) == 2 ? 22 : 20;
            s32 cost;
            s16 palette;
            func_0027D050(D_8022D104 + 0x320, D_8022D100 + 0x2828, 48, 32, 2);
            func_0027D30C(right - 26, baseY + offset + 1, 12);
            cost = func_0027A0BC(slot);
            palette = ((u32)g_player_goth[0] < cost);
            func_0027D050(D_8022C9D8[palette], D_8022D120, 80, 17, 2);
            func_0027D68C(right - 80, baseY + offset, cost, -7);
            if (class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low) == 2) {
                y += 28 + 8;
            } else {
                y += 24 + 12;
            }
        }
    }
}

void func_0027F0EC(Obj27 *object)
{
    Panel *panel = object->win;
    Ovl16List *list = (Ovl16List *)&object->w18;
    s16 x = panel->field2C;
    s16 y = panel->field30;
    s16 slot;

    ovl16_emit(0xDE000000, (u32)D_8022CAB8);
    y += 3;
    x += 5;
    for (slot = 0; slot < 5; slot++) {
        Ovl16ListEntry *entry = list->entries[slot];
        s16 mark = ovl16_entry_mark(list, entry);
        if (mark != 0) {
            func_0004ef34((void *)func_0027A06C(slot), x + 30, y + 2);
            if (class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low) == 2) {
                y += 28 + 8;
            } else {
                y += 24 + 12;
            }
        }
    }
}

void func_0027F234(Obj27 *object)
{
    Panel *panel = object->win;
    Ovl16List *list = (Ovl16List *)&object->w18;
    s16 x = panel->field2C;
    s16 y = panel->field30;
    s16 slot;

    ovl16_emit(0xDE000000, (u32)D_8022CAB8);
    y += 3;
    x += 5;
    for (slot = 0; slot < 5; slot++) {
        Ovl16ListEntry *entry = list->entries[slot];
        s16 mark = ovl16_entry_mark(list, entry);
        if (mark != 0) {
            s32 kind = class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low);
            func_0027D930(x, y + 1, kind);
            func_0027DF68(entry, x, y + 1, mark);
            if (mark == 1) {
                func_0027DB44(x - 15, y + 20, 12);
            } else if (mark == 2) {
                func_0027DB44(x - 7, y + 20, 4);
            }
            if (kind == 2) {
                y += 28 + 8;
            } else {
                y += 24 + 12;
            }
        }
    }
}

void func_0027F3EC(Obj27 *object)
{
    Panel *panel = object->win;
    Ovl16List *list = (Ovl16List *)&object->w18;
    s16 x = panel->field2C;
    s16 y = panel->field30;
    Ovl16Gfx *scissor;
    s16 slot;

    y += 3;
    ovl16_emit(0xE7000000, 0);
    scissor = gTitleCardDisplayListCursor++;
    scissor->command = 0xED000000 | SUBPIXEL(object->win->field30 < 0 ? 0 : object->win->field30);
    scissor->argument = ((object->win->field34 == 320 ? 319 * 4 : SUBPIXEL(object->win->field34)) << 12) |
                        (object->win->field38 == 240 ? 239 * 4 : SUBPIXEL(object->win->field38));
    ovl16_emit(0xE7000000, 0);
    for (slot = 0; slot < 5; slot++) {
        Ovl16ListEntry *entry = list->entries[slot];
        if (ovl16_entry_mark(list, entry)) {
            if (slot == *(s16 *)((u8 *)object + 0x10)) {
                u8 kind = class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low);
                if (kind == 2) {
                    y += 7;
                } else {
                    y += 8;
                }
                ovl16_draw_cursor(x - 16, y + 2, 1);
                break;
            }
            if (class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low) == 2) {
                y += 28 + 8;
            } else {
                y += 24 + 12;
            }
        }
    }
}

void func_0027F75C(void *entry) {
    unsigned char *base = (unsigned char *)entry;
    unsigned short prev;

    **(int **)(base + 0x18) = 0;
    prev = *(unsigned short *)(base + 0x1E);
    *(signed short *)(base + 0x1C) = 0;
    *(unsigned short *)(base + 0x1E) = prev ^ prev;
}

s32 func_0027F778(void *record)
{
    Obj27 *object = record;
    Ovl16List *list = (Ovl16List *)&object->w18;
    s16 slot;
    s16 any = 0;

    object->h = 0;
    list->flags ^= list->flags;
    list->flags |= 3;
    for (slot = 0; slot < 5; slot++) {
        if (ovl16_entry_mark(list, list->entries[slot]) != 0) {
            Ovl16ListEntry *entry = list->entries[slot];
            if (class_get_unit_size(entry->primary_class_id.bytes.low, entry->secondary_class_id.bytes.low) == 2) {
                object->h += 28 + 8;
            } else {
                object->h += 24 + 12;
            }
            any = 1;
        }
    }
    if (!any) {
        return 0;
    }
    object->h += 11;
    (*(s16 *)((u8 *)object + 0x10)) = 0;
    object->w = 124;
    object->x = 30;
    object->y = 230 - object->h;
    for (slot = 0; slot < 5; slot++) {
        if (ovl16_entry_mark(list, list->entries[(*(s16 *)((u8 *)object + 0x10))])) {
            break;
        }
        ((*(s16 *)((u8 *)object + 0x10)))++;
    }
    object->fn = func_00280460;
    object->win = 0;
    return 1;
}

static inline s16 ShopYesNo27(void) {
    if (D_800E79B0 & 0x8000) {
        return D_8022CB2A;
    }
    if (D_800E79B0 & 0x4000) {
        return 0;
    }
    if (D_800E9BE4[0] & 0x800) {
        if (D_8022CB2A != 1) {
            D_800EA604((SoundChannel *)D_800EB1F0, 2);
        }
        D_8022CB2A = 1;
    } else if (D_800E9BE4[0] & 0x400) {
        if (D_8022CB2A != 0) {
            D_800EA604((SoundChannel *)D_800EB1F0, 2);
        }
        D_8022CB2A = 0;
    }
    return -1;
}

s32 func_0027F968(void) {
    Obj27 *o = D_8022CB20;
    u8 *sub = (u8 *)&o->w18;
    s16 r;
    if (o->w24 == ((void *)0)) {
        return 0;
    }
    D_8022CB28 = 2;
    if (((Panel *)o->w24)->field18 <= 200) {
        return 0;
    }
    r = ShopYesNo27();
    if (r == 1) {
        D_800EA604((SoundChannel *)D_800EB1F0, 0);
        if ((*(Panel * *)((u8 *)(sub) + (0xC))) != ((void *)0) && !(((Panel *)(*(Panel * *)((u8 *)(sub) + (0xC))))->field28 & 2)) {
            D_8017C384((*(Panel * *)((u8 *)(sub) + (0xC))));
            return 1;
        }
        return 1;
    }
    if (r == 0) {
        D_800EA604((SoundChannel *)D_800EB1F0, 1);
        if ((*(Panel * *)((u8 *)(sub) + (0xC))) != ((void *)0) && !(((Panel *)(*(Panel * *)((u8 *)(sub) + (0xC))))->field28 & 2)) {
            D_8017C384((*(Panel * *)((u8 *)(sub) + (0xC))));
            return 2;
        }
        return 2;
    }
    return 0;
}

void func_0027FAFC(s16 mode) {
    Obj27 *o = D_8022CB20;
    D_8022CB2A = 1;
    { Ovl16Gfx *_g = (Ovl16Gfx *)(gTitleCardDisplayListCursor++); _g->command = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->argument = (unsigned int)(D_8022CAB8); };
    if (mode == 0) {
        o->w24 = D_8017BFB0(4, 0, func_00280410, D_8022CB64[0][0], D_8022CB64[0][1],
                               D_8022CB64[0][2], D_8022CB64[0][3], D_8022CB64[0][4],
                               D_8022CB64[0][5], D_8022CB64[0][6], D_8022CB64[0][7]);
    } else if (mode == 1) {
        o->w24 = D_8017BFB0(4, 0, func_00280410, D_8022CB64[1][0], D_8022CB64[1][1],
                               D_8022CB64[1][2], D_8022CB64[1][3], D_8022CB64[1][4],
                               D_8022CB64[1][5], D_8022CB64[1][6], D_8022CB64[1][7]);
    }
}

void func_0027FC24(void) {
    D_8022D108 = D_8009DD38(0x1DB3672);
    D_8022D10C = D_8009DD38(0x1DBB2AC);
    D_8022D110 = D_8009DD38(0x1DB47A0);
    D_8022D114 = D_8009DD38(0x1DC3320);
    D_8022D118 = D_8009DD38(0x1DF98EA);
    D_8022D11C = D_8009DD38(0x1DB156C);
    D_8022D120 = D_8009DD38(0x1DC2EE8);
    D_8022D100 = D_8009DD38(0x1DC873E);
    D_8022D104 = D_8009DD38(0x1DCB92C);
    D_8017BDC0();
}

void func_0027FCF0(void) {
    func_000016C4(D_8022D108);
    func_000016C4(D_8022D10C);
    func_000016C4(D_8022D110);
    func_000016C4(D_8022D114);
    func_000016C4(D_8022D118);
    func_000016C4(D_8022D11C);
    func_000016C4(D_8022D120);
    func_000016C4(D_8022D100);
    func_000016C4(D_8022D104);
    D_8017BED4();
}

static inline void Win27_MoveTo(Panel *w, s16 *r) {
    if (w == ((void *)0) || r == ((void *)0)) {
        return;
    }
    w->field1E = 8;
    w->field26 |= 1;
    w->field3C = r[0];
    w->field40 = r[1];
    w->field44 = r[2];
    w->field48 = r[3];
    D_80184130(w);
}

static inline void Win27_SetRect4C(Panel *w, Rect27 *r) {
    w->field4C = r->x0;
    w->field50 = r->y0;
    w->field54 = r->x1;
    w->field58 = r->y1;
}

static inline void Win27_Close(Panel *w) {
    if (w != ((void *)0) && !(w->field28 & 2)) {
        D_8017C384(w);
    }
}

s32 func_0027FD7C(u16 msg, Task27 *t) {
    Obj27 *o = (Obj27 *)((u8 *)t + 0x18);
    u8 *sub = (u8 *)&o->w18;
    Rect27 a;
    Rect27 b;
    Rect27 r;
    Rect27 r2;
    Rect27 r3;
    s16 res;
    switch (msg) {
        case 0x11:
            func_0027CF50(t);
            break;
        case 0x10:
            (*(u8 * *)((u8 *)(t) + (0))) = D_8022CB84;
            o->w18 = (s32 *)D_8022D134;
            o->w14 = 0;
            o->h1C = 0;
            o->w24 = ((void *)0);
            o->w20 = ((void *)0);
            D_8022CB20 = o;
            D_8022CB28 = 0;
            t->state = 0x100;
            o->h1E ^= o->h1E; /* retail loads the field and xors it (lhu/xor/sh); "= 0" is two instructions shorter */
            break;
        case 0x100:
            a = D_8022D098;
            b = D_8022D098;
            a.y0 = b.y0 = 0xCD;
            a.y1 = b.y1 = 0xE1;
            b.x0 = a.x0 = a.x1 = 0x1E;
            b.x1 = 0x74;
            o->w20 = D_8017BFB0(2, 0, func_002803C0, a.x0, a.y0, a.x1, a.y1, b.x0, b.y0, b.x1, b.y1);
            t->state = 0x109;
            break;
        case 0x102:
            r = D_8022D0A0;
            r2 = D_8022D098;
            res = func_0027F778(o);
            if (res == 0) {
                t->state = 0x10B;
                break;
            }
            r.x1 = o->x + o->w;
            if (o->win == ((void *)0)) {
                o->win = D_8017BFB0(0x401, 0, o->fn, r.x0, r.y0, r.x1, r.y1, o->x, o->y, (s16)(o->x + o->w),
                                       (s16)(o->y + o->h));
            }
            r.x1 = r.x0 + o->w;
            Win27_SetRect4C((Panel *)o->win, &r);
            r2.y0 = o->y - 0x19;
            r2.y1 = o->y - 5;
            r2.x0 = o->x;
            r2.x1 = r2.x0 + 0x56;
            Win27_MoveTo((Panel *)o->w20, &r2.x0);
            r2.x0 = r2.x1 = 10;
            Win27_SetRect4C((Panel *)o->w20, &r2);
            t->hE = 9;
            t->hC = 0x103;
            t->state = 0;
            break;
        case 0x103:
            res = func_0027E8B0(o);
            D_8022CB28 = 1;
            if (res == 1) {
                D_800EA604((SoundChannel *)D_800EB1F0, 0);
                t->state = 0x10A;
            } else if (res == 2) {
                D_800EA604((SoundChannel *)D_800EB1F0, 1);
                t->state = 0x10B;
            } else if (res == 3) {
                D_800EA604((SoundChannel *)D_800EB1F0, 9);
                t->state = 0x10C;
            }
            break;
        case 0x106:
            Win27_Close((Panel *)o->w24);
            Win27_Close((Panel *)o->win);
            t->hE = 3;
            t->hC = 0x107;
            t->state = 0;
            break;
        case 0x107:
            r3 = D_8022D098;
            r3.y0 = 0xCD;
            r3.y1 = 0xE1;
            r3.x0 = 0x1E;
            r3.x1 = 0x74;
            Win27_MoveTo((Panel *)o->w20, &r3.x0);
            r3.x0 = r3.x1 = 10;
            Win27_SetRect4C((Panel *)o->w20, &r3);
            t->state = 0x109;
            break;
        case 0x108:
            Win27_Close((Panel *)o->w24);
            Win27_Close((*(Panel * *)((u8 *)(sub) + (8))));
            Win27_Close((Panel *)o->win);
            t->hE = 0xF;
            t->hC = 0x11;
            t->state = 0;
            break;
        case 0x109:
        case 0x10A:
        case 0x10B:
        case 0x10C:
            break;
    }
    o->win = D_8017F334(0x401);
    o->w20 = D_8017F334(2);
    o->w24 = D_8017F334(4);
    return 0;
}

Task27 *func_00280398(void) {
    return func_0027CEDC(func_0027FD7C);
}

short func_002803B8(void *state)
{
    return *(short *)((unsigned char *)state + 0x28);
}

void func_002803C0(Panel *panel, int selector) {
    Obj27 *o = D_8022CB20;
    Ovl16Gfx *g = gTitleCardDisplayListCursor;
    g->command = 0xFA000000;
    gTitleCardDisplayListCursor = g + 1;
    g->argument = ((unsigned char *)o->w20)[0x19] | 0xFFFFFF00;
    func_0027EC18(o);
}

void func_00280410(Panel *panel, int selector) {
    Obj27 *o = D_8022CB20;
    Ovl16Gfx *g = gTitleCardDisplayListCursor;
    g->command = 0xFA000000;
    gTitleCardDisplayListCursor = g + 1;
    g->argument = ((u8 *)o->w24)[0x19] | 0xFFFFFF00;
    func_0027EA38(o);
}

void func_00280460(Panel *panel, int selector) {
    Ovl16Gfx *g = gTitleCardDisplayListCursor;
    Obj27 *o = D_8022CB20;
    u8 *q;
    g->command = 0xFA000000;
    q = (u8 *)o->win;
    gTitleCardDisplayListCursor = g + 1;
    g->argument = q[0x19] | 0xFFFFFF00;
    func_0027F0EC(o);
    func_0027EEE0(D_8022CB20);
    func_0027F234(D_8022CB20);
    func_0027F3EC(D_8022CB20);
}
