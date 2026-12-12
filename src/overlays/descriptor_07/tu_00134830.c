#include "common/bcopy.h"
#include "game/combat_draw_commands.h"
#include "game/dialog134.h"
#include "game/panel_constructor.h"
#include "game/scenario_loader_draw.h"

s32 D_801F0B40;
struct { s32 y; } D_801F0B48;

extern u16 *D_801F0CA0;
extern u16 *D_800C4BDC;
static s32 D_801ED4A4[] = {
    0x1C, 0, 1,
    0x1D, 2, 3,
    0x1E, 2, 3,
    0x23, 2, 3,
    0x2F, 2, 3,
    0x35, 2, 3,
    0x55, 2, 3,
    0x56, 2, 3,
    0x65, 2, 3,
    0x73, 2, 3,
    0x7C, 2, 3,
    0x7D, 2, 3,
    0x80, 2, 3,
};

extern signed char *D_801ED494[];
extern u8 D_8019EE40[];
extern u16 *D_800C4C4C;
extern signed char *D_801ED584;
extern signed char *D_801ED588;
extern s32 D_801ED598;
extern s32 D_801ED59C;
extern u8 D_801ED5A0;
extern u8 D_801ED5A4;
extern u8 *D_801ED290[];

void D_8017C384(Panel *w);
void D_8020CDA0(s32 se);
void bzero(void *p, s32 n);
void D_80179034(void *s, s32 x, s32 y);
void D_8017C4B4(int a);
s32 D_8017B550(u8 c);
void D_80201384(s32 a, s32 b, s32 c, s32 d);
void D_8020D780(s32 x, s32 y);
void D_8020DAA8(s32 x, s32 y);
void D_801818A0(s32 x, s32 y);
u8 D_801793E4(u8 c, s32 a);
extern u8 func_0004f2e4(u8, s32);

static void func_001354FC(Dialog134 *dialog, s32 *rectangles);
static s32 func_00135670(s32 a);

s32 func_00134830(s32 id, void *a, void *b, void *c, s32 d, s32 x2) {
    if (D_801ED540.id == -1) {
        D_801ED540.d = d;
        D_801ED540.id = id;
        D_801ED540.a = a;
        D_801ED540.b = b;
        D_801ED540.c = c;
        D_801F0B40 = 0;
        D_801ED540.x2 = x2;
        func_0013511C(&D_801ED540);
        D_801ED540.win = D_8017BFB0(4, 0, func_00134CD4, D_801ED540.x,
                                                  D_801ED540.y, D_801ED540.w,
                                                  D_801ED540.h, D_801ED540.x2,
                                                  D_801ED540.y2, D_801ED540.w2,
                                                  D_801ED540.h2);
        return 2;
    }
    if (D_801ED540.win->field26 == 0) {
        if ((*D_800C4BDC & D_801F0CA0[0]) || (*D_800C4BDC & D_801F0CA0[1])) {
            D_8020CDA0(6);
            D_8017C384(D_801ED540.win);
            D_801ED540.id = -1;
            return (*D_800C4BDC & D_801F0CA0[0]) ? 1 : 3;
        }
    }
    return 2;
}

s32 func_001349BC(s32 id, void *a, void *b, void *c, s32 sel, s32 d, s32 x2) {
    s32 r[8];
    if (D_801ED540.id == -1) {
        s32 k;
        D_801ED540.d = d;
        D_801ED540.id = id;
        D_801ED540.a = a;
        D_801ED540.b = b;
        D_801ED540.c = c;
        k = func_00135670(id);
        D_801ED540.opt0 = D_801ED494[D_801ED4A4[k + 1]];
        D_801ED540.opt1 = D_801ED494[D_801ED4A4[k + 2]];
        D_801F0B40 = 0;
        D_801ED540.sel = sel != 0;
        D_801ED540.x2 = x2;
        func_0013511C(&D_801ED540);
        func_001354FC(&D_801ED540, r);
        D_801ED540.win = D_8017BFB0(4, 0, func_00134CD4, D_801ED540.x,
                                                  D_801ED540.y, D_801ED540.w,
                                                  D_801ED540.h, D_801ED540.x2,
                                                  D_801ED540.y2, D_801ED540.w2,
                                                  D_801ED540.h2);
        D_801ED540.win2 = D_8017BFB0(4, 0, func_00134FA8, r[0], r[1], r[2], r[3], r[4],
                                                   r[5], r[6], r[7]);
        return 2;
    }
    if (D_801ED540.win->field26 == 0 && D_801ED540.win2->field26 == 0) {
        if ((*D_800C4BDC & D_801F0CA0[0]) || (*D_800C4BDC & D_801F0CA0[1])) {
            D_8017C384(D_801ED540.win);
            D_8017C384(D_801ED540.win2);
            D_801ED540.id = -1;
            if (*D_800C4BDC & D_801F0CA0[0]) {
                s32 se;
                if (D_801ED540.sel == 0) {
                    D_8019EE40[0] = 0;
                    se = 6;
                } else {
                    D_8019EE40[0] = 1;
                    se = 1;
                }
                D_8020CDA0(se);
                return 1;
            }
            D_8020CDA0(1);
            return 3;
        } else {
            u16 pad = *D_800C4C4C;
            if (pad & 0x800) {
                if (D_801ED540.sel != 0) {
                    D_801ED540.sel = 0;
                    D_8020CDA0(2);
                }
            } else if (pad & 0x400) {
                if (D_801ED540.sel != 1) {
                    D_801ED540.sel = 1;
                    D_8020CDA0(2);
                }
            }
        }
    }
    return 2;
}

