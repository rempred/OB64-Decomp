#include "common/bcopy.h"
#include "common/ob64_runtime_strings.h"
#include "common/types.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/descriptor_15_animation_calls.h"
#include "game/descriptor_15_archive.h"
#include "game/descriptor_15_frame.h"
#include "game/descriptor_15_image_scene.h"
#include "game/descriptor_15_image_slots.h"
#include "game/descriptor_15_indexed_pixels.h"
#include "game/descriptor_15_load_palette.h"
#include "game/descriptor_15_palettes.h"
#include "game/dispatch_view.h"
#include "game/sound_channel_services.h"
#include "game/sound_channel_table.h"

typedef struct {
    u8 kind, number, category, unused;
    u16 value;
    u8 detail[2];
    u8 text[1];
} ImageTextRecord;

static s32 D_801B8B30[][2] = {
    { 20, 34 }, { 20, 24 }, { 12, 24 }, { 16, 40 }, { 16, 40 }, { 16, 40 }
};
static s32 D_801B8B60[][7] = {
    { 0, 2, 5, 6, 12, 0, 0 },
    { 2, 2, 4, 5, 0, 0, 1 },
    { 1, 1, 5, 5, 15, 15, 1 }
};
static s32 D_801B8BB4[7] = { 2, 2, 0, 0, 0, 0, 0 };
static s32 D_801B8BD0[] = { 0, 1, 15 };
static Descriptor15ImageScene *image_scene = 0;
static Descriptor15Archive *image_archive = 0;
static Descriptor15Slot *D_801B8BE4 = 0;
static s32 D_801B8BE8 = -1;
static s32 D_801B8BEC = 0;

/* Keep the slot displacement separate from the images field offset. */
static inline SizeCE **scene_image_slot(s32 index)
{
    Descriptor15ImageScene *scene = image_scene;
    u32 offset = (u32)index * sizeof(scene->images[0]);
    u32 field = (u8 *)scene->images - (u8 *)scene;
    return (SizeCE **)((u8 *)(offset + (u32)scene) + field);
}

extern u8 D_80190CF0[];
extern u8 D_80190CC0[];
extern u8 D_801B8BF0[];
extern char *D_801B8B1C[];
extern char *D_801B8A44[];
extern char D_801B8A3C[];
extern const char D_801B9B8C[]; /* "%s Scene %d" */
extern const char D_801B9B98[]; /* "999:59:59" */
extern const char D_801B9BA4[]; /* "%d:%02d:%02d" */
extern u8 D_801B8C20[];
extern u16 D_800C4B28;
extern u8 D_801B8C78[];
extern u8 D_80187031;
extern s32 D_801BA6F0;
extern s32 D_801BA6EC;
extern u8 D_801BA6E1;
extern SoundChannel g_bgm_sound_channel;
extern SoundChannel g_func_0015DF10_default;
extern SoundChannel D_800EB1F0;
extern u16 D_800E8100;
extern u8 D_801936AA;
extern u16 g_state_slot_status;
extern u16 *D_800C4BBC;
extern u8 D_801B8CF0[];
extern u8 D_801B8C80[];
extern u8 D_801B8C50[];

u32 func_0000ABE0(const u8 *source);
u32 boot_lzss_decompress(u8 *destination, const u8 *source);
void guMtxF2L(float matrix[4][4], void *fixed);
u32 func_001CE0C4(s32 size, u32 width);
void func_001CE174(void *image, u32 textureMemory, u32 tile,
                   int type, int format, int width, int height,
                   int x0, int y0, int x1, int y1, u32 palette,
                   u32 cms, u32 cmt, u32 masks, u32 maskt,
                   u32 shifts, u32 shiftt);
u32 resource_read_header_size(u32 key);
void *resource_dma_read(void *destination, u32 key);
void func_001D01F0(void *set);
void guMtxIdentF(float matrix[4][4]);
void bzero(void *destination, s32 bytes);
s32 rand(void);
u16 func_0004f3c8(s8 *text);
u8 func_0004f2e4(u8 character, s32 alternate);
s32 func_00050620(u8 **cursor);
u8 *func_000507e8(s32 id);
s32 sprintf(char *buffer, const char *format, ...);
void guMtxIdent(void *matrix);
void *boot_resource_probe_dispatch_result_build(s32 id);
void func_001CF960(void);
void func_0004ef60(void);
void func_00051cc0(void);
void boot_resource_probe_dispatch_apply(s32 key);
void func_0003fd74(SoundChannel *channel, s32 duration);
void func_00054d64(s32 key, u16 id, s16 left, s16 top, s16 right, s16 bottom);
void boot_resource_probe_finalize(s32 id);
s32 func_00046694(s32 mask);
void func_00048294(void);
s32 func_0004813c(s32 mask);
void func_000466f4(void);
void boot_resource_probe_dispatch_prepare(s32 id);
void func_00051e10(void);
void func_0004f1bc(void);
void func_001CF9C0(void);

void *func_001DBF70(u32 index)
{
    u8 *result = 0;
    Descriptor15Archive *archive = image_archive;
    u32 offset;
    u32 bytes;
    u8 *source;
    u8 *decoded;

    index--;
    if (archive->signature == 0x4D583300 && index < archive->count) {
        void *directory = archive + 1;
        if (archive->flags & 2) {
            u16 *entry = directory;
            u32 start, end;
            start = entry[index];
            end = entry[index + 1];
            bytes = end - start;
            offset = start;
        } else {
            u32 *entry = directory;
            u32 start, end;
            /* The KMC barrier keeps the range start live through the length calculation. */
            do {
                start = entry[index];
                end = entry[index + 1];
                bytes = end - start;
                offset = start;
            } while (0);
        }
        source = (u8 *)archive + offset;
        if (archive->flags & 1) {
            decoded = resource_alloc(func_0000ABE0(source));
            boot_lzss_decompress(decoded, source);
            result = decoded;
        } else {
            decoded = resource_alloc(bytes);
            memcpy(source, decoded, bytes);
            result = decoded;
        }
    }
    return result;
}

static inline u32 expand_color(u32 pixel)
{
    u32 color;
    color = ((pixel & 0xF800) << 16) | ((pixel & 0x7C0) << 13) | ((pixel & 0x3E) << 10);
    if (pixel & 1) return color | 0xFF;
    return color;
}

