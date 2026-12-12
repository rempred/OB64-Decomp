#include "game/scenario_1b_sprite.h"
#include "common/bcopy.h"
#include "game/scenario_1b_scene.h"
#include "game/combat_draw_commands.h"

typedef struct {
    u8 magic0, magic1, field_02, flags;
    u16 width, height;
} ImageHeader;

typedef struct {
    u16 sec0;
    u16 unk02;
    u16 sec1;
    u8 unk06[0x10];
    u16 size;
} TblHdr;

typedef struct {
    u8 magic[2], field02, format;
    u16 width, height;
} SpriteImage;

extern u8 D_80187C59[][72];
extern u8 *D_8021C9E0;
extern u8 *D_8021C9E4;
extern u8 D_8021C800[];
extern TblHdr *D_8021C9E8;

void *func_00001330(unsigned int size);
void *func_000016C4(void *ptr);
void *resource_alloc(u32);
void *resource_free(void *);
s32 equipment_get_element(s32);
void *resource_load_decompressed(u32);
u32 resource_read_header_size(u32);
void *resource_dma_read(void *, u32);
void bzero(void *p, s32 n);
u32 D_8009DAF4(u32 handle);
void *D_8009DBB8(void *dst, u32 handle);

u8 *func_001B7630(u8 *texture, u32 page)
{
    u32 width;
    s32 height;
    u32 pixel_bytes;
    u32 alpha_bytes;
    u32 offset;
    u32 page_index;
    u8 *record;
    u8 format;
    u8 flags;
    if (texture == ((void *)0)) {
        return ((void *)0);
    }
    format = texture[3];
    width = *(u16 *)(texture + 4);
    height = *(u16 *)(texture + 6);
    if (format & 2) {
        pixel_bytes = ((width + 3) >> 2 << 4) * height;
        alpha_bytes = 0;
    } else if (format & 4) {
        pixel_bytes = ((width + 7) >> 3 << 3) * height;
        if (format & 1) {
            alpha_bytes = ((width + 15) >> 4 << 3) * height;
        } else {
            alpha_bytes = pixel_bytes;
        }
    } else {
        pixel_bytes = ((width + 3) >> 2 << 3) * height;
        if (format & 1) {
            alpha_bytes = ((width + 15) >> 4 << 3) * height;
        } else {
            alpha_bytes = ((width + 7) >> 3 << 3) * height;
        }
    }
    offset = 8;
    record = texture + 8;
    for (page_index = 0; page_index < texture[2]; page_index++) {
        if (page_index == page) {
            return record;
        }
        flags = record[3];
        offset += 8;
        if (flags & 1) {
            offset += pixel_bytes;
        }
        if (flags & 2) {
            offset += alpha_bytes;
        }
        if (flags & 4) {
            offset += 0x200;
        }
        record = texture + offset;
    }
    return ((void *)0);
}

u8 *func_001B7754(u8 *t, u32 page) {
    u8 *e = func_001B7630(t, page);
    u16 w;
    s32 h;
    s32 stride;
    if (e == ((void *)0)) {
        return ((void *)0);
    }
    w = *(u16 *)(t + 4);
    h = *(u16 *)(t + 6);
    if (e[3] & 2) {
        if (!(e[3] & 1)) {
            return e + 8;
        }
        if (t[3] & 2) {
            stride = ((u32)(w + 3) >> 2) << 4;
        } else if (t[3] & 4) {
            stride = ((u32)(w + 7) >> 3) << 3;
        } else {
            stride = ((u32)(w + 3) >> 2) << 3;
        }
        return e + (stride * h + 8);
    }
    return ((void *)0);
}

