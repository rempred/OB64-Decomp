#include "common/bcopy.h"
#include "common/ob64_runtime_strings.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/cold_boot_loader_79730.h"
#include "game/cold_boot_loader_options.h"
#include "game/cold_boot_loader_panels.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"

typedef struct { s32 cms, cmt, mask_s, mask_t; } TileMode;

typedef struct LoaderSaveRowTag {
    u8 label, number, location, pad03;
    u16 hours;
    u8 minutes, seconds;
    char text[1];
} LoaderSaveRow;

typedef struct { s16 x, y; u8 padding[12]; } LoaderVertex;

typedef struct { u8 padding[16]; LoaderVertex *vertices; } LoaderGraphics;

extern TileMode D_801A7070[];
extern char *D_801A77E8[];
extern char D_801A81A4[];
extern char D_801A81A8[];
extern char D_801A81AC[];
extern char D_801A81BC[];
extern char D_801A6E98[];
extern LoaderGraphics *g_active_frame_buffers;
extern u16 D_800E79E0;
extern u8 D_800E9C0E;
extern LoaderVertex D_801A6F18[];
extern CombatDrawCommand D_801A7820[];
extern CombatDrawCommand D_801A7858[];
extern void *D_801A7798[];
extern u8 D_801A7814[];
extern u32 g_player_goth;

void func_000523b4(s32 alpha);
s32 sprintf(char *buffer, const char *format, ...);
void func_0004ef34(void *text, s32 x, s32 y);
void func_000577a0(s32 x, s32 y);
void func_00081474(s32 x, s32 y, s32 value, s32 digits);
void func_00057b2c(s32 left, s32 y, s32 right, s32 selected, s32 count);
s32 event_flag_test(s16 flag);
char *attack_get_name(s32 classId);

#define FIELD COMBAT_DRAW_FIELD
#define FLAGS(tile, mode) (FIELD(tile, 24, 3) | FIELD((mode)->cmt, 18, 2) | \
                           FIELD((mode)->mask_t, 14, 4) | FIELD((mode)->cms, 8, 2) | \
                           FIELD((mode)->mask_s, 4, 4))
#define MAX_ONE(v) ((v) < 1 ? 1 : (v))
#define LOAD_COUNT(w, h) ((((w) * (h) + 3) >> 2) - 1)
#define DXT(w) ((2048 + MAX_ONE((w) / 16) - 1) / MAX_ONE((w) / 16))
#define QUARTER_S32(p) ((s32)((u32)(p) << 2))
#define CLIP(p) ((u32)((s16)QUARTER_S32(p) > 0 ? (s16)QUARTER_S32(p) : 0) & 0xFFF)
#define ADJUST(p) (((s16)QUARTER_S32(p) * 1024) >> 7)
#define NEG(p) (ADJUST(p) < 0 ? ADJUST(p) : 0)
#define QUARTER(v) ((s16)((v) * 4))
#define EDGE(v) ((u32)(QUARTER(v) > 0 ? QUARTER(v) : 0) & 0xFFF)
#define STEP(v) (((s32)QUARTER(v) * 1024) >> 7)
#define NEGATIVE(v) ((v) < 0 ? (v) : 0)

void func_0007e4f0(void *palette, void *image, u16 width, u16 height, u16 index)
{
    TileMode *mode = &D_801A7070[index];
    COMBAT_DRAW_PAIR(0xFD100000, (u32)palette);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)image);
    COMBAT_DRAW_PAIR(0xF5500000, FLAGS(7, mode));
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x07000000 |
        FIELD(LOAD_COUNT(width, height) < 2047 ? LOAD_COUNT(width, height) : 2047, 12, 12) |
        FIELD(DXT(width), 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5400000 | FIELD(((width >> 1) + 7) >> 3, 9, 9), FLAGS(0, mode));
    COMBAT_DRAW_PAIR(0xF2000000, FIELD((width - 1) * 4, 12, 12) | FIELD((height - 1) * 4, 0, 12));
}

void func_0007e7ac(s32 x, s32 y, u16 index)
{
    Loader79730Tile *tile = &D_801A6FB8[index];
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE4000000 | (CLIP(x + tile->width) << 12) | CLIP(y + tile->height),
                     (CLIP(x) << 12) | CLIP(y));
    COMBAT_DRAW_PAIR(0xE1000000,
        COMBAT_DRAW_FIELD((tile->s << 5) - ((s16)QUARTER_S32(x) < 0 ? NEG(x) : 0), 16, 16) |
        COMBAT_DRAW_FIELD((tile->t << 5) - (QUARTER_S32(y) < 0 ? NEG(y) : 0), 0, 16));
    COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static inline void draw_save_cursor(s16 cursor, s32 x, s32 y)
{
    s32 offset = cursor * 38;
    offset += 10;
    func_000577a0(x - 2, y + offset);
}

