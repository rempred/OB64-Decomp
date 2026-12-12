#include "common/types.h"
#include "game/battle_image_record.h"
#include "game/boot_archive_record.h"
#include "game/character_record.h"
#include "game/class_sprite.h"
#include "game/cold_boot_task.h"
#include "game/combat_draw.h"
#include "game/combat_draw_commands.h"
#include "game/image_1f_view.h"
#include "game/image_pixel_write.h"

typedef float f32;

typedef struct {
    s32 (*draw)(u8 *o);
    s32 sx;
    s32 sy;
    s32 sz;
    u8 unk10[8];
    void *img;
    u8 unk1C[4];
    f32 mf[4][4];
    u16 flags;
    s16 unk62;
    s16 unk64;
    s16 id;
} Ent23;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    u8 pad0[0x244];
    void *img;
    void *pal;
    u8 pad24C[0x124];
    u16 x;
    u16 y;
} Pic23;

typedef struct {
    u8 buffer[0x100];
    u8 *source;
    u8 *start;
    u8 *cursor;
    s32 length;
    s32 ticks;
    u32 size;
    s32 line;
    s16 x, y;
} BootMessage;

typedef struct {
    u8 *image;
    s16 x, y;
} Window;

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    u8 pad6[6];
    s8 nx;
    s8 ny;
    s8 nz;
    u8 a;
} Vtx23;

typedef union { struct { u32 w0, w1; } words; long long force_align[1]; } GfxU23;

typedef struct { s32 pad0; f32 mf[4][4]; s16 a, b, c; s16 pad4A; u32 col; } Obj23b;

typedef struct {
    s32 (*draw)(u8 *);
    float matrix[4][4];
    s16 field_44, field_46, field_48;
    u32 color;
    s16 extent;
} StatBar;

typedef struct {
    u8 unk00[4];
    f32 m[4][4];
    s16 h44;
    u8 unk46[0xA];
    s16 h50;
    u8 unk52[2];
} Part23;

typedef struct {
    u8 unk0[4];
    u16 w;
    u16 h;
} SizeEB;

typedef struct {
    u8 id;
    u8 pad[3];
    u8 *text;
} Title23;

typedef struct {
    u8 *font;
    u8 *text;
    s16 x;
    s16 y;
} Caption23;

typedef struct {
    s32 w0;
    s32 w4;
    s16 h8;
    s16 hA;
    s32 w[16];
    void *owner;
} Spr23;

typedef struct {
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} Rect23;

typedef struct {
    Ent23 ent[4];
    void *asset_1A0;
    u8 reserved_1A4[0x98];
    u16 field_23C;
    u8 reserved_23E[2];
    u8 class_id;
    void *resource;
    u16 *pixels;
    BootMessage message;
    Window window;
    s16 y0, y1;
    StatBar bars[7];
    u8 *img5C4, *img5C8;
    u8 reserved_5CC[0x40];
    u8 *img60C;
    s16 field_610, field_612;
    u8 reserved_614[4];
    CharacterRecord record;
    u8 reserved_64C[4];
    u16 flags;
    s16 field_652;
    u8 saved_654, saved_655;
    s16 fade;
} BootContext;

extern BootContext *D_801EFE48;
extern Gfx *gTitleCardDisplayListCursor;
extern Gfx D_801F0230[];
extern u16 D_801EFE50[];

static const u8 D_801F04D0[48] = "There is no details message of@nthis charcter.";

extern Gfx D_801F01D0[];
extern Gfx D_801F0250[];
extern Vtx23 *D_80197178;
extern u8 *D_801969B0;
extern u8 D_801F02B8[];
extern u32 D_801EFE70[];
extern u8 D_801F0320[];
extern Title23 D_801EFF04[27];
extern s8 D_801EFE8C[][2];
extern s8 D_801EFE8D[][2];
extern u8 D_801EFE34[];
extern Gfx D_801F0380[];
extern u8 D_801CEAAB;
extern ResourceArchiveTemplate D_801F0490;
extern u8 D_801976DA[];
extern u8 D_800E9C12[];
extern u8 D_801CEAAE;
extern u8 D_801CEAAD;
extern u8 D_801CEAAC;
extern void *D_801EFE4C;
extern s32 D_800E9C0A;

void func_0004ef18(void);
void func_00050604(void);
void func_0004ef34(void *, s32, s32);
void D_801B5CAC(s32 a, s32 b, s32 c);
void bzero(void *p, int n);
void guMtxF2L(void *mf, void *m);
void func_000225d0(void *m, f32 l, f32 r, f32 b, f32 t, f32 n, f32 f, f32 scale);
void guMtxIdent(void *m);
void guMtxIdentF(float matrix[4][4]);
void func_00022e90(f32 mf[4][4], f32 r, f32 p, f32 h);
void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 r[4][4]);
void D_801AD9D4(Spr23 *s, s32 a);
void D_801ADD88(Spr23 *s, s32 x, s32 y, s32 a, s32 b);
s32 D_801C49A0(s32 x, s32 y, s16 h, s32 a, s32 b, u16 c, void *out);
s32 D_801C8B68(u8 *u);
s32 D_801C8BA4(u8 *u);
u16 D_801C8FB8(u8 *u);
s32 D_801C8C90(u8 *u);
s32 D_801BE9A8(s32 siz, s32 w);
void D_801BA0DC(void *timg, s32 a, s32 b, s32 fmt, s32 siz, s32 stride, s32 height, s32 uls, s32 ult,
    s32 lrs, s32 lrt, s32 c, s32 d, s32 e, s32 f, s32 g, s32 h, s32 i);
