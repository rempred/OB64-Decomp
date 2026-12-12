#include "common/bcopy.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_15_frame.h"
#include "game/descriptor_15_image.h"
#include "game/descriptor_15_image_slots.h"
#include "game/descriptor_15_tasks.h"
#include "game/display_list_cursor.h"
#include "game/loader_2447a0_texture.h"
#include "game/sound_channel_services.h"

typedef struct {
    u8 *text;
    s16 x, y;
    u8 field08, alpha, kind, flags;
} Descriptor15CaptionEntry;

typedef struct {
    s16 index;
    u8 pad02[2];
    s32 delay;
    s16 first, second;
} Descriptor15Fade;

typedef struct {
    u8 *text;
    s16 x, y;
    s16 alpha;
    u8 kind;
    u8 flags;
} Descriptor15Caption;

typedef struct {
    s32 index;
    s32 delay;
    Descriptor15Caption *captions;
} Descriptor15Sequence;

typedef struct {
    u8 *text;
    u8 kind;
    u8 pad05[3];
    s32 delay;
} Descriptor15Cue;

extern u8 D_80190CA0[];
extern u8 D_801BA568[][2];
extern s8 D_801B942C[][2];
extern u8 D_801B94C0[];
extern u16 D_801B94A8[];
extern Descriptor15Cue D_801B8D00[];
extern s16 D_801BA560;
extern u8 D_801B93F0[];
extern SoundChannel g_bgm_sound_channel;
extern u8 D_801B9508[];

u32 func_001CE114(s32 size, u32 width, s32 height);
void func_001E920C(s32 index);
void func_001E9138(void);
void func_001E9170(void);
void func_0004ef60(void);
void func_001E0B60(void);
void func_801AAAC0(void);
void bzero(void *destination, s32 bytes);
void *resource_load_decompressed(u32 key);
s32 func_00050620(u8 **cursor);
u8 *func_000507e8(s32 id);
void func_001E91C0(void);
void func_0004f1bc(void);
void func_001E9154(void);
void func_001E988C(s32 index, s32 alpha);
void func_001E9918(s32 previous, s32 index, s32 alpha, s32 blend);

static inline u8 *lookup_glyph(u8 *text, u8 *control) {
    Descriptor15TaskScene *scene;
    u8 codepoint;

    *control = 0;
    codepoint = *text;
    scene = D_801B94B8;
    if (codepoint >= 'A' && codepoint <= 'Z') {
        return scene->records + (codepoint - 'A') * 112;
    } else if (codepoint >= 'a' && codepoint <= 'z') {
        return scene->records + (codepoint - 'a' + 26) * 112;
    } else if (codepoint == '.') {
        return scene->records + 52 * 112;
    } else {
        if (codepoint == ' ') {
            *control = 1;
        } else if (codepoint == '\t') {
            /* KMC uses the loop weight to choose the tab and newline registers. */
            do {
                *control = 2;
            } while (0);
        } else if (codepoint == '\n') {
            *control = 3;
        }
        return 0;
    }
}

static inline void read_metric(s16 *advance, s16 *bearing, s16 *y_offset, u8 code) {
    s16 slot;

    *y_offset = 0;
    if (code >= 'A' && code <= 'Z') {
        slot = code - 'A';
    } else if (code >= 'a' && code <= 'z') {
        slot = code - 'a' + 26;
        if (code == 'q' || code == 'g' || code == 'p') {
            *y_offset = 1;
        }
    } else if (code == '.') {
        slot = 52;
    } else {
        return;
    }

    {
        const u8 *widths = (const u8 *)&D_801BA568;
        const u8 *offsets = widths + 1;
        s32 displacement = slot * 2;

        *advance = (s8)widths[displacement];
        *bearing = (s8)offsets[displacement];
    }
}

/* The two halfword arguments preserve the operand order in the branch delay slot. */
static inline u32 glyph_texture_offset(s16 base, s16 offset) {
    return (u32)-NONPOS((s16)((s16)(base + offset) * 4) * 8) & 0xFFFF;
}

