#include "common/types.h"
#include "game/boot_archive_record.h"
#include "game/boot_memory_copy.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_15_frame.h"
#include "game/descriptor_15_image_slots.h"
#include "game/descriptor_15_palette.h"
#include "game/loader_2447a0_texture.h"

typedef struct { s16 x, y, opacity, delay; u8 flags; } Label;

typedef struct { s16 x, y, opacity, delay; s32 number; u8 flags; } Number;

typedef struct { u16 year; u8 month, day; } Date420;

typedef struct { s16 *value, target, frames; } Fade;

typedef struct { u8 *text; s16 x, y, alpha; u8 shown, flags; } Caption;

/* Each archive slot has an image, a palette and 0x20 bytes of display state. */
typedef struct {
    SizeCE *image;
    u16 *palette;
    union {
        Label label;
        Number number;
        PalettePosition label_draw;
        NumberPosition number_draw;
        u8 reserved[0x20];
    } position;
} DisplaySlot;

typedef struct {
    Fade fade;
    SizeCE *font;
    u8 reserved_0C[0xC];
    DisplaySlot slots[7];
    Caption caption;
    u8 reserved_13C[0x14];
} DisplayState;

#define DISPLAY ((DisplayState *)D_801B989C)
#define DISPLAY_SLOTS { \
    &DISPLAY->slots[0], &DISPLAY->slots[1], &DISPLAY->slots[2], &DISPLAY->slots[3], \
    &DISPLAY->slots[4], &DISPLAY->slots[5], &DISPLAY->slots[6], 0 \
}

static const struct {
    u32 pad;
    ResourceArchiveTemplate archive;
} D_801BA4DC = { 0, {{ 0 }} };

extern s8 D_801B9820[][2];

static u16 D_801BA6C0;
static s16 *D_801BA6C4;

extern s16 D_801B98A0;
extern s32 D_801B98A4;
extern u8 g_chaos_frame;
extern Date420 g_calendar_date;
extern s16 D_801B98A8;
extern s32 D_801B98AC;
extern u8 D_801B98B0[];
extern u16 D_800E79B0;
extern CombatDrawCommand D_801B98B8[];
extern s16 D_801B9900;
extern s16 D_801B9902;
extern s16 D_801B9904;
extern s16 D_801B9906;
extern s16 D_801B9908;
extern u16 D_801B990C[];
extern s16 D_801B990A;
extern CombatDrawCommand D_801B9920[];
extern u8 D_801B9968[];

u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *destination, u32 handle);
void *func_00001330(u32 size);
void *func_000016C4(void *allocation);
u32 func_001CE114(s32 size, u32 width, s32 height);
s32 calendar_increment_day(Date420 *date);
void *D_8009DD38(u32 handle);
void bzero(void *destination, s32 bytes);
void func_001E9138(void);
void func_001E91C0(void);
void func_001E9154(void);
void *resource_free(void *allocation);

static inline void init_archive(ResourceArchiveTemplate *destination) {
    *destination = D_801BA4DC.archive;
}

static void func_001EAE50(void) {
    DisplaySlot *slots[] = DISPLAY_SLOTS;
    s16 index;
    for (index = 0; slots[index] != 0; index++) {
        DisplaySlot *slot = slots[index];
        ResourceArchiveTemplate arc;
        ResourceArchiveTemplate req;
        s32 size;
        u8 *raw;
        SizeCE *image;
        init_archive(&arc);
        init_archive(&req);
        req.request.record_index = index;
        size = D_8009DAF4(0x374CBA);
        raw = func_00001330(size);
        D_8009DBB8(raw, 0x374CBA);
        arc.input.size = size;
        arc.input.buffer = raw;
        boot_resource_archive_load_many(&arc.input, &req.request, 1);
        func_000016C4(raw);
        slot->image = (SizeCE *)req.request.buffer;
        slot->palette = func_00001330(0x20);
        image = slot->image;
        memcpy_aligned(slot->palette, (u8 *)image + (func_001CE114(0, image->w, image->h) + sizeof(*image)), 0x20);
    }
}