void func_0007e94c(Panel *panel, s32 index)
{
    s32 numbers[2];
    char nameStorage[64], previousStorage[64];
    char *name, *previous;
    s32 x = panel->field2C, y = panel->field30;
    s32 i, slot;
    s32 offset, textY, timeY;
    s32 label;
    u16 hours;
    u8 minutes, seconds;
    s32 textX;
    s32 emptyOffset, detailOffset, timeOffset, nameOffset;

    func_000523b4(*(s16 *)((u8 *)panel + index * 2 + 0x18));
    name = nameStorage;
    i = 0;
    previous = previousStorage;
    emptyOffset = 7;
    textX = x + 18;
    timeOffset = 0;
    detailOffset = 24;
    slot = 0;
    nameOffset = 8;
    for (; i < 2; slot++, i++) {
        LoaderSaveRow *row = D_80197AF8->saveRows[slot];
        if (row) {
            hours = row->hours;
            minutes = row->minutes;
            seconds = row->seconds;
            offset = nameOffset;
            textY = y + offset;
            if (hours >= 100) {
                hours = 99;
                minutes = 59;
                seconds = 59;
            }
            offset = timeOffset;
            offset += 24;
            timeY = y + offset;
            func_00081474(x + 128, timeY, hours, 2);
            func_0004ef34(D_801A81A4, x + 148, timeY);
            func_00081474(x + 158, timeY, minutes, 2);
            func_0004ef34(D_801A81A4, x + 178, timeY);
            func_00081474(x + 188, timeY, seconds, 2);
            label = D_80197AF8->saveRows[slot]->label;
            sprintf(name, D_801A81A8,
                    D_801A77E8[D_80197AF8->saveRows[slot]->location == 0x35 ? label + 1 : label]);
            numbers[slot] = D_80197AF8->saveRows[slot]->number;
            if (numbers[slot] == 0) {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81BC, previous);
            } else if (D_80197AF8->saveRows[slot]->location != 0x35) {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81AC, previous, numbers[slot]);
            } else {
                strcpy_0002c950((unsigned char *)previous, (const unsigned char *)name);
                sprintf(name, D_801A81BC, previous);
            }
            func_0004ef34(nameStorage, textX, textY);
            func_0004ef34(D_801A7510[D_80197AF8->saveRows[slot]->location - 1].text, x + 107, textY);
            offset = detailOffset;
            func_0004ef34(D_80197AF8->saveRows[slot]->text, textX, y + offset);
        } else {
            offset = emptyOffset;
            func_0004ef34(D_801A6E98, x + 18, y + offset);
        }
        emptyOffset += 38;
        detailOffset += 40;
        timeOffset += 40;
        nameOffset += 40;
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    draw_save_cursor(D_80197AF8->saveRowIndex, x, y);
    func_0007e4f0(D_80197AF8->buffer04 + 0x80, D_80197AF8->buffer04 + 0x340, 48, 16, 0);
    func_0007e7ac(x + 16, y - 3, 3);
}