static u32 func_001DC064(u8 *pixels, void *palette, s32 format, s32 size, s32 width,
                  s32 height, u32 x, s32 y)
{
    u16 *colors = (u16 *)palette;
    u32 row = func_001CE070(size, width) * y;
    u32 color = 0;

    u8 index;
    switch (format) {
    case 0:
        switch (size) {
        case 2: color = expand_color(*(u16 *)(pixels + (x * 2 + row))); break;
        case 3: color = *(u32 *)(pixels + (x * 4 + row)); break;
        }
        break;
    case 2:
        switch (size) {
        case 0:
            index = pixels[row + (x >> 1)];
            index = (x & 1) ? (index & 15) : (index >> 4);
            color = expand_color(colors[index]);
            break;
        case 1:
            color = expand_color(colors[pixels[row + x]]);
            break;
        }
        break;
    }
    return color;
}

static inline u16 pack_color(u32 color)
{
    return ((color >> 16) & 0xF800) | ((color >> 13) & 0x7C0)
         | ((color >> 10) & 0x3E) | 1;
}

static inline u32 find_color(u16 *palette, u32 count, u32 color)
{
    u32 index;
    u16 packed = pack_color(color);
    for (index = 0; index < count; index++) {
        if (palette[index] == packed) {
            break;
        }
    }
    return index;
}

static inline void write_pixel(void *pixels, void *palette, s32 format, s32 size, s32 width,
                               u32 column, s32 y, u32 color)
{
    u8 *output = pixels;
    u16 *colors = palette;
    u32 row = func_001CE070(size, width) * y;
    switch (format) {
    case 0:
        switch (size) {
        case 2: {
            u16 *destination = (u16 *)(output + (column * 2 + row));

            /* Finish computing the destination before packing the color. */
            do {
                *destination = pack_color(color);
            } while (0);
            break;
        }
        case 3:
            *(u32 *)(output + (column * 4 + row)) = color;
            break;
        }
        break;
    case 2:
        switch (size) {
        case 0: {
            u32 index = find_color(colors, 16, color);
            u32 original = output[row + (column >> 1)];
            u32 nibble;
            if (column & 1) {
                nibble = index & 15;
                original &= 0xF0;
            } else {
                original &= 15;
                nibble = index << 4;
            }
            original |= nibble;
            output[row + (column >> 1)] = original;
            break;
        }
        case 1:
            output[row + column] = find_color(colors, 256, color);
            break;
        }
        break;
    }
}

void func_001DC1CC(SizeCE *destination, SizeCE *source, s32 left, s32 top)
{
    u8 *input = (u8 *)(source + 1);
    u8 *output = (u8 *)(destination + 1);
    u16 *input_palette = (u16 *)first_palette(source);
    u16 *output_palette = (u16 *)first_palette(destination);
    s32 x, y;

    for (y = 0; y < source->h; y++) {
        for (x = 0; x < source->w; x++) {
            u32 color = func_001DC064(input, input_palette, source->unk0[2], source->unk0[3],
                                      source->w, source->h, x, y);
            if (color & 0xFF) {
                write_pixel(output, output_palette, destination->unk0[2], destination->unk0[3],
                            destination->w, left + x, top + y, color);
            }
        }
    }
}

static void func_001DC4D8(void)
{
    Descriptor15ImageScene *scene = image_scene;
    Descriptor15Resources *resources = &scene->animation.resources;
    s32 frame = resources->frame;
    u32 i;
    if (frame < 96) return;
    for (i = 0; i < resources->set->n; i++) {
        Descriptor15Slot *slot = resources->slots[i];
        if (slot == 0) continue;
        if (i >= 40 && i < 49) {
            if ((u32)(frame - 96) < 48) slot->index = 14;
            else if ((u32)(frame - 144) < 12) slot->index = 10;
            else slot->index = 6;
        } else if (i >= 31 && i < 40) {
            slot->index = (u32)(frame - 96) < 60 ? image_scene->color : 6;
        } else if ((i >= 158 && i < 176) || (i >= 176 && i < 194)) {
            if (frame >= 96) slot->index = 6;
        } else if (i >= 49 && i < 67) {
            if ((u32)(frame - 96) < 48) slot->index = 15;
            else if (frame >= 157) slot->index = 7;
            else slot->index = 8;
        } else if (i >= 67 && i < 85) {
            if ((u32)(frame - 96) < 48) slot->index = 15;
            else if (frame >= 157) slot->index = 7;
            else slot->index = 9;
        }
    }
}

s32 func_001DC638(Descriptor15Slot *slot)
{
    Descriptor15ImageScene *scene;
    SizeCE *image;
    s32 *settings;
    s32 index;
    guMtxF2L(slot->transform->matrix, D_801969B0);
    COMBAT_DRAW_PAIR(0xDA380000, (u32)D_801969B0);
    index = slot->index;
    scene = image_scene;
    image = scene->images[index];
    settings = slot->index < 3 ? D_801B8B60[slot->index] : D_801B8BB4;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    if (D_801B8BE8 != settings[6]) {
        if (settings[6]) {
            COMBAT_DRAW_PAIR(0xE200001C, 0x504240);
        } else {
            COMBAT_DRAW_PAIR(0xE200001C, 0x552078);
        }
        D_801B8BE8 = settings[6];
    }
    if (image->unk0[2] == 2) {
        COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
        if (image_scene->values[image_scene->selection] == slot->index) {
            DESCRIPTOR15_LOAD_PALETTE(second_palette(image));
        } else {
            DESCRIPTOR15_LOAD_PALETTE(first_palette(image));
        }
    } else {
        COMBAT_DRAW_PAIR(0xE3001001, 0);
    }
    func_001CE174((u8 *)(image + 1), 0, 0, image->unk0[2], image->unk0[3],
                  func_001CE0C4(image->unk0[3], image->w), image->h,
                  slot->left, 0, slot->right, image->h - 1, 0,
                  settings[0], settings[1], settings[2], settings[3], settings[4], settings[5]);
    if (slot->resource != 0) {
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xDB060038, (u32)slot->resource - 0x80000000u);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xDE000000, 0x0E000000);
    }
    COMBAT_DRAW_PAIR(0xD8380002, 0x40);
    D_801969B0++;
    return 0;
}

static s32 func_001DCA34(s32 index)
{
    if ((u32)(index - 13) < 9) return 13;
    if ((u32)(index - 22) < 9) return 22;
    if ((u32)(index - 31) < 9) return 39;
    if ((u32)(index - 40) < 9) return 48;
    if ((u32)(index - 49) < 18) return 49;
    if ((u32)(index - 67) < 18) return 67;
    if ((u32)(index - 85) < 18) return 102;
    if ((u32)(index - 104) < 18) return 121;
    if ((u32)(index - 122) < 18) return 122;
    if ((u32)(index - 140) < 18) return 140;
    if ((u32)(index - 158) < 18) return 175;
    if ((u32)(index - 176) < 18) return 193;
    return 0;
}