s32 D_801BEA0C(s32 siz, s32 w);
s32 battle_actor_secondary_class_is_one(void *u);
void *func_000016C4(void *pointer);
void *resource_alloc(u32);
void *func_0023D090(s32);
void func_0023E494(void);
u32 resource_read_header_size(u32);
void *resource_dma_read(void *, u32);
void *resource_free(void *);
void func_0023E9E0(u8 **);
void D_8017A714(void);
u32 D_801BF59C(u8 *img, u8 *pal, u32 fmt, u32 siz, u32 w, u32 h, u32 x, u32 y);

void func_0023EC00(void)
{
  BootContext *c = D_801EFE48;
  c->y0 = 0x14;
  c->y1 = 0xA2;
  c->window.x = 0x14;
  c->window.y = 0xF2;
  c->field_652 = 0;
}

static inline s32 fadeOut23(s16 *f, u8 step) {
    if (*f != 0xFF) {
        *f = step + *f;
        if (*f < 0xFF) {
            return 0;
        }
        *f = 0xFF;
        return 1;
    }
    return 0;
}

static inline void close23(BootContext *s) {
    if (s->window.y >= s->y1) {
        s->window.y -= 8;
        if (s->window.y <= s->y1) {
            s->window.y = s->y1;
            s->y1 = 0xF2;
        }
    }
}

s32 func_0023EC2C(void) {
    BootContext *s = D_801EFE48;
    u8 step = 25;
    s16 *f = &s->field_652;
    close23(s);
    return fadeOut23(f, step);
}

static inline s32 fade23(s16 *f, u8 step) {
    if (*f != 0) {
        *f -= step;
        if (*f > 0) {
            return 0;
        }
        *f = 0;
        return 1;
    }
    return 0;
}

static inline void open23(BootContext *s) {
    if (s->window.y != s->y1) {
        s->window.y += 8;
        if (s->window.y >= s->y1) {
            s->window.y = s->y1;
        }
    }
}

s32 func_0023ECC8(void) {
    BootContext *s = D_801EFE48;
    u8 step = 25;
    s16 *f = &s->field_652;
    open23(s);
    return fade23(f, step);
}