static u8 *func_001B7800(u8 *desc, u32 index) {
    u32 w = *(u16 *)(desc + 4);
    u32 h = *(u16 *)(desc + 6);
    u8 *tex = func_001B7630(desc, index);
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

u8 *func_001B78F8(u8 *t, u32 index) {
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
    e = func_001B7630(t, index);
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
    base = func_001B78F8(t, e[2]);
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
        { u8 *_e = func_001B7630(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        { u8 *_e = func_001B7630(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        { u8 *_e = func_001B7630(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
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
        { u8 *_e = func_001B7630(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        ssrc = func_001B7754(t, index);
        { u8 *_e = func_001B7630(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        sprev = func_001B7754(base, 0);
        { u8 *_e = func_001B7630(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
        sdst = func_001B7754(out, 0);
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
            bcopy(func_001B7800(t, index), func_001B7800(out, 0), 0x200);
        }
    } else if (!(f & 6)) {
        u8 *src;
        u8 *ssrc;
        u8 *prev;
        u8 *sprev;
        u8 *dst;
        u8 *sdst;
        { u8 *_e = func_001B7630(t, index); if (_e == ((void *)0)) { src = ((void *)0); } else { src = ((void *)0); if (_e[3] & 1) { src = _e + 8; } } };
        ssrc = func_001B7754(t, index);
        { u8 *_e = func_001B7630(base, 0); if (_e == ((void *)0)) { prev = ((void *)0); } else { prev = ((void *)0); if (_e[3] & 1) { prev = _e + 8; } } };
        sprev = func_001B7754(base, 0);
        { u8 *_e = func_001B7630(out, 0); if (_e == ((void *)0)) { dst = ((void *)0); } else { dst = ((void *)0); if (_e[3] & 1) { dst = _e + 8; } } };
        sdst = func_001B7754(out, 0);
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

static inline u8 *primary_data(ImageHeader *header)
{
    ImageHeader *record = (ImageHeader *)func_001B7630((u8 *)header, 0);
    if (record == 0)
        return 0;
    if (record->flags & 1)
        return (u8 *)(record + 1);
    return 0;
}

static inline u32 expand_pixel(u32 pixel)
{
    u32 result = ((u32)(pixel & 0xF800) << 16) | ((u32)(pixel & 0x07C0) << 13);
    result |= (pixel & 0x003E) << 10;
    if (pixel & 1)
        result |= 0xFF;
    return result;
}

static inline u32 expand_alpha(u32 pixel, u32 alpha)
{
    u32 result =
        ((u32)(pixel & 0xF800) << 16) | ((u32)(pixel & 0x07C0) << 13) | ((u32)(pixel & 0x003E) << 10);
    result |= alpha;
    return result;
}

u8 *func_001B81D8(u8 *input, u32 page, u16 *table, u8 *attribute)
{
    ImageHeader *source = (ImageHeader *)func_001B78F8(input, page);
    s32 color_pitch;
    u32 width, height;
    s32 output_pitch, alpha_pitch;
    ImageHeader *result;
    s32 output_bytes;
    u32 *destination;
    u32 x, y;

    if (source == 0)
        return 0;
    if (attribute != 0)
        *attribute = ((u8 *)source)[12];
    width = source->width;
    height = source->height;
    output_pitch = ((width + 3) >> 2) * 16;
    output_bytes = output_pitch * (s32)height;
    if (source->flags & 2) {
        color_pitch = output_pitch;
        alpha_pitch = 0;
    } else if (source->flags & 4) {
        color_pitch = ((width + 7) >> 3) * 8;
        if (source->flags & 1)
            alpha_pitch = ((width + 15) >> 4) * 8;
        else
            alpha_pitch = color_pitch;
    } else {
        color_pitch = ((width + 3) >> 2) * 8;
        if (source->flags & 1)
            alpha_pitch = ((width + 15) >> 4) * 8;
        else
            alpha_pitch = ((width + 7) >> 3) * 8;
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
            alpha = func_001B7754((u8 *)source, 0);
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
            alpha = func_001B7754((u8 *)source, 0);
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
        return ((u16 *)D_8021C9E0)[primary * 4 + variant * 2 + side] >> 12;
    return ((u16 *)D_8021C9E0)[secondary * 4 + variant * 2 + side] >> 12;
}

static inline float part_scale(u16 value) { return (value >> 10) + (value & 0x3FF) / 1024.0f; }

SprFrame *func_001B8730(SprFrame *entry, SprRec *model, s32 primary, s32 secondary, s32 variant,
                        s32 side, s32 palette, u32 index)
{
    u32 *offsets = model->res44;
    u16 *record;
    u32 i;
    u32 page = 0;

    if (index >= offsets[0] / 4)
        return 0;
    entry->idx = index;
    record = (u16 *)((u8 *)offsets + offsets[index]);
    entry->n = *record++;
    for (i = 0; i < entry->n; i++) {
        u32 id = record[0];
        u8 *descriptor;
        u8 *frame;
        u16 *colors;

        entry->part[i].cell = id;
        entry->part[i].x = (s16)record[1];
        entry->part[i].y = (s16)record[2];
        entry->part[i].w = record[3];
        entry->part[i].h = record[4];
        entry->part[i].z = record[5];
        entry->part[i].u = part_scale(record[6]);
        entry->part[i].v = part_scale(record[7]);
        record += 8;
        switch (model->bytes48[id]) {
        case 0:
            page = model_kind(primary, secondary, variant, side);
            break;
        case 1:
            page = ((u8 *)D_8021C9E4)[palette];
            break;
        case 2:
            page = (u8)equipment_get_element((u16)palette);
            break;
        }
        descriptor = resource_load_decompressed(model->chunks[id + 4]);
        colors = (u16 *)model->res50 + model->bytes4C[id] * 256;
        if (page >= descriptor[2])
            page = 0;
        frame = func_001B81D8(descriptor, page, colors, 0);
        entry->img[i] = frame;
        resource_free(descriptor);
    }
    return entry;
}

static inline u16 model_selector(s32 primary, s32 secondary, s32 variant, s32 side)
{
    if (D_80187C59[primary][0] == secondary)
        return ((u16 *)D_8021C9E0)[primary * 4 + variant * 2 + side];
    return ((u16 *)D_8021C9E0)[secondary * 4 + variant * 2 + side];
}

static inline u8 model_kind_byte(s32 primary, s32 secondary, s32 variant, s32 side)
{
    if (D_80187C59[primary][0] == secondary)
        return ((u16 *)D_8021C9E0)[primary * 4 + variant * 2 + side] >> 12;
    return ((u16 *)D_8021C9E0)[secondary * 4 + variant * 2 + side] >> 12;
}

SprRec *func_001B8A0C(SprRec *model, s32 primary, s32 secondary, s32 variant, s32 side, s32 palette)
{
    u32 *handles;
    u32 *layout;
    u32 pointer_bytes, index_bytes, size;
    u8 *next;

    model->id = model_selector(primary, secondary, variant, side) & 0xFFF;
    if (!model->id)
        return 0;
    handles = resource_alloc(resource_read_header_size(0x3B6CD0));
    resource_dma_read(handles, 0x3B6CD0);
    model->chunk = handles[model->id - 1];
    model->chunks = resource_alloc(resource_read_header_size(model->chunk));
    if (!model->chunks) {
        resource_free(handles);
        return 0;
    }
    resource_dma_read(model->chunks, model->chunk);
    resource_free(handles);
    model->res44 = resource_load_decompressed(model->chunks[0]);
    model->res40 = resource_load_decompressed(model->chunks[1]);
    layout = resource_load_decompressed(model->chunks[2]);
    model->res50 = resource_load_decompressed(model->chunks[3]);
    model->kind = model_kind_byte(primary, secondary, variant, side);
    model->byte10 = ((u8 *)D_8021C9E4)[palette];
    model->byte14 = (u8)equipment_get_element((u16)palette);
    model->count = layout[0];
    model->hdr1C = layout[1];
    model->hdr20 = layout[2];
    model->hdr24 = layout[3];
    index_bytes = (model->count + 7) & ~7U;
    pointer_bytes = (model->count * sizeof(void *) + 7) & ~7U;
    size = pointer_bytes + index_bytes + index_bytes + index_bytes + index_bytes;
    model->buf = resource_alloc(size);
    model->bufEnd = model->buf + size;
    next = model->buf;
    model->words = next;
    next += pointer_bytes;
    model->bytes48 = next;
    next += index_bytes;
    model->bytes3C = next;
    next += index_bytes;
    model->bytes4C = next;
    next += index_bytes;
    model->bytes38 = next;
    bzero(model->words, pointer_bytes);
    bzero(model->bytes3C, index_bytes);
    bzero(model->bytes38, index_bytes);
    bcopy(layout + 8, model->bytes48, model->count);
    bcopy((u8 *)layout + layout[7], model->bytes4C, model->count);
    resource_free(layout);
    return model;
}

static void *func_001B8CDC(s32 cls, s32 b, s32 c, s32 d, s32 e) {
    SprRec rec;
    SprRec *r;
    SprSet *o;
    u8 *base;
    u8 *p;
    u8 n;
    u32 i;
    r = func_001B8A0C(&rec, cls, b, c, d, e);
    if (r == ((void *)0)) {
        return ((void *)0);
    }
    o = func_00001330(sizeof(SprSet));
    bzero(o, sizeof(SprSet));
    base = r->res40;
    {
        u32 j;
        p = base + *(u32 *)(base + 0x14);
        n = *p++;
        for (i = 0; i < n; i++) {
            if (*p == 1) {
                o->l[0].id[o->l[0].n] = p[1];
                o->l[0].v[o->l[0].n] = p[2] >> 1;
                for (j = 0; j < o->nFrames; j++) {
                    if (o->frames[j].idx == p[1]) {
                        break;
                    }
                }
                if (j >= o->nFrames) {
                    func_001B8730(&o->frames[o->nFrames], r, cls, b, c, d, e, p[1]);
                    o->nFrames++;
                }
                o->l[0].n++;
            }
            p += D_8021C800[*p];
        }
    }
    {
        u32 j;
        p = base + *(u32 *)base;
        n = *p++;
        for (i = 0; i < n; i++) {
            if (*p == 1) {
                o->l[1].id[o->l[1].n] = p[1];
                o->l[1].v[o->l[1].n] = p[2] >> 1;
                for (j = 0; j < o->nFrames; j++) {
                    if (o->frames[j].idx == p[1]) {
                        break;
                    }
                }
                if (j >= o->nFrames) {
                    func_001B8730(&o->frames[o->nFrames], r, cls, b, c, d, e, p[1]);
                    o->nFrames++;
                }
                o->l[1].n++;
            }
            p += D_8021C800[*p];
        }
    }
    {
        u32 k;
        for (k = 0; k < r->count; k++) {
            func_000016C4(((void **)r->words)[k]);
        }
    }
    func_000016C4(r->chunks);
    func_000016C4(r->res44);
    func_000016C4(r->res40);
    func_000016C4(r->res50);
    func_000016C4(r->buf);
    return o;
}

void **func_001B902C(void) {
    TblHdr *tmp = func_00001330(D_8009DAF4(0x315736));
    void **r;
    s32 one = 1;
    u32 o;
    D_8009DBB8(tmp, 0x315736);
    D_8021C9E8 = func_00001330(tmp->size);
    bcopy(tmp, D_8021C9E8, tmp->size);
    o = D_8021C9E8->sec0;
    D_8021C9E0 = (u8 *)D_8021C9E8 + o;
    o = D_8021C9E8->sec1;
    D_8021C9E4 = (u8 *)D_8021C9E8 + o;
    func_000016C4(tmp);
    r = func_00001330(8);
    bzero(r, 8);
    r[0] = func_001B8CDC(1, 1, 0, 1, one);
    r[1] = func_001B8CDC(1, 1, 0, 0, one);
    return r;
}

static inline void FreeTable1B7(u8 *t) {
    u32 i;
    u32 j;
    if (t != ((void *)0)) {
        for (i = 0; i < (*(u32 *)((u8 *)(t) + (0x108))); i++) {
            for (j = 0; j < (*(u32 *)((u8 *)(t + i * 0x2C) + (0x110))); j++) {
                func_000016C4((*(void * *)((u8 *)(t + i * 0x2C + j * 4) + (0x134))));
            }
        }
        func_000016C4(t);
    }
}

void func_001B9120(u8 **s) {
    FreeTable1B7(s[0]);
    FreeTable1B7(s[1]);
    func_000016C4(s);
    func_000016C4(D_8021C9E8);
    D_8021C9E8 = ((void *)0);
}

#define MINIMUM(a, b) ((a) < (b) ? (a) : (b))
#define PAIR COMBAT_DRAW_PAIR
#define SYNC() PAIR(0xE7000000, 0)
#define QUARTER(x) ((s32)((u32)(x) << 2))
#define CLIPPED(x) ((u32)((s16)QUARTER(x) > 0 ? (s16)QUARTER(x) : 0) & 0xFFF)
#define POSITIVE(x) ((x) > 0 ? (x) : 0)
#define ADJUST(x) ((s16)QUARTER(x) * 8)
#define NEGATIVE(x) ((x) < 0 ? (x) : 0)
#define LEFT (x + frame->part[part].x)
#define TOP (y + row + frame->part[part].y)
#define RIGHT (LEFT + frame->part[part].w)
#define BOTTOM (TOP + rows)
#define MIRROR_RIGHT (x - frame->part[part].x)
#define MIRROR_LEFT (x - (width + frame->part[part].x))
#define LINE (((((s32)image->width * 2 + 7) >> 3) & 0x1FF) << 9)
#define END_X (((((u32)image->width - 1) * 4) & 0xFFF) << 12)

static inline s32 image_pitch(SpriteImage *image)
{
    u32 format = image->format;
    u32 width = image->width;
    if (format == 3)
        return ((width + 3) >> 2) << 4;
    if (format == 2)
        return ((width + 3) >> 2) << 3;
    if (format == 1)
        return ((width + 7) >> 3) << 3;
    return ((width + 15) >> 4) << 3;
}

static inline s32 tile_width(SpriteImage *image)
{
    u32 format = image->format;
    u32 width = image->width;
    if (format == 3)
        return ((width + 3) >> 2) << 2;
    if (format == 2)
        return ((width + 3) >> 2) << 2;
    if (format == 1)
        return ((width + 7) >> 3) << 3;
    return ((width + 15) >> 4) << 4;
}

void func_001B924C(SprSet **sets, s32 list, s32 slot, s32 primary, s32 mirrored, s32 origin_x,
                   s32 origin_y)
{
    SprSet *set;
    SprFrame *frame;
    u32 part, row;
    if (primary)
        set = sets[0];
    else
        set = sets[1];
    if (list == 0) {
        for (part = 0; part < set->nFrames; part++) {
            if (set->frames[part].idx == set->l[0].id[slot])
                break;
        }
    } else {
        for (part = 0; part < set->nFrames; part++) {
            if (set->frames[part].idx == set->l[1].id[slot])
                break;
        }
    }
    frame = &set->frames[part];
    {
        s32 x = origin_x, y = origin_y;
        for (part = 0; part < frame->n; part++) {
            SpriteImage *image = frame->img[part];
            s32 pitch = image_pitch(image);
            s32 width = tile_width(image);
            s32 limit = 4096 / pitch;
            for (row = 0; row < frame->part[part].h; row += limit) {
                u32 rows, first_y;
                rows = MINIMUM(frame->part[part].h - row, (u32)limit);
                first_y = (row * 4) & 0xFFF;

                PAIR(0xFD180000 | ((width - 1) & 0xFFF), (u32)(image + 1));
                PAIR(0xF5180000 | LINE, 0x07000000);
                PAIR(0xE6000000, 0);
                PAIR(0xF4000000 | first_y, 0x07000000 | END_X | (((row + rows - 1) * 4) & 0xFFF));
                SYNC();
                PAIR(0xF5180000 | LINE, 0);
                PAIR(0xF2000000 | first_y, END_X | (((row + rows - 1) * 4) & 0xFFF));
                if (mirrored) {
                    SYNC();
                    PAIR(0xE4000000 | (CLIPPED(MIRROR_RIGHT) << 12) | CLIPPED(BOTTOM),
                         (CLIPPED(MIRROR_LEFT) << 12) | CLIPPED(TOP));
                    PAIR(0xE1000000,
                         ((u32)(((s16)QUARTER(MIRROR_LEFT) < 0)
                                    ? ((width - 1) * 32) -
                                          POSITIVE(((s16)QUARTER(MIRROR_LEFT) * -1024) >> 7)
                                    : (u16)((width - 1) * 32))
                          << 16) |
                             (u16)((row << 5) - (QUARTER(TOP) < 0 ? NEGATIVE(ADJUST(TOP)) : 0)));
                    PAIR(0xF1000000, 0xFC000400);
                    SYNC();
                } else {
                    SYNC();
                    PAIR(0xE4000000 | (CLIPPED(RIGHT) << 12) | CLIPPED(BOTTOM),
                         (CLIPPED(LEFT) << 12) | CLIPPED(TOP));
                    PAIR(0xE1000000,
                         ((u32)(0 - ((s16)QUARTER(LEFT) < 0 ? NEGATIVE(ADJUST(LEFT)) : 0)) << 16) |
                             (u16)((row << 5) - (QUARTER(TOP) < 0 ? NEGATIVE(ADJUST(TOP)) : 0)));
                    PAIR(0xF1000000, 0x04000400);
                    SYNC();
                }
            }
        }
    }
}

#undef MINIMUM
#undef PAIR
#undef SYNC
#undef QUARTER
#undef CLIPPED
#undef POSITIVE
#undef ADJUST
#undef NEGATIVE
#undef LEFT
#undef TOP
#undef RIGHT
#undef BOTTOM
#undef MIRROR_RIGHT
#undef MIRROR_LEFT
#undef LINE
#undef END_X