static void func_001DCAFC(SkelCE *set, Descriptor15Transform *transforms, Descriptor15Slot **slots)
{
    s32 index;
    Descriptor15Archive *archive = resource_alloc(resource_read_header_size(0x39FAFC));

    resource_dma_read(archive, 0x39FAFC);
    image_archive = archive;
    for (index = 0; index < set->n; index++) {
        RecCE *record;
        if (slots[index] == 0) {
            continue;
        }
        memset_00023780(slots[index], sizeof(Descriptor15Slot));
        slots[index]->draw = func_001DC638;
        record = &set->recs[index];
        if (record->h6 == 0) {
            continue;
        }
        slots[index]->transform = &transforms[index];
        slots[index]->resource = func_001DBF70(record->h6);
        slots[index]->index = *(u16 *)(record->unk0 + 2);
        slots[index]->field0C = *(u16 *)(record->unk0 + 4);
        if ((u32)index - 13 < 9 || (u32)index - 22 < 9) {
            slots[index]->left = ((u32)index - func_001DCA34(index)) * 16;
            {
                s32 edge = index + 1;
                s32 origin = func_001DCA34(index);
                slots[index]->right = (edge - origin) * 16 - 1;
            }
        } else if ((u32)index - 31 < 9 || (u32)index - 40 < 9) {
            slots[index]->left = (func_001DCA34(index) - index) * 16;
            {
                s32 edge = index - 1;
                s32 origin = func_001DCA34(index);
                slots[index]->right = (origin - edge) * 16 - 1;
            }
        } else if ((u32)index - 85 < 18 || (u32)index - 104 < 18 ||
                   (u32)index - 158 < 18 || (u32)index - 176 < 18) {
            slots[index]->left = (func_001DCA34(index) - index) * 8;
            {
                s32 edge = index - 1;
                s32 origin = func_001DCA34(index);
                slots[index]->right = (origin - edge) * 8 - 1;
            }
        } else if ((u32)index - 49 < 18 || (u32)index - 67 < 18 ||
                   (u32)index - 122 < 18 || (u32)index - 140 < 18) {
            slots[index]->left = ((u32)index - func_001DCA34(index)) * 8;
            {
                s32 edge = index + 1;
                s32 origin = func_001DCA34(index);
                slots[index]->right = (edge - origin) * 8 - 1;
            }
        } else if (index < 13) {
            SizeCE *image = image_scene->images[*(u16 *)(record->unk0 + 2)];
            slots[index]->left = 0;
            slots[index]->right = func_001CE0C4(image->unk0[3], image->w) - 1;
        } else {
            slots[index]->left = 0;
            slots[index]->right = 0;
        }
        slots[index]->top = index;
        slots[index]->bottom = 0;
        if ((u32)index - 158 < 18) {
            slots[index]->index = image_scene->color;
        }
        {
            Descriptor15ImageScene *scene = image_scene;
            Descriptor15Slot *slot = slots[index];
            scene->slots[scene->last_slot++] = slot;
        }
    }
    resource_free(image_archive);
    image_archive = 0;
}

static inline void load_camera(Descriptor15CameraView *view)
{
    Descriptor15CameraData *camera;
    u32 *groups;
    s32 index;

    view->data = func_001CED40(0x395218, 1);
    camera = view->data;
    camera->groups = (u32 **)((u32)camera->groups + (u32)camera);
    camera->view = (float *)((u32)camera->view + (u32)camera);
    *camera->groups = (u32 *)((u32)*camera->groups + (u32)camera);
    groups = *camera->groups;
    for (index = 0; index < 10; index++) {
        if (groups[index] != 0) {
            u32 *entry = (u32 *)(groups[index] + (u32)camera);
            groups[index] = (u32)entry;
            *entry += (u32)camera;
        }
    }
    view->fovy = 12.88f;
    view->near_plane = 100.0f;
    view->far_plane = 500.0f;
    view->eye[0] = camera->view[0];
    view->eye[1] = camera->view[1];
    view->eye[2] = camera->view[2];
    view->at[0] = camera->view[3];
    view->at[1] = camera->view[4];
    view->at[2] = camera->view[5];
}

static inline void fill_slots(SkelCE *set, Descriptor15Slot **out)
{
    u32 index;

    D_801B8BE4 = resource_alloc(set->n * sizeof(*D_801B8BE4));
    for (index = 0; index < set->n; index++) {
        if (set->recs[index].h6 != 0) {
            out[index] = &D_801B8BE4[index];
        } else {
            out[index] = 0;
        }
    }
}

static void func_001DCE74(void)
{
    Descriptor15ImageScene *scene = image_scene;
    Descriptor15Resources *resources = &scene->animation.resources;
    u32 bytes;

    resources->set = func_001CED40(0x395218, 0);
    func_001D01F0(resources->set);
    bytes = resources->set->n * sizeof(Descriptor15Transform) + resources->set->n * sizeof(Descriptor15Slot *);
    if (bytes & 63) {
        bytes = (bytes & ~63u) + 64;
    }
    resources->allocation = resource_alloc(bytes);
    memset_00023780(resources->allocation, bytes);
    resources->transforms = (Descriptor15Transform *)resources->allocation;
    resources->slots = (Descriptor15Slot **)(resources->allocation + resources->set->n * sizeof(Descriptor15Transform));
    fill_slots(resources->set, resources->slots);
    func_001DCAFC(resources->set, resources->transforms, resources->slots);
    guMtxIdentF(scene->animation.root.matrix);
    scene->animation.resources.frame = 10;
    scene->animation.root.scale = 1.0f;
    load_camera(&image_scene->camera);
}

static void func_001DD0C8(void)
{
    Descriptor15ImageScene *scene = image_scene;
    Descriptor15Slot *slot;
    s32 index;

    D_801B8BE8 = -1;
    for (index = 0; index < 7; index++) {
        slot = image_scene->slots[index];
        if ((u32)(scene->animation.resources.frame - 96) < 46) {
            if ((u32)((u16)slot->top - 2) < 2 || slot->top == 6) {
                continue;
            }
        }
        if (slot != 0 && slot->transform->scale != 0.0f) {
            slot->draw(slot);
        }
    }
    for (index = image_scene->last_slot; index >= 7; index--) {
        slot = image_scene->slots[index];
        if (slot != 0 && slot->transform->scale >= 0.8f) {
            slot->draw(slot);
        }
    }
}