static void func_0023ED48(void) {
    Pic23 *s = (Pic23 *)D_801EFE48;
    s16 x = s->x;
    s16 y = s->y;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_801F0230); };
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(s->pal); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(256) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((255)) & ((0x01 << (10)) - 1)) << (14))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; } };
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(s->img); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xF3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((((((40) * (48) + 1) >> 1) - 1) < (2047)) ? ((((40) * (48) + 1) >> 1) - 1) : (2047)))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((1 << 11) + ((1) > (((40) * (1) / 8)) ? (1) : (((40) * (1) / 8))) - 1) / ((1) > (((40) * (1) / 8)) ? (1) : (((40) * (1) / 8))))) & ((0x01 << (12)) - 1)) << (0)))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((40) * 1) + 7) >> 3) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(((40) - 1) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)(((48) - 1) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 46) << 2)) > (0) ? ((s16)((x + 46) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 54) << 2)) > (0) ? ((s16)((y + 54) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 6) << 2)) > (0) ? ((s16)((x + 6) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 6) << 2)) > (0) ? ((s16)((y + 6) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(((0) - (((s16)((x + 6) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : (((((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) < (0)) ? ((((s16)((x + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((0) - ((((y + 6) << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)((y + 6) << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)((y + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0))) : (((((((s16)((y + 6) << 2) * (s16)(1 << 10)) >> 7)) < (0)) ? ((((s16)((y + 6) << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

static void func_0023F068(void)
{
    BootMessage *message;
    if (D_801EFE48->flags & 0x20)
        return;
    message = &D_801EFE48->message;
    message->ticks += 256;
    while (message->ticks > 256) {
        u8 *cursor = message->cursor;
        s16 character = *cursor;
        s16 lead = character & 0xFF;
        if (character == 0) {
            message->ticks = 256;
            D_801EFE48->flags |= 0x20;
        } else {
            u32 first = lead & 0xFFFF;
            if (first <= 0x80 || (((u32)(lead - 0xA0) < 0x40) | (first >= 0xFD))) {
                if (character == '@') {
                    message->cursor = cursor + 2;
                    switch (cursor[1]) {
                    case 'c':
                        message->length = 0;
                        break;
                    case 's':
                        message->ticks = -0x800;
                        break;
                    case 'w':
                        message->ticks = -0x2000;
                        break;
                    case 'n':
                        message->buffer[message->length++] = '\n';
                        if (++message->line < 3)
                            message->ticks += 256;
                        break;
                    }
                } else {
                    message->buffer[message->length++] = *message->cursor++;
                }
            } else {
                message->buffer[message->length++] = *message->cursor++;
                message->buffer[message->length++] = *message->cursor++;
            }
        }
        message->ticks -= 256;
    }
    message->buffer[message->length] = 0;
}

void func_0023F20C(void) {
    unsigned char *state = *(unsigned char **)0x801EFE48;

    *(unsigned short *)(state + 0x650) |= 0x10;
}

int func_0023F224(void) {
    return (*(unsigned short *)((signed char *)(*(void **)0x801EFE48) + (0x650))) & 0x20;
}

#define COMMAND(first_word, second_word) { \
    CombatDrawCommand *command = g_display_list_cursor++; \
    command->first = (first_word); \
    command->second = (second_word); \
}

#define COORD(value) ((u32)(s32)((value) * 4.0f) & 0xfff)
#define PIPE_SYNC() COMMAND(0xE7000000, 0)
#define MAX_ZERO(n) ((n) < 0 ? 0 : (n))
#define MIN_HEIGHT(n) ((n) <= 240 ? (n) : 240)

static void func_0023F238(void)
{
    BootContext *context = D_801EFE48;
    BootMessage *message = &context->message;
    if (context->flags & 0x10) {
        Window *window = &context->window;
        PIPE_SYNC();
        PIPE_SYNC();
        COMMAND(0xED000000 | COORD(MAX_ZERO(window->x + 48)) << 12 | COORD(MAX_ZERO(window->y + 8)),
                COORD(window->x + 274 == 320 ? 319 : window->x + 274) << 12 |
                COORD(MIN_HEIGHT(window->y + 53) == 240 ? 239 : MIN_HEIGHT(window->y + 53)));
        PIPE_SYNC();
        func_0004ef18();
        func_00050604();
        PIPE_SYNC();
        COMMAND(0xF9000000, 0xFFFFFF01);
        COMMAND(0xE2001E01, 1);
        COMMAND(0xE3001001, 0x8000);
        COMMAND(0xFD100000, (u32)D_801EFE50);
        COMMAND(0xE8000000, 0);
        COMMAND(0xF5000100, 0x07000000);
        COMMAND(0xE6000000, 0);
        COMMAND(0xF0000000, 0x0703C000);
        PIPE_SYNC();
        func_0004ef34(message->buffer, window->x + message->x, window->y + message->y);
        if (message->line >= 3) {
            message->y -= 14;
            message->line--;
        }
        PIPE_SYNC();
        COMMAND(0xE2001E01, 0);
        PIPE_SYNC();
        COMMAND(0xED000000, 0x004FC3BC);
        PIPE_SYNC();
    }
}

void func_0023F604(void) {
    if (D_801EFE48->flags & 0x10) {
        func_0023F068();
    }
}

static inline u8 *find_message(u8 *text, u32 size, u8 id)
{
    u32 offset = 0;
    u8 *cursor = text;

    if (offset < size) {
        int marker = '$';
        s32 key = id;
        u32 limit = size;

        do {
            if (*cursor++ == marker) {
                s32 number = (cursor[0] - '0') * 100 + (cursor[1] - '0') * 10
                           + (cursor[2] - '0');
                cursor += 3;
                offset += 3;
                if (key == number)
                    return cursor;
            }
        } while (++offset < limit);
    }
    return (u8 *)D_801F04D0;
}

void func_0023F638(u8 class_id)
{
    BootContext *context = D_801EFE48;
    BootMessage *message;
    void *resource = class_load_sprite(class_id, 0, &context->pixels);

    context->class_id = class_id;
    context->resource = resource;
    message = &D_801EFE48->message;
    message->cursor = message->start = find_message(message->source, message->size, class_id);
    message->length = 0;
    message->ticks = 256;
    message->line = 0;
    message->x = 50;
    message->y = 8;
}

void func_0023F760(void) {
    unsigned char *state = *(unsigned char **)0x801EFE48;

    *(unsigned short *)(state + 0x650) |= 4;
}

void func_0023F778(void) {
    BootContext *s = D_801EFE48;
    if (s->flags & 4) {
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = 0xDE000000;
            _g->w1 = (u32)D_801F01D0;
        }
        D_801B5CAC(((struct { u8 pad[0x36C]; s32 v; } *)s)->v, s->window.x, s->window.y);
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = 0xE7000000;
            _g->w1 = 0;
        }
        func_0023ED48();
        func_0023F238();
    }
}

static void func_0023F804(void) {
    u8 *e;
    s32 i;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_801F0250); };
    i = 0;
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0xFA000000;
        e = (u8 *)&D_801EFE48->img60C;
        _g->w1 = (*(u8 *)((u8 *)(D_801EFE48) + (0x653)));
    }
    do {
        D_801B594C((Size1F *)(*(u8 * *)((u8 *)(e) + (0))), 0, 0, (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(e) + (0)))) + (4))), 16, (*(s16 *)((u8 *)(e) + (4))), i * 16);
        i++;
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    } while (i < 8);
    D_801B594C((Size1F *)(*(u8 * *)((u8 *)(e) + (0))), 0, 0, (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(e) + (0)))) + (4))), (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(e) + (0)))) + (6))),
                  (*(s16 *)((u8 *)(e) + (4))), i * 16);
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

static void func_0023F938(s16 a, s16 b, s16 c) {
    Vtx23 *v = D_80197178;
    s32 i;
    for (i = 0; i < 16; i++) {
        bzero(D_80197178, 0x10);
        if ((u32)(i % 4) >= 2) {
            D_80197178->x = 0;
        } else {
            D_80197178->x = -a;
        }
        if (i == 0 || i == 3 || (u32)(i - 4) < 4 || (u32)(i - 13) < 2) {
            D_80197178->y = b;
        } else {
            D_80197178->y = -b;
        }
        if ((u32)i < 4 || (u32)(i - 5) < 2 || i == 8 || i == 11) {
            D_80197178->z = c;
        } else {
            D_80197178->z = -c;
        }
        if ((u32)i < 4) {
            D_80197178->nz = 0x7F;
        } else if ((u32)(i - 4) < 4) {
            D_80197178->ny = 0x7F;
        } else if ((u32)(i - 8) < 4) {
            D_80197178->ny = -0x7F;
        } else {
            D_80197178->nz = -0x7F;
        }
        D_80197178->a = 0xFF;
        D_80197178++;
    }
    {
        Gfx *_g = gTitleCardDisplayListCursor++;
        _g->w0 = 0x01010020;
        _g->w1 = (u32)v;
    }
    for (i = 0; i < 16; i += 4) {
        {
            Gfx *_g = gTitleCardDisplayListCursor++;
            _g->w0 = ((unsigned int)(((unsigned int)(6) & ((0x01 << (8)) - 1)) << (24))) | (((unsigned int)(((unsigned int)(i * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((i + 1) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((i + 2) * 2) & ((0x01 << (8)) - 1)) << (0))));
            _g->w1 = ((unsigned int)(((unsigned int)(i * 2) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((i + 2) * 2) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((i + 3) * 2) & ((0x01 << (8)) - 1)) << (0)));
        }
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    }
}

s32 func_0023FBD8(u8 *o) {
    Obj23b *ob = (Obj23b *)o;
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xE7000000); _g->words.w1 = (u32)(0); };
    func_000225d0(D_801969B0, -160.0f, 160.0f, -120.0f, 120.0f, 1.0f, 2000.0f, 1.0f);
    guMtxIdent(D_801969B0 + 0x40);
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDA380007); _g->words.w1 = (u32)((D_801969B0 += 0x40) - 0x40); };
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDA380002); _g->words.w1 = (u32)((D_801969B0 += 0x40) - 0x40); };
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDE000000); _g->words.w1 = (u32)(D_801F02B8); };
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDB0A0000); _g->words.w1 = (u32)(ob->col); };
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDB0A0004); _g->words.w1 = (u32)(ob->col); };
    guMtxF2L(ob->mf, D_801969B0);
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xDA380001); _g->words.w1 = (u32)(D_801969B0); };
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xFA000000); _g->words.w1 = (u32)((u8)D_801EFE48->field_652); };
    func_0023F938(ob->a, ob->b, ob->c);
    { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xD8380002); _g->words.w1 = (u32)(0x40); };
    D_801969B0 += 0x40;
    return 0;
}