void func_00134CD4(Panel *panel, s32 index) {
    Dialog134 *dialog = &D_801ED540;

    if (PANEL_ALPHA(panel, index) != 0) {
        s32 x = panel->field2C;
        s32 y = panel->field30;
        s32 line;
        s32 length;
        s32 text_y;
        u8 *cursor;
        u8 *start;
        signed char *dst;
        signed char buffer[0x100];
        g_display_list_cursor->first = 0xE7000000;
        g_display_list_cursor->second = 0;
        g_display_list_cursor++;
        line = 0;
        D_8017C4B4(PANEL_ALPHA(panel, index));
        cursor = dialog->text;
        text_y = y + 4;
        for (start = cursor; line < dialog->lines; line++) {
            bzero(buffer, 0x100);
            dst = buffer;
            length = 0;
            while (1) {
                if (D_8017B550(*cursor)) {
                    s32 c = cursor[1] | (cursor[0] << 8);
                    if (c == 0x8197) {
                        bcopy(start, dst, length);
                        cursor += 2;
                        break;
                    }
                    if (c == 0x8194) {
                        bcopy(start, dst, length);
                        start += length + 2;
                        dst += length;
                        bcopy(dialog->a, dst, dialog->lenA);
                        dst += dialog->lenA;
                        length = 0;
                        cursor++;
                    } else if (c == 0x8190) {
                        bcopy(start, dst, length);
                        start += length + 2;
                        dst += length;
                        bcopy(dialog->b, dst, dialog->lenB);
                        dst += dialog->lenB;
                        length = 0;
                        cursor++;
                    } else if (c == 0x8193) {
                        bcopy(start, dst, length);
                        start += length + 2;
                        dst += length;
                        bcopy(dialog->c, dst, dialog->lenC);
                        dst += dialog->lenC;
                        length = 0;
                        cursor++;
                    } else {
                        length += 2;
                        cursor++;
                    }
                } else if (*cursor == 0) {
                    bcopy(start, dst, length);
                    break;
                } else {
                    length++;
                }
                cursor++;
            }
            D_80179034(buffer, dialog->x2 + 4, text_y);
            text_y += 15;
            start = cursor;
        }
        if (dialog->d != 0) {
            D_80201384(PANEL_RECT(panel, 0), PANEL_RECT(panel, 1) - 12,
                       PANEL_RECT(panel, 2), PANEL_RECT(panel, 3));
            g_display_list_cursor->first = 0xE3001001;
            g_display_list_cursor->second = 0x8000;
            g_display_list_cursor++;
            if (dialog->d == 1) {
                D_8020D780(x + 6, y - 10);
            } else if (dialog->d == 2) {
                D_8020DAA8(x + 6, y - 10);
            }
        }
    }
}

void func_00134FA8(Panel *panel, s32 index) {
    if (PANEL_ALPHA(panel, index) != 0) {
        s32 x = panel->field2C;
        s32 y = panel->field30;
        s32 text_x, text_y;
        signed char buffer[0x100];
        g_display_list_cursor->first = 0xE7000000;
        g_display_list_cursor->second = 0;
        g_display_list_cursor++;
        text_y = y + 1;
        D_8017C4B4(PANEL_ALPHA(panel, index));
        bzero(buffer, 0x100);
        bcopy(D_801ED584, buffer, D_801ED598);
        text_x = x + 0x17;
        D_80179034(buffer, text_x, text_y);
        bzero(buffer, 0x100);
        text_y = y + 0x10;
        bcopy(D_801ED588, buffer, D_801ED59C);
        D_80179034(buffer, text_x, text_y);
        D_801818A0(x + (D_801ED5A4 & 0xF) - 1, text_y + (D_801ED5A0 - 1) * 15 + 2);
        if (D_801ED5A4 & 0xF0) {
            D_801ED5A4++;
            if ((D_801ED5A4 & 0xF) >= 5) {
                D_801ED5A4 &= 0xF;
            }
        } else {
            D_801ED5A4--;
            if (!(D_801ED5A4 & 0xF)) {
                D_801ED5A4 |= 0xF0;
            }
        }
    }
}