void func_001EB030(s32 character, s32 x, s32 y)
{
    DisplayState *state = DISPLAY;
    s32 index = character - 'A';
    s32 column = (index % 16) * 16;
    s32 row = (index / 16) * 16;
    {
        u8 *pixels;
        CombatDrawCommand *command = g_display_list_cursor;
        command->first = 0xFD08007F;
        pixels = (u8 *)state->font;
        g_display_list_cursor = command + 1;
        command->second = (u32)pixels + 32;
    }
    COMBAT_DRAW_PAIR(0xF5080200, 0x07080200);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF4000000 | COMBAT_DRAW_FIELD(column * 2, 12, 12) | COMBAT_DRAW_FIELD(row * 4, 0, 12),
                     0x07000000 | COMBAT_DRAW_FIELD((column + 16) * 2, 12, 12) | COMBAT_DRAW_FIELD((row + 16) * 4, 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xF5000200, 0x00080200);
    COMBAT_DRAW_PAIR(0xF2000000 | COMBAT_DRAW_FIELD(column * 4, 12, 12) | COMBAT_DRAW_FIELD(row * 4, 0, 12),
                     COMBAT_DRAW_FIELD((column + 16) * 4, 12, 12) | COMBAT_DRAW_FIELD((row + 16) * 4, 0, 12));
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    DRAW_STRIP(x * 4, y * 4, (x + 16) * 4, (y + 16) * 4, column, row);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

static void func_001EB308(u8 *string, s32 x, s32 y)
{
    DisplayState *state = DISPLAY;
    u8 *text;
    s32 character, index;
    text = string;
    {
        u8 *pixels;
        CombatDrawCommand *command = g_display_list_cursor;
        command->first = 0xFD100000;
        pixels = (u8 *)state->font;
        g_display_list_cursor = command + 1;
        command->second = (u32)pixels;
    }
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);

    while (*text) {
        character = *text;
        text++;
        if (character < 'A' || character > '{') {
            if (character == '3') character = '|';
            else if (character == '&') character = '}';
            else {
                x += 8;
                continue;
            }
        }
        index = character - 'A';
        x -= D_801B9820[index][0];
        func_001EB030(character, x, y);
        x += 16 - D_801B9820[index][1];
    }
}

static s32 func_001EB4D8(void)
{
    s16 *current = DISPLAY->fade.value;
    s16 target = DISPLAY->fade.target;
    s16 step = DISPLAY->fade.frames;
    s16 delta;
    s16 distance = target - *current;
    if (distance == 0) {
        return 1;
    }
    if (distance > 0) {
        delta = target / step;
    } else {
        delta = -((0xFF - target) / step);
    }
    *current += delta;
    if (delta < 0) {
        if (*current <= target) {
            *current = target;
            return 1;
        }
    } else if (*current >= target) {
        *current = target;
        return 1;
    }
    return 0;
}

static inline s32 elapsed_days(void)
{
    s32 year = g_calendar_date.year;
    s32 month = g_calendar_date.month;
    s32 day = g_calendar_date.day;
    s32 elapsed = 0;

    g_calendar_date.year = 251;
    g_calendar_date.month = 4;
    g_calendar_date.day = 1;
    for (; elapsed < 9999; elapsed++) {
        calendar_increment_day(&g_calendar_date);
        if (year == g_calendar_date.year && month == g_calendar_date.month && day == g_calendar_date.day) break;
    }
    return elapsed;
}