SizeCE *func_001DD220(s32 direct_color, s32 alternate)
{
    u8 format = 2, size = 1;
    u32 colors = 256;
    SizeCE *source, *image;

    if (direct_color) {
        format = 0;
        size = 2;
        colors = 0;
    }
    source = alternate ? image_scene->templates[1] : image_scene->templates[0];
    {
        s32 palette_bytes = colors * 2;
        s16 header_bytes = palette_bytes + sizeof(SizeCE);
        image = resource_alloc(func_001CE114(size, source->w, source->h) + header_bytes + palette_bytes);
    }
    image->unk0[0] = '6';
    image->unk0[1] = '4';
    image->unk0[2] = format;
    image->unk0[3] = size;
    image->w = source->w;
    image->h = source->h;
    if (colors != 0) {
        bzero(first_palette(image), 0x400);
        memcpy(first_palette(source), first_palette(image), 0x80);
        memcpy(D_80190CF0, first_palette(image) + 0x100, 8);
        memcpy(first_palette(source), second_palette(image), 0x80);
        memcpy(D_80190CC0, second_palette(image) + 0x100, 8);
        memcpy(source + 1, image + 1, func_001CE114(size, source->w, source->h));
    } else {
        func_001DC1CC(image, source, 0, 0);
    }
    return image;
}

static SizeCE *func_001DD48C(void)
{
    s32 format = 2;
    u32 bytes = func_001CE114(1, 144, 112);
    SizeCE *image = resource_alloc(bytes + 0x408);
    image->unk0[0] = '6';
    image->unk0[1] = '4';
    image->unk0[2] = format;
    image->unk0[3] = 1;
    image->w = 144;
    image->h = 112;
    bzero(image + 1, bytes + 0x600);
    memcpy(D_80190CF0, first_palette(image) + 0x100, 8);
    memcpy(D_80190CC0, second_palette(image) + 0x100, 8);
    memcpy(D_801B8BF0, first_palette(image) + 0x140, 48);
    *(u16 *)(second_palette(image) + 0x106) = 0xE7AF;
    return image;
}

static inline u8 read_index(void *data, u8 size, u16 width, u32 x, u32 y)
{
    u8 *pixels = data;
    u32 row = func_001CE070(size, width) * y;
    u8 color = 0;

    switch (size) {
    case 0:
        color = pixels[row + (x >> 1)];
        if (x & 1) {
            color &= 15;
        } else {
            color >>= 4;
        }
        break;
    case 1:
        color = pixels[row + x];
        break;
    }
    return color;
}

static inline void write_mirrored_index(void *data, u8 size, u16 width,
                                        u32 x, u32 y, u32 index)
{
    s32 color = (u8)index;
    u8 *pixels = data;
    u32 row = func_001CE070(size, width) * y;

    switch (size) {
    case 0: {
        u32 value = pixels[row + (x >> 1)];
        u8 packed;
        if (x & 1) {
            packed = (value & 0xF0) | (color & 15);
        } else {
            packed = (value & 15) | (index << 4);
        }
        pixels[row + (x >> 1)] = packed;
        break;
    }
    case 1:
        pixels[row + x] = color;
        break;
    }
}

static void func_001DD5F0(void)
{
    SizeCE *loaded = func_001CED40(0x39A1B0, 6);
    SizeCE *image;
    SizeCE *source;
    u32 x, y;
    u8 *palette;

    image_scene->templates[0] = loaded;
    if (loaded != 0) {
        image_scene->images[14] = loaded;
    }
    source = image_scene->templates[0];
    image = resource_alloc(func_001CE114(source->unk0[3], source->w, source->h) + 0x208);
    memcpy(source, image, sizeof(SizeCE));
    for (y = 0; y < source->h; y++) {
        for (x = 0; x < source->w; x++) {
            u32 sample;

            sample = read_index(source + 1, image->unk0[3], source->w, x, y);
            if (sample != 0) {
                u32 mirrored = (image->w - x) - 1;
                write_mirrored_index(image + 1, image->unk0[3], image->w, mirrored, y,
                                     sample);
            }
        }
    }
    palette = first_palette(source);
    memcpy(palette, first_palette(image), 0x200);
    image_scene->templates[1] = image;
    if (image != 0) {
        image_scene->images[15] = image;
    }
}

static void func_001DD880(SizeCE *destination, SizeCE *source, s32 left, s32 top)
{
    s32 source_x;
    s32 source_y;
    u8 *source_pixels;
    u8 *destination_pixels;
    s32 x;
    s32 y;

    source_x = (rand() % 2) * 11;
    source_pixels = (u8 *)(source + 1);
    destination_pixels = (u8 *)(destination + 1);
    source_y = (rand() % 8) * 8;
    for (y = 0; y < 8; y++) {
        for (x = 0; x < 11; x++) {
            s32 color = (u8)indexed_pixel(source_pixels, source->unk0[3], source->w,
                                          x + source_x, y + source_y);
            if (color != 0) {
                set_indexed_pixel(destination_pixels, destination->unk0[3], destination->w,
                                  x + left, y + top, color + 0x98);
            }
        }
    }
}

static void func_001DDAB4(void)
{
    SizeCE *source = func_001CED40(0x39A1B0, 16);
    SizeCE *image;
    s32 x, y;
    image = func_001DD220(0, 0);
    {
        u8 *from = first_palette(source);
        memcpy(from, first_palette(image) + 0x130, 16);
        for (y = 0; y < 10; y++) {
            for (x = 0; x < 10; x++) {
                func_001DD880(image, source, (x * 11) + 16, 16 + y * 8);
            }
        }
    }
    image_scene->grids[0] = image;
    if (image != 0) image_scene->images[6] = image;
    image = func_001DD220(0, 1);
    {
        u8 *from = first_palette(source);
        memcpy(from, first_palette(image) + 0x130, 16);
        for (y = 0; y < 10; y++) {
            for (x = 0; x < 10; x++) {
                func_001DD880(image, source, (x * 11) + 16, 16 + y * 8);
            }
        }
    }
    image_scene->grids[1] = image;
    if (image != 0) image_scene->images[7] = image;
    resource_free(source);
}

