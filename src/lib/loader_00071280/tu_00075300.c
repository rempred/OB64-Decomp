#include "common/bcopy.h"
#include "common/ob64_runtime_strings.h"
#include "common/types.h"
#include "game/cold_boot_071280.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"

typedef struct {
    u16 w;
    u16 h;
    s16 s;
    s16 t;
} Icon151;

typedef struct {
    u8 pad[0x10];
    u8 *vertices;
} VertexBuffer;

typedef struct {
    u8 pad[0x28];
    s32 alpha;
    s8 step;
} Fade712;

typedef struct {
    s16 mode;
    u8 pad[0x22];
    u8 *texture;
} TextureState;

typedef struct {
    s8 *names[12];
} MonthNames;

typedef struct {
    u16 x[3];
} DateColumnPositions;

typedef struct {
    s16 x[7];
} GlyphColumnPositions;

typedef struct {
    u8 v[29];
} Cycle712;

typedef struct {
    u16 *text;
    s32 last_row;
} TextPage;

typedef struct {
    s16 phase;
    u8 timer, flags, frame, pad05[0x1F];
    u8 *texture;
    u8 pad28[0x48];
    u8 page, pad71[3], tab, pad75[7];
    s32 first_row, saved_row, saved_column, alpha;
    s8 step;
    u8 pad8D[3];
    s32 row, visible_rows, last_row, column, last_column;
} NameMenu;

typedef struct {
    const char *labels[15];
} LabelTable;

typedef struct {
    u32 size;
    u8 pad4[4];
    u16 marker;
    u8 extension[4], name[16], pad1E[2];
} NoteRecord;

typedef struct {
    u8 prefix00[0x24];
    s32 first_row;
    u8 pad28[8];
    s32 visible_rows, row_count, last_column, mode, column, selected_note, slot, field4C,
        selected_row;
    NoteRecord records[16];
    u8 pad254[0x450 - 0x254];
    s32 row_slots[4];
    u8 pad460[0x18];
    s32 free_bytes;
} Directory;

typedef struct {
    s16 x[4];
} HeaderPositions;

typedef struct {
    u8 pad[0x34];
    s32 w34;
} Win712;

typedef struct {
    signed char *a;
    signed char *b;
} Help2_712;

typedef struct {
    signed char *s[4];
} Help712;

static u8 D_801A1930[64] = {
    0xFF, 0x60, 0xFF, 0x88, 0x00, 0x00, 0x00, 0x00,
    0x6F, 0xC0, 0x53, 0xC0, 0x00, 0x00, 0x00, 0x3F,
    0xFF, 0x60, 0x00, 0x78, 0x00, 0x00, 0x00, 0x00,
    0x6F, 0xC0, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0x00, 0xA0, 0x00, 0x78, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF,
    0x00, 0xA0, 0xFF, 0x88, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x53, 0xC0, 0x00, 0x00, 0x00, 0x3F,
};

static Icon151 D_801A1970[] = {
    { 8, 8, 0, 0 },
    { 8, 8, 8, 0 },
    { 6, 12, 0, 0 },
    { 6, 12, 7, 0 },
    { 18, 12, 14, 0 },
    { 14, 12, 50, 0 },
    { 18, 12, 32, 0 },
    { 22, 12, 64, 0 },
    { 22, 8, 0, 0 },
    { 22, 8, 22, 0 },
    { 45, 8, 0, 0 },
};

extern u8 *D_801951AC;
extern u8 *D_8019780C;
extern VertexBuffer *g_active_frame_buffers;
extern u16 D_800E79E0;
extern u8 D_801A2524[];
extern const MonthNames D_801A24E8;
extern const DateColumnPositions D_801A2518;
extern const char D_801A2520[];
extern u8 D_801939D1;
extern u16 D_800E79B0[];
extern const GlyphColumnPositions D_801A2528;
extern Cycle712 D_801A2468;
extern TextPage D_801A2C50[];
extern const LabelTable D_801A25B0;
extern const char D_801A25EC[];
extern char D_801A2630[];
extern const HeaderPositions D_801A2644;
extern char *D_801A1A2C[];
extern char *D_801A1A20[];
extern char D_801A25F8[];
extern char D_801A2600[];
extern char D_801A2608[];
extern char D_801A2650[];
extern const char D_801A264C[];
extern char D_801A265C[];
extern char D_801A2680[];
extern char D_801A2694[];
extern char D_801A26A4[];
extern const char D_801A26A0[];
extern char D_801A26A8[];
extern char D_801A26B8[];
extern char D_801A26C0[];
extern char D_801A26C4[];
extern char D_801A26CC[];
extern char D_801A26D0[];
extern const char D_801A28B4[];
extern u8 D_801A28C8[];
extern u8 D_801A28CC[];
extern u8 D_801A28D4[];
extern u8 D_801A28E4[];
extern u8 D_801A28F8[];
extern u8 D_801A2910[];
extern signed char D_801A291C[];
extern signed char D_801A2934[];
extern Help2_712 D_801A1A3C[];
extern Help712 D_801A1ACC[];
extern const char D_801A2C24[];
extern const char D_801A2C34[];
extern char D_801A2C44[];
extern char *cold_071280_labels_801a1a0c[];