void func_001E120C(u8 *initial, s32 initial_x, s32 initial_y) {
    u8 *text = initial;
    u32 x;
    u32 y;
    u32 coordinate;
    s16 clip_y;
    u8 control;
    s16 advance;
    s16 bearing;
    s16 y_offset;

    advance = 0;
    bearing = 0;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)D_80190CA0);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    {
        CombatDrawCommand *p = g_display_list_cursor;
        g_display_list_cursor = p + 1;
        p[0].first = 0xE7000000;
        p[0].second = 0;
        p[1].first = 0xE200001C;
        p[1].second = 0x00504240;
        /* Publish both advances in order before the final setup words. */
        gTitleCardDisplayListCursor = p + 2;
        gTitleCardDisplayListCursor = p + 3;
        p[2].first = 0xE3001001;
        p[2].second = 0x8000;
    }

    /* Reuse this temporary for the next X so KMC keeps the incoming Y for clipping. */
    coordinate = initial_y;
    y = coordinate;
    x = initial_x;
    if (*text != 0) {
        clip_y = (s16)coordinate;
        do {
            u8 *glyph;
            u32 left;

            glyph = lookup_glyph(text, &control);
            read_metric(&advance, &bearing, &y_offset, *text++);
            if (control == 1) {
                x += 13;
            } else if (control == 2) {
                x = 180;
            } else if (control == 3) {
                x = 60;
            } else if (glyph) {
                s32 x_bearing = (u16)bearing;

                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xFD500000, (u32)glyph);
                COMBAT_DRAW_PAIR(0xF5500000, 0x07010040);
                COMBAT_DRAW_PAIR(0xE6000000, 0);
                left = x + x_bearing;
                COMBAT_DRAW_PAIR(0xF3000000, 0x07037800);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xF5400200, 0x00010040);
                COMBAT_DRAW_PAIR(0xF2000000, 0x0003C034);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                {
                    u32 right = QUARTER_COORD((left + 11) * 4) << 12;
                    u32 bottom = QUARTER_COORD(((y + (u16)y_offset) + 14) * 4);
                    u32 left_field = QUARTER_COORD(left * 4) << 12;
                    u32 top = QUARTER_COORD((y + (u16)y_offset) * 4);
                    COMBAT_DRAW_PAIR((0xE4000000 | right) | bottom, left_field | top);
                }
                COMBAT_DRAW_PAIR(
                    0xE1000000,
                    (((s16)(left * 4) < 0) ? ((u32)(-NONPOS((s16)(left * 4) * 8)) << 16) : 0U) |
                        ((clip_y + y_offset) * 4 < 0 ? glyph_texture_offset((s16)y, y_offset) : 0U));
                COMBAT_DRAW_PAIR(0xF1000000, 0x04000400);
                coordinate = x + (u16)advance;
                x = coordinate;
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
            }
        } while (*text);
    }
}

void func_001E175C(s32 character, s32 x, s32 y)
{
    Descriptor15TaskScene *state = D_801B94B8;
    s32 index = character - 'A';
    s32 column = (index % 16) * 16;
    s32 row = (index / 16) * 16;
    {
        u8 *pixels;
        CombatDrawCommand *command = g_display_list_cursor;
        command->first = 0xFD08007F;
        pixels = state->fieldD0;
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
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_001E1A48(u8 *initial_text, s32 x, s32 y)
{
    u8 *text = initial_text;
    Descriptor15TaskScene *scene = D_801B94B8;
    u32 character;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)scene->fieldD0);
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    while (*text != 0) {
        character = *text++;
        if ((u32)(character - 'A') >= 0x3B) {
            if (character == '3') character = 0x7C;
            else if (character == '&') character = 0x7D;
            else if (character == '.') character = 0x7B;
            else if (character == ',') character = 0x7E;
            else {
                x += 8;
                continue;
            }
        }
        x -= D_801B942C[character - 'A'][0];
        func_001E175C(character, x, y);
        x += 16 - D_801B942C[character - 'A'][1];
    }
}

void func_001E1C50(s32 kind, s32 x, s32 y)
{
    struct Descriptor15TaskSlot *slot;
    SizeCE *image;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3000A01, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE200001C, 0x00504240);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFC129A25, 0xFF37FFFF);
    slot = &D_801B94B8->slots[kind - 3];
    image = slot->data;
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (func_001CE114(0, image->w, image->h) + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_001CEE8C(image, 0, 0, image->w, image->h, x, y);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_001E1E78(Descriptor15Task *task)
{
    struct { u8 pad[8]; Descriptor15CaptionEntry *entries; } *draw = (void *)((u8 *)task + 0x18);
    s16 index;
    if (task != 0) {
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B94C0);
        for (index = 0; index < 20; index++) {
            Descriptor15CaptionEntry *entry = &draw->entries[index];
            if (entry->flags & 1) {
                COMBAT_DRAW_PAIR(0xFB000000, 0xFFFFFF00 | entry->alpha);
                if (entry->kind == 1) {
                    func_001E1A48(entry->text, entry->x, entry->y);
                } else if (entry->kind == 2) {
                    func_001E120C(entry->text, entry->x, entry->y);
                } else if (entry->kind != 0) {
                    func_001E1C50(entry->kind, entry->x, entry->y);
                }
            }
        }
    }
}

