#include "common/bcopy.h"
#include "game/combat_draw_commands.h"
#include "game/ovl01_sprite.h"

typedef struct {
    u8 magic0, magic1, field_02, flags;
    u16 width, height;
} ImageHeader;

typedef struct {
    u8 magic[2], field02, format;
    u16 width, height;
} SpriteImage;

extern u16 *D_8019A798;
extern void *D_8019A790;
extern void *D_8019A794;
extern u8 D_80187C59[][72];
extern u8 D_8019A570[];

u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);
void *func_00001330(unsigned int);
void *func_000016C4(void *ptr);
extern void *resource_free(void *resource);
void *resource_alloc(u32);
s32 equipment_get_element(s32);
void *resource_load_decompressed(u32);
u32 resource_read_header_size(u32);
void *resource_dma_read(void *, u32);
void bzero(void *, s32);

void func_0006e810(void) {
    u16 *tmp = func_00001330(D_8009DAF4(0x315736));
    u32 o;
    D_8009DBB8(tmp, 0x315736);
    D_8019A798 = func_00001330(tmp[0x16 / 2]);
    bcopy(tmp, D_8019A798, tmp[0x16 / 2]);
    o = D_8019A798[0];
    D_8019A790 = (u8 *)D_8019A798 + o;
    o = D_8019A798[2];
    D_8019A794 = (u8 *)D_8019A798 + o;
    func_000016C4(tmp);
}

void func_0006e8a8(void)
{
    resource_free(D_8019A798);
    D_8019A798 = 0;
}

u8 *func_0006e8d4(u8 *t, u32 page) {
    u32 w;
    s32 h;
    u32 pix;
    u32 sub;
    u32 off;
    u32 i;
    u8 *e;
    u8 f;
    u8 g;
    if (t == ((void *)0)) {
        return ((void *)0);
    }
    f = t[3];
    w = *(u16 *)(t + 4);
    h = *(u16 *)(t + 6);
    if (f & 2) {
        pix = ((w + 3) >> 2 << 4) * h;
        sub = 0;
    } else if (f & 4) {
        pix = ((w + 7) >> 3 << 3) * h;
        if (f & 1) {
            sub = ((w + 15) >> 4 << 3) * h;
        } else {
            sub = pix;
        }
    } else {
        pix = ((w + 3) >> 2 << 3) * h;
        if (f & 1) {
            sub = ((w + 15) >> 4 << 3) * h;
        } else {
            sub = ((w + 7) >> 3 << 3) * h;
        }
    }
    off = 8;
    e = t + 8;
    for (i = 0; i < t[2]; i++) {
        if (i == page) {
            return e;
        }
        g = e[3];
        off += 8;
        if (g & 1) {
            off += pix;
        }
        if (g & 2) {
            off += sub;
        }
        if (g & 4) {
            off += 0x200;
        }
        e = t + off;
    }
    return ((void *)0);
}

u8 *func_0006e9f8(u8 *descriptor, u32 page)
{
    u32 width, height, pitch;
    u8 *entry = func_0006e8d4(descriptor, page);

    if (!entry) return 0;
    width = *(u16 *)(descriptor + 4);
    height = *(u16 *)(descriptor + 6);
    if (entry[3] & 2) {
        if (entry[3] & 1) {
            if (descriptor[3] & 2) pitch = ((width + 3) >> 2) << 4;
            else if (descriptor[3] & 4) pitch = ((width + 7) >> 3) << 3;
            else pitch = ((width + 3) >> 2) << 3;
            return entry + (8 + pitch * height);
        }
        return entry + 8;
    }
    return 0;
}