void D_8017C4B4(int);
void D_80179034(void *, int, int);
int func_000238B0(char *, const char *, ...);
u8 func_0004f2e4(u8, s32);
void func_000523b4(int);
void func_0004ef34(void *, s32, s32);
void func_00057404(s32, s32, s32);
void func_000577a0(s32, s32);
void decode_glyph_to_ascii(const u8 *glyphs, u8 *output, u32 length);
void D_80181504(s32, s32, s32);
s32 func_000745c0(s32, void *, void *);
void D_801818A0(s32, s32 b);
s32 strlen(const s8 *);

static void func_0007819c(s32 x, s32 y, u8 cycle);
static void func_0007828c(u8 *s, u8 *tmp);
static void func_00078344(u8 *src, u8 *dst, s32 n);

#define NAME_MENU ((NameMenu *)D_801951AC)
#define NAME_MENU_FLAGS (*(u32 *)D_801951AC)
#define DIRECTORY_MENU ((Directory *)D_8019780C)
#define DIRECTORY_MENU_FLAGS (*(u32 *)D_8019780C)

static void func_00075300(s32 x, s32 y, s32 k) {
    Icon151 *e = &D_801A1970[(u16)k];
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE4) & ((0x01 << (8)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)((x + e->w) << 2)) > (0) ? ((s16)((x + e->w) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)((y + e->h) << 2)) > (0) ? ((s16)((y + e->h) << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); _g->second = ((unsigned int)(((unsigned int)((0)) & ((0x01 << (3)) - 1)) << (24))) | ((unsigned int)(((unsigned int)((((s16)(x << 2)) > (0) ? ((s16)(x << 2)) : (0))) & ((0x01 << (12)) - 1)) << (12))) | ((unsigned int)(((unsigned int)((((s16)(y << 2)) > (0) ? ((s16)(y << 2)) : (0))) & ((0x01 << (12)) - 1)) << (0))); { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xE1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)(((e->s << 5) - (((s16)(x << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(x << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)(((e->t << 5) - (((y << 2) < 0) ? (((s16)(1 << 10) < 0) ? ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) > (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0))) : ((((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) < (0) ? ((((s16)(y << 2) * (s16)(1 << 10)) >> 7)) : (0)))) : 0))) & ((0x01 << (16)) - 1)) << (0))))); }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)((0xF1)) & ((0x01 << (8)) - 1)) << (24))); _g->second = (unsigned int)((((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (16))) | ((unsigned int)(((unsigned int)((1 << 10)) & ((0x01 << (16)) - 1)) << (0))))); }; };
    { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; };
}