s32 func_001E1FA0(u16 state, Descriptor15Task *task)
{
    s32 event;
    Descriptor15TaskScene *scene;
    Descriptor15Interpolation *fade_control;
    Descriptor15Fade *fade = (Descriptor15Fade *)((u8 *)task + 0x18);

    event = state;
    scene = D_801B94B8;
    fade_control = &scene->interpolation;
    if (event == 0x100) {
        goto start_fade;
    }
    if (event < 0x101) {
        if (event == 0x10) {
            goto start_task;
        }
        if (event == 0x11) {
            goto release_task;
        }
    } else {
        if (event == 0x102) {
            goto finish_fade;
        }
        if (event < 0x102) {
            goto advance_fade;
        }
    }
    return 0;

release_task:
    task->callback = 0;
    task->waiting = 0;
    task->next = D_801BA5D8;
    D_801BA5D8 = task - D_801BA6E4;
    scene->secondary = 0;
    goto done;

start_task:
    fade->index = 0;
    fade->delay = 34;
    fade->first = 0;
    fade->second = 0;
    task->state = 0x100;
    goto done;

start_fade:
    if (--fade->delay <= 0) {
        fade->delay = 0;
        fade_control->value = &fade->first;
        fade_control->target = 155;
        fade_control->frames = 120;
        if (func_001E0A38()) {
            u32 delay = D_801B94A8[fade->index];
            task->state = 0x101;
            fade->delay = delay;
        }
    }
    return 0;

advance_fade:
    if (--fade->delay <= 0) {
        fade->second = 0;
        if (++fade->index == 7) {
            fade->index = 6;
            fade->first = 155;
            fade->second = 255;
            task->state = 0x102;
            goto done;
        }
        fade->delay = D_801B94A8[fade->index];
    }
    fade_control->value = &fade->first;
    fade_control->target = 155;
    fade_control->frames = 120;
    func_001E0A38();
    fade_control->value = &fade->second;
    fade_control->target = 255;
    fade_control->frames = 120;
    func_001E0A38();
    goto done;

finish_fade:
    fade_control->value = &fade->first;
    fade_control->target = 0;
    fade_control->frames = 120;
    if (func_001E0A38()) {
        task->state = 0x11;
    }

done:
    return 0;
}

static inline void set_caption(Descriptor15Caption *caption, Descriptor15Sequence *sequence, s32 x, s32 y)
{
    u8 *text = D_801B8D00[sequence->index].text;
    caption->x = x;
    caption->y = y;
    caption->alpha = 0;
    caption->text = text;
    caption->kind = D_801B8D00[sequence->index].kind;
}

static inline void start_caption(Descriptor15Sequence *sequence, s32 slot, s32 x, s32 y)
{
    Descriptor15Caption *caption = &sequence->captions[slot];
    caption->flags |= 1;
    set_caption(caption, sequence, x, y);
    sequence->index++;
}

static inline void scroll_caption(Descriptor15Sequence *sequence, s32 index)
{
    Descriptor15Caption *caption = &sequence->captions[index];
    if (caption->flags & 1) {
        s32 alpha = caption->alpha;
        if (--caption->y < 40) {
            alpha -= 7;
            if (alpha < 0) {
                alpha = 0;
            }
        } else if (caption->y < 220) {
            alpha += 5;
            if (alpha > 255) {
                alpha = 255;
            }
        }
        caption->alpha = alpha;
        if (caption->y < -16) {
            caption->flags ^= caption->flags;
        }
    }
}

static inline s16 fade_caption(Descriptor15Interpolation *control, Descriptor15Caption *caption, s16 target)
{
    control->target = target;
    control->frames = 34;
    control->value = &caption->alpha;
    return func_001E0A38();
}

static inline void pause_sequence(Descriptor15Task *task, s16 delay, u16 next)
{
    task->delay = delay;
    task->resume_state = next;
    task->state = 0;
}