static inline void write_palette_index(u8 *data, u8 size, u16 width, u32 x, u32 y, u32 index)
{
    u32 color = index;
    u8 *pixels = data;
    u32 row = func_001CE070(size, width) * y;

    switch (size) {
    case 0: {
        u32 value = pixels[row + (x >> 1)];
        u32 nibble;
        if (x & 1) {
            value &= 0xF0;
            nibble = color & 15;
        } else {
            value &= 15;
            nibble = color << 4;
        }
        value |= nibble;
        pixels[row + (x >> 1)] = value;
        break;
    }
    case 1:
        pixels[row + x] = color;
        break;
    }
}

void func_001DDCA4(Descriptor15ImageEntry *entry)
{
    s32 x;
    s32 y;
    s32 top;
    s32 bottom;
    s32 right;
    s32 left;
    SizeCE *source;
    SizeCE *image;
    u8 *input_pixels;
    u8 *pixels;
    u8 *palette;

    source = func_001CED40(0x39A1B0, 10);
    image = entry->image;
    input_pixels = (u8 *)(source + 1);
    pixels = (u8 *)(image + 1);
    top = entry->top;
    bottom = entry->bottom;
    left = entry->left;
    right = entry->right;
    for (y = 0; y < source->h; y++) {
        for (x = 0; x < source->w; x++) {
            s32 color = (u8)indexed_pixel(input_pixels, source->unk0[3], source->w, x, y);
            if (color != 0) {
                u8 index = color + 0x88;
                write_palette_index(pixels, image->unk0[3], image->w, x + left, y + top, index);
                write_palette_index(pixels, image->unk0[3], image->w, right - x, y + top, index);
                write_palette_index(pixels, image->unk0[3], image->w, x + left, bottom - y, index);
                write_palette_index(pixels, image->unk0[3], image->w, right - x, bottom - y, index);
            }
        }
    }
    palette = first_palette(source);
    memcpy(palette, first_palette(image) + 0x110, 16);
    palette = first_palette(source) + 16;
    memcpy(palette, second_palette(image) + 0x110, 16);
    resource_free(source);
}

void func_001DE18C(Descriptor15ImageEntry *entry, s32 index)
{
    SizeCE *source;
    SizeCE *image;
    s32 left;
    s32 top;
    u8 *input_pixels;
    u8 *destination_pixels;
    s32 x;
    s32 y;
    u8 *palette;

    source = func_001CED40(0x39A1B0, index + 11);
    image = entry->image;
    input_pixels = (u8 *)(source + 1);
    destination_pixels = (u8 *)(image + 1);
    left = (entry->right - entry->left - source->w) / 2 + entry->x - 2;
    top = entry->y - 20;
    for (y = 0; y < source->h; y++) {
        for (x = 0; x < source->w; x++) {
            s32 color = (u8)indexed_pixel(input_pixels, source->unk0[3], source->w, x, y);
            if (color != 0) {
                set_indexed_pixel(destination_pixels, image->unk0[3], image->w,
                                  x + left, y + top, color + 0x90);
            }
        }
    }
    palette = first_palette(source);
    memcpy(palette, first_palette(image) + 0x120, 16);
    palette = first_palette(source) + 16;
    memcpy(palette, second_palette(image) + 0x120, 16);
    resource_free(source);
}

static void func_001DE484(SizeCE *image, s32 left, s32 top, u8 *glyph)
{
    s32 x;
    s32 y;
    u8 *destination_pixels = (u8 *)(image + 1);
    for (y = 0; y < 14; y++) {
        for (x = 0; x < 11; x++) {
            s32 color = (u8)indexed_pixel(glyph, 0, 11, x, y);
            if (color != 0) {
                set_indexed_pixel(destination_pixels, image->unk0[3], image->w,
                                  left + x, top + y, (u8)(color - 0x80));
            }
        }
    }
}

static inline s32 next_line(s32 y, s32 spacing)
{
    s32 next_y = y + 14;
    return next_y + spacing;
}

static inline s32 detail_left(u16 width, s32 x, s32 inset)
{
    u32 center = (116 - (s32)width) / 2;
    s32 origin = center + x;
    u32 margin = inset + 6;

    return origin + margin;
}

static inline void load_glyph(s16 code, u32 size, u8 *buffer)
{
    u8 *source;

    if (code >= 0) {
        source = func_000507e8(code);
        if (source != 0) {
            memcpy(source, buffer, size);
            return;
        }
    }
    memset_00023780(buffer, size);
}

#define READ_TEXT_WIDTH(width, line_text) \
    do { \
        (width) = func_0004f3c8((s8 *)(line_text)); \
    } while (0)
#define LOAD_GLYPH(code, size, buffer) \
    do { \
        load_glyph((code), (size), (buffer)); \
    } while (0)

static inline void draw_glyphs(SizeCE *image, u8 *cursor, s32 x, s32 top)
{
    u8 glyph[0x70];
    u8 *buffer;

    if (*cursor) {
        buffer = glyph;
        do {
            u32 advance;
            s16 code;

            advance = (u8)func_0004f2e4(*cursor, 0);
            code = (s16)func_00050620(&cursor);
            LOAD_GLYPH(code, sizeof(glyph), buffer);
            func_001DE484(image, x, top, glyph);
            x += advance;
        } while (*cursor);
    }
}

static inline void draw_missing(s32 x, SizeCE *image, s32 inset, s32 y)
{
    u8 *cursor;
    s32 draw_x, draw_y;
    u16 width;

    do {
        draw_y = y;
    } while (0);
    width = func_0004f3c8((s8 *)D_801B8A3C);
    draw_x = (116 - (s32)width) / 2 + x + inset;
    cursor = (u8 *)D_801B8A3C;
    draw_glyphs(image, cursor, draw_x, draw_y);
}