void func_0023FDCC(BootActor *actor)
{
    BootContext *context = D_801EFE48;
    CharacterRecord *record = &context->record;
    u16 value;

    record->primary_class_id = actor->primary_class;
    record->secondary_class_id = actor->secondary_class;
    func_8016F11C(record, 8);
    actor->stats[0] = record->max_hp;
    actor->stats[1] = record->strength;
    value = record->vitality;
    actor->stats[2] = value;
    actor->stats[3] = record->intelligence;
    actor->stats[4] = record->mentality;
    actor->stats[5] = record->agility;
    actor->stats[6] = record->dexterity;

    {
        s32 index;
        s32 row_offset;
        u16 *stat;
        for (stat = actor->stats, index = 0, row_offset = 0; index < 7; index++, stat++, row_offset--) {
            StatBar *bar = &D_801EFE48->bars[index];
            bar->field_44 = 0;
            bar->field_46 = 2;
            bar->field_48 = 2;
            bar->color = D_801EFE70[index];
            bar->extent = (*stat / 150.0f) * 60.0f;
            guMtxIdentF(bar->matrix);
            value = 10;
            bar->matrix[3][0] = 105.0f;
            bar->draw = func_0023FBD8;
            bar->matrix[3][1] = 75 + 8 * row_offset;
            bar->matrix[3][2] = -value;
        }
    }
}