s32 func_001E21D4(u16 state, Descriptor15Task *task)
{
    Descriptor15TaskScene *scene = D_801B94B8;
    Descriptor15Interpolation *control = &scene->interpolation;
    Descriptor15Sequence *sequence = (Descriptor15Sequence *)((u8 *)task + 0x18);
    Descriptor15Caption *caption;
    Descriptor15Task *secondary;
    s16 index;
    u8 kind;

    switch (state) {
    case 0x11:
        resource_free(sequence->captions);
        task->callback = 0;
        task->waiting = 0;
        task->next = D_801BA5D8;
        D_801BA5D8 = task - D_801BA6E4;
        D_801B94B8->task = 0;
        break;
    case 0x10:
        sequence->captions = resource_alloc(20 * sizeof(Descriptor15Caption));
        sequence->index = 0;
        D_801BA560 = 4;
        for (index = 0; index < 20; index++) {
            caption = &sequence->captions[index];
            caption->flags ^= caption->flags;
        }
        task->state = 0x100;
        break;
    case 0x100:
        start_caption(sequence, 18, 90, 100);
        sequence->delay = D_801B8D00[sequence->index].delay;
        start_caption(sequence, 19, 87, 125);
        sequence->delay = D_801B8D00[sequence->index].delay;
        pause_sequence(task, 60, 0x101);
        break;
    case 0x101:
        if (fade_caption(control, &sequence->captions[18], 255)) {
            func_001E920C(0);
            func_001E920C(1);
            func_001E920C(2);
            func_001E920C(3);
            pause_sequence(task, 10, 0x102);
        }
        break;
    case 0x102:
        if (fade_caption(control, &sequence->captions[19], 255)) {
            secondary = start_task(func_001E1FA0);
            D_801B94B8->secondary = secondary;
            pause_sequence(task, 80, 0x103);
        }
        break;
    case 0x103:
        if (--sequence->delay <= 0) {
            sequence->delay = 0;
            if (D_801B8D00[sequence->index].text != 0) {
                for (index = 0; index < 20; index++) {
                    caption = &sequence->captions[index];
                    if (caption->flags == 0) {
                        break;
                    }
                    if (index == 19) {
                        caption = sequence->captions;
                    }
                }
                kind = D_801B8D00[sequence->index].kind;
                if (kind == 1) {
                    set_caption(caption, sequence, 75, 240);
                } else if (kind == 2) {
                    set_caption(caption, sequence, 95, 240);
                } else if (kind == 5) {
                    set_caption(caption, sequence, 63, 240);
                }
                caption->flags |= 1;
                sequence->index++;
                sequence->delay = D_801B8D00[sequence->index].delay;
            } else if (D_801B8D00[sequence->index].kind == 7) {
                sequence->index++;
                sequence->delay = D_801B8D00[sequence->index].delay;
                for (index = 18; index < 20; index++) {
                    caption = &sequence->captions[index];
                    kind = D_801B8D00[sequence->index].kind;
                    if (kind == 1) {
                        set_caption(caption, sequence, 75, 120);
                    } else if (kind == 2) {
                        set_caption(caption, sequence, 95, 140);
                    }
                    caption->flags |= 1;
                    sequence->index++;
                }
                task->state = 0x104;
            } else if (D_801B8D00[sequence->index].kind == 0) {
                sequence->index++;
                sequence->delay = 68;
                task->state = 0x105;
            }
        }
        for (index = 0; index < 20; index++) {
            scroll_caption(sequence, index);
        }
        break;
    case 0x104:
        if (--sequence->delay <= 0) {
            sequence->delay = 0;
            fade_caption(control, &sequence->captions[18], 255);
            if (fade_caption(control, &sequence->captions[19], 255)) {
                func_001E920C(D_801BA560++);
                task->state = 0x103;
            }
        }
        for (index = 0; index < 18; index++) {
            scroll_caption(sequence, index);
        }
        break;
    case 0x105:
        if (--sequence->delay <= 0) {
            sequence->delay = 0;
            if (D_801B8D00[sequence->index].text != 0) {
                start_caption(sequence, 10, 70, 240);
                start_caption(sequence, 11, 119, 280);
                caption = &sequence->captions[12];
                caption->flags |= 1;
                caption->text = D_801B8D00[sequence->index].text;
                caption->x = 117;
                caption->y = 430;
                caption->alpha = 0;
                caption->kind = D_801B8D00[sequence->index].kind;
                sequence->index++;
                start_caption(sequence, 13, 99, 450);
                start_caption(sequence, 14, 109, 470);
                sequence->delay = 0;
            } else if (sequence->captions[12].y < 90) {
                sequence->delay = 102;
                task->state = 0x106;
            }
        }
        for (index = 0; index < 20; index++) {
            scroll_caption(sequence, index);
        }
        break;
    case 0x106:
        if (--sequence->delay <= 0) {
            sequence->delay = 0;
            for (index = 12; index < 15; index++) {
                caption = sequence->captions;
                caption += index;
                if (fade_caption(control, caption, 0)) {
                    task->state = 0x11;
                }
            }
        }
        break;
    }
    return 0;
}

