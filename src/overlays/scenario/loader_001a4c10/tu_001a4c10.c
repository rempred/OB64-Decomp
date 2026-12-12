#include "game/scenario_loader_1a4c10.h"
#include "game/panel_constructor.h"
#include "game/cold_boot_loader_options.h"
#include "game/scenario_item_views.h"
#include "game/cutscene_panels.h"
#include "game/icon_coordinate.h"
#include "game/map_unit.h"

extern LoaderOption D_80219420[13];
extern ScenarioCursor D_80219634;
extern u8 D_80219550;
extern u8 D_80214A66;
extern u8 D_80214A67;
extern u8 D_80219600;
extern u16 D_80219554[];
extern u16 D_800E8100;
extern u16 D_800C4B28;
extern u16 *D_801F0CA0;
extern u16 *D_800C4BDC;
extern s8 *D_800C47F0;
u8 *D_80219640;
extern s16 D_80219636;
extern s16 D_80219638;
extern s16 D_8021963A;
extern s32 D_80214F4C;
static void *D_80219500[] = {
    (void *)0x80219390, (void *)0x80219394, (void *)0x80219398, (void *)0x802193A0,
    (void *)0x802193A8, (void *)0x802193B0, (void *)0x802193B8, (void *)0x802193C0,
    (void *)0x802193C8, (void *)0x802193D0, (void *)0x802193D8, (void *)0x802193E0,
    (void *)0x802193E8, (void *)0x802193EC, (void *)0x802193F0, (void *)0x802193F4,
    (void *)0x802193F8, (void *)0x80219400, (void *)0x80219410, (void *)0x802195A0,
};
extern u8 D_801936A7;

void *resource_load_decompressed(u32 key);
void *resource_free(void *memory);
void func_0015DF10(u32 value);
void func_8020DDD0(ScenarioCursor *cursor);
void func_00052284(Panel *panel);
void func_001524F4(s32 x0, s32 y0, s32 x1, s32 y1);
void func_001520E0(void *palette, void *image, u16 width, u16 height, u16 mode);
void func_000523b4(s32 alpha);
void func_0004ef34(void *text, s32 x, s32 y);
void func_00057b2c(s32 left, s32 y, s32 right, s32 selected, s32 count);
void func_000577a0(s32 x, s32 y);
void *func_000016C4(void *ptr);
void D_8017C584(Panel *, s32);
struct Panel *D_8017F36C(unsigned short id);
struct Panel * D_8017F334(unsigned short);
void D_801807F4(Panel *w, u32 a);

static void func_001A5658(void);
static void func_001A578C(void);
static void func_001A58BC(s32 a);