static inline s32 TextLen134(u8 *s, s32 *w) {
    s32 n = 0;
    while (*s != 0) {
        s32 c = D_801793E4(*s, 0);
        if (c == 0xB) {
            s++;
            n += 2;
        } else {
            n++;
        }
        s++;
        *w += c;
    }
    return n;
}

void func_0013511C(Dialog134 *d) {
    s32 w0;
    s32 w1;
    s32 w2;
    s32 top;
    u8 *t;
    s32 alt;
    s32 max;
    s32 cur;
    s32 lines;
    s32 x;
    s32 y;
    s32 h;
    s32 right;
    s32 bottom;
    w2 = 0;
    w1 = 0;
    w0 = 0;
    top = d->x2;
    if (d->a != 0) {
        d->lenA = TextLen134((u8 *)d->a, &w0);
    }
    if (d->b != 0) {
        d->lenB = TextLen134((u8 *)d->b, &w1);
    }
    if (d->c != 0) {
        d->lenC = TextLen134((u8 *)d->c, &w2);
    }
    t = D_801ED290[d->id];
    alt = 0;
    max = 0;
    cur = 0;
    lines = 1;
    while (*t != 0) {
        if (D_8017B550(*t)) {
            u16 c = t[1] | (t[0] << 8);
            if (c == 0x8197) {
                lines++;
                if (max < cur) {
                    max = cur;
                }
                cur = 0;
            } else if (c == 0x8194) {
                cur += w0;
            } else if (c == 0x8190) {
                cur += w1;
            } else if (c == 0x8193) {
                cur += w2;
            } else {
                cur += 0xB;
            }
            t++;
        } else if (*t == 0xE) {
            alt = 1;
        } else if (*t == 0xF) {
            alt = 0;
        } else {
            cur += D_801793E4(*t, alt);
        }
        t++;
    }
    if (max < cur) {
        max = cur;
    }
    d->unk04 = max;
    d->lines = lines;
    d->text = D_801ED290[d->id];
    x = (320 - max) / 2;
    h = lines * 15;
    y = (240 - h) / 2;
    right = 320 - x;
    bottom = 0xEE - y;
    if (D_801F0B40 == 0) {
        d->y2 = y + 0x21;
        d->x2 = x - 4;
        d->w2 = right + 4;
        d->h2 = bottom + 0x25;
        d->x = 0x9C;
        d->w = 0xA4;
        d->y = d->y2;
        d->h = d->y + 4;
    } else {
        d->x2 = x - 4;
        d->w2 = right + 4;
        d->y2 = D_801F0B48.y;
        d->h2 = d->y2 + h + 2;
        d->x = (d->x2 + d->w2) / 2 - 4;
        d->w = (d->x2 + d->w2) / 2 + 4;
        d->y = d->y2;
        d->h = d->y2 + 4;
    }
    d->h2 += 3;
    if (top != -1) {
        s32 old = d->y2;
        d->y2 = top;
        d->h2 = top + (d->h2 - old);
        d->y = d->y2;
        d->h = d->y + 4;
    }
}

static inline s32 measure_option(u8 *text, s32 *width)
{
    s32 length = 0;
    while (*text) {
        s32 glyph_width = func_0004f2e4(*text, 0);
        if (glyph_width == 11) {
            ++text;
            length += 2;
        } else {
            ++length;
        }
        ++text;
        *width += glyph_width;
    }
    return length;
}

static inline s32 option_left(s32 right, s32 width, s32 second_width)
{
    if (width < second_width) width = second_width;
    return right - width - 16;
}

static void func_001354FC(Dialog134 *dialog, s32 *rectangles)
{
    /* Retail accumulates into both stack words without clearing them. */
    s32 first_width, second_width;
    s32 left, right, bottom, center;
    dialog->len0 = measure_option((u8 *)dialog->opt0, &first_width);
    dialog->len1 = measure_option((u8 *)dialog->opt1, &second_width);
    right = dialog->w2;
    left = option_left(right - 22, first_width, second_width);
    bottom = dialog->h2;
    center = (left + right) / 2;
    *rectangles++ = center - 2;
    *rectangles++ = bottom + 1;
    *rectangles++ = center + 2;
    *rectangles++ = bottom + 3;
    *rectangles++ = left;
    *rectangles++ = bottom + 1;
    *rectangles++ = right;
    *rectangles = bottom + 37;
}

static s32 func_00135670(s32 a) {
    s32 *p = D_801ED4A4;
    s32 i = 0;
    while (*p != a) {
        p += 3;
        i += 3;
    }
    return i;
}