void func_000754a0(s32 source)
{
    u32 texture;
    if (source == 0) {
        texture = *(u32 *)(D_801951AC + 0x24);
    } else {
        texture = *(u32 *)(D_8019780C + 0x1C);
    }

    COMBAT_DRAW_PAIR(0xDA380007, (u32)g_panel_list + 0x80000008);
    COMBAT_DRAW_PAIR(0xDA380005, (u32)g_panel_list + 0x80000048);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)g_panel_list + 0x80000088);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3000A01, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xD9000000, 0);
    COMBAT_DRAW_PAIR(0xD9FFFFFF, 0x200404);
    COMBAT_DRAW_PAIR(0xE200001C, 0x0F0A4000);
    COMBAT_DRAW_PAIR(0xFC121824, 0xFF33FFFF);
    COMBAT_DRAW_PAIR(0xE3000C00, 0x80000);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD100000, texture + 0x80);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, texture + 0x4A0);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07018060);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF200);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400800, 0x18060);
    COMBAT_DRAW_PAIR(0xF2000000, 0xFC0FC);
    bcopy(D_801A1930, g_active_frame_buffers->vertices + D_800E79E0 * 16, 64);
    COMBAT_DRAW_PAIR(0x01004008, (u32)(g_active_frame_buffers->vertices + D_800E79E0 * 16));
    COMBAT_DRAW_PAIR(0x06000204, 0x406);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    D_800E79E0 += 4;
    COMBAT_DRAW_PAIR(0xE3000C00, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF279);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_00075998(struct Panel *panel, int slot) {
    { Fade712 *f = (Fade712 *)(D_801951AC + 0x60); if (f->step != 0) { f->alpha += f->step; if (f->alpha >= 0xFF) { f->alpha = 0xFF; } else if (f->alpha <= 0) { f->alpha = 0; f->step = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE3000A01; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xFCFFFFFF; _g->second = 0xFFFDF6FB; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE200001C; _g->second = 0x5041C8; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xFA000000; _g->second = ((u8 *)(D_801951AC + 0x60))[0x2B]; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE45003C0; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE1000000; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xF1000000; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; } };
}

void func_00075b50(struct Panel *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
    s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
    D_8017C4B4(e[0xC]);
    func_00076b64(x + 0xC, y + 0xC);
}

void func_00075b9c(Panel *panel, s32 slot)
{
    char text[16];
    MonthNames months = D_801A24E8;
    DateColumnPositions columns = D_801A2518;
    s32 x = panel->field2C;
    s32 y = panel->field30;

    D_8017C4B4(((s16 *)((u32)panel + (u32)slot * 2))[12]);
    strcpy_0002c950((unsigned char *)text, (const unsigned char *)months.names[D_801951AC[0xAA] - 1]);
    D_80179034(text, x + columns.x[0], y + 4);
    func_000238B0(text, D_801A2520, (u8)(D_801951AC[0xAB] / 10U));
    D_80179034(text, x + columns.x[1], y + 4);
    func_000238B0(text, D_801A2520, (u8)(D_801951AC[0xAB] % 10U));
    D_80179034(text, x + columns.x[2], y + 4);
    D_80179034(D_801A2524, x + columns.x[D_801951AC[0x75]], y + 6);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x00008000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((TextureState *)D_801951AC)->texture + 0x60);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)((TextureState *)D_801951AC)->texture + 0x3E0);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0705F2AB);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400600, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x000BC01C);
    func_00075300(x + 8, y - 7, 10);
}

void func_00075f78(Panel *panel, s32 slot)
{
    s32 x = panel->field2C;
    s32 y, text_width, column;
    u8 *cursor;

    if (D_801939D1 == 0) {
        x -= 6;
    }
    column = 0;
    y = panel->field30;
    D_8017C4B4(((s16 *)((u32)panel + (u32)slot * 2))[12]);
    D_80179034(D_801951AC + 0x5C, x + 16, y + 4);
    cursor = D_801951AC + 0x5C;
    text_width = 0;
    for (; column < D_801951AC[0x75]; column++) {
        s32 width = func_0004f2e4(*cursor, 0);
        if (width == 11) {
            cursor += 2;
        } else {
            cursor++;
        }
        text_width += width;
    }
    D_80179034(D_801A2524, (x + 16) + text_width, y + 8);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x00008000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((TextureState *)D_801951AC)->texture + 0x40);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)((TextureState *)D_801951AC)->texture + 0x3A0);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x0701F800);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400200, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x0003C01C);
    if (((TextureState *)D_801951AC)->mode == 2) {
        func_00075300(panel->field2C + 8, panel->field38 + (((D_800E79B0[0] >> 1) & 1) - 3), 0);
        func_00075300(panel->field34 - 16, (panel->field38 - 3) + (D_800E79B0[0] & 1), 1);
    }
}

static inline void draw_animated_cursor(s32 x, s32 y, u8 active)
{
    Cycle712 frames = D_801A2468;
    s32 frame_offset = 0;
    if (active) {
        frame_offset = frames.v[NAME_MENU->frame++];
        if (frame_offset == 99) {
            NAME_MENU->frame = 0;
            frame_offset = 0;
        }
    }
    func_000577a0(x + frame_offset, y);
}