void func_001A4C10(void)
{
    LoaderOption *row;
    u8 position, previous;
    s32 row_index;
    u16 action;

    s8 stick_x, stick_y;
    switch (D_80219550) {
    case 1: {
        s32 visible_row, skipped;
        D_80219640 = resource_load_decompressed(0x01DD2486);
        D_80219634.field04 = 6;
        D_80219634.field06 = 12;
        position = D_80214A66 & 0x7F;
        if ((u8)func_001A5968()) {
            D_80219420[5].enabled = 1;
            D_80219634.field06++;
            if (!(D_80214A66 & 0x80)) {
                skipped = 0;
                for (row_index = 0; row_index <= position; row_index++)
                    skipped += !D_80219420[row_index].enabled;
                position += skipped;
            }
        } else {
            D_80219420[5].enabled = 0;
            if (D_80214A66 & 0x80) {
                skipped = 0;
                for (row_index = 0; row_index <= position; row_index++)
                    skipped -= !D_80219420[row_index].enabled;
                position += skipped;
            }
        }
        if (!position || position > D_80219634.field06) {
            D_80219634.field02 = 0;
            D_80219634.field00 = 0;
        } else {
            D_80219634.field00 = position;
            D_80219634.field02 = D_80214A67;
        }
        skipped = 0;
        for (visible_row = 0; visible_row <= D_80219634.field00; visible_row++)
            skipped += !D_80219420[visible_row].enabled;
        func_001A58BC((D_80219634.field00 + skipped) | 0x5C000);
        func_00051eb0(0x400, 0, func_001A5388, 160, 44, 160, 48, 40, 44, 282, 150);
        func_001A5658();
        D_80219550 = 2;
        break;
    }
    case 2: {
        s32 cursor_position;
        s32 last_row;
        s32 row_number;
        LoaderOption *table;
        s32 option_index, last_cursor;
        s32 skipped;
        cursor_position = D_80219634.field00;
        skipped = 0;
        row_number = 0;
        if (cursor_position >= 0) {
            last_row = cursor_position;
            table = D_80219420;
            do {
                skipped += !table[row_number].enabled;
            } while (++row_number <= last_row);
        }
        option_index = D_80219634.field00 + skipped;
        last_cursor = D_80219634.field00;
        row = &D_80219420[option_index];
        action = 0;
        previous = row->saved;
        if (*D_800C4BDC & D_801F0CA0[0])
            action = 2;
        else if (*D_800C4BDC & D_801F0CA0[1]) {
            func_0015DF10(1);
            action = 3;
        } else
            func_8020DDD0(&D_80219634);
        switch (action) {
        case 2:
            if (D_80219634.field00 == D_80219634.field06) {
                func_0015DF10(27);
                func_001A578C();
            } else if (row->saved + 1 > row->last)
                row->saved = row->first;
            else
                row->saved++;
            break;
        case 3:
            func_00052284(panel_find_by_id(0x400));
            func_00052284(panel_find_by_id(5));
            D_80219550 = 3;
            D_80219600 = 0;
            break;
        default:
            if (last_cursor != D_80219634.field00) {
                cursor_position = D_80219634.field00;
                skipped = 0;
                row_number = 0;
                if (cursor_position >= 0) {
                    last_row = cursor_position;
                    table = D_80219420;
                    do {
                        skipped += !table[row_number].enabled;
                    } while (++row_number <= last_row);
                }
                option_index = D_80219634.field00 + skipped;
                row = &D_80219420[option_index];
                previous = row->saved;
                /* KMC barrier: preserves register allocation and key scheduling for func_001A58BC. */
                do {
                    row_index = option_index++;
                } while (0);
                option_index--;
                func_001A58BC(row_index | 0x5C000);
            }
            if (D_80219634.field00 != D_80219634.field06) {
                stick_x = D_800C47F0[2];
                stick_y = D_800C47F0[3];
                stick_x = stick_x < 0 ? -stick_x : stick_x;
                stick_y = stick_y < 0 ? -stick_y : stick_y;
                if (!(row->flags & 0x80)) {
                    if (stick_x > stick_y || (D_800E8100 & 0x300)) {
                        if (D_800C4B28 & 0x200) {
                            if (row->first >= row->saved)
                                row->saved = row->last;
                            else
                                row->saved--;
                        } else if (D_800C4B28 & 0x100) {
                            if (row->saved >= row->last)
                                row->saved = row->first;
                            else
                                row->saved++;
                        }
                    }
                } else if (stick_x > stick_y || (D_800E8100 & 0x300)) {
                    if (D_800C4B28 & 0x200) {
                        if (row->first < row->saved)
                            row->saved--;
                    } else if (D_800C4B28 & 0x100) {
                        if (row->saved < row->last)
                            row->saved++;
                    }
                }
            }
        }
        if (row->saved != previous) {
            if (row->flags & 0x80)
                func_0015DF10(27);
            else
                func_0015DF10(0);
            switch (option_index) {
            case 0:
                D_800E9C0A.h2 = D_80219554[row->saved];
                break;
            case 1:
                D_800E9C0A.h0 = (4 - row->saved) * 128 + 256;
                break;
            case 2:
                D_800E9C0A.b6 = row->saved;
                break;
            case 3:
                D_800E9C0A.b4 = row->saved;
                break;
            case 4:
                D_800E9C0A.b9 = row->saved;
                break;
            case 5:
                D_800E9C0A.bA = row->saved;
                break;
            case 6:
                D_800E9C0A.bB = row->saved;
                break;
            case 7:
                D_800E9C0A.bC = row->saved;
                break;
            case 8:
                D_800E9C0A.b5 = row->saved;
                break;
            case 9:
                D_800E9C0A.b8 = row->saved;
                break;
            case 10:
                D_800E9C0A.bD = row->saved;
                break;
            case 11:
                D_800E9C0A.bE = row->saved;
                break;
            case 12:
                D_800E9C0A.b7 = row->saved;
                D_800EA8CC(D_800E9C0A.b7 == 0);
                break;
            }
        }
        break;
    }
    case 3:
        if (D_80219600 >= 9) {
            D_80219550 = 0;
            D_80214A66 = D_80219634.field00;
            D_80214A67 = D_80219634.field02;
            if ((u8)func_001A5968())
                D_80214A66 |= 0x80;
            resource_free(D_80219640);
        } else
            D_80219600++;
    }
}