void func_001DE604(void *source, SizeCE *image, s32 x, s32 y, s32 inset, s32 spacing)
{
    char text[256];
    s32 draw_y, draw_x;
    u8 *line_text;
    u16 width;

    if (source != 0) {
        u8 kind, number;
        u16 value;
        ImageTextRecord *record;

        do {
            line_text = ((ImageTextRecord *)source)->text;
        } while (0);
        READ_TEXT_WIDTH(width, line_text);
        do {
            draw_y = y;
        } while (0);
        draw_x = (116 - (s32)width) / 2 + x + inset;
        draw_glyphs(image, line_text, draw_x, draw_y);

        record = source;
        if (record->category == 0x35) {
            kind = record->kind + 1;
            number = 0;
        } else {
            number = record->number;
            kind = record->kind;
        }
        line_text = (u8 *)D_801B8B1C[kind];
        if (number) {
            sprintf(text, D_801B9B8C, (char *)line_text, number);
        } else {
            strcpy_0002c950((unsigned char *)text, (const unsigned char *)line_text);
        }
        line_text = (u8 *)text;
        READ_TEXT_WIDTH(width, line_text);
        draw_y = next_line(draw_y, spacing);
        draw_x = (116 - (s32)width) / 2 + x + inset;
        draw_glyphs(image, line_text, draw_x, draw_y);

        line_text = (u8 *)D_801B8A44[record->category];
        width = (u16)func_0004f3c8((s8 *)line_text);
        draw_y = next_line(draw_y, spacing);
        draw_x = (116 - (s32)width) / 2 + x + inset;
        draw_glyphs(image, line_text, draw_x, draw_y);

        value = record->value;
        if (value >= 1000) {
            sprintf(text, D_801B9B98, value);
        } else {
            sprintf(text, D_801B9BA4, value, record->detail[0],
                    record->detail[1]);
        }
        line_text = (u8 *)text;
        width = (u16)func_0004f3c8((s8 *)line_text);
        draw_y = next_line(draw_y, spacing);
        draw_x = detail_left(width, x, inset);
        draw_glyphs(image, line_text, draw_x, draw_y);
    } else {
        draw_missing(x, image, inset, y);
    }
}

static void func_001DEB10(s32 index)
{
    Descriptor15ImageEntry *entry = &image_scene->entries[index];
    entry->image = func_001DD220(index >= 3, index < 2);
    entry->x = D_801B8B30[index][0];
    entry->y = D_801B8B30[index][1];
    entry->top = entry->y - 12;
    entry->left = entry->x - 2;
    entry->right = entry->x + 113;
    entry->bottom = entry->y + 74;
    if ((u32)index < 3) {
        func_001DE604(entry->source, entry->image, entry->x, entry->y, 0, 2);
        func_001DDCA4(entry);
        func_001DE18C(entry, index);
    } else {
        SizeCE *base = func_001CED40(0x39A1B0, index + 4);
        SizeCE *left = func_001CED40(0x39A1B0, 14);
        SizeCE *right = func_001CED40(0x39A1B0, 15);
        func_001DC1CC(entry->image, base, entry->x, entry->y);
        func_001DC1CC(entry->image, left, entry->x + 3, entry->y - 36);
        func_001DC1CC(entry->image, right, entry->x + 56, entry->y - 4);
        resource_free(right);
        resource_free(left);
        resource_free(base);
    }
    if (entry->image != 0) {
        *scene_image_slot(index + 8) = entry->image;
    }
}

static inline Descriptor15ImageEntry *entry_at(u32 slot)
{
    Descriptor15ImageScene *scene = image_scene;
    return &scene->entries[slot];
}

static void func_001DECCC(void)
{
    u32 index;

    for (index = 0; index < 3; index++) {
        Descriptor15ImageEntry *entry = &image_scene->entries[index + 6];
        entry->image = func_001DD48C();
        entry->x = D_801B8B30[index][0];
        entry->y = D_801B8B30[index][1];
        entry->top = entry->y - 11;
        entry->bottom = entry->y + 68;
        entry->left = entry->x - 3;
        entry->right = entry->x + 114;
        entry->source = entry_at(index)->source;
        func_001DE604(entry->source, entry->image, entry->x, entry->y, 0, 1);
        func_001DDCA4(entry);
        func_001DE18C(entry, index);
        if (entry->image != 0) {
            *scene_image_slot(index + 16) = entry->image;
        }
    }
}

static void func_001DEE0C(void)
{
    SizeCE *image;

    if ((u32)(image_scene->animation.resources.frame - 96) < 48) {
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8C20);
        image = image_scene->images[16];
        if (image_scene->selection == 0) {
            DESCRIPTOR15_LOAD_PALETTE(second_palette(image));
        } else {
            DESCRIPTOR15_LOAD_PALETTE(first_palette(image));
        }
        func_001CEE8C(image, 15, 10, image->w - 20, image->h - 18, 174, 24);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        image = image_scene->images[17];
        if (image_scene->selection == 1) {
            DESCRIPTOR15_LOAD_PALETTE(second_palette(image));
        } else {
            DESCRIPTOR15_LOAD_PALETTE(first_palette(image));
        }
        func_001CEE8C(image, 15, 1, image->w - 20, image->h - 18, 174, 119);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        image = image_scene->images[18];
        if (image_scene->selection == 2) {
            DESCRIPTOR15_LOAD_PALETTE(second_palette(image));
        } else {
            DESCRIPTOR15_LOAD_PALETTE(first_palette(image));
        }
        func_001CEE8C(image, 9, 1, image->w - 25, image->h - 18, 28, 120);
    }
}

static s32 func_001DF2C0(void)
{
    u32 selection = image_scene->selection;
    if (D_800C4B28 & 0x808) {
        if (selection == 1 && image_scene->values[0] != -1) {
            image_scene->selection = 0;
        }
    } else if (D_800C4B28 & 0x404) {
        if (selection == 0 && image_scene->values[1] != -1) {
            image_scene->selection = 1;
        }
    } else if (D_800C4B28 & 0x101) {
        if (selection == 2 && image_scene->values[image_scene->previous] != -1) {
            image_scene->selection = image_scene->previous;
        }
    } else if (D_800C4B28 & 0x202) {
        if (selection < 2 && image_scene->values[2] != -1) {
            image_scene->previous = selection;
            image_scene->selection = 2;
        }
    }
    return selection != image_scene->selection;
}

static void func_001DF3AC(u32 palette, s32 index)
{
    if (palette < 4) {
        SizeCE *image = *scene_image_slot(index + 16);
        u8 *source;
        if (palette == 0) {
            source = second_palette(image) + 0x110;
        } else {
            source = first_palette(image) + (palette * 16 + 0x130);
        }
        memcpy(source, second_palette(image) + 0x110, 16);
    }
}