static inline void initialize_tasks(void)
{
    Descriptor15Task *task;
    s32 index;

    D_801BA5DA = 3;
    D_801B94BC = resource_alloc(3 * sizeof(Descriptor15Task));
    D_801BA6E4 = D_801B94BC;
    for (index = 0; index < D_801BA5DA; index++) {
        D_801BA6E4[index].callback = 0;
    }
    task = D_801BA6E4;
    for (index = 1; index < D_801BA5DA; index++) {
        task->next = index;
        task++;
    }
    task->next = 0xFFFF;
}

void func_001E2E24(void)
{
    s16 index;
    u8 **records;
    u8 *cursor;
    Descriptor15TaskScene *scene;

    func_001E9138();
    initialize_tasks();
    func_00003564(0, 1, 1, 0x200, 1, 0x800, 0x2000);
    D_801B94B8 = resource_alloc(sizeof(*D_801B94B8));
    bzero(D_801B94B8, sizeof(*D_801B94B8));
    func_001E9170();
    func_0004ef60();
    {
        Descriptor15TaskScene *owner = D_801B94B8;
        void *texture = resource_load_decompressed(0x1DD375A);
        cursor = D_801B93F0;
        owner->fieldD0 = texture;
    }
    scene = D_801B94B8;
    scene->records = resource_alloc(53 * 0x70);
    records = &scene->records;
    for (index = 0; *cursor != 0; index++) {
        u8 *source = func_000507e8((s16)func_00050620(&cursor));
        if (source != 0) {
            memcpy(source, *records + index * 0x70, 0x70);
        } else {
            bzero(*records + index * 0x70, 0x70);
        }
    }
    func_001E0B60();
    func_801AAAC0();
}

void func_001E3004(void)
{
    Descriptor15TaskScene *scene;
    s16 index;

    func_001E91C0();
    scene = D_801B94B8;
    if (scene->fieldD0 != 0) {
        resource_free(scene->fieldD0);
        scene->fieldD0 = 0;
    }
    scene = D_801B94B8;
    if (scene->records != 0) {
        resource_free(scene->records);
        scene->records = 0;
    }
    for (index = 0; index < 4; index++) {
        void **slot = &D_801B94B8->slots[index].data;
        if (*slot != 0) {
            resource_free(*slot);
            *slot = 0;
        }
    }
    func_0004f1bc();
    if (D_801B94BC != 0) {
        resource_free(D_801B94BC);
        D_801B94BC = 0;
    }
    resource_free(D_801B94B8);
    D_801B94B8 = 0;
    func_001E9154();
}

s16 func_001E3104(void)
{
    Descriptor15Task *task;
    s32 index;

    switch (D_801B94B8->state) {
    case 1:
        return -1;
    case 0:
        D_801B94B8->task = 0;
        D_801B94B8->secondary = 0;
        D_801B94B8->state = 2;
        break;
    case 2:
        func_0003fb94(&g_bgm_sound_channel, 16);
        D_801B94B8->task = start_task(func_001E21D4);
        D_801B94B8->state = 4;
        break;
    case 4:
        if (D_801B94B8->task == 0 && D_801B94B8->secondary == 0) {
            D_801B94B8->state = 5;
        }
        break;
    case 5:
        D_801B94B8->state = 1;
        break;
    }
    task = D_801BA6E4;
    for (index = 0; index < D_801BA5DA; index++) {
        if (task->callback != 0) {
            if (task->state >= 0x10) {
                task->callback(task->state, task);
            } else if (task->state == 0 && task->delay != -1) {
                if (--task->delay <= 0) {
                    task->state = task->resume_state;
                }
            }
        }
        task++;
    }
    return 0;
}

void func_001E32E0(Descriptor15Frame *frame)
{
    Descriptor15Task *secondary;
    D_801969B0 = frame->matrices + gCardMatrixCount;
    D_80197178 = frame->vertices + D_800E79E0;
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_801B9508);
    secondary = D_801B94B8->secondary;
    if (secondary != 0) {
        s16 *fade = (s16 *)((u8 *)secondary + 0x18);
        if (fade[0] == 0) {
            func_001E988C(0, fade[4]);
        } else if (fade[5] < 255) {
            func_001E9918(fade[0] - 1, fade[0], 200, fade[5]);
        } else {
            func_001E988C(fade[0], fade[4]);
        }
    }
    gCardMatrixCount += D_801969B0 - (frame->matrices + gCardMatrixCount);
    D_800E79E0 += D_80197178 - (frame->vertices + D_800E79E0);
    func_001E1E78(D_801B94B8->task);
}