static s16 func_001EB608(void)
{
    Label *labels[] = {
        &DISPLAY->slots[0].position.label, &DISPLAY->slots[1].position.label,
        &DISPLAY->slots[2].position.label, &DISPLAY->slots[3].position.label, 0
    };
    Number *numbers[] = {&DISPLAY->slots[4].position.number, &DISPLAY->slots[5].position.number, 0};
    Label *title = &DISPLAY->slots[6].position.label;
    Fade *fade;
    s16 index;
    u8 complete;

    if (D_801BA6C0 & 2) {
        D_801BA6C4 = &D_801B98A0;
        switch (*D_801BA6C4) {
        case 0:
            for (index = 0; labels[index]; index++) {
                labels[index]->flags &= ~1;
            }
            for (index = 0; numbers[index]; index++) {
                numbers[index]->flags &= ~1;
            }
            title->flags &= ~1;
            labels[0]->x = 0x60;
            labels[0]->y = 0x25;
            labels[0]->opacity = 0;
            labels[0]->delay = 0x96;
            labels[0]->flags |= 1;
            labels[2]->x = 0xD0;
            labels[2]->y = 0x4D;
            labels[2]->opacity = 0;
            labels[2]->delay = 0xB4;
            labels[2]->flags |= 1;
            numbers[0]->x = 0xD0;
            numbers[0]->y = 0x4D;
            numbers[0]->opacity = 0;
            numbers[0]->delay = 0xB4;
            numbers[0]->number = g_chaos_frame & 0x7F;
            numbers[0]->flags |= 1;
            labels[1]->x = 0x96;
            labels[1]->y = 0x85;
            labels[1]->opacity = 0;
            labels[1]->delay = 0xF0;
            labels[1]->flags |= 1;
            labels[3]->x = 0xE0;
            labels[3]->y = 0xAD;
            labels[3]->opacity = 0;
            labels[3]->delay = 0x10E;
            labels[3]->flags |= 1;
            numbers[1]->x = 0xE0;
            numbers[1]->y = 0xAD;
            numbers[1]->opacity = 0;
            numbers[1]->delay = 0x10E;
            numbers[1]->number = elapsed_days();
            numbers[1]->flags |= 1;
            title->flags |= 1;
            title->opacity = 0;
            title->delay = 0;
            title->x = 16;
            title->y = 80;
            D_801B98A4 = 90;
            *D_801BA6C4 = 2;
            break;
        case 2:
            if (--D_801B98A4 < 0) *D_801BA6C4 = 3;
            break;
        case 3:
            complete = 0;
            index = 0;
            fade = &DISPLAY->fade;
            for (; labels[index]; index++) {
                if (labels[index]->delay > 0) {
                    labels[index]->delay--;
                } else {
                    fade->value = &labels[index]->opacity;
                    fade->target = 255;
                    fade->frames = 60;
                    complete += func_001EB4D8();
                }
            }
            for (index = 0; numbers[index]; index++) {
                if (numbers[index]->delay > 0) {
                    numbers[index]->delay--;
                } else {
                    fade->value = &numbers[index]->opacity;
                    fade->target = 255;
                    fade->frames = 60;
                    complete += func_001EB4D8();
                }
            }
            if (title->delay > 0) {
                title->delay--;
            } else {
                fade->value = &title->opacity;
                fade->target = 255;
                fade->frames = 90;
                complete += func_001EB4D8();
            }
            if (complete == 7) {
                D_801B98A4 = 0;
                D_801BA6C0 |= 4;
                *D_801BA6C4 = 4;
            }
            break;
        case 4:
            if (!(D_801BA6C0 & 4) && --D_801B98A4 < 0) *D_801BA6C4 = 5;
            break;
        case 5:
            complete = 0;
            index = 0;
            fade = &DISPLAY->fade;
            for (; labels[index]; index++) {
                if (labels[index]->delay > 0) {
                    labels[index]->delay--;
                } else {
                    fade->value = &labels[index]->opacity;
                    fade->target = 0;
                    fade->frames = 60;
                    complete += func_001EB4D8();
                }
            }
            for (index = 0; numbers[index]; index++) {
                if (numbers[index]->delay > 0) {
                    numbers[index]->delay--;
                } else {
                    fade->value = &numbers[index]->opacity;
                    fade->target = 0;
                    fade->frames = 60;
                    complete += func_001EB4D8();
                }
            }
            if (title->delay > 0) {
                title->delay--;
            } else {
                fade->value = &title->opacity;
                fade->target = 0;
                fade->frames = 60;
                complete += func_001EB4D8();
            }
            if (complete == 7) {
                D_801B98A4 = 0;
                *D_801BA6C4 = 6;
            }
            break;
        case 6:
            D_801BA6C0 &= ~2;
            return 1;
        }
    }
    return 0;
}

