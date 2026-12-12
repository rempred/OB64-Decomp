#include "common/bcopy.h"
#include "common/reflect_light.h"
#include "common/types.h"
#include "game/boot_archive_record.h"
#include "game/boot_mode_message_fields.h"
#include "game/combat_draw_commands.h"
#include "game/descriptor_15_animation.h"
#include "game/descriptor_15_animation_calls.h"
#include "game/descriptor_15_frame.h"
#include "game/descriptor_15_image_state.h"
#include "game/dispatch_view.h"
#include "game/sound_channel_services.h"

typedef struct { ResourceArchiveTemplate input, output; } ArchivePair;

typedef struct {
    ReflectLight (*lights)[2];
    Hilite *hilites;
    DispatchMatrix *matrices;
    u8 pad0C[4];
    Loader244Vertex *vertices;
} Descriptor15DrawBuffers;

extern ResourceArchiveTemplate D_801B9B30;
extern CombatDrawCommand D_801B8500[];
extern CombatDrawCommand D_801B8538[];
extern CombatDrawCommand D_801B8568[];
extern ReflectLight *D_801BA6F4;
extern s32 D_801BA6F0;
extern s32 D_801BA6EC;
extern u8 D_801BA6E0;
extern u8 D_801BA6E1;
extern u8 D_801BA70C;
extern u16 D_800E8100;
extern SoundChannel g_bgm_sound_channel;
extern Descriptor15DrawBuffers *g_active_frame_buffers;
extern u16 D_800C4C48;
extern CombatDrawCommand D_801B8498[];
extern CombatDrawCommand D_801B84E0[];
extern CombatDrawCommand D_801B8598[];
extern CombatDrawCommand D_80186610[];

u32 resource_read_header_size(u32 key);
void *resource_alloc(u32 bytes);
void *resource_free(void *allocation);
void *resource_dma_read(void *destination, u32 key);
void *resource_load_decompressed(u32 key);
u32 func_001CE114(s32 size, u32 width, s32 height);
void func_00022428(void *matrix, ReflectLight light[2], float x, float y, float z,
                   float at_x, float at_y, float at_z, float up_x, float up_y, float up_z);
void func_000225d0(void *matrix, float left, float right, float bottom, float top,
                   float near_plane, float far_plane, float scale);
void guTranslate(void *matrix, float x, float y, float z);
void *func_001CED40(s32 archive, s32 index);
void guMtxF2L(float matrix[4][4], void *fixed);
void *func_001CEBE0(s32 archive, s32 index, s32 *size);
void bzero(void *destination, s32 bytes);
void func_001D01F0(void *set);
void func_001CF960(void);
void func_001CF4B4(void);
void *func_001CEAD0(s32 archive);
void guMtxIdentF(float matrix[4][4]);
void func_001CF9C0(void);
void func_0003fd74(SoundChannel *ch, s32 duration);
s32 func_00046694(s32 flags);
void func_001CF588(void);
void guScaleF(float matrix[4][4], float x, float y, float z);
void guMtxCatF(float a[4][4], float b[4][4], float out[4][4]);
void func_001CF8F0(void);
void func_001CFA18(void);