static void func_001DF494(void)
{
    Descriptor15ImageScene *scene = image_scene;
    u16 normalization;

    func_000228d0(D_801969B0, &normalization, scene->camera.fovy, 4.0f / 3.0f,
                  scene->camera.near_plane, scene->camera.far_plane, 1.0f);
    COMBAT_DRAW_PAIR(0xDB0E0000, normalization);
    func_000210c0(D_801969B0 + 1, scene->camera.eye[0], scene->camera.eye[1], scene->camera.eye[2],
                  scene->camera.at[0], scene->camera.at[1], scene->camera.at[2], 0.0f, 1.0f, 0.0f);
    guMtxIdent(D_801969B0 + 2);
    COMBAT_DRAW_PAIR(0xDA380007, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380005, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
}

static inline void *entry_source(s32 index)
{
    Descriptor15ImageScene *scene = image_scene;
    u32 offset = (u32)index * sizeof(scene->entries[0]);
    u32 field_offset = (u8 *)scene->entries - (u8 *)scene;
    return ((Descriptor15ImageEntry *)((u8 *)(offset + (u32)scene) + field_offset))->source;
}

static void func_001DF5F4(void)
{
    u32 index;
    u8 *record;
    s32 active;
    s32 color;

    for (index = 0; index < 3; index++) {
        void **destination = &image_scene->entries[index].source;
        void *source = boot_resource_probe_dispatch_result_build(D_801B8BD0[index]);
        *destination = source;
        if (source != 0) image_scene->values[index] = D_801B8C78[index];
        else image_scene->values[index] = -1;
    }
    if (D_80187031 >= 2) D_80187031 = 0;
    if (entry_source(D_80187031) == 0) D_80187031 ^= 1;
    active = image_scene->entries[2].source ? 2 : D_80187031;
    record = entry_source(active);
    color = 11;
    if (record != 0) {
        u8 kind = record[0];
        if (record[2] == 0x35) kind++;
        switch (kind) {
        case 0:
        case 1:
        case 2: color = 11; break;
        case 3: color = 12; break;
        case 4: color = 13; break;
        default: color = 11; break;
        }
    }
    image_scene->color = color;
    image_scene->previous = -1;
    image_scene->selection = -1;
}

void func_001DF788(void)
{
    s32 index;

    func_001CF960();
    func_0004ef60();
    func_00051cc0();
    image_scene = resource_alloc(sizeof(*image_scene));
    bzero(image_scene, sizeof(*image_scene));
    for (index = 0; index < 6; index++) {
        SizeCE *image = func_001CED40(0x39A1B0, index);
        if (image != 0) {
            image_scene->images[index] = image;
        }
    }
    func_001DD5F0();
    func_001DDAB4();
    func_001DF5F4();
    func_001DCE74();
    D_801BA6F0 = 0;
    D_801BA6EC = 0;
    D_801BA6E1 = 0;
    D_801B8BEC = 0;
    boot_resource_probe_dispatch_apply(14);
    func_00003564(0, 2, 1, 0x200, 1, 0x80, 0x3700);
}

static inline s32 selection_color(u8 *record)
{
    s32 color = 11;
    if (record != 0) {
        u8 kind = record[0];
        if (record[2] == 0x35) kind++;
        switch (kind) {
        case 0: case 1: case 2: color = 11; break;
        case 3: color = 12; break;
        case 4: color = 13; break;
        default: color = 11; break;
        }
    }
    return color;
}

static inline s32 scan_records(s32 previous)
{
    s32 found = 0;
    s32 slot = 0;
    Descriptor15ImageScene *owner = image_scene;


    do {
        u8 *record;
        s32 byte_offset;

        /* Keep the entry offset separate from the scene base across the loop. */
        do {
            byte_offset = slot * sizeof(Descriptor15ImageEntry) + ((u8 *)owner->entries - (u8 *)owner);
        } while (0);
        record = ((Descriptor15ImageEntry *)((u8 *)owner + byte_offset))->source;
        if (record != 0) {
            u8 kind = record[0];
            if (record[2] == 0x35) kind++;
            switch (previous - 3) {
            case 0:
                if (kind < 3) found = 1;
                break;
            case 1:
                if (kind == 3) found = 1;
                break;
            case 2:
                if (kind == 4) found = 1;
                break;
            }
        }
        if (found) break;
        ++slot;
    } while (slot < 3);
    return found;
}

s32 func_001DF888(void)
{
    Descriptor15ImageScene *scene = image_scene;
    s32 complete = 0;
    Curve **curves;
    Descriptor15CameraView *camera;
    float time;
    s32 i;

    if (D_801B8BEC != 1) {
        func_001CFE68(scene->animation.resources.frame, (CurveInput *)scene->animation.resources.set,
                     scene->animation.resources.transforms);
        func_001D013C(scene, scene->animation.resources.set,
                      (MtxCE *)scene->animation.resources.transforms);
    }
    camera = &image_scene->camera;
    time = (float)scene->animation.resources.frame / 30.0f;
    curves = (Curve **)camera->data->groups[0];
    if (D_801B8BEC != 1) {
        for (i = 0; i < 3; i++) camera->eye[i] = func_001CFA60(curves[i], time);
        for (i = 0; i < 3; i++) camera->at[i] = func_001CFA60(curves[i + 3], time);
        if (D_801B8BEC != 1) scene->animation.resources.frame++;
    }
    switch (D_801BA6EC) {
    case 0:
        func_800EA6B0(&g_bgm_sound_channel, 4, 10);
        D_801BA6EC = 1;
        break;
    case 1: {
        s32 previous = D_801BA6F0;
        s32 next = previous + 1;
        D_801BA6F0 = next;
        if (next < 4) {
            func_001DEB10(previous);
        } else if (next < 7) {
            s32 found = scan_records(previous);
            if (found) func_001DEB10(D_801BA6F0 - 1);
        } else {
            D_801BA6F0 = 0;
            D_801BA6EC = 2;
        }
        break;
    }
    case 2:
        if (++D_801BA6F0 == 21) {
            D_801BA6F0 = 0;
            D_801BA6EC = 3;
        }
        break;
    case 3:
        if (scene->animation.resources.frame == 95) func_001DECCC();
        else if (scene->animation.resources.frame == 96) {
            s32 active;
            if (D_80187031 >= 2) D_80187031 = 0;
            if (!(*(u8 **)((u32)D_80187031 * sizeof(Descriptor15ImageEntry) + (u32)image_scene + 0xDC))) D_80187031 ^= 1;
            active = image_scene->entries[2].source ? 2 : D_80187031;
            image_scene->selection = active;
            image_scene->previous = active == 2 ? D_80187031 : active;
            D_801BA6EC = 4;
        }
        break;
    case 4:
        D_801B8BEC = 1;
    case 5:
        if (func_001DF2C0()) {
            func_0003fb94(&D_800EB1F0, 2);
            image_scene->color = selection_color((*(u8 **)((u32)image_scene->selection * sizeof(Descriptor15ImageEntry) + (u32)image_scene + 0xDC)));
        }
        if (D_800E8100 & 0x9000) {
            D_801BA6F0 = 0;
            if (D_801B8BD0[image_scene->selection] != 15) {
                D_801BA6EC = 10;
                func_0003fb94(&g_func_0015DF10_default, 0);
            } else if (image_scene->entries[2].source != 0) {
                D_801BA6EC = 6;
                func_0003fb94(&g_func_0015DF10_default, 9);
            }
        }
        break;
    case 6:
        func_00054d64(0x46079, 15, 56, 110, 270, 150);
        D_801BA6EC = 7;
        break;
    case 7:
        if (g_panel_list->fieldD4 == 0) D_801BA6EC = 8;
        else if (g_panel_list->fieldD4 == 1) D_801BA6EC = 9;
        break;
    case 8:
        if (!panel_find_by_id(0x10F)) D_801BA6EC = 10;
        break;
    case 9:
        if (!panel_find_by_id(0x10F)) D_801BA6EC = 4;
        break;
    case 10:
        if (++D_801BA6F0 != 0) {
            func_001DF3AC(D_801BA6F0, image_scene->selection);
            if (D_801BA6F0 == 3) {
                D_801BA6F0 = 3;
                D_801BA6EC = 11;
            }
        }
        break;
    case 11:
        if (--D_801BA6F0 != -1) {
            func_001DF3AC(D_801BA6F0, image_scene->selection);
            if (D_801BA6F0 == 0) {
                D_801BA6EC = 12;
                D_801B8BEC = 0;
                scene->animation.resources.frame = 142;
            }
        }
        break;
    case 12: D_801BA6EC = 13; break;
    case 13:
        if (scene->animation.resources.frame >= *(s32 *)image_scene->animation.resources.set - 50) {
            D_801BA6F0 = 0;
            D_801BA6EC = 14;
        }
        break;
    case 14:
        if (D_801BA6F0 >= 6) {
            func_0003fd74(&g_bgm_sound_channel, 20 - D_801BA6F0);
            D_801BA6EC = 15;
        }
    case 15:
        if (++D_801BA6F0 == 21) D_801BA6EC = 16;
        break;
    case 16:
        if (D_801BA6F0 == 0) {
            D_801BA6EC = 17;
            complete = 1;
        } else D_801BA6F0--;
        break;
    case 17: return 0;
    }
    func_001DC4D8();
    if ((D_800E8100 & 0x4000) && (u32)(D_801BA6EC - 2) < 4) {
        if (D_801BA6EC < 3) D_801BA6F0 = 20 - D_801BA6F0;
        else if (D_801BA6EC >= 4) func_0003fb94(&g_func_0015DF10_default, 1);
        D_801BA6EC = 14;
        D_801BA6E1 = 1;
        D_801B8BEC = 1;
    }
    return complete;
}

void func_001E001C(void)
{
    if (D_801BA6E1 == 0) {
        s32 selection;
        boot_resource_probe_dispatch_apply(D_801B8BD0[image_scene->selection]);
        selection = D_801B8BD0[image_scene->selection];
        if (selection != 15) {
            D_80187031 = selection;
        } else if (func_00046694(0x80) == 0 && image_scene->entries[2].source != 0) {
            boot_resource_probe_finalize(D_801B8BD0[2]);
        }
    }
    if (D_801BA6E1 != 0) {
        g_state_slot_status = 0x8004;
    } else if (image_scene->selection == 2) {
        g_state_slot_status = 3;
        D_800C4BBC[2] = 5;
    } else if (D_801936AA == 0x35) {
        D_800C4BBC[2] = 5;
        func_00048294();
        func_0004813c(1);
        func_000466f4();
        g_state_slot_status = 2;
    } else {
        g_state_slot_status = 0x8005;
    }
}

static inline void draw_fade(s32 alpha)
{
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8C50);
    COMBAT_DRAW_PAIR(0xFA000000, (u8)alpha);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE44FC3BC, 0);
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
}