void func_001A5388(Panel *panel, s32 index)
{
    s32 i, row_index, x, y, text_x, offset;
    s16 alpha = *(s16 *)((u8 *)panel + 0x18 + index * 2);
    if (!alpha)
        return;
    x = panel->field2C;
    y = panel->field30;
    func_000523b4(alpha);
    row_index = 0;
    for (i = 0; i <= D_80219636; i++) {
        LoaderOption *rows = D_80219420;
        row_index += !rows[i].enabled;
    }
    {
        s32 skipped = row_index;
        row_index = D_80219636 + skipped;
    }
    for (i = 0; i < D_80219638; i++, row_index++) {
        LoaderOption *row = &D_80219420[row_index];
        s32 row_y;
        offset = i * 16 + 6;
        while (!row->enabled) {
            row_index++;
            row = &D_80219420[row_index];
        }
        row_y = y + offset;
        func_0004ef34(row->text, x + 18, row_y);
        if (row->flags & 0x80) {
            func_00057b2c(x + 152, row_y, x + 190, row->saved - row->first, row->last - row->first + 1);
            text_x = x + 194;
        } else
            text_x = x + 152;
        func_0004ef34(D_80219500[(row->flags & 0x7F) + row->saved - row->first], text_x, y + offset);
    }
    {
        s32 *rect = (s32 *)((u8 *)panel + 0x7C);
        s32 phase;
        func_001524F4(rect[0] - 4, rect[1] - 4, rect[2] + 8, rect[3]);
        D_80214F4C++;
        D_80214F4C %= 8;
        if (D_80214F4C < 4)
            phase = D_80214F4C;
        else
            phase = 7 - D_80214F4C;
        {
            s32 cursor_x = phase - 4;
            s32 cursor_y = (D_80219634.field00 - D_80219636) * 16 + 8;
            func_000577a0(x + cursor_x, y + cursor_y);
        }
    }
    func_001520E0(D_80219640 + 0x80, D_80219640 + 0x340, 48, 16, 0);
    func_00151F40(x + 88, y - 3, 0x5B);
    if (D_80219638 <= D_8021963A)
        func_000535d0(panel, D_80219636, D_80219638, D_8021963A, panel->field34 - 3, panel->field30 + 4,
                      panel->field38 - 12);
}

static void func_001A5658(void) {
    LoaderOption *o = D_80219420;
    if (D_800E9C0A.h2 == 0x100) {
        D_80219420[0].saved = 0;
    } else if (D_800E9C0A.h2 == 0x200) {
        D_80219420[0].saved = 1;
    } else {
        D_80219420[0].saved = 2;
    }
    (++o)->saved = 4 - (D_800E9C0A.h0 - 0x100) / 128;
    (++o)->saved = D_800E9C0A.b6;
    (++o)->saved = D_800E9C0A.b4;
    (++o)->saved = D_800E9C0A.b9;
    (++o)->saved = D_800E9C0A.bA;
    (++o)->saved = D_800E9C0A.bB;
    (++o)->saved = D_800E9C0A.bC;
    (++o)->saved = D_800E9C0A.b5;
    (++o)->saved = D_800E9C0A.b8;
    (++o)->saved = D_800E9C0A.bD;
    (++o)->saved = D_800E9C0A.bE;
    o[1].saved = D_800E9C0A.b7;
    D_800EA8CC(D_800E9C0A.b7 == 0);
}

static void func_001A578C(void) {
    s32 i;
    LoaderOption *o = D_80219420;
    for (i = 0; i < 13; i++) {
        (o + i)->saved = (o + i)->value;
    }
    D_800E9C0A.h2 = ((2 - D_80219420[0].saved) << 8) + 0x100;
    D_800E9C0A.h0 = ((4 - D_80219420[1].saved) << 7) + 0x100;
    D_800E9C0A.b6 = D_80219420[2].saved;
    D_800E9C0A.b4 = D_80219420[3].saved;
    D_800E9C0A.b9 = D_80219420[4].saved;
    D_800E9C0A.bA = D_80219420[5].saved;
    D_800E9C0A.bB = D_80219420[6].saved;
    D_800E9C0A.bC = D_80219420[7].saved;
    D_800E9C0A.b5 = D_80219420[8].saved;
    D_800E9C0A.b8 = D_80219420[9].saved;
    D_800E9C0A.bD = D_80219420[10].saved;
    D_800E9C0A.bE = D_80219420[11].saved;
    D_800E9C0A.b7 = D_80219420[12].saved;
    D_800EA8CC(D_80219420[12].saved == 0);
}

static void func_001A58BC(s32 a) {
    Panel *w;
    if (D_8017F36C(5) == 0) {
        w = D_8017BFB0(5, 0, D_8017C584, 0x98, 0xAA, 0xA8, 0xBA, 0x1C, 0x9E, 0x124, 0xC6);
    } else {
        w = D_8017F334(5);
        func_000016C4((*(void * *)((u8 *)(w) + (0xD0))));
    }
    D_801807F4(w, a);
}

s32 func_001A5968(void)
{
    s32 id = D_801936A7;
    s32 allowed = 1;
    if (!(g_map_unit_ptrs[0]->flags & 0x40) || ((id == 0x27) | (id == 0x33)) ||
        (((u32)(id - 0x2F) < 2) | (id == 0x3C)) || id == 0x3D)
        allowed = 0;
    return allowed;
}

void func_001A59D8(void) {
    D_80214A66 = 0;
    D_80214A67 = 0;
}