void func_0007ecec(Panel *panel, s32 index)
{
    s32 x = panel->field2C, y = panel->field30;
    s32 i, left, selectionOffset, vertexX, labelX;

    if (D_800E9C0E) {
        left = D_80197AF8->count * 9;
        left = 160 - left;
        selectionOffset = D_80197AF8->selection * 18;
        labelX = left + selectionOffset;
        vertexX = 160 - selectionOffset;
        vertexX -= left;
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        D_801A6F18[0].x = vertexX + 23;
        D_801A6F18[1].x = vertexX + 23;
        D_801A6F18[2].x = vertexX - 41;
        D_801A6F18[2].y = D_801A6F18[1].y = -32;
        D_801A6F18[3].y = D_801A6F18[0].y = 0;
        D_801A6F18[3].x = vertexX - 41;
        COMBAT_DRAW_PAIR(0xFA000000, -1);
        memcpy(D_801A6F18, g_active_frame_buffers->vertices + D_800E79E0, 64);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801A7820);
        COMBAT_DRAW_PAIR(0xFD180000, (u32)D_80197AF8->buffer24);
        COMBAT_DRAW_PAIR(0xF5180000, 0x07054150);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5181000, 0x54150);
        COMBAT_DRAW_PAIR(0xF2000000, 0x7C07C);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0x01004008, (u32)(g_active_frame_buffers->vertices + D_800E79E0));
        D_800E79E0 += 4;
        COMBAT_DRAW_PAIR(0x06000204, 0x406);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801A7858);
        func_0007e4f0(D_80197AF8->buffer20, (u8 *)D_80197AF8->buffer1C +
                     D_80197AF8->choices[D_80197AF8->selection] * 0x2D8, 112, 13, 0);
        func_0007e7ac(labelX - 44, y + 26, 22);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
    func_000523b4(*(s16 *)((u8 *)panel + index * 2 + 0x18));
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
    func_0007e4f0((u8 *)D_80197AF8->buffer10 + 0x500, (u8 *)D_80197AF8->buffer0C + 0x3CC8, 32, 22, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    for (i = 0; i < D_80197AF8->count; i++) {
        s32 offset = i * 18 + 2;
        if (i == D_80197AF8->selection) {
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
        } else {
            COMBAT_DRAW_PAIR(0xFA000000, 0x606060FF);
        }

        func_0007e7ac(x + offset, y + 2, 1);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80197AF8->buffer18);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xFD500000, (u32)D_80197AF8->buffer14);
    COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF3000000, 0x073FF400);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5480400, 0);
    COMBAT_DRAW_PAIR(0xF2000000, 0x3C1FC);
    for (i = 0; i < D_80197AF8->count; i++) {
        s32 offset = i * 18 + 3;
        s32 texture, vertical, digitX, digitY;
        CombatDrawCommand *command;

        digitY = y + 4;
        texture = D_80197AF8->choices[i];
        if (i == D_80197AF8->selection) {
            COMBAT_DRAW_PAIR(0xFA000000, 0xFFFFFFFF);
        } else {
            COMBAT_DRAW_PAIR(0xFA000000, 0x606060FF);
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        digitX = x + offset;
        command = g_display_list_cursor++;
        command->first = 0xE4000000 | (EDGE(digitX + 16) << 12) | EDGE(digitY + 16);
        command->second = (EDGE(digitX) << 12) | EDGE(digitY);

        command = g_display_list_cursor++;
        command->first = 0xE1000000;
        vertical = texture * 512;
        command->second =
            ((u32)(0 - (QUARTER(digitX) < 0 ? NEGATIVE(STEP(digitX)) : 0)) << 16) |
            ((vertical - (digitY * 4 < 0 ? NEGATIVE(STEP(digitY)) : 0)) & 0xFFFF);
        COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
    }
}

void func_0007f53c(Panel *panel, s32 index)
{
    s32 i, rowIndex, x, y, textX, offset;
    s16 alpha = *(s16 *)((u8 *)panel + 0x18 + index * 2);
    if (!alpha) return;
    x = panel->field2C;
    y = panel->field30;
    func_000523b4(alpha);
    rowIndex = 0;
    for (i = 0; i <= (u16)D_80197AF8->first; i++) {
        LoaderOption *rows = D_801A76B8;
        rowIndex += !rows[i].enabled;
    }
    {
        s32 skipped = rowIndex;
        rowIndex = D_80197AF8->first + skipped;
    }
    for (i = 0; i < D_80197AF8->visibleRows; i++, rowIndex++) {
        LoaderOption *row = &D_801A76B8[rowIndex];
        s32 rowY;
        offset = i * 16 + 6;
        while (!row->enabled) {
            rowIndex++;
            row = &D_801A76B8[rowIndex];
        }
        rowY = y + offset;
        func_0004ef34(row->text, x + 18, rowY);
        if (row->flags & 0x80) {
            func_00057b2c(x + 152, rowY, x + 190, row->saved - row->first, row->last - row->first + 1);
            textX = x + 194;
        } else textX = x + 152;
        func_0004ef34(D_801A7798[(row->flags & 0x7F) + row->saved - row->first], textX, y + offset);
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xED000000, 0x004FC3BC);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    {
        s32 offset = (D_80197AF8->cursor - (u16)D_80197AF8->first) * 16;
        offset += 8;
        func_000577a0(x - 2, y + offset);
    }
    func_0007e4f0(D_80197AF8->buffer04 + 0x80, D_80197AF8->buffer04 + 0x340, 48, 16, 0);
    func_0007e7ac(x + 88, y - 3, 4);
    if (D_80197AF8->visibleRows <= D_80197AF8->totalRows)
        func_000535d0(panel, D_80197AF8->first, D_80197AF8->visibleRows, D_80197AF8->totalRows,
                      panel->field34 - 3, panel->field30 + 4, panel->field38 - 12);
}