void func_001E0148(Descriptor15Frame *frame)
{
    D_801969B0 = frame->matrices + gCardMatrixCount;
    D_80197178 = frame->vertices + D_800E79E0;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xDC080008, (u32)D_801B8CF0);
    func_001DF494();
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8C80);
    func_001DD0C8();
    func_001DEE0C();
    switch (D_801BA6EC) {
    case 0:
    case 1:
    case 16:
    case 17:
        draw_fade(255);
        break;
    case 2:
        draw_fade(255 - (s16)(D_801BA6F0 * 255 / 20));
        break;
    case 14:
    case 15:
        draw_fade(255 - (s16)(255 - D_801BA6F0 * 255 / 20));
        break;
    }
    COMBAT_DRAW_PAIR(0xD7000000, 0);
    gCardMatrixCount += D_801969B0 - (frame->matrices + gCardMatrixCount);
    D_800E79E0 += D_80197178 - (frame->vertices + D_800E79E0);
}

static inline void release_resources(Descriptor15Resources *resources)
{
    Descriptor15Slot **slots = resources->slots;
    u32 index;

    for (index = 0; index < resources->set->n; index++) {
        if (slots[index] != 0) {
            resource_free(slots[index]->resource);
            slots[index]->resource = 0;
        }
    }
    resource_free(D_801B8BE4);
    D_801B8BE4 = 0;
    resource_free(resources->allocation);
    resources->allocation = 0;
    resource_free(resources->set);
    resources->set = 0;
}

void func_001E05B4(void)
{
    Descriptor15ImageScene *scene;
    s32 image_index;
    u32 entry_index;

    boot_resource_probe_dispatch_prepare(14);
    release_resources(&image_scene->animation.resources);
    scene = image_scene;
    resource_free(scene->camera.data);
    scene->camera.data = 0;
    for (image_index = 0; image_index < 19; image_index++) {
        if (image_scene->images[image_index] != 0) {
            resource_free(image_scene->images[image_index]);
            image_scene->images[image_index] = 0;
        }
    }
    for (entry_index = 0; entry_index < 3; entry_index++) {
        void **source = &image_scene->entries[entry_index].source;
        if (*source != 0) {
            resource_free(*source);
            *source = 0;
        }
    }
    resource_free(image_scene);
    image_scene = 0;
    func_00051e10();
    func_0004f1bc();
    func_001CF9C0();
}