void func_0023FF6C(void) {
    f32 m[4][4];
    s32 i;
    Part23 *e;
    f32 (*mtx)[4];
    if (!((*(u16 *)((u8 *)(D_801EFE48) + (0x650))) & 2)) {
        return;
    }
    for (i = 0; i < 7; i++) {
        e = (Part23 *)((u8 *)D_801EFE48 + 0x378) + i;
        mtx = e->m;
        if (e->h44 < e->h50) {
            e->h44 += 2;
            if (e->h44 < e->h50) {
                goto rot;
            }
        }
        e->h44 = e->h50;
    rot:
        func_00022e90(m, 5.0f, 0.0f, 0.0f);
        guMtxCatF(m, mtx, mtx);
    }
}

static void func_00240048(void) {
    SizeEB *s = (*(SizeEB * *)((u8 *)(D_801EFE48) + (0x5C4)));
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_801F0320); };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xFA) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((*(u8 *)((u8 *)(D_801EFE48) + (0x653)))) & ((0x01 << (8)) - 1)) << (0)))); };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)((2 << 14)); };
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)((u8 *)s + (D_801BE978(0, s->w, s->h) + 8)); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; } };
    D_801B5CAC((s32)s, 0xFF, 0x2B);
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

void func_002401C8(u8 id) {
    BootContext *c = D_801EFE48;
    Caption23 *cap = (Caption23 *)&c->img5C8;
    u32 i;
    u8 *s;
    s32 w;
    s32 k;
    (*(u8 * *)((u8 *)(c) + (0x5CC))) = D_801EFE34;
    for (i = 0; i < 27; i++) {
        if (D_801EFF04[i].id == id) {
            cap->text = D_801EFF04[i].text;
        }
    }
    s = cap->text;
    w = 0;
    while (*s != 0) {
        k = (*s++ - 'A') * 2;
        w -= ((s8 *)D_801EFE8C)[k];
        w += 16 - ((s8 *)D_801EFE8D)[k];
    }
    cap->x = 0x113 - w;
    cap->y = 0x1E;
}

static inline s32 FontCell23(u8 c) {
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    if (c >= 'a' && c <= 'z') {
        return c - 'A';
    }
    return 58;
}