void func_000762d8(Panel *panel, s32 slot)
{
    u16 glyphs[11][2];
    GlyphColumnPositions columns = D_801A2528;
    s32 row, column;
    s32 x, y;
    u8 page;
    s16 value;
    for (row = 10; row >= 0; row--) {
        glyphs[row][1] = 0;
    }
    value = ((s16 *)((u32)panel + (u32)slot * sizeof(s16)))[12];
    if (value == 0) {
        return;
    }
    x = panel->field2C;
    y = panel->field30;
    func_000523b4(value);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)NAME_MENU->texture);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x7000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)NAME_MENU->texture + 0xA0);
    COMBAT_DRAW_PAIR(0xF5500000, 0x7000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x711F156);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400C00, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x17C02C);
    func_00075300(x + 36, y + 8, 2);
    func_00075300(x + 70, y + 8, 3);
    func_00075300(x + 104, y + 10, 4);
    func_00075300(x + 138, y + 10, 5);
    func_00075300(x + 172, y + 10, 6);
    func_00075300(x + 206, y + 10, 7);
    if (NAME_MENU->tab == 2) {
        page = 6;
    } else {
        page = NAME_MENU->page;
    }
    for (row = 0; row < NAME_MENU->visible_rows; row++) {
        s32 index = NAME_MENU->first_row + row;
        if (index <= NAME_MENU->last_row) {
            s32 row_y;
            u16 *cells = D_801A2C50[page].text + index * 10;
            for (column = 0, row_y = row * 20 + 38; column < 10; column++) {
                glyphs[column][0] = *cells++;
                glyphs[column][1] = 0;
                func_0004ef34(glyphs[column], x + column * 23 + 20, y + row_y);
            }
        }
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_00057404(x - 3, y + 24, panel->field34 + 2);
    if (NAME_MENU->tab == 2 && NAME_MENU->phase == 2) {
        COMBAT_DRAW_PAIR(0xFD100000, (u32)NAME_MENU->texture + 0x20);
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x7000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x703C000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFD500000, (u32)NAME_MENU->texture + 0x2E0);
        COMBAT_DRAW_PAIR(0xF5500000, 0x7000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x705F2AB);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5400600, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0xBC01C);
        func_00075300(x + 24, y - 7, 8);
        func_00075300(panel->field34 - 46, y - 7, 9);
    }
    if (NAME_MENU->row >= 0) {
        draw_animated_cursor(NAME_MENU->column * 23 + x, (NAME_MENU->row - NAME_MENU->first_row) * 20 + y + 38,
                             (NAME_MENU_FLAGS & 0xFFFF0001) == 0x20001);
    } else {
        draw_animated_cursor(
            x + *(const s16 *)((const u8 *)&columns + (u32)NAME_MENU->column * sizeof(s16)) - 4, y + 10,
            (NAME_MENU_FLAGS & 0xFFFF00FF) == 0x20001);
    }
    if (NAME_MENU->last_row >= 5) {
        s32 right = panel->field34 - 4;
        s32 top = panel->field30 + 30;
        s32 bottom = panel->field38 - 12;
        func_000535d0(panel, NAME_MENU->first_row, NAME_MENU->visible_rows, NAME_MENU->last_row, right, top,
                      bottom);
    }
}

void func_00076b64(s32 x, s32 y)
{
    LabelTable table = D_801A25B0;
    char text[0x38];

    func_000238B0(text, D_801A25EC, table.labels[D_801951AC[0xAE] - 1], D_801951AC[0xAF]);
    D_80179034(text, x, y);
}

