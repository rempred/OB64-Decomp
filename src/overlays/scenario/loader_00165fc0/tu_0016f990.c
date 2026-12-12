#include "game/scenario_loader_165fc0.h"
#include "common/types.h"
#include "game/stage_map_camera.h"
#include "game/map_unit.h"

extern u16 *D_800C4BDC;
extern u16 *D_801F0CA0;
extern u8 *D_801F0CB0[];
extern s32 D_801F3658;
extern s32 D_801F1074;
extern s32 D_801F0DE8;
extern void *D_8018F58C;
extern u8 D_80210219;
extern u8 D_801F105F[];
extern u8 D_80214A60;
extern u8 D_80214A62;
extern u8 D_80214A63;
extern u8 D_801F365D;
extern s32 D_801F0DE0;
extern u8 D_801F0FDF;
extern u8 D_801F0FE0;
extern u8 D_801F0FE1;

void func_00167C30(void);
void func_0015DF10(u32 sound);
void D_801B2D2C(void *u);
void D_801C8EAC(s32 a);
u8 D_801DADF0(void *u);

void func_0016F990(void)
{
    u8 *unit;
    /* Retail reserves unused space below the saved return address. */
    u32 frame_words[4];
    if ((*D_800C4BDC & D_801F0CA0[0]) || (*D_800C4BDC & D_801F0CA0[1])) {
        unit = D_801F0CB0[D_801F3658];
        if (*(u32 *)unit & 0x40) {
            unit = D_801F0CB0[D_801F1074];
            D_801F3658 = D_801F1074;
        }
        func_0010D484(*(float *)(unit + 8), *(float *)(unit + 12),
                      *(float *)(unit + 16), D_8018F58C, 0x2F);
        D_801F0DE8 = 0;
        func_00167C30();
        D_80210219 = 0x11;
        func_0015DF10(6);
    } else if (*D_800C4BDC & D_801F0CA0[15]) {
        D_801F105F[0] ^= 1;
        func_0015DF10(6);
    }
}

void func_0016FA90(void) {
    s32 cur = D_801F3658;
    MapUnit *u = g_map_unit_ptrs[cur];
    s32 sel;
    if ((u8)(D_80214A60 - 1) < 2) {
        if (D_80214A60 == 1) {
            sel = D_801F1074;
            D_801B2D2C(u);
            D_801C8EAC(1);
            *(u32 *)u &= ~2;
            D_801F3658 = cur;
            D_801F1074 = sel;
            D_801F365D |= 1;
            u->bytes_90[1] = D_80214A62;
            u->bytes_90[2] = D_80214A63;
        }
        D_801F0DE0 = 4;
        D_801F0FE1 = D_801DADF0(u);
        D_801F0FDF = 1;
        D_801F0FE0 = 2;
    }
}