static void func_0024027C(void) {
    BootContext *c = D_801EFE48;
    Caption23 *cap = (Caption23 *)&c->img5C8;
    u8 *s;
    s32 x;
    s32 y;
    s32 ch;
    s16 idx;
    s32 k;
    s32 row;
    s32 ss;
    s32 tt;
    s32 *ps = &ss;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (14) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)((2 << 14)); };
    { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((1) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(c->img5C8); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE8) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)((256 + (((0) & 0xf) * 16))) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF0) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = ((unsigned int)(((unsigned int)((7)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((15)) & ((0x01 << (10)) - 1)) << (14))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; } };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xFA) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((*(u8 *)((u8 *)(c) + (0x653)))) & ((0x01 << (8)) - 1)) << (0)))); };
    s = cap->text;
    x = cap->x;
    y = cap->y;
    while (*s != 0) {
        ch = *s++;
        k = (ch - 'A') * 2;
        idx = FontCell23(ch);
        *ps = (s16)(idx % 16) * 16;
        row = idx / 16;
        *(&tt) = row * 16;
        x -= ((s8 *)D_801EFE8C)[k];
        if (k != 60) {
            { { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xFD) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((256) >> 1)) - 1) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = (unsigned int)(cap->font + 0x20); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(1) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((((ss + 16) - (ss) + 1) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE6) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((ss) << (2 - 1)) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((tt) << 2) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(7) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((ss + 16) << (2 - 1)) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((tt + 16) << 2) & ((0x01 << (12)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF5) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(2) & ((0x01 << (3)) - 1)) << (21))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (19))) | ((unsigned int)(((unsigned int)((((((ss + 16) - (ss) + 1) >> 1) + 7) >> 3)) & ((0x01 << (9)) - 1)) << (9))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (9)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (20))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (18))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (10))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (2)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (4))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (4)) - 1)) << (0))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xF2) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((ss) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((tt) << 2) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)(0) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((ss + 16) << 2) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((tt + 16) << 2) & ((0x01 << (12)) - 1)) << (0))); } };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + 16) << 2)) > (0) ? ((s16)((x + 16) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + 16) << 2)) > (0) ? ((s16)((y + 16) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)(((ss << 5) - (((s16)(x << 2) < 0) ? (((s16)(1024) < 0) ? ((((((s16)(x << 2) * (s16)(1024)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1024)) >> 7)) : (0))) : (((((((s16)(x << 2) * (s16)(1024)) >> 7)) < (0)) ? ((((s16)(x << 2) * (s16)(1024)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((tt << 5) - (((y << 2) < 0) ? (((s16)(1024) < 0) ? ((((((s16)(y << 2) * (s16)(1024)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1024)) >> 7)) : (0))) : (((((((s16)(y << 2) * (s16)(1024)) >> 7)) < (0)) ? ((((s16)(y << 2) * (s16)(1024)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)((((unsigned int)(((unsigned int)((1024)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1024)) & ((0x01 << (16)) - 1)) << (0))))); }; };
            { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
        }
        x += 16 - ((s8 *)D_801EFE8D)[k];
        { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    }
}

void func_00240720(u8 *u) {
    u8 *e = (u8 *)D_801EFE48 + 0x5D4;
    s32 *xy = (s32 *)((u8 *)D_801EFE48 + 0x5DC);
    Spr23 s;
    s = *(Spr23 *)(((u8 **)u)[0] + 0x44);
    s.w0 = (*(s32 *)((u8 *)(u) + (0x50)));
    s.owner = ((u8 **)u)[0];
    D_801AD9D4(&s, 0);
    D_801ADD88(&s, (*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), D_801C8B68(u), D_801C8BA4(u));
    (*(s32 *)((u8 *)(e) + (4))) = D_801C49A0((*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), s.hA, D_801C8B68(u),
                                     D_801C8BA4(u), D_801C8FB8(u), xy);
    (*(u8 * *)((u8 *)(e) + (0))) = u;
    (*(s16 *)((u8 *)(e) + (0x18))) = 0xF0 - (*(s32 *)((u8 *)(e) + (0x10)));
    (*(s16 *)((u8 *)(e) + (0x1A))) = (*(s32 *)((u8 *)(e) + (0xC))) + 0x87;
    if (D_801C8C90(u) != 0) {
        e = (u8 *)D_801EFE48 + 0x5F0;
        xy = (s32 *)((u8 *)D_801EFE48 + 0x5F8);
        s = *(Spr23 *)(((u8 **)u)[1] + 0x44);
        s.w0 = (*(s32 *)((u8 *)(u) + (0x50)));
        s.owner = ((u8 **)u)[1];
        D_801AD9D4(&s, 0);
        D_801ADD88(&s, (*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), D_801C8B68(u), D_801C8BA4(u));
        (*(s32 *)((u8 *)(e) + (4))) = D_801C49A0((*(s32 *)((u8 *)(u) + (0x48))), (*(s32 *)((u8 *)(u) + (0x4C))), s.hA, D_801C8B68(u),
                                         D_801C8BA4(u), D_801C8FB8(u), xy);
        (*(u8 * *)((u8 *)(e) + (0))) = u;
        (*(s16 *)((u8 *)(e) + (0x18))) = 0xE4 - (*(s32 *)((u8 *)(e) + (0x10)));
        (*(s16 *)((u8 *)(e) + (0x1A))) = (*(s32 *)((u8 *)(e) + (0xC))) + 0x8A;
    }
}

void func_00240964(BattleImageRecord *img, s16 x, s16 y) {
    s32 stride = D_801BE9A8(2, img->w);
    BattleImageRecord *mask = (BattleImageRecord *)((u8 *)img + (stride * img->h + 8));
    s32 band = 0x800 / stride;
    s32 row;
    s32 n;
    for (row = 0; row < img->h; row += band) {
        n = band;
        if (img->h - row < band) {
            n = img->h - row;
        }
        D_801BA0DC(mask->data, 0x100, 0, 4, 1, D_801BEA0C(1, mask->w), mask->h, 0, row,
                      D_801BEA0C(1, mask->w) - 1, row + n - 1, 0, 0, 0, 0, 0, 0, 0);
        D_801BA0DC(img->data, 0, 1, 0, 2, D_801BEA0C(2, img->w), img->h, 0, row,
                      D_801BEA0C(2, img->w) - 1, row + n - 1, 0, 0, 0, 0, 0, 0, 0);
        { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xE7000000); _g->words.w1 = (u32)(0); };
        { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + img->w) << 2)) > (0) ? ((s16)((x + img->w) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + row + n) << 2)) > (0) ? ((s16)((y + row + n) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->words.w1 = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + row) << 2)) > (0) ? ((s16)((y + row) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xE1 << 24); _g->words.w1 = (u32)(((unsigned int)(((unsigned int)(((D_801BEA0C(img->siz, img->w) - 1) << 5) - (((s16)(x << 2) < 0) ? (((s16)(-1024) < 0) ? ((((s16)(x << 2) * (s16)(-1024)) >> 7) > (0) ? (((s16)(x << 2) * (s16)(-1024)) >> 7) : (0)) : (((((s16)(x << 2) * (s16)(-1024)) >> 7) < (0)) ? (((s16)(x << 2) * (s16)(-1024)) >> 7) : (0))) : 0)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((row << 5) - ((((y + row) << 2) < 0) ? (((s16)(1024) < 0) ? ((((s16)((y + row) << 2) * (s16)(1024)) >> 7) > (0) ? (((s16)((y + row) << 2) * (s16)(1024)) >> 7) : (0)) : (((((s16)((y + row) << 2) * (s16)(1024)) >> 7) < (0)) ? (((s16)((y + row) << 2) * (s16)(1024)) >> 7) : (0))) : 0)) & ((0x01 << (16)) - 1)) << (0)))); }; { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xF1 << 24); _g->words.w1 = (u32)(((unsigned int)(((unsigned int)((-1024)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1024)) & ((0x01 << (16)) - 1)) << (0)))); }; };
        { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xE7000000); _g->words.w1 = (u32)(0); };
        { GfxU23 *_g = (GfxU23 *)(gTitleCardDisplayListCursor++); _g->words.w0 = (0xE7000000); _g->words.w1 = (u32)(0); };
    }
}

static void func_00240D20(void) {
    BootContext *c = D_801EFE48;
    u8 **target;
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xDE) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = (unsigned int)(D_801F0380); };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xFA) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(0) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((*(u8 *)((u8 *)(c) + (0x653)))) & ((0x01 << (8)) - 1)) << (0)))); };
    target = &(*(u8 * *)((u8 *)(c) + (0x5D4)));
    if (battle_actor_secondary_class_is_one((*(u8 * *)((u8 *)(c) + (0x5D4))))) {
        func_00240964((*(BattleImageRecord **)((u8 *)(c) + (0x5D8))), (*(s16 *)((u8 *)(c) + (0x5EC))) - 10, (*(s16 *)((u8 *)(c) + (0x5EE))) - 5);
        func_00240964((*(BattleImageRecord **)((u8 *)(c) + (0x5D8))), (*(s16 *)((u8 *)(c) + (0x5EC))) + 10, (*(s16 *)((u8 *)(c) + (0x5EE))));
        func_00240964((*(BattleImageRecord **)((u8 *)(c) + (0x5D8))), (*(s16 *)((u8 *)(c) + (0x5EC))) - 3, (*(s16 *)((u8 *)(c) + (0x5EE))) + 5);
    } else {
        func_00240964((*(BattleImageRecord **)((u8 *)(c) + (0x5D8))), (*(s16 *)((u8 *)(c) + (0x5EC))), (*(s16 *)((u8 *)(c) + (0x5EE))));
    }
    if (D_801C8C90(*target)) {
        func_00240964((*(BattleImageRecord **)((u8 *)(D_801EFE48) + (0x5F4))), (*(s16 *)((u8 *)(D_801EFE48) + (0x608))),
                                 (*(s16 *)((u8 *)(D_801EFE48) + (0x60A))));
    }
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = (((unsigned int)(((unsigned int)(0xE3) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)(32 - (20) - (2)) & ((0x01 << (8)) - 1)) << (8))) | ((unsigned int)(((unsigned int)((2) - 1) & ((0x01 << (8)) - 1)) << (0)))); _g->w1 = (unsigned int)(0); };
    { Gfx *_g = (Gfx *)(gTitleCardDisplayListCursor++); _g->w0 = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->w1 = 0; };
}

