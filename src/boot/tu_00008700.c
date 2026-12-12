#include "common/types.h"
#include "game/ovl03_map_draw.h"
#include "common/reflect_light.h"
#include "game/boot_display_frame_buffers.h"
#include "game/rdp_setup_displaylist.h"

typedef struct {
    u32 words[0x58 / sizeof(u32)];
} BootRecord58;

typedef float f32;

extern Gfx *gTitleCardDisplayListCursor;
extern u16 gCardMatrixCount;
extern u16 D_800E7A0E;
extern u16 D_800C4C24;
extern u16 D_800C4C48;
extern u32 g_resource_state_word;
extern void *D_800E8210;

void func_000228d0(void *m, u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
void func_000210c0(void *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
s32 func_0000378C(void);

void boot_state_record_copy_58_leaf(BootRecord58 *destination, const BootRecord58 *source)
{
    *destination = *source;
}

void boot_display_list_transform_record_emit(Camera *cam) {
    u16 perspNorm;
    D_800E7A0E = gCardMatrixCount;
    func_000228d0(g_active_frame_buffers->matrix_slots[gCardMatrixCount].matrix, &perspNorm, cam->fovy, cam->aspect, cam->near, cam->far,
                  cam->scale);
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDB0E0000); _g->w1 = (perspNorm); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDA380007); _g->w1 = (((u32)(g_active_frame_buffers->matrix_slots[gCardMatrixCount++].matrix) - 0x80000000)); };
    if (cam->light1[0] == 0.0f && cam->light1[1] == 0.0f && cam->light1[2] == 0.0f) {
        D_800C4C24 = gCardMatrixCount;
        func_000210c0(g_active_frame_buffers->matrix_slots[D_800C4C24].matrix, cam->eye[0], cam->eye[1], cam->eye[2], cam->at[0], cam->at[1],
                 cam->at[2], cam->up[0], cam->up[1], cam->up[2]);
    } else {
        D_800C4C24 = gCardMatrixCount;
        func_00021dd4(g_active_frame_buffers->matrix_slots[D_800C4C24].matrix, g_active_frame_buffers->lookat[D_800C4C48],
                       &g_active_frame_buffers->hilite[D_800C4C48], cam->eye[0], cam->eye[1], cam->eye[2], cam->at[0],
                       cam->at[1], cam->at[2], cam->up[0], cam->up[1], cam->up[2], cam->light1[0],
                       cam->light1[1], cam->light1[2], cam->light2[0], cam->light2[1], cam->light2[2],
                       cam->texWidth, cam->texHeight);
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDC08000A); _g->w1 = ((u32)g_active_frame_buffers->lookat[D_800C4C48]); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDC08030A); _g->w1 = ((u32)g_active_frame_buffers->lookat[D_800C4C48++] + 0x10); };
    }
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xDA380005); _g->w1 = (((u32)(g_active_frame_buffers->matrix_slots[gCardMatrixCount++].matrix) - 0x80000000)); };
}

void boot_display_list_transform_wrapper_clamped_rect_emit(Camera *camera)
{
    boot_display_list_transform_record_emit(camera);
}

static void func_00008A74(s16 left, s16 top, s16 right, s16 bottom)
{
    u16 index;
    BootFrameBuffers *frame;
    Gfx *packet;
    u32 edge;
    Gfx *cursor;
    Gfx *scissor;

    if (left < 0) left = 0;
    else if (left >= 320) left = 319;
    if (top < 0) top = 0;
    else if (top >= 240) top = 239;
    if (right < 0) right = 0;
    else if (right >= 320) right = 319;
    if (bottom < 0) bottom = 0;
    else if (bottom >= 240) bottom = 239;
    index = gCardMatrixCount;
    frame = g_active_frame_buffers;
    frame->matrix_slots[gCardMatrixCount].viewport.scale[0] = (right - left + 1) * 2;
    frame->matrix_slots[gCardMatrixCount].viewport.scale[1] = (bottom - top + 1) * 2;
    frame->matrix_slots[gCardMatrixCount].viewport.scale[2] = 511;
    frame->matrix_slots[gCardMatrixCount].viewport.scale[3] = 0;
    frame->matrix_slots[gCardMatrixCount].viewport.translation[0] = (left + right) * 2;
    frame->matrix_slots[gCardMatrixCount].viewport.translation[1] = (top + bottom) * 2;
    frame->matrix_slots[gCardMatrixCount].viewport.translation[2] = 511;
    gCardMatrixCount = index + 1;
    frame->matrix_slots[index].viewport.translation[3] = 0;
    cursor = gTitleCardDisplayListCursor;
    gTitleCardDisplayListCursor = cursor + 1;
    cursor[0].w0 = 0xE7000000;
    cursor[0].w1 = 0;
    gTitleCardDisplayListCursor = cursor + 2;
    cursor[1].w0 = 0xDC080008;
    cursor[1].w1 = (u32)&frame->matrix_slots[index];
    cursor[2].w0 = 0xE7000000;
    gTitleCardDisplayListCursor = cursor + 3;
    cursor[2].w1 = 0;
    scissor = cursor + 3;
    gTitleCardDisplayListCursor = cursor + 4;
    if (left >= 0) edge = 0xED000000 | (((u32)(s32)((float)left * 4.0f) & 0xFFF) << 12);
    else edge = 0xED000000;
    scissor->w0 = edge;
    if (top >= 0) scissor->w0 = edge | ((s32)((float)top * 4.0f) & 0xfff);
    edge = right + 1 == 320 ? 0x4FC000 : (((s32)((float)(right + 1) * 4.0f) & 0xFFF) << 12);
    scissor->w1 = edge | (bottom + 1 == 240 ? 0x3BC : ((s32)((float)(bottom + 1) * 4.0f) & 0xFFF));
    packet = gTitleCardDisplayListCursor++;
    packet->w0 = 0xE7000000;
    packet->w1 = 0;
}