static s32 func_001EBD5C(void)
{
    if (D_801BA6C0 & 1) {
        D_801BA6C4 = &D_801B98A8;
        switch (*D_801BA6C4) {
        case 0: {
            Caption *caption;
            DISPLAY->caption.flags &= ~1;
            caption = &DISPLAY->caption;
            caption->shown = 1;
            caption->flags |= 1;
            caption->alpha = 0;
            caption->text = D_801B98B0;
            caption->x = 120;
            caption->y = 112;
            *D_801BA6C4 = 2;
            D_801B98AC = 90;
            break;
        }
        case 2:
            if (--D_801B98AC < 0) *D_801BA6C4 = 3;
            break;
        case 3: {
            DisplayState *state = DISPLAY;
            state->fade.value = &state->caption.alpha;
            state->fade.target = 255;
            state->fade.frames = 60;
            if ((s16)func_001EB4D8()) {
                D_801B98AC = 60;
                *D_801BA6C4 = 4;
            }
            break;
        }
        case 4:
            if (--D_801B98AC < 0) *D_801BA6C4 = 5;
            break;
        case 5: {
            DisplayState *state = DISPLAY;
            state->fade.value = &state->caption.alpha;
            state->fade.target = 0;
            state->fade.frames = 60;
            if ((s16)func_001EB4D8()) {
                *D_801BA6C4 = 6;
                D_801B98AC = 0;
            }
            break;
        }
        case 6:
            D_801BA6C0 = (D_801BA6C0 & ~1) | 2;
            break;
        }
    }
    return 0;
}

void func_001EBF30(void) {
    DisplayState *state;
    func_001E9138();
    func_00003564(0, 1, 1, 0x200, 1, 0x800, 0x2000);
    D_801B989C = func_00001330(sizeof(DisplayState));
    bzero(D_801B989C, sizeof(DisplayState));
    state = DISPLAY;
    state->font = D_8009DD38(0x1DD375A);
    func_001EAE50();
    D_801BA6C0 = (D_801BA6C0 ^ D_801BA6C0) | 1;
}

static inline void release_slots(void)
{
    s16 index;
    DisplaySlot *slots[] = DISPLAY_SLOTS;

    for (index = 0; slots[index]; index++) {
        DisplaySlot *slot = slots[index];
        if (slot->image) {
            resource_free(slot->image);
            resource_free(slot->palette);
            slot->image = 0;
            slot->palette = 0;
        }
    }
}

void func_001EBFCC(void)
{
    DisplayState *state;

    func_001E91C0();
    state = DISPLAY;
    if (state->font) {
        resource_free(state->font);
        state->font = 0;
    }
    release_slots();
    resource_free(D_801B989C);
    D_801B989C = 0;
    func_001E9154();
}

s16 func_001EC124(void) {
    u16 flags = D_801BA6C0;
    if ((flags & 4) && (D_800E79B0 & 0x8000)) {
        D_801BA6C0 = (flags & 0xFFFB) | 8;
    }
    func_001EBD5C();
    return func_001EB608() != 0;
}

#define LOAD_SLOT_PALETTE(address) { \
    COMBAT_DRAW_PAIR(0xFD100000, (u32)(address)); \
    COMBAT_DRAW_PAIR(0xE8000000, 0); \
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000); \
    COMBAT_DRAW_PAIR(0xE6000000, 0); \
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000); \
    COMBAT_DRAW_PAIR(0xE7000000, 0); \
}

static void func_001EC184(void) {
    DisplayState *state = DISPLAY;
    SizeCE *image = state->font;
    if (!(state->caption.flags & 1)) {
        return;
    }
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B98B8);
    LOAD_SLOT_PALETTE((u8 *)image + (func_001CE114(0, image->w, image->h) + 8));
    COMBAT_DRAW_PAIR(0xFB000000, (u8)state->caption.alpha | 0xEFEFEF00);
    func_001EB308(state->caption.text, state->caption.x, state->caption.y);
}