void func_00240EB0(void) {
    unsigned char *state = *(unsigned char **)0x801EFE48;

    *(unsigned short *)(state + 0x650) |= 2;
}

void func_00240EC8(void) {
    s32 i;
    u8 *o;
    if (D_801EFE48->flags & 2) {
        func_0023F804();
        for (i = 0; i < 7; i++) {
            o = (u8 *)D_801EFE48 + 0x378 + i * 0x54;
            (*(void (**)(u8 *))o)(o);
        }
        func_00240048();
        func_0024027C();
        func_00240D20();
    }
}

s32 func_00240F50(void) {
    BootContext *c = D_801EFE48;
    s32 r;
    c->fade -= 8;
    if ((s16)c->fade > 0) {
        r = 0;
        D_801CEAAB = c->fade;
    } else {
        r = 1;
        D_801CEAAB = 0;
        c->fade = 0;
    }
    return r;
}

s32 func_00240F98(void) {
    BootContext *c = D_801EFE48;
    c->fade += 8;
    if (c->fade >= 0xFF) {
        D_801CEAAB = 0xFF;
        c->fade = 0xFF;
        return 1;
    }
    D_801CEAAB = c->fade;
    return 0;
}

void func_00240FF0(void) {
    BootContext *s = D_801EFE48;
    s32 i;
    if ((*(void * *)((u8 *)(s) + (0x244))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x244))));
        (*(void * *)((u8 *)(s) + (0x244))) = ((void *)0);
        (*(s32 *)((u8 *)(s) + (0x248))) = 0;
    }
    D_801EFE48->flags &= 3;
    for (i = 0; i < 2; i++) {
        u8 *e = (u8 *)D_801EFE48 + 0x5D4 + i * 0x1C;
        if ((*(void * *)((u8 *)(e) + (4))) != ((void *)0)) {
            func_000016C4((*(void * *)((u8 *)(e) + (4))));
            (*(void * *)((u8 *)(e) + (4))) = ((void *)0);
        }
    }
    D_801EFE48->flags &= ~2;
}

static inline void init_template(ResourceArchiveTemplate *out)
{
    *out = D_801F0490;
}

static inline void load_first(s32 handle)
{
    BootContext *context = D_801EFE48;
    context->asset_1A0 = func_0023D090(handle);
}

static inline void load_text(s32 handle)
{
    BootContext *context;
    ResourceArchiveTemplate arc, req;
    init_template(&arc);
    init_template(&req);
    context = D_801EFE48;
    arc.input.size = resource_read_header_size(handle);
    arc.input.buffer = resource_alloc(arc.input.size);
    resource_dma_read(arc.input.buffer, handle);
    boot_resource_archive_load_many(&arc.input, &req.request, 1);
    resource_free(arc.input.buffer);
    context->message.size = req.request.size;
    context->message.source = req.request.buffer;
}