void func_0007f7fc(Panel *panel, s32 index)
{
    s32 x, y;
    s32 offsetY;
    s32 classIndex;
    s32 flagHigh;
    s32 endHigh;
    s16 value = ((s16 *)((u8 *)panel + 0x18))[index];

    if (value != 0) {
        x = panel->field2C;
        y = panel->field30;
        func_000523b4(value);
        /* The explicit back edge keeps KMC from hoisting the high-halfword increment. */
        flagHigh = 5 << 16;
        classIndex = 5;
        endHigh = 21 << 16;
        offsetY = 6;
next_flag:
        if (event_flag_test(flagHigh >> 16)) {
            func_0004ef34(attack_get_name(D_801A7814[classIndex - 5]), x + 32, y + offsetY);
            offsetY += 16;
        }
        classIndex++;
        flagHigh += 1 << 16;
        if (flagHigh < endHigh) {
            goto next_flag;
        }
    }
}

void func_0007f8bc(Panel *panel, s32 index)
{
    s32 x = panel->field2C;
    s32 y = panel->field30;
    s16 alpha = *(s16 *)((u8 *)panel + index * 2 + 0x18);
    if (alpha) {
        func_000523b4(alpha);
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
        func_0007e4f0((u8 *)D_80197AF8->buffer10 + 0x2A0, (u8 *)D_80197AF8->buffer0C + 0x948, 64, 64, 0);
        func_0008265c(x + 8, y + 8, g_player_goth, 7);
        COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)D_80197AF8->buffer10 + 0x320));
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFD500000, (u32)((u8 *)D_80197AF8->buffer0C + 0x2828));
        COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x0717F2AB);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5400600, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0xBC07C);
        func_0007e7ac(x + 60, y + 10, 17);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        func_0007e7ac(x + 8, y - 6, 18);
        func_0007e7ac(x + 32, y - 6, 19);
    }
}

void func_0007fb98(Panel *panel, s32 index)
{
    s16 alpha = *(s16 *)((u8 *)panel + index * 2 + 0x18);
    if (alpha) {
        s32 x = panel->field2C, y = panel->field30;
        s32 i;
        s32 row;
        func_000523b4(alpha);
        row = (u16)D_80197AF8->field31C;
        for (i = 0; i < (u16)D_80197AF8->field31E; i++, row++) {
            if (i < D_80197AF8->squadCount) {
                s32 numberY, textY;
                numberY = i * 16 + 10;
                textY = i * 16 + 6;
                COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
                COMBAT_DRAW_PAIR(0xD7000002, 0x80008000);
                func_0007e4f0((u8 *)D_80197AF8->buffer10 + 0x2A0, (u8 *)D_80197AF8->buffer0C + 0x948, 64, 64, 0);
                func_0008265c(x + 16, y + numberY, g_squad_records[D_80197AF8->squads[row].squad].number, -2);
                func_0004ef34(g_player_character_records[g_squad_records[D_80197AF8->squads[row].squad].members[0]].record.name, x + 32, y + textY);
            }
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000, 0x4FC3BC);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        {
            s32 offset = (D_80197AF8->field31A - (u16)D_80197AF8->field31C) * 16;
            offset += 8;
            func_000577a0(x - 2, y + offset);
        }
        COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)D_80197AF8->buffer10 + 0x4E0));
        COMBAT_DRAW_PAIR(0xE8000000, 0);
        COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xFD500000, (u32)((u8 *)D_80197AF8->buffer0C + 0x3C48));
        COMBAT_DRAW_PAIR(0xF5500000, 0x07000000);
        COMBAT_DRAW_PAIR(0xE6000000, 0);
        COMBAT_DRAW_PAIR(0xF3000000, 0x0703F400);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xF5400400, 0);
        COMBAT_DRAW_PAIR(0xF2000000, 0x7C01C);
        func_0007e7ac(x + 32, y - 3, 0);
        if ((u16)D_80197AF8->field31E <= (u16)D_80197AF8->lastSquad)
            func_000535d0(panel, D_80197AF8->field31C, D_80197AF8->field31E, D_80197AF8->lastSquad,
                          panel->field34 - 3, panel->field30 + 4, panel->field38 - 12);
    }
}