static void func_001EC2E8(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[0].image;
    u16 *palette = state->slots[0].palette;
    PalettePosition *position = &state->slots[0].position.label_draw;
    if (!(position->flags & 1)) return;
    if (D_801B9900++ >= 3) {
        D_801B9900 = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    func_001CEE8C(image, 0, 0, image->w, image->h, position->x, position->y);
}

static void func_001EC480(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[1].image;
    u16 *palette = state->slots[1].palette;
    PalettePosition *position = &state->slots[1].position.label_draw;
    if (!(position->flags & 1)) return;
    if (D_801B9902++ >= 3) {
        D_801B9902 = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    func_001CEE8C(image, 0, 0, image->w, image->h, position->x, position->y);
}

static void func_001EC618(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[2].image;
    u16 *palette = state->slots[2].palette;
    PalettePosition *position = &state->slots[2].position.label_draw;
    if (!(position->flags & 1)) return;
    if (D_801B9904++ >= 3) {
        D_801B9904 = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    func_001CEE8C(image, 0, 0, image->w, image->h, position->x, position->y);
}

static void func_001EC7B0(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[3].image;
    u16 *palette = state->slots[3].palette;
    PalettePosition *position = &state->slots[3].position.label_draw;
    if (!(position->flags & 1)) return;
    if (D_801B9906++ >= 3) {
        D_801B9906 = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    func_001CEE8C(image, 0, 0, image->w, image->h, position->x, position->y);
}

static void func_001EC948(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[4].image;
    u16 *palette = state->slots[4].palette;
    NumberPosition *position = &state->slots[4].position.number_draw;
    s16 digits;
    s16 place;
    s16 value;
    if (!(position->flags & 1)) return;
    if (D_801B9908++ >= 3) {
        D_801B9908 = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    digits = 1;
    value = position->number;
    while (value >= 10) {
        value /= 10;
        digits++;
    }

    for (; digits > 0; digits--) {
        value = position->number;
        for (place = 1; place < digits; place++) value /= 10;
        value %= 10;
        if (value > 0) value--;
        else value = 9;
        func_001CEE8C(image, value * 16, 0, 16, 16, position->x - digits * 16, position->y);
    }
}

static void func_001ECC28(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image = state->slots[5].image;
    u16 *palette = state->slots[5].palette;
    NumberPosition *position = &state->slots[5].position.number_draw;
    s16 digits;
    s16 place;
    s16 value;
    s16 offset;
    if (!(position->flags & 1)) return;
    if (D_801B990A++ >= 3) {
        D_801B990A = 0;
        rotate_palette(palette, 9, 15);
    }
    LOAD_SLOT_PALETTE(palette);
    COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | position->alpha);
    digits = 1;
    value = position->number;
    while (value >= 10) {
        value /= 10;
        digits++;
    }
    offset = digits * 16;
    for (; digits > 0; digits--) {
        value = position->number;
        for (place = 1; place < digits; place++) value /= 10;
        value %= 10;
        if (value > 0) value--;
        else value = 9;
        func_001CEE8C(image, value * 16, 0, 16, 16, position->x - offset, position->y);
        offset -= D_801B990C[value];
    }
}

static void func_001ECF34(void)
{
    DisplayState *state = DISPLAY;
    SizeCE *image;

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B9920);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCFA7D);
    image = state->slots[6].image;
    if (state->slots[6].position.label_draw.flags & 1) {
        COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | state->slots[6].position.label_draw.alpha);
        func_001CEE8C(image, 0, 0, image->w, image->h, state->slots[6].position.label.x, state->slots[6].position.label.y);
    }
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFC129A25, 0xFF37FFFF);
    func_001EC2E8();
    func_001EC480();
    func_001EC618();
    func_001EC7B0();
    func_001EC948();
    func_001ECC28();
}

void func_001ED108(Descriptor15Frame *buffers)
{
    D_801969B0 = buffers->matrices + gCardMatrixCount;
    D_80197178 = buffers->vertices + D_800E79E0;
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_801B9968);
    gCardMatrixCount += D_801969B0 - (buffers->matrices + gCardMatrixCount);
    D_800E79E0 += D_80197178 - (buffers->vertices + D_800E79E0);
    func_001EC184();
    func_001ECF34();
}
