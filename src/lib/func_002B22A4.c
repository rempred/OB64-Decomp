#include "game/dispatch_transform.h"
#include "game/loader_2447a0_texture.h"

extern const double D_80243C90;
extern u8 *D_8022A970;
extern void *resource_alloc(u32 bytes);
extern void func_002B5044(void *image, s8 format, s8 size, s16 width, u16 height);
extern s32 func_0029BA30(s32 pixel);
extern void func_002B25DC(u32 *pixels, s32 width, s32 height, s32 radius_x, s32 radius_y,
                          s32 center_alpha, s32 max_alpha);
extern void func_002B24F0(u32 *pixels, s32 width, s32 height);

void *func_002B22A4(s32 unused, s32 alpha)
{
    TextureHeader *source;
    TextureHeader *image;
    s32 width;
    s32 height;
    s32 row;
    s32 column;
    const u8 *source_pixels;
    u32 *pixels;
    s32 texture_width;
    double scaled_width;
    float radius_x;
    float radius_y;

    D_8022A970[0x83D] = alpha;
    source = *(TextureHeader **)(D_8022A970 + 0x4C);
    *(TextureHeader **)(D_8022A970 + 0x50) = source;
    width = source->width >> 1;
    height = source->height >> 1;
    image = resource_alloc(height * func_00201E38(3, width) + 8);
    *(TextureHeader **)(D_8022A970 + 0x4C) = image;
    func_002B5044(image, 0, 3, width, height);
    pixels = (u32 *)(image + 1);
    image->first[0] = '7';
    source_pixels = (const u8 *)(source + 1);

    for (row = 0; row < height; row++) {
        u32 *out;
        const u16 *in;
        u32 stride;

        column = 0;
        out = pixels + ((row * func_00201E38(3, width)) >> 2);
        stride = func_00201E38(2, source->width) << 1;
        /* Both scopes affect how KMC weights the input cursor across calls. */
        do {
            do {
                in = (const u16 *)(source_pixels + row * stride);
                for (; column < width; column++) {
                    *out++ = func_0029BA30(*in);
                    in += 2;
                }
            } while (0);
        } while (0);
    }

    pixels = (u32 *)(image + 1);
    texture_width = func_00201E9C(3, width);
    scaled_width = texture_width;
    if (texture_width < 0)
        scaled_width += D_80243C90;
    radius_x = (float)scaled_width * 0.5f;
    radius_y = (float)height * 0.58f;
    func_002B25DC(pixels, func_00201E9C(3, width), height, radius_x, radius_y, 400, alpha);

    /* End the first use so KMC recomputes the pixel address for this call. */
    pixels = 0;
    pixels = (u32 *)(image + 1);
    func_002B24F0(pixels, func_00201E9C(3, width), height);
    return image;
}