void func_00076c2c(Panel *panel, s32 slot)
{
    s16 *entry = (s16 *)((u32)slot * 2 + (u32)panel);
    s16 value = entry[12];

    if (value != 0) {
        s32 x = panel->field2C;
        s32 y = panel->field30;

        D_8017C4B4(value);
        D_80179034(D_801A2630, x + 8, y);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

void func_00076cdc(Panel *panel, s32 slot)
{
    char *label;
    char number[32];
    HeaderPositions positions = D_801A2644;
    u8 name[128];
    u8 extension[24];
    char text[256];
    s32 row_offset_y, row_y;
    s32 x, y, row, note_index, label_style, mode;
    s16 value = ((s16 *)((u32)panel + (u32)slot * 2))[12];
    if (value == 0) {
        return;
    }
    x = panel->field2C;
    y = panel->field30;
    func_000523b4(value);
    for (row = 0; row < 4; row++) {
        switch (DIRECTORY_MENU->mode) {
        case 0:
        case 100:
        case 107:
        case 108:
        case 115:
        case 117:
        case 118:
            func_000238B0(text, D_801A264C, D_801A1A2C[row]);
            break;
        case 1:
            func_000238B0(text, D_801A2650, DIRECTORY_MENU->column == row ? D_801A25F8 : D_801A2608,
                          D_801A1A2C[row]);
            break;
        default:
            func_000238B0(text, D_801A2650, DIRECTORY_MENU->column == row ? D_801A2600 : D_801A2608,
                          D_801A1A2C[row]);
        }
        func_0004ef34(text, x + positions.x[row] + 16, y + 4);
    }
    mode = DIRECTORY_MENU->mode;
    if (mode >= 3 && (mode <= 7 || DIRECTORY_MENU->mode == 101)) {
        func_0004ef34(D_801A265C, x + 64, y + 19);
    } else {
        func_0004ef34(D_801A2680, x + 64, y + 19);
        func_0004ef34(D_801A2694, x + 192, y + 19);
    }
    for (row = 0; row < DIRECTORY_MENU->visible_rows; row++) {
        row_offset_y = row * 13 + 40;
        note_index = DIRECTORY_MENU->first_row + row;
        label_style = -1;
        switch (DIRECTORY_MENU->mode) {
        case 2:
            label_style = 0;
            /* Fall through. */
        case 3:
            if (label_style == -1) {
                label_style = DIRECTORY_MENU->selected_row == row ? 2 : 0;
            }
            /* Fall through. */
        case 4:
        case 5:
        case 6:
        case 7:
        case 101:
            if (label_style == -1) {
                label_style = DIRECTORY_MENU->selected_row == row ? 1 : 0;
            }
            func_000238B0(number, D_801A26A0, D_801A1A20[label_style]);
            func_0004ef34(number, x + 30, y + row_offset_y);
            number[0] = (row + 1) % 10 + '0';
            number[1] = 0;
            if (row == 0) {
                func_0004ef34(number, x + 30, y + 40);
            } else {
                func_0004ef34(number, x + 28, y + row_offset_y);
            }
            row_y = y + row_offset_y;
            func_0004ef34(D_801A26A4, x + 36, row_y);
            if (DIRECTORY_MENU->row_slots[row] != -1) {
                func_000238B0(text, D_801A26A8, row + 1);
                label = text;
            } else {
                label = D_801A26B8;
            }
            func_0004ef34(label, x + 44, row_y);
            func_000238B0(number, D_801A26A0, D_801A1A20[0]);
            func_0004ef34(number, x + 30, y + row_offset_y);
            continue;
        case 0:
        case 1:
        case 100:
        case 102:
        case 104:
        case 106:
        case 107:
        case 108:
        case 115:
        case 117:
        case 118:
            label_style = 0;
            /* Fall through. */
        case 8:
        case 13:
            if (label_style == -1) {
                label_style = DIRECTORY_MENU->selected_note == note_index ? 2 : 0;
            }
            /* Fall through. */
        default:
            if (label_style == -1) {
                label_style = DIRECTORY_MENU->selected_note == note_index ? 1 : 0;
            }
            func_000238B0(number, D_801A26A0, D_801A1A20[label_style]);
            func_0004ef34(number, x + 30, (y + 40) + row * 13);
            if (note_index < DIRECTORY_MENU->row_count) {
                s32 digit;
                NoteRecord *record;
                if ((note_index + 1) / 10 != 0) {
                    func_0004ef34(D_801A26C0, x + 22, (y + 40) + row * 13);
                }
                digit = (note_index + 1) % 10;
                number[0] = digit + '0';
                number[1] = 0;
                if (digit == 1) {
                    func_0004ef34(number, x + 30, y + row_offset_y);
                } else {
                    func_0004ef34(number, x + 28, y + row_offset_y);
                }
                func_0004ef34(D_801A26A4, x + 36, (y + 40) + row * 13);

                if (DIRECTORY_MENU->records[note_index].marker != 0) {
                    record = &DIRECTORY_MENU->records[note_index];
                    func_00078344(record->name, (u8 *)text, 16);
                    decode_glyph_to_ascii((u8 *)text, name, 16);
                    name[16] = 0;
                    func_0007828c(name, (u8 *)text);
                    func_00078344(DIRECTORY_MENU->records[note_index].extension, (u8 *)text, 4);
                    decode_glyph_to_ascii((u8 *)text, extension, 4);
                    extension[4] = 0;
                    func_0007828c(extension, (u8 *)text);
                    func_000238B0(text, D_801A26C4, name, extension);
                    func_0004ef34(text, x + 44, (y + 40) + row * 13);
                    func_000238B0(text, D_801A26CC,
                                  (u32)(DIRECTORY_MENU->records[note_index].size + 255) >> 8);
                    func_0004ef34(text, x + 200, (y + 40) + row * 13);
                }
            }
        }
        func_000238B0(number, D_801A26A0, D_801A1A20[0]);
        func_0004ef34(number, x + 30, y + row_offset_y);
    }
    func_0004ef34(D_801A26D0, x + 36, y + 98);
    func_000238B0(number, D_801A26CC, DIRECTORY_MENU->free_bytes / 256);
    func_0004ef34(number, x + 200, y + 98);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_00057404(x - 3, y + 16, panel->field34 + 2);
    func_00057404(x - 3, y + 30, panel->field34 + 2);
    func_00057404(x - 3, y + 92, panel->field34 + 2);
    switch (DIRECTORY_MENU->mode) {
    case 1:
        func_0007819c(x + positions.x[DIRECTORY_MENU->column] - 4, y + 4,
                      (DIRECTORY_MENU_FLAGS & 0xFFFF00FF) == 0x20001);
        break;
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 101:
        func_0007819c(x, DIRECTORY_MENU->selected_row * 13 + y + 42, (DIRECTORY_MENU_FLAGS & 0xFFFF0001) == 0x20001);
        break;
    case 8:
    case 13:
        func_0007819c(x, (DIRECTORY_MENU->selected_note - DIRECTORY_MENU->first_row) * 13 + y + 42,
                      (DIRECTORY_MENU_FLAGS & 0xFFFF0001) == 0x20001);
    }
    if (DIRECTORY_MENU->mode < 3)
        goto draw_scrollbar;
    if (DIRECTORY_MENU->mode < 8)
        return;
    if (DIRECTORY_MENU->mode == 101)
        return;
draw_scrollbar:
    if (DIRECTORY_MENU->row_count >= 5) {
        s32 right;
        s32 top;
        s32 bottom;
        Panel *window;
        u8 first;
        u8 last;
        u8 visible;
        right = panel->field34 - 4;
        top = panel->field30 + 32;
        bottom = panel->field38 - 24;
        window = panel;
        first = DIRECTORY_MENU->first_row;
        last = DIRECTORY_MENU->row_count - 1;
        visible = DIRECTORY_MENU->visible_rows;
        func_000535d0(window, first, visible, last, right, top, bottom);
    }
}

void func_000775b8(struct Panel *panel, int slot) {
    { Fade712 *f = (Fade712 *)(D_8019780C); if (f->step != 0) { f->alpha += f->step; if (f->alpha >= 0xFF) { f->alpha = 0xFF; } else if (f->alpha <= 0) { f->alpha = 0; f->step = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE3000A01; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xFCFFFFFF; _g->second = 0xFFFDF6FB; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE200001C; _g->second = 0x5041C8; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xFA000000; _g->second = ((u8 *)(D_8019780C))[0x2B]; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE45003C0; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xE1000000; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = 0xF1000000; _g->second = 0; } { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; { CombatDrawCommand *_g = g_display_list_cursor++; _g->first = ((unsigned int)(((unsigned int)(0xE7) & ((0x01 << (8)) - 1)) << (24))); _g->second = 0; }; } };
}

void func_00077770(Panel *panel, s32 index)
{
    char text[32];
    s16 value = ((s16 *)((u32)panel + (u32)index * 2))[12];

    if (value != 0) {
        s32 x = panel->field2C;
        s32 y = panel->field30;
        s32 slot = -1;
        s32 mode;
        D_8017C4B4(value);
        mode = *(s32 *)(D_8019780C + 0x3C);
        switch (mode) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 101: {
            s32 selected = *(s32 *)(D_8019780C + 0x450 + 4 * *(s32 *)(D_8019780C + 0x50));
            if (selected != -1) {
                slot = selected;
            }
            break;
        }
        default:
            slot = *(s32 *)(D_8019780C + 0x44);
        }
        if (slot != -1) {
            func_000238B0(text, D_801A28B4, slot + 1);
            D_80179034(text, x + 20, y + 2);
            if (func_000745c0(slot, D_801A28C8, D_801A28CC)) {
                func_00078038(D_8019780C + (slot * 26 + 0x298), x + 20, y + 19, 0);
            } else {
                D_80179034(D_801A28D4, x + 12, y + 24);
                D_80179034(D_801A28E4, x + 12, y + 40);
            }
        } else {
            D_80179034(D_801A28F8, x + 12, y + 2);
            D_80179034(D_801A2910, x + 12, y + 24);
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        D_80181504(x - 3, y + 12, panel->field34 + 2);
    }
}

void func_00077974(struct Panel *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        s32 slot;
        s32 t;
        D_8017C4B4(e[0xC]);
        D_80179034(D_801A291C, x + 8, y + 2);
        slot = 0;
        switch ((*(s32 *)((u8 *)(D_8019780C) + (0x3C)))) {
            case 0:
            case 1:
            case 100:
            case 102:
            case 104:
            case 106:
            case 107:
            case 108:
            case 115:
                break;
            case 2:
            case 9:
                if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 0) {
                    slot = 2;
                }
                break;
            default:
                if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 0) {
                    slot = 1;
                }
                break;
        }
        func_00078038(D_8019780C + 0x264, x + 4, y + 0x13, slot);
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xE7000000;
            _g->second = 0;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xED000000;
            _g->second = 0x4FC3BC;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xE7000000;
            _g->second = 0;
        }
        D_80181504(x - 3, y + 0xC, ((Win712 *)o)->w34 + 2);
        t = (*(s32 *)((u8 *)(D_8019780C) + (0x3C)));
        if (t == 2) {
            goto cursor;
        }
        if (t == 9) {
        cursor:
            if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 0) {
                func_0007819c(x - 12, y + 6, ((*(u32 *)((u8 *)(D_8019780C) + (0))) & 0xFFFF0001) == 0x20001);
            }
        }
    }
}