void boot_display_list_flagged_rect_packet_emit(s16 x0, s16 y0, s16 x1, s16 y1) {
    if (func_0000378C()) {
        if (x0 < 0) {
            x0 = 0;
        } else if (x0 >= 320) {
            x0 = 319;
        }
        if (y0 < 0) {
            y0 = 0;
        } else if (y0 >= 320) {
            y0 = 319;
        }
        if (x1 < 0) {
            x1 = 0;
        } else if (x1 >= 320) {
            x1 = 319;
        }
        if (y1 < 0) {
            y1 = 0;
        } else if (y1 >= 240) {
            y1 = 239;
        }
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE200001C); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE3000A01); _g->w1 = (0x300000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFE000000); _g->w1 = (g_resource_state_word - 0x80000000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFF10013F); _g->w1 = (g_resource_state_word - 0x80000000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF7000000); _g->w1 = (0xFFFCFFFC); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF6000000 | ((unsigned int)(((unsigned int)(x1) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y1) & ((0x01 << (10)) - 1)) << (2)))); _g->w1 = (((unsigned int)(((unsigned int)(x0) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y0) & ((0x01 << (10)) - 1)) << (2)))); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFF10013F); _g->w1 = ((u32)D_800E8210 - 0x80000000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE3000A01); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    }
}

void boot_display_list_color_rect_packet_emit(u16 color, s16 x0, s16 y0, s16 x1, s16 y1) {
    if (x0 < 0) {
        x0 = 0;
    } else if (x0 >= 320) {
        x0 = 319;
    }
    if (y0 < 0) {
        y0 = 0;
    } else if (y0 >= 320) {
        y0 = 319;
    }
    if (x1 < 0) {
        x1 = 0;
    } else if (x1 >= 320) {
        x1 = 319;
    }
    if (y1 < 0) {
        y1 = 0;
    } else if (y1 >= 240) {
        y1 = 239;
    }
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE200001C); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE3000A01); _g->w1 = (0x300000); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    if (func_0000378C()) {
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFE000000); _g->w1 = (g_resource_state_word - 0x80000000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFF10013F); _g->w1 = (g_resource_state_word - 0x80000000); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF7000000); _g->w1 = (0xFFFCFFFC); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF6000000 | ((unsigned int)(((unsigned int)(x1) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y1) & ((0x01 << (10)) - 1)) << (2)))); _g->w1 = (((unsigned int)(((unsigned int)(x0) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y0) & ((0x01 << (10)) - 1)) << (2)))); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
        { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    }
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xFF10013F); _g->w1 = ((u32)D_800E8210 - 0x80000000); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF7000000); _g->w1 = ((color << 16) | color); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xF6000000 | ((unsigned int)(((unsigned int)(x1) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y1) & ((0x01 << (10)) - 1)) << (2)))); _g->w1 = (((unsigned int)(((unsigned int)(x0) & ((0x01 << (10)) - 1)) << (14))) | ((unsigned int)(((unsigned int)(y0) & ((0x01 << (10)) - 1)) << (2)))); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE3000A01); _g->w1 = (0); };
    { Gfx *_g = gTitleCardDisplayListCursor++; _g->w0 = (0xE7000000); _g->w1 = (0); };
}