static void func_001D8850(void)
{
    ArchivePair first, second;
    u8 *base = D_801B848C->prefix;
    {
        u32 *directory = resource_alloc(resource_read_header_size(0x32BB3E));
        u32 key, size;
        u8 *source;

        resource_dma_read(directory, 0x32BB3E);
        key = directory[5];
        resource_free(directory);
        size = resource_read_header_size(key);
        source = resource_alloc(size);
        resource_dma_read(source, key);
        if (source[2] == '-' && source[3] == 'l' && source[4] == 'h') {
            first.input = D_801B9B30;
            first.output = D_801B9B30;
            first.input.input.buffer = source;
            first.input.input.size = size;
            boot_resource_archive_load_many(&first.input.input, &first.output.request, 1);
            memcpy(first.output.request.buffer, base, first.output.request.size);
            resource_free(first.output.request.buffer);
            resource_free(first.input.input.buffer);
        }
    }
    {
        u32 *directory = resource_alloc(resource_read_header_size(0x32BB3E));
        u32 key, size;
        u8 *source;

        resource_dma_read(directory, 0x32BB3E);
        key = directory[6];
        resource_free(directory);
        size = resource_read_header_size(key);
        source = resource_alloc(size);
        resource_dma_read(source, key);
        if (source[2] == '-' && source[3] == 'l' && source[4] == 'h') {
            second.input = D_801B9B30;
            second.output = D_801B9B30;
            second.input.input.buffer = source;
            second.input.input.size = size;
            boot_resource_archive_load_many(&second.input.input, &second.output.request, 1);
            memcpy(second.output.request.buffer, base + 0x1000, second.output.request.size);
            resource_free(second.output.request.buffer);
            resource_free(second.input.input.buffer);
        }
    }
    D_801B848C->images[0] = resource_load_decompressed(0x1A90644);
    D_801B848C->images[1] = resource_load_decompressed(0x1A933C4);
}