void func_00077b70(struct Panel *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        s32 slot;
        s32 t;
        D_8017C4B4(e[0xC]);
        D_80179034(D_801A2934, x + 8, y + 2);
        slot = 0;
        switch ((*(s32 *)((u8 *)(D_8019780C) + (0x3C)))) {
            case 0:
            case 1:
            case 100:
            case 102:
            case 104:
            case 106:
            case 107:
            case 108:
            case 115:
                break;
            case 2:
            case 9:
                if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 1) {
                    slot = 2;
                }
                break;
            default:
                if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 1) {
                    slot = 1;
                }
                break;
        }
        func_00078038(D_8019780C + 0x27E, x + 4, y + 0x13, slot);
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xE7000000;
            _g->second = 0;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xED000000;
            _g->second = 0x4FC3BC;
        }
        {
            CombatDrawCommand *_g = g_display_list_cursor++;
            _g->first = 0xE7000000;
            _g->second = 0;
        }
        D_80181504(x - 3, y + 0xC, ((Win712 *)o)->w34 + 2);
        t = (*(s32 *)((u8 *)(D_8019780C) + (0x3C)));
        if (t == 2) {
            goto cursor;
        }
        if (t == 9) {
        cursor:
            if ((*(s32 *)((u8 *)(D_8019780C) + (0x48))) == 1) {
                func_0007819c(x - 12, y + 6, ((*(u32 *)((u8 *)(D_8019780C) + (0))) & 0xFFFF0001) == 0x20001);
            }
        }
    }
}