u8 *func_0006eaa4(u8 *desc, u32 index) {
    u32 w = *(u16 *)(desc + 4);
    u32 h = *(u16 *)(desc + 6);
    u8 *tex = func_0006e8d4(desc, index);
    u32 off;
    if (tex == ((void *)0)) {
        return ((void *)0);
    }
    off = 8;
    if (tex[3] & 1) {
        if (desc[3] & 2) {
            off = h * (((w + 3) >> 2) << 4) + 8;
        } else if (desc[3] & 4) {
            off = h * (((w + 7) >> 3) << 3) + 8;
        } else {
            off = h * (((w + 3) >> 2) << 3) + 8;
        }
    }
    if (tex[3] & 2) {
        if (desc[3] & 1) {
            off += h * (((w + 15) >> 4) << 3);
        } else {
            off += h * (((w + 7) >> 3) << 3);
        }
    }
    if (tex[3] & 4) {
        return tex + off;
    }
    return ((void *)0);
}

u8 *func_0006eb9c(u8 *t, u32 index) {
    u8 f = t[3];
    u32 w = *(u16 *)(t + 4);
    u32 h = *(u16 *)(t + 6);
    s32 pitch;
    s32 subPitch;
    s32 texBytes;
    s32 subBytes;
    s32 size;
    u8 *e;
    s32 dsize;
    u8 *out;
    u8 *base;
    u8 *hdr;
    u8 g;
    u32 x;
    u32 y;
    u16 half;
    if (f & 2) {
        pitch = ((u32)(w + 3) >> 2) * 16;
        subPitch = 0;
    } else if (f & 4) {
        pitch = ((u32)(w + 7) >> 3) * 8;
        if (f & 1) {
            subPitch = ((u32)(w + 15) >> 4) * 8;
        } else {
            subPitch = pitch;
        }
    } else {
        pitch = ((u32)(w + 3) >> 2) * 8;
        if (f & 1) {
            subPitch = ((u32)(w + 15) >> 4) * 8;
        } else {
            subPitch = ((u32)(w + 7) >> 3) * 8;
        }
    }
    texBytes = pitch * h;
    e = func_0006e8d4(t, index);
    subBytes = subPitch * h;
    if (index == e[2]) {
        g = e[3];
        size = 0x10;
        if (g & 1) {
            size = texBytes + 0x10;
        }
        if (g & 2) {
            size += subBytes;
        }
        if (g & 4) {
            size += 0x200;
        }
        out = func_00001330(size);
        bcopy(t, out, 8);
        out[2] = 1;
        bcopy(e, out + 8, size - 8);
        out[10] = 0;
        return out;
    }
    base = func_0006eb9c(t, e[2]);
    g = e[3];
    dsize = 0x10;
    if (g & 1) {
        dsize = texBytes + 0x10;
    }
    if (g & 2) {
        dsize += subBytes;
    }
    if (g & 4) {
        dsize += 0x200;
    }
    out = func_00001330(dsize);
    bcopy(t, out, 8);
    hdr = out + 8;
    out[2] = 1;
    bcopy(e, hdr, 8);
    out[10] = 0;
    f = t[3];
    if (f & 2) {
        u8 *src;
        u8 *prev;
        u8 *dst;
        { u8 *_e = func_0006e8d4(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        { u8 *_e = func_0006e8d4(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        { u8 *_e = func_0006e8d4(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) {
                ((u32 *)dst)[x] = ((u32 *)prev)[x] ^ ((u32 *)src)[x];
            }
            dst += pitch;
            prev += pitch;
            src += pitch;
        }
    } else if (f & 4) {
        u8 *src;
        u8 *ssrc;
        u8 *prev;
        u8 *sprev;
        u8 *dst;
        u8 *sdst;
        { u8 *_e = func_0006e8d4(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        ssrc = D_80197F08(t, index);
        { u8 *_e = func_0006e8d4(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        sprev = D_80197F08(base, 0);
        { u8 *_e = func_0006e8d4(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
        sdst = D_80197F08(out, 0);
        g = hdr[3];
        if (g & 1) {
            if (g & 8) {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        dst[x] = src[x];
                    }
                    dst += pitch;
                    src += pitch;
                }
            } else {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        dst[x] = prev[x] - src[x];
                    }
                    dst += pitch;
                    prev += pitch;
                    src += pitch;
                }
            }
        }
        if (hdr[3] & 2) {
            if (t[3] & 1) {
                half = (w + 1) >> 1;
                for (y = 0; y < h; y++) {
                    for (x = 0; x < half; x++) {
                        u8 hi = ((sprev[x] & 0xF0) - (ssrc[x] & 0xF0)) & ~0xF;
                        u8 lo = ((sprev[x] & 0xF) - (ssrc[x] & 0xF)) & 0xF;
                        sdst[x] = lo | hi;
                    }
                    sdst += subPitch;
                    sprev += subPitch;
                    ssrc += subPitch;
                }
            } else {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        sdst[x] = sprev[x] - ssrc[x];
                    }
                    sdst += subPitch;
                    sprev += subPitch;
                    ssrc += subPitch;
                }
            }
        }
        if (hdr[3] & 4) {
            bcopy(func_0006eaa4(t, index), func_0006eaa4(out, 0), 0x200);
        }
    } else if (!(f & 6)) {
        u8 *src;
        u8 *ssrc;
        u8 *prev;
        u8 *sprev;
        u8 *dst;
        u8 *sdst;
        { u8 *_e = func_0006e8d4(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        ssrc = D_80197F08(t, index);
        { u8 *_e = func_0006e8d4(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        sprev = D_80197F08(base, 0);
        { u8 *_e = func_0006e8d4(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
        sdst = D_80197F08(out, 0);
        g = hdr[3];
        if (g & 1) {
            if (g & 8) {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        ((u16 *)dst)[x] = ((u16 *)src)[x];
                    }
                    dst += pitch;
                    src += pitch;
                }
            } else {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        ((u16 *)dst)[x] = ((u16 *)prev)[x] - ((u16 *)src)[x];
                    }
                    dst += pitch;
                    src += pitch;
                    prev += pitch;
                }
            }
        }
        if (hdr[3] & 2) {
            if (t[3] & 1) {
                half = (w + 1) >> 1;
                for (y = 0; y < h; y++) {
                    for (x = 0; x < half; x++) {
                        u8 hi = ((sprev[x] & 0xF0) - (ssrc[x] & 0xF0)) & ~0xF;
                        u8 lo = ((sprev[x] & 0xF) - (ssrc[x] & 0xF)) & 0xF;
                        sdst[x] = lo | hi;
                    }
                    sdst += subPitch;
                    sprev += subPitch;
                    ssrc += subPitch;
                }
            } else {
                for (y = 0; y < h; y++) {
                    for (x = 0; x < w; x++) {
                        sdst[x] = sprev[x] - ssrc[x];
                    }
                    sdst += subPitch;
                    sprev += subPitch;
                    ssrc += subPitch;
                }
            }
        }
    }
    func_000016C4(base);
    return out;
}

static u32 func_0006f47c(u32 rgba) {
    s32 g = (rgba >> 16) & 0xFF;
    s32 r;
    s32 b = (rgba >> 8) & 0xFF;
    u32 a = rgba & 0xFF;
    s32 max = rgba >> 24;
    if (max < g) {
        max = g;
    }
    if (max < b) {
        max = b;
    }
    if (max < 128) {
        r = max * 112 / 128 + 24;
        g = max * 112 / 128 + 28;
        b = max * 96 / 128 + 8;
    } else {
        r = max * 80 / 128 + 56;
        g = max * 80 / 128 + 60;
        b = max * 80 / 128 + 40;
    }
    r <<= 8;
    return (((u32)r << 16) + ((u32)g << 16) + ((u32)b << 8)) | a;
}

static inline u8 *primary_data(ImageHeader *header)
{
    ImageHeader *record = (ImageHeader *)func_0006e8d4((u8 *)header, 0);
    if (record == 0) return 0;
    if (record->flags & 1) return (u8 *)(record + 1);
    return 0;
}

static inline u32 expand_pixel(u32 pixel)
{
    u32 result = ((u32)(pixel & 0xF800) << 16)
               | ((u32)(pixel & 0x07C0) << 13);
    result |= (pixel & 0x003E) << 10;
    if (pixel & 1) result |= 0xFF;
    return result;
}

static inline u32 expand_alpha(u32 pixel, u32 alpha)
{
    u32 result = ((u32)(pixel & 0xF800) << 16)
               | ((u32)(pixel & 0x07C0) << 13)
               | ((u32)(pixel & 0x003E) << 10);
    result |= alpha;
    return result;
}

u8 *func_0006f53c(u8 *input, u32 page, u16 *table, u8 *attribute)
{
    ImageHeader *source = (ImageHeader *)func_0006eb9c(input, page);
    s32 color_pitch;
    u32 width, height;
    s32 output_pitch, alpha_pitch;
    ImageHeader *result;
    s32 output_bytes;
    u32 *destination;
    u32 x, y;

    if (source == 0) return 0;
    if (attribute != 0) *attribute = ((u8 *)source)[12];
    width = source->width;
    height = source->height;
    output_pitch = ((width + 3) >> 2) * 16;
    output_bytes = output_pitch * (s32)height;
    if (source->flags & 2) {
        color_pitch = output_pitch;
        alpha_pitch = 0;
    } else if (source->flags & 4) {
        color_pitch = ((width + 7) >> 3) * 8;
        if (source->flags & 1) alpha_pitch = ((width + 15) >> 4) * 8;
        else alpha_pitch = color_pitch;
    } else {
        color_pitch = ((width + 3) >> 2) * 8;
        if (source->flags & 1) alpha_pitch = ((width + 15) >> 4) * 8;
        else alpha_pitch = ((width + 7) >> 3) * 8;
    }
    result = resource_alloc(output_bytes + 8);
    result->magic0 = 0x36;
    result->magic1 = 0x34;
    result->field_02 = 0;
    result->flags = 3;
    result->width = width;
    result->height = height;
    destination = (u32 *)(result + 1);
    if (!(source->flags & 2)) {
        if (source->flags & 4) {
            u8 *primary;
            u8 *alpha;
            primary = primary_data(source);
            alpha = func_0006e9f8((u8 *)source, 0);
            if (source->flags & 1) {
                for (y = 0; y < height; y++) {
                    for (x = 0; x < width; x += 2) {
                        u32 pixel = expand_pixel(table[primary[x]]);
                        u32 high_alpha;
                        u32 low_alpha;
                        u32 second_pixel;
                        pixel &= 0xFFFFFF00;
                        high_alpha = alpha[x >> 1] & 0xF0;
                        pixel |= high_alpha;
                        pixel |= high_alpha >> 4;
                        destination[x] = pixel;
                        second_pixel = expand_pixel(table[primary[x + 1]]);
                        second_pixel &= 0xFFFFFF00;
                        low_alpha = alpha[x >> 1] & 0x0F;
                        destination[x + 1] = second_pixel | (low_alpha << 4) | low_alpha;
                    }
                    destination = (u32 *)((u8 *)destination + output_pitch);
                    primary += color_pitch;
                    alpha += alpha_pitch;
                }
            } else {
                for (y = 0; y < height; y++) {
                    for (x = 0; x < width; x++) {
                        u32 pixel = expand_pixel(table[primary[x]]);
                        destination[x] = (pixel & 0xFFFFFF00) | alpha[x];
                    }
                    destination = (u32 *)((u8 *)destination + output_pitch);
                    primary += color_pitch;
                    alpha += alpha_pitch;
                }
            }
        } else {
            u16 *primary;
            u8 *alpha;
            primary = (u16 *)primary_data(source);
            alpha = func_0006e9f8((u8 *)source, 0);
            if (source->flags & 1) {
                for (y = 0; y < height; y++) {
                    for (x = 0; x < width; x += 2) {
                        u32 pixel = expand_pixel(primary[x]);
                        u32 high_alpha;
                        u32 low_alpha;
                        u32 second_pixel;
                        pixel &= 0xFFFFFF00;
                        high_alpha = alpha[x >> 1] & 0xF0;
                        pixel |= high_alpha;
                        pixel |= high_alpha >> 4;
                        destination[x] = pixel;
                        second_pixel = expand_pixel(primary[x + 1]);
                        second_pixel &= 0xFFFFFF00;
                        low_alpha = alpha[x >> 1] & 0x0F;
                        destination[x + 1] = second_pixel | (low_alpha << 4) | low_alpha;
                    }
                    destination = (u32 *)((u8 *)destination + output_pitch);
                    primary = (u16 *)((u8 *)primary + color_pitch);
                    alpha += alpha_pitch;
                }
            } else {
                for (y = 0; y < height; y++) {
                    u16 *color_pixel = (u16 *)primary;
                    u8 *alpha_pixel = alpha;
                    for (x = 0; x < width; x += 2) {
                        destination[x] = expand_alpha(*color_pixel++, *alpha_pixel++);
                        destination[x + 1] = expand_alpha(*color_pixel++, *alpha_pixel++);
                    }
                    destination = (u32 *)((u8 *)destination + output_pitch);
                    primary = (u16 *)((u8 *)primary + color_pitch);
                    alpha += alpha_pitch;
                }
            }
        }
    }
    resource_free(source);
    return (u8 *)result;
}

static inline u32 model_kind(s32 primary, s32 secondary, s32 variant, s32 side)
{
    if (D_80187C59[primary][0] == secondary)
        return ((u16 *)D_8019A790)[primary * 4 + variant * 2 + side] >> 12;
    return ((u16 *)D_8019A790)[secondary * 4 + variant * 2 + side] >> 12;
}

static inline float part_scale(u16 value)
{
    return (value >> 10) + (value & 0x3FF) / 1024.0f;
}

static inline u32 frame_pitch(u32 format, u32 width)
{
    if (format == 3) return ((width + 3U) >> 2) << 4;
    else if (format == 2) return ((width + 3U) >> 2) << 3;
    else if (format == 1) return ((width + 7U) >> 3) << 3;
    else return ((width + 15U) >> 4) << 3;
}

static inline void tint_frame(u8 *frame)
{
    u32 width = *(u16 *)(frame + 4);
    u32 height = *(u16 *)(frame + 6);
    u32 x, y;
    u32 pitch;
    u8 *row;

    pitch = frame_pitch(frame[3], width);
    row = frame + 8;
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) ((u32 *)row)[x] = func_0006f47c(((u32 *)row)[x]);
        row += pitch;
    }
}

SpriteEntry *func_0006fa94(SpriteEntry *entry, Model6E *model, s32 primary, s32 secondary,
                           s32 variant, s32 side, s32 palette, u32 index, s32 tint)
{
    u32 *offsets = model->p44;
    u16 *record;
    u32 i;
    u32 page = 0;

    if (index >= offsets[0] / 4) return 0;
    record = (u16 *)((u8 *)offsets + offsets[index]);
    entry->count = *record++;
    for (i = 0; i < entry->count; i++) {
        u32 id = record[0];
        u8 *descriptor;
        u8 *frame;
        u16 *colors;

        entry->parts[i].part_index = id;
        entry->parts[i].x = (s16)record[1];
        entry->parts[i].y = (s16)record[2];
        entry->parts[i].width = record[3];
        entry->parts[i].height = record[4];
        entry->parts[i].parameter = record[5];
        entry->parts[i].scale_x = part_scale(record[6]);
        entry->parts[i].scale_y = part_scale(record[7]);
        record += 8;
        switch (model->p48[id]) {
        case 0:
            page = model_kind(primary, secondary, variant, side);
            break;
        case 1: page = ((u8 *)D_8019A794)[palette]; break;
        case 2: page = (u8)equipment_get_element((u16)palette); break;
        }
        descriptor = resource_load_decompressed(model->p08[id + 4]);
        colors = (u16 *)model->p50 + model->p4C[id] * 256;
        if (page >= descriptor[2]) page = 0;
        frame = func_0006f53c(descriptor, page, colors, 0);
        entry->frames[i] = frame;
        if (tint) tint_frame(entry->frames[i]);
        resource_free(descriptor);
    }
    return entry;
}

static inline u16 model_selector(s32 primary, s32 secondary, s32 variant, s32 side)
{
    if (D_80187C59[primary][0] == secondary)
        return ((u16 *)D_8019A790)[primary * 4 + variant * 2 + side];
    return ((u16 *)D_8019A790)[secondary * 4 + variant * 2 + side];
}

Model6E *func_0006fe44(Model6E *model, s32 primary, s32 secondary, s32 variant, s32 side, s32 palette)
{
    u32 *handles;
    u32 *layout;
    u32 pointer_bytes, index_bytes, size;
    u8 *next;

    model->id = model_selector(primary, secondary, variant, side) & 0xFFF;
    if (!model->id) return 0;
    handles = resource_alloc(resource_read_header_size(0x3B6CD0));
    resource_dma_read(handles, 0x3B6CD0);
    model->handle = handles[model->id - 1];
    model->p08 = resource_alloc(resource_read_header_size(model->handle));
    if (!model->p08) {
        resource_free(handles);
        return 0;
    }
    resource_dma_read(model->p08, model->handle);
    resource_free(handles);
    model->p44 = resource_load_decompressed(model->p08[0]);
    model->p40 = resource_load_decompressed(model->p08[1]);
    layout = resource_load_decompressed(model->p08[2]);
    model->p50 = resource_load_decompressed(model->p08[3]);
    model->kind = (u8)model_kind(primary, secondary, variant, side);
    model->unk10 = ((u8 *)D_8019A794)[palette];
    model->unk14 = (u8)equipment_get_element((u16)palette);
    model->count = layout[0];
    model->unk1C = layout[1];
    model->unk20 = layout[2];
    model->unk24 = layout[3];
    index_bytes = (model->count + 7) & ~7U;
    pointer_bytes = (model->count * sizeof(void *) + 7) & ~7U;
    size = pointer_bytes + index_bytes + index_bytes + index_bytes + index_bytes;
    model->p28 = resource_alloc(size);
    model->p2C = model->p28 + size;
    next = model->p28;
    model->parts = (void **)next;
    next += pointer_bytes;
    model->p48 = next;
    next += index_bytes;
    model->p3C = next;
    next += index_bytes;
    model->p4C = next;
    next += index_bytes;
    model->p38 = next;
    bzero(model->parts, pointer_bytes);
    bzero(model->p3C, index_bytes);
    bzero(model->p38, index_bytes);
    bcopy(layout + 8, model->p48, model->count);
    bcopy((u8 *)layout + layout[7], model->p4C, model->count);
    resource_free(layout);
    return model;
}

static inline void FreeModel6E(Model6E *m) {
    u32 i;
    for (i = 0; i < m->count; i++) {
        func_000016C4(m->parts[i]);
    }
    func_000016C4(m->p08);
    func_000016C4(m->p44);
    func_000016C4(m->p40);
    func_000016C4(m->p50);
    func_000016C4(m->p28);
}

SpriteTable *func_00070114(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f) {
    Model6E tmp;
    Model6E *m = func_0006fe44(&tmp, a, b, c, d, e);
    SpriteTable *t;
    if (m == ((void *)0)) {
        return ((void *)0);
    }
    t = func_00001330(0xDA8);
    bzero(t, 0xDA8);
    if (func_0006fa94(t->entries, m, a, b, c, d, e, f, 0) == 0) {
        D_80199E00(t);
        FreeModel6E(m);
        return ((void *)0);
    }
    t->count = 1;
    FreeModel6E(m);
    return t;
}

static inline void read_frames(u8 *streams, u32 group, u32 *frames)
{
    u32 i, count;
    u8 *command;

    command = streams + ((u32 *)streams)[group];
    /* Preserve the order of the two default frame stores. */
    ((volatile u32 *)frames)[1] = 0;
    ((volatile u32 *)frames)[0] = 0;
    count = *command++;
    for (i = 0; i < count; i++) {
        if (command[0] == 1) {
            frames[0] = command[1];
            break;
        }
        command += D_8019A570[*command];
    }
    command = streams + ((u32 *)streams)[group + 38];
    count = *command++;
    for (i = 0; i < count; i++) {
        if (command[0] == 1) frames[1] = command[1];
        command += D_8019A570[*command];
    }
    command = streams + ((u32 *)streams)[group + 10];
    count = *command++;
    for (i = 0; i < count; i++) {
        if (command[0] == 1) {
            frames[2] = command[1];
            break;
        }
        command += D_8019A570[*command];
    }
}

static inline void release_model(Model6E *model)
{
    u32 part;
    for (part = 0; part < model->count; part++) resource_free(model->parts[part]);
    resource_free(model->p08);
    resource_free(model->p44);
    resource_free(model->p40);
    resource_free(model->p50);
    resource_free(model->p28);
}

SpriteTable *func_000702c0(s32 primary, s32 secondary, s32 variant, s32 side,
                           s32 palette, u32 count, s32 mode)
{
    Model6E storage;
    u32 frames[3];
    Model6E *model;
    SpriteTable *table;
    u8 *streams;

    model = func_0006fe44(&storage, primary, secondary, variant, side, palette);
    if (!model) return 0;
    table = resource_alloc(sizeof(*table));
    bzero(table, sizeof(*table));
    streams = model->p40;
    read_frames(streams, 0, frames);
    if (!func_0006fa94(&table->entries[0], model, primary, secondary, variant, side, palette,
                       mode ? (mode == 1 ? frames[1] : frames[2]) : frames[0], mode == 1)) {
        func_000708f0(table);
        release_model(model);
        return 0;
    }
    table->count++;
    if (secondary == 10 || secondary == 25 || secondary == 123) {
        read_frames(streams, 50, frames);
        if (!func_0006fa94(&table->entries[1], model, primary, secondary, variant, side,
                           palette, frames[0], mode == 1)) {
            func_000708f0(table);
            release_model(model);
            return 0;
        }
        table->entries[1].x = 10;
        table->entries[1].y = 3;
        table->count++;
    }
    if (primary == 1 && count >= 2) {
        if (count >= 2) {
            func_0006fa94(&table->entries[1], model, primary, secondary, variant, side, palette,
                          frames[0], mode == 1);
            table->entries[0].x = 8;
            table->entries[0].y = -8;
            table->entries[1].x = -10;
            table->entries[1].y = -3;
            table->count++;
        }
        if (count >= 3) {
            func_0006fa94(&table->entries[2], model, primary, secondary, variant, side, palette,
                          frames[0], mode);
            table->entries[0].x = 8;
            table->entries[0].y = -10;
            table->entries[1].x = -12;
            table->entries[1].y = -5;
            table->entries[2].x = 2;
            table->entries[2].y = 0;
            table->count++;
        }
    }
    release_model(model);
    return table;
}

SpriteTable *func_00070864(s32 primary, s32 secondary, s32 variant, s32 side, s32 palette, u32 count)
{
    return func_000702c0(primary, secondary, variant, side, palette, count, 0);
}

SpriteTable *func_00070890(s32 primary, s32 secondary, s32 variant, s32 side, s32 palette, u32 count)
{
    return func_000702c0(primary, secondary, variant, side, palette, count, 1);
}

SpriteTable *func_000708c0(s32 primary, s32 secondary, s32 variant, s32 side, s32 palette, u32 count)
{
    return func_000702c0(primary, secondary, variant, side, palette, count, 2);
}

void func_000708f0(SpriteTable *table)
{
    u32 entry, frame;

    if (table) {
        for (entry = 0; entry < table->count; entry++) {
            for (frame = 0; frame < table->entries[entry].count; frame++) {
                resource_free(table->entries[entry].frames[frame]);
            }
        }
        resource_free(table);
    }
}

#define MINIMUM(a, b) ((a) < (b) ? (a) : (b))
#define PAIR COMBAT_DRAW_PAIR
#define SYNC() PAIR(0xE7000000, 0)
#define QUARTER(x) ((s32)((u32)(x) << 2))
#define CLIPPED(x) ((u32)((s16)QUARTER(x) > 0 ? (s16)QUARTER(x) : 0) & 0xFFF)
#define ADJUST(x) ((s16)QUARTER(x) * 8)
#define NEGATIVE(x) ((x) < 0 ? (x) : 0)
#define LEFT (entry_x + entry->parts[frame_index].x)
#define TOP (entry_y + row + entry->parts[frame_index].y)
#define RIGHT (LEFT + entry->parts[frame_index].width)
#define BOTTOM (TOP + rows)
#define LINE (((((s32)image->width * 2 + 7) >> 3) & 0x1FF) << 9)
#define END_X (((((u32)image->width - 1) * 4) & 0xFFF) << 12)

static inline s32 image_pitch(SpriteImage *image)
{
    u32 format = image->format;
    u32 width = image->width;
    if (format == 3) return ((width + 3) >> 2) << 4;
    if (format == 2) return ((width + 3) >> 2) << 3;
    if (format == 1) return ((width + 7) >> 3) << 3;
    return ((width + 15) >> 4) << 3;
}

static inline s32 tile_width(SpriteImage *image)
{
    u32 format = image->format;
    u32 width = image->width;
    if (format == 3) return ((width + 3) >> 2) << 2;
    if (format == 2) return ((width + 3) >> 2) << 2;
    if (format == 1) return ((width + 7) >> 3) << 3;
    return ((width + 15) >> 4) << 4;
}

void func_00070988(SpriteTable *table, s32 x, s32 y)
{
    u32 entry_index;
    u32 frame_index, row;

    for (entry_index = 0; entry_index < table->count; entry_index++) {
        SpriteEntry *entry = &table->entries[entry_index];
        s32 entry_x = x + entry->x;
        s32 entry_y = y + entry->y;

        for (frame_index = 0; frame_index < entry->count; frame_index++) {
            SpriteImage *image = entry->frames[frame_index];
            s32 pitch = image_pitch(image);
            s32 width = tile_width(image);
            s32 limit = 4096 / pitch;

            for (row = 0; row < entry->parts[frame_index].height; row += limit) {
                u32 rows;
                u32 first_y;
                u32 last_y;

                rows = MINIMUM(entry->parts[frame_index].height - row, (u32)limit);
                first_y = (row * 4) & 0xFFF;
                last_y = ((row + rows - 1) * 4) & 0xFFF;
                PAIR(0xFD180000 | ((width - 1) & 0xFFF), (u32)(image + 1));
                PAIR(0xF5180000 | LINE, 0x07000000);
                PAIR(0xE6000000, 0);
                PAIR(0xF4000000 | first_y, 0x07000000 | END_X | last_y);
                SYNC();
                PAIR(0xF5180000 | LINE, 0);
                PAIR(0xF2000000 | first_y, END_X | last_y);
                SYNC();
                PAIR(0xE4000000 | (CLIPPED(RIGHT) << 12) | CLIPPED(BOTTOM),
                     (CLIPPED(LEFT) << 12) | CLIPPED(TOP));
                PAIR(0xE1000000, ((u32)(0 - ((s16)QUARTER(LEFT) < 0 ? NEGATIVE(ADJUST(LEFT)) : 0)) << 16) |
                     (u16)((row << 5) - (QUARTER(TOP) < 0 ? NEGATIVE(ADJUST(TOP)) : 0)));
                PAIR(0xF1000000, 0x04000400);
                SYNC();
            }
        }
    }
}