static void func_001D8ACC(void)
{
    Descriptor15ImageState *state = D_801B848C;
    SizeCE *image = (SizeCE *)state->prefix;

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8500);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (func_001CE114(1, image->w, image->h) + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_001CF3AC(image, 160 - (image->w >> 1), 160);
    image = (SizeCE *)(state->prefix + 0x1000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (func_001CE114(0, image->w, image->h) + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x0703C000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_001CF3AC(image, 205, 147);
    COMBAT_DRAW_PAIR(0xD7000000, 0);
}

static void func_001D8D30(void)
{
    SizeCE *image = D_801B848C->images[0];

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8538);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (func_001CE114(image->unk0[3], image->w, image->h) + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_001CF3AC(image, 0, 0);
    COMBAT_DRAW_PAIR(0xD7000000, 0);
}

void func_001D8E98(void)
{
    SizeCE *image = D_801B848C->images[1];

    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8568);
    COMBAT_DRAW_PAIR(0xE3001001, 0x8000);
    COMBAT_DRAW_PAIR(0xFD100000, (u32)((u8 *)image + (func_001CE114(image->unk0[3], image->w, image->h) + 8)));
    COMBAT_DRAW_PAIR(0xE8000000, 0);
    COMBAT_DRAW_PAIR(0xF5000100, 0x07000000);
    COMBAT_DRAW_PAIR(0xE6000000, 0);
    COMBAT_DRAW_PAIR(0xF0000000, 0x073FC000);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_001CF3AC(image, 0, 0);
    COMBAT_DRAW_PAIR(0xD7000000, 0);
}

static void func_001D9000(void)
{
    Descriptor15ImageState *scene = D_801B848C;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000225d0(D_801969B0, -160.0f, 160.0f, -120.0f, 120.0f, 1.0f, 2000.0f, 1.0f);
    func_00022428(D_801969B0 + 1, D_801BA6F4,
                 scene->eye[0], scene->eye[1], scene->eye[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
    COMBAT_DRAW_PAIR(0xDC08000A, (u32)D_801BA6F4);
    COMBAT_DRAW_PAIR(0xDC08030A, (u32)(D_801BA6F4 + 1));
    D_801BA6F4 += 2;
    guTranslate(D_801969B0 + 2, 0.0f, 20.0f, 0.0f);
    COMBAT_DRAW_PAIR(0xDA380007, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380005, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
}

static void func_001D91CC(void)
{
    Descriptor15ImageState *scene = D_801B848C;

    COMBAT_DRAW_PAIR(0xE7000000, 0);
    func_000225d0(D_801969B0, -160.0f, 160.0f, -120.0f, 120.0f, 1.0f, 2000.0f, 1.0f);
    func_000210c0(D_801969B0 + 1,
                 scene->eye[0], scene->eye[1], scene->eye[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
    guTranslate(D_801969B0 + 2, 0.0f, 20.0f, 0.0f);
    COMBAT_DRAW_PAIR(0xDA380007, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380005, (u32)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
}

static void func_001D9338(void)
{
    u8 *from = 0;
    u8 *to = 0;
    s32 *frame = &D_801B848C->frame;
    s32 plane;

    for (plane = 0; plane < 3; plane++) {
        u8 *out;
        s32 step;
        u8 *pixels;
        s32 index;

        pixels = D_801B8488;
        out = pixels + plane * 0x1000;
        if (*frame < 8) {
            from = pixels + (plane + 6) * 0x1000;
            to = pixels + (plane + 3) * 0x1000;
            step = *frame;
        } else if (*frame < 16) {
            D_801B848C->field110C = 1;
            from = pixels + (plane + 3) * 0x1000;
            to = pixels + (plane + 9) * 0x1000;
            step = *frame - 8;
        } else {
            step = -1;
        }
        if (step >= 0) {
            for (index = 0; index < 0x400; index++) {
                *out = (*to - *from) * step / 8 + *from;
                out++;
                from++;
                to++;
                *out = (*to - *from) * step / 8 + *from;
                out++;
                from++;
                to++;
                *out = (*to - *from) * step / 8 + *from;
                out += 2;
                from += 2;
                to += 2;
            }
        }
    }
    (*frame)++;
}

static inline SizeCE *expand_image(s32 index)
{
    SizeCE *source = func_001CED40(0x32BB3E, index);
    SizeCE *expanded = resource_alloc(func_001CE114(3, 32, 32) + 8);
    u16 *src = (u16 *)(source + 1);
    u32 *dst = (u32 *)(expanded + 1);
    s32 pixel;

    expanded->unk0[0] = '6';
    expanded->unk0[1] = '4';
    expanded->unk0[3] = 3;
    expanded->unk0[2] = 0;
    expanded->w = 32;
    expanded->h = 32;
    for (pixel = 0; pixel < 1024; pixel++) {
        u32 color = *src;
        u32 rgba = ((color & 0xF800) << 16) | ((color & 0x7C0) << 13) | ((color & 0x3E) << 10);
        if (color & 1) {
            rgba |= 255;
        }
        *dst++ = rgba;
        src++;
    }
    resource_free(source);
    return expanded;
}

static void func_001D94A8(void)
{
    u32 bytes = func_001CE114(3, 32, 32);
    SizeCE *image;
    s32 plane;

    image = expand_image(4);
    memcpy(image + 1, D_801B8488 + 0x6000, bytes);
    memcpy(image + 1, D_801B8488 + 0x7000, bytes);
    memcpy(image + 1, D_801B8488 + 0x8000, bytes);
    resource_free(image);
    image = expand_image(1);
    memcpy(image + 1, D_801B8488 + 0x9000, bytes);
    resource_free(image);
    image = expand_image(2);
    memcpy(image + 1, D_801B8488 + 0xA000, bytes);
    resource_free(image);
    image = expand_image(3);
    memcpy(image + 1, D_801B8488 + 0xB000, bytes);
    resource_free(image);
    image = expand_image(0);
    memcpy(image + 1, D_801B8488 + 0x3000, bytes);
    memcpy(image + 1, D_801B8488 + 0x4000, bytes);
    memcpy(image + 1, D_801B8488 + 0x5000, bytes);
    resource_free(image);
    for (plane = 0; plane < 3; plane++) {
        memcpy(D_801B8488 + (plane + 6) * 0x1000, D_801B8488 + plane * 0x1000, bytes);
    }
}

s32 func_001D99DC(Descriptor15Slot *slot)
{
    if (slot->transform->scale != 0.0f) {
        guMtxF2L(slot->transform->matrix, D_801969B0);
        COMBAT_DRAW_PAIR(0xDA380000, (u32)D_801969B0);
        COMBAT_DRAW_PAIR(0xE3001001, 0);
        if (D_801B848C->field110C == 0) {
            COMBAT_DRAW_PAIR(0xFD180000, (u32)(D_801B8488 + slot->index * 0x1000));
            COMBAT_DRAW_PAIR(0xF5180000, 0x07014050);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5181000, 0x00014050);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0007C07C);
            COMBAT_DRAW_PAIR(0xF2000000 | COMBAT_DRAW_FIELD(slot->left * 4, 12, 12)
                             | COMBAT_DRAW_FIELD(slot->top * 4, 0, 12),
                             COMBAT_DRAW_FIELD(slot->right * 4, 12, 12)
                             | COMBAT_DRAW_FIELD(slot->bottom * 4, 0, 12));
            slot->top = (slot->top + 1) & 31;
            slot->bottom = slot->top + 31;
            slot->left = (slot->left + 1) & 31;
            slot->right = slot->left + 31;
        } else {
            COMBAT_DRAW_PAIR(0xFD180000, (u32)(D_801B8488 + slot->index * 0x1000));
            COMBAT_DRAW_PAIR(0xF5180000, 0x07094250);
            COMBAT_DRAW_PAIR(0xE6000000, 0);
            COMBAT_DRAW_PAIR(0xF3000000, 0x073FF080);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xF5181000, 0x00094250);
            COMBAT_DRAW_PAIR(0xF2000000, 0x0007C07C);
        }
        if (slot->resource != 0) {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xDB060038, (u32)slot->resource - 0x80000000u);
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xDE000000, 0x0E000000);
        }
        COMBAT_DRAW_PAIR(0xD8380002, 0x40);
        D_801969B0++;
    }
    return 0;
}

void func_001D9D8C(SkelCE *set, Descriptor15Transform *transforms,
                   Descriptor15Slot **slots)
{
    u32 index;
    u32 resource_count = 0;
    s32 size;

    for (index = 0; index < set->n; index++) {
        RecCE *record;
        if (slots[index] != 0) {
            bzero(slots[index], sizeof(Descriptor15Slot));
            slots[index]->draw = func_001D99DC;
            record = &set->recs[index];
            if (record->h6 != 0) {
                void *source;
                slots[index]->transform = &transforms[index];
                source = func_001CEBE0(0x32CA42, record->h6, &size);
                slots[index]->resource = (void *)(0x80026C00u + resource_count * 0x960);
                memcpy(source, slots[index]->resource, size);
                resource_free(source);
                slots[index]->index = *(u16 *)(record->unk0 + 2);
                slots[index]->field0C = *(u16 *)(record->unk0 + 4);
                slots[index]->left = 0;
                slots[index]->right = slots[index]->left + 31;
                slots[index]->top = 0;
                slots[index]->bottom = slots[index]->top + 31;
                resource_count++;
            }
        }
    }
}

void func_001D9EF0(void)
{
    Descriptor15Animation *animation;
    Descriptor15Resources *resources;
    u32 bytes;

    func_001CF960();
    func_001CF4B4();
    bzero(D_801B8488, 0x70800);
    D_801B848C->eye[0] = 0.0f;
    D_801B848C->eye[1] = 0.0f;
    D_801B848C->eye[2] = 500.0f;
    func_001D8850();
    func_001D94A8();
    D_801B8490 = resource_alloc(sizeof(Descriptor15Animation));
    bzero(D_801B8490, sizeof(Descriptor15Animation));
    animation = D_801B8490;
    resources = &animation->resources;
    resources->set = func_001CEAD0(0x32B48A);
    func_001D01F0(resources->set);
    bytes = resources->set->n * sizeof(Descriptor15Transform) + resources->set->n * sizeof(Descriptor15Slot *);
    if (bytes & 63) {
        bytes = (bytes & ~63u) + 64;
    }
    resources->allocation = (u8 *)0x80025C00;
    bzero(resources->allocation, bytes);
    resources->transforms = (Descriptor15Transform *)resources->allocation;
    resources->slots = (Descriptor15Slot **)(resources->allocation + resources->set->n * sizeof(Descriptor15Transform));
    func_001D0348(resources->set, (void **)resources->slots);
    func_001D9D8C(resources->set, resources->transforms, resources->slots);
    guMtxIdentF(animation->root.matrix);
    resources->frame = 0;
    animation->root.scale = 1.0f;
    D_801BA6F0 = 0;
    D_801BA6EC = 0;
    D_801BA6E1 = 0;
    D_801BA70C = 0;
    D_801BA6E0 = 0;
    D_801B848C->field1114 = 0;
    D_801B848C->field1116 = 0;
    D_801B848C->field1118 = 2.0f;
    func_00003564(0, 2, 1, 0x10, 1, 1, 0x1000);
}

void func_001DA098(void)
{
    Descriptor15Resources *list;
    Descriptor15Slot **slot;
    u32 index;

    bzero(D_801B8488, 0x70800);
    list = &D_801B8490->resources;
    slot = list->slots;
    for (index = 0; index < list->set->n; index++) {
        if (slot[index] != 0) {
            resource_free(slot[index]);
            slot[index] = 0;
        }
    }
    resource_free(list->set);
    resource_free(D_801B8490);
    D_801B8490 = 0;
    resource_free(D_801B848C->images[0]);
    D_801B848C->images[0] = 0;
    resource_free(D_801B848C->images[1]);
    D_801B848C->images[1] = 0;
    func_001CF9C0();
}

static inline void reduce_opacity(void)
{
    Descriptor15ImageState *scene = D_801B848C;
    scene->field1114 -= 32;
    if (scene->field1114 < 0) scene->field1114 = 0;
}

static inline void draw_animation(Descriptor15Animation *animation)
{
    float matrix[4][4];
    func_001CFE68(animation->resources.frame, (CurveInput *)animation->resources.set, animation->resources.transforms);
    guScaleF(matrix, D_801B848C->field1118, D_801B848C->field1118, D_801B848C->field1118);
    guMtxCatF(matrix, animation->root.matrix, matrix);
    func_001D013C(matrix, animation->resources.set, (MtxCE *)animation->resources.transforms);
}

s32 func_001DA180(void)
{
    Descriptor15ImageState *scene;
    Descriptor15Animation *current;
    s32 last;
    switch (D_801BA6EC) {
    case 0:
        D_801BA6E0 = 1;
        D_801BA6F0 = 0;
        D_801BA6EC++;
        break;
    case 2:
        if (++D_801BA6F0 == 91) {
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        break;
    case 3:
        D_801BA6EC++;
        break;
    case 4:
        if (D_801B848C->field1114 == 0) {
            D_801BA6E0 = 0;
            D_801BA6F0 = 0;
            D_801B848C->field1114 = 0;
            D_801BA6EC++;
        }
        reduce_opacity();
        break;
    case 5:
        D_801BA70C = 1;
        D_801BA6F0 = 0;
        D_801BA6EC++;
        break;
    case 1:
    case 6:
        scene = D_801B848C;
        if (scene->field1114 == 255) {
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        scene->field1114 += 32;
        if (scene->field1114 > 255) scene->field1114 = 255;
        break;
    case 7:
        if (++D_801BA6F0 == 181) {
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        break;
    case 8:
        D_801BA6EC++;
        break;
    case 9:
        if (D_801B848C->field1114 == 0) {
            D_801BA70C = 0;
            D_801BA6F0 = 0;
            D_801B848C->field1114 = 255;
            D_801BA6EC++;
        }
        reduce_opacity();
        break;
    case 10:
        D_801BA6E1 = 1;
        D_801BA6EC++;
        break;
    case 11:
        draw_animation(D_801B8490);
        current = D_801B8490;
        if (++current->resources.frame == 50) func_0003fb94(&g_bgm_sound_channel, 52);
        {
            s32 frame;
            SkelCE *set;
            set = D_801B8490->resources.set;
            frame = current->resources.frame;
            last = *(s32 *)set;
            if (frame >= last) {
                current->resources.frame = last;
                D_801BA6EC++;
            }
        }
        break;
    case 12:
        if (++D_801BA6F0 == 9) {
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        break;
    case 13:
        func_001D9338();
        if (++D_801BA6F0 == 65) D_801BA6EC++;
        {
            Descriptor15ImageState *state = D_801B848C;
            state->field1116 = (u16)D_801B848C->field1116 + 32;
            if (state->field1116 > 255) state->field1116 = 255;
        }
        break;
    case 14:
        if (D_801B848C->field1114 == 0) {
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        reduce_opacity();
        break;
    case 15:
        if (++D_801BA6F0 != 1) {
            func_001CF588();
            D_801BA6E1 = 0;
            D_801BA6F0 = 0;
            D_801BA6EC++;
        }
        break;
    case 16:
        if (++D_801BA6F0 == 4) return 1;
        break;
    }
    if (func_00046694(2)) {
        if ((u32)(D_801BA6EC - 11) < 3 && D_800E8100) {
            func_0003fd74(&g_bgm_sound_channel, 10);
            D_801BA6EC = 14;
        }
    }
    return 0;
}

static inline void emit_fade(s32 opacity, s32 full)
{
    if (opacity != full) {
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B84E0);
        COMBAT_DRAW_PAIR(0xFA000000, 0xFF & (full - opacity));
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80186610);
    }
}

static inline void draw_slots(Descriptor15Animation *animation)
{
    u32 i;

    for (i = 0; i < animation->resources.set->n; i++) {
        Descriptor15Slot *slot = animation->resources.slots[i];
        if (slot != 0) {
            slot->draw(slot);
        }
    }
}

static inline void begin_frame(u32 vertex_index)
{
    Descriptor15DrawBuffers *frame = g_active_frame_buffers;
    Loader244Vertex *vertices;
    ReflectLight *lights;
    u32 light_offset;
    vertices = frame->vertices;
    D_801969B0 = frame->matrices + gCardMatrixCount;
    light_offset = D_800C4C48 * sizeof(*frame->lights);
    lights = frame->lights[0];
    D_80197178 = vertices + vertex_index;
    D_801BA6F4 = (ReflectLight *)((u8 *)lights + light_offset);
}

void func_001DA5CC(void)
{
    Descriptor15DrawBuffers *frame;

    begin_frame(D_800E79E0);
    func_001CF8F0();
    if (D_801BA6E1) {
        func_001CFA18();
        if (D_801B848C->field1116) {
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8498);
            COMBAT_DRAW_PAIR(0xDE000000, (u32)D_80186610);
            func_001D8ACC();
        }
        if (D_801BA6EC < 14) emit_fade(D_801B848C->field1116, 255);
        if (D_801B848C->field110C == 0) func_001D9000();
        else func_001D91CC();
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801B8598);
        if (D_801B848C->field110C == 0) {
            COMBAT_DRAW_PAIR(0xE7000000, 0);
            COMBAT_DRAW_PAIR(0xD9FFFFFF, 0x40000);
            COMBAT_DRAW_PAIR(0xD7000002, 0x07C007C0);
            COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFCF87C);
        }
        draw_slots(D_801B8490);
        COMBAT_DRAW_PAIR(0xD7000000, 0);
        if (D_801BA6EC >= 14) emit_fade(D_801B848C->field1114, 255);
    } else if (D_801BA70C) {
        func_001CFA18();
        func_001D8D30();
        if ((D_801BA6EC == 6) | (D_801BA6EC == 9)) emit_fade(D_801B848C->field1114, 255);
    } else if (D_801BA6E0) {
        func_001CFA18();
        func_001D8E98();
        if ((D_801BA6EC == 1) | (D_801BA6EC == 4)) emit_fade(D_801B848C->field1114, 255);
    }
    frame = g_active_frame_buffers;
    gCardMatrixCount += D_801969B0 - (frame->matrices + gCardMatrixCount);
    D_800E79E0 += D_80197178 - (frame->vertices + D_800E79E0);
    D_800C4C48 += ((u8 *)D_801BA6F4 - ((u8 *)frame->lights[0] + D_800C4C48 * sizeof(*frame->lights))) >> 5;
}