void func_00077d78(struct Panel *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        s32 m;
        D_8017C4B4(e[0xC]);
        switch ((*(s32 *)((u8 *)(D_8019780C) + (0x3C)))) {
            case 5:
                m = 9;
                break;
            case 6:
                m = 12;
                break;
            case 11:
                m = 10;
                break;
            case 12:
                m = 13;
                break;
            case 14:
                m = 11;
                break;
            case 15:
                m = 14;
                break;
            case 0x75:
                m = 16;
                break;
            case 0x76:
                m = 17;
                break;
            default:
                m = (*(s32 *)((u8 *)(D_8019780C) + (0x3C))) - 100;
                break;
        }
        if (D_801A1A3C[m].b == ((void *)0)) {
            D_80179034(D_801A1A3C[m].a, x + 8, y + 8);
        } else {
            D_80179034(D_801A1A3C[m].a, x + 8, y + 1);
            D_80179034(D_801A1A3C[m].b, x + 8, y + 0x10);
        }
    }
}

void func_00077ef0(struct Panel *o, s32 k) {
    s16 *e = (s16 *)(k * 2 + (s32)o);
    if (e[0xC] != 0) {
        s32 x = (*(s32 *)((u8 *)(o) + (0x2C)));
        s32 y = (*(s32 *)((u8 *)(o) + (0x30)));
        s32 m;
        s32 t;
        s32 big = 100;
        D_8017C4B4(e[0xC]);
        t = (*(s32 *)((u8 *)(D_8019780C) + (0x3C)));
        m = 0;
        if (t != big) {
            m = t == 0x74;
        }
        D_80179034(D_801A1ACC[m].s[0], x + 4, y + 1);
        D_80179034(D_801A1ACC[m].s[1], x + 8, y + 0x10);
        D_80179034(D_801A1ACC[m].s[2], x + 8, y + 0x1F);
        if (D_801A1ACC[m].s[3] != ((void *)0)) {
            D_80179034(D_801A1ACC[m].s[3], x + 8, y + 0x2E);
        }
        t = (*(s32 *)((u8 *)(D_8019780C) + (0x3C)));
        if (t == big) {
            goto draw;
        }
        if (t == 0x74) {
        draw:
            {
                s32 row = (*(s32 *)((u8 *)(D_8019780C) + (0x4C))) * 15 + 0x12;
                func_0007819c(x + 4, y + row, ((*(u32 *)((u8 *)(D_8019780C) + (0))) & 0xFFFF0001) == 0x20001);
            }
        }
    }
}

