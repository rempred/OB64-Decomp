#include "game/boot_command_stream.h"
#include "game/class_sprite.h"

typedef struct {
    u16 sprite[2];
    u8 flags;
} ClassSpriteInfo;

extern ClassSpriteInfo g_class_sprite_table[];

unsigned int D_8009DAF4(unsigned int handle);
void *D_8009DBB8(void *dst, unsigned int handle);
void *D_8009DD38(unsigned int handle);
void *func_00001330(unsigned int size);
void *func_000016C4(void *p);

void *class_load_sprite(u8 class_id, u8 variant, u16 **out_pixels)
{
    u32 *handles = func_00001330(D_8009DAF4(0x1DFB6EA));
    u16 key;
    s32 resource_index;
    s32 palette_index;
    u8 *chunk;
    u32 *entry;
    if (variant == 0) {
        key = g_class_sprite_table[class_id].sprite[0];
        resource_index = key >> 3;
    } else {
        key = g_class_sprite_table[class_id].sprite[1];
        resource_index = key >> 3;
    }
    palette_index = key & 7;
    D_8009DBB8(handles, 0x1DFB6EA);
    resource_index *= 4;
    /* KMC keeps the scaled resource_index first when both address operands are words. */
    entry = (u32 *)(resource_index + (u32)handles);
    if (D_8009DAF4(*entry) != 0) {
        chunk = D_8009DD38(*entry);
        *out_pixels = (u16 *)(chunk + (palette_index * 0xA0 + 0x780));
    } else {
        chunk = 0;
        *out_pixels = 0;
    }
    func_000016C4(handles);
    return chunk;
}

void *func_00045bec(unsigned int identity, unsigned int variant, void **palette)
{
    u16 key;
    unsigned char *texture;
    unsigned int resource_index, palette_index;
    if ((unsigned char)variant == 0) {
        key = g_class_sprite_table[(unsigned char)identity].sprite[0];
    } else {
        key = g_class_sprite_table[(unsigned char)identity].sprite[1];
    }
    resource_index = key >> 3;
    palette_index = key & 7;
    if (key) {
        texture = boot_command_stream_dispatch(0x01DFB6EA, resource_index, -10);
        *palette = texture + (palette_index * 0xA0 + 0x780);
    } else {
        texture = 0;
        *palette = 0;
    }
    return texture;
}