static inline void load_image(s32 handle)
{
    BootContext *context = D_801EFE48;
    context->img60C = func_0023D090(handle);
    context->field_610 = 200;
    context->field_612 = 0;
}

void func_002410A0(void)
{
    D_801EFE48 = resource_alloc(sizeof(BootContext));
    bzero(D_801EFE48, sizeof(BootContext));
    load_first(0x36BC52);
    func_0023E494();
    load_text(0x36A070);
    func_0023E9E0(&D_801EFE48->window.image);
    load_image(0x36AB9C);
    {
        BootContext *first = D_801EFE48;
        void *asset = func_0023D090(0x36AA92);
        BootContext *second = D_801EFE48;
        first->img5C4 = asset;
        second->img5C8 = func_0023D090(0x1DD375A);
    }
    D_801EFE48->saved_654 = *D_801976DA;
    *D_801976DA = 24;
    D_801EFE48->saved_655 = *D_800E9C12;
    *D_800E9C12 = 1;
    D_801CEAAC = D_801CEAAD = D_801CEAAE = 0;
    D_801EFE48->fade = 255;
    D_801EFE48->field_23C = 0;
    D_801EFE48->flags |= 1;
    func_00050604();
}

void func_0024128C(void) {
    u8 *s;
    void **pp;
    s32 i;
    s32 off;
    (*(u8 *)((u8 *)(&D_800E9C0A) + (8))) = D_801EFE48->saved_655;
    *D_801976DA = D_801EFE48->saved_654;
    for (i = 0, off = 0x1AC; i < 6; off += 0x18) {
        pp = (void **)((u8 *)D_801EFE48 + off);
        i++;
        if (*pp != ((void *)0)) {
            func_000016C4(*pp);
            *pp = ((void *)0);
        }
    }
    s = (u8 *)D_801EFE48;
    if ((*(void * *)((u8 *)(s) + (0x1A0))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x1A0))));
        (*(void * *)((u8 *)(s) + (0x1A0))) = ((void *)0);
        s = (u8 *)D_801EFE48;
    }
    if ((*(void * *)((u8 *)(s) + (0x150))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x150))));
        (*(void * *)((u8 *)(s) + (0x150))) = ((void *)0);
    }
    s = (u8 *)D_801EFE48;
    if ((*(void * *)((u8 *)(s) + (0xE8))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0xE8))));
        (*(s32 *)((u8 *)(s) + (0xE8))) = 0;
    }
    func_000016C4(D_801EFE4C);
    s = (u8 *)D_801EFE48;
    {
        void *p = (*(void * *)((u8 *)(s) + (0x36C)));
        D_801EFE4C = ((void *)0);
        if (p != ((void *)0)) {
            func_000016C4(p);
            (*(s32 *)((u8 *)(s) + (0x36C))) = 0;
        }
    }
    s = (u8 *)D_801EFE48;
    if ((*(void * *)((u8 *)(s) + (0x34C))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x34C))));
        (*(void * *)((u8 *)(s) + (0x34C))) = ((void *)0);
        s = (u8 *)D_801EFE48;
    }
    if ((*(void * *)((u8 *)(s) + (0x244))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x244))));
        (*(void * *)((u8 *)(s) + (0x244))) = ((void *)0);
        (*(s32 *)((u8 *)(s) + (0x248))) = 0;
    }
    s = (u8 *)D_801EFE48;
    if ((*(void * *)((u8 *)(s) + (0x60C))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x60C))));
        (*(void * *)((u8 *)(s) + (0x60C))) = ((void *)0);
        s = (u8 *)D_801EFE48;
    }
    if ((*(void * *)((u8 *)(s) + (0x5C4))) != ((void *)0)) {
        func_000016C4((*(void * *)((u8 *)(s) + (0x5C4))));
        (*(void * *)((u8 *)(s) + (0x5C4))) = ((void *)0);
    }
    s = (u8 *)D_801EFE48;
    {
        void *p = (*(void * *)((u8 *)(s) + (0x5C8)));
        i = 0;
        if (p != ((void *)0)) {
            func_000016C4(p);
            (*(s32 *)((u8 *)(s) + (0x5C8))) = 0;
        }
    }
    for (off = 0x5D4; i < 2; off += 0x1C) {
        pp = (void **)((u8 *)D_801EFE48 + off + 4);
        i++;
        if (*pp != ((void *)0)) {
            func_000016C4(*pp);
            *pp = ((void *)0);
        }
    }
    D_8017A714();
    func_000016C4(D_801EFE48);
    D_801EFE48 = ((void *)0);
}

void func_00241494(u8 *dst, s32 dx, s32 dy, u8 *src, Rect23 r) {
    u8 *sImg = src + 8;
    u8 *sPal = sImg + D_801BE978(src[3], (*(u16 *)((u8 *)(src) + (4))), (*(u16 *)((u8 *)(src) + (6))));
    u8 *dImg = dst + 8;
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