void func_00078038(u8 *record, s32 x, s32 y, s32 slot)
{
    char text[64];
    s32 label = record[0] + (record[2] == 0x35);

    func_000238B0(text, D_801A26A0, D_801A1A20[slot]);
    D_80179034(text, x, y);
    if (record[0] != 0xFF) {
        func_000238B0(text, D_801A264C, record + 8);
        D_80179034(text, x, y);
        y += 16;
        func_000238B0(text, D_801A2C24, cold_071280_labels_801a1a0c[label], record[1]);
        D_80179034(text, x, y);
        y += 16;
        func_000238B0(text, D_801A2C34, *(u16 *)(record + 4), record[6], record[7]);
        D_80179034(text, x, y);
        y += 16;
    } else {
        D_80179034(D_801A2C44, x, y);
    }
    func_000238B0(text, D_801A26A0, D_801A1A20[0]);
    D_80179034(text, x, y);
}

static void func_0007819c(s32 x, s32 y, u8 cycle) {
    Cycle712 t = D_801A2468;
    s32 k = 0;
    if (cycle) {
        k = t.v[D_8019780C[4]];
        D_8019780C[4]++;
        if (k == 99) {
            D_8019780C[4] = 0;
            k = 0;
        }
    }
    D_801818A0(x + k, y);
}

static void func_0007828c(u8 *s, u8 *tmp) {
    s32 n;
    s32 i;
    s32 len;
    func_0002C950((unsigned char *)tmp, (const unsigned char *)s);
    n = strlen((signed char *)s);
    len = 0;
    for (i = 0; i < n; i++) {
        if (tmp[i] == '@') {
            s[len] = '{';
            s[len + 1] = 'T';
            s[len + 2] = '0';
            s[len + 3] = '9';
            s[len + 4] = '}';
            len += 5;
        } else {
            s[len] = tmp[i];
            len++;
        }
    }
    s[len] = '\0';
}

static void func_00078344(u8 *src, u8 *dst, s32 n) {
    u8 buf[1];
    s32 i;
    s32 len = 0;
    for (i = 0; i < n; i++) {
        u8 c = src[i];
        if (c == 0 || (u8)(c - 0xF) < 0x33) {
            dst[len] = c;
        } else {
            dst[len] = 0xF;
        }
        len++;
    }
    dst[len] = 0;
}
