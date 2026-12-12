#include "game/sound_channel_table.h"
#include "game/sound_channel_services.h"

typedef signed int s32;

static s32 D_801D06B0[8];

extern unsigned short D_800E810E;
extern SoundChannel g_bgm_sound_channel;
extern SoundChannel D_800EB100;
extern SoundChannel D_800EB150;
extern SoundChannel D_800EB1A0;
extern SoundChannel D_800EB1F0;
extern SoundChannel g_func_0015DF10_match;
extern SoundChannel g_func_0015DF10_default;

extern void func_800EA604(SoundChannel *channel, int request);

void func_00208D80(void) {
    *(int *)0x801D06CC = -1;
    *(int *)0x801D06C8 = -1;
    *(int *)0x801D06C4 = -1;
    *(int *)0x801D06C0 = -1;
    *(int *)0x801D06BC = -1;
    *(int *)0x801D06B8 = -1;
    *(int *)0x801D06B4 = -1;
    *(int *)0x801D06B0 = -1;
}

void func_00208DC8(void *arg0, int arg1)
{
    if (arg0 == &g_func_0015DF10_match) {
        *(int *)0x801D06C4 = arg1;
    } else if (arg0 == &g_func_0015DF10_default) {
        *(int *)0x801D06C8 = arg1;
    } else if (arg0 == 0) {
        if (D_800E810E != 12) {
            func_800EA604(0, arg1);
        }
    } else if (arg0 == &g_bgm_sound_channel) {
        *(int *)0x801D06B0 = arg1;
    } else if (arg0 == &D_800EB100) {
        *(int *)0x801D06B4 = arg1;
    } else if (arg0 == &D_800EB150) {
        *(int *)0x801D06B8 = arg1;
    } else if (arg0 == &D_800EB1A0) {
        *(int *)0x801D06BC = arg1;
    } else {
        *(int *)0x801D06C0 = arg1;
    }
}

void func_00208EB0(void) {
    if (D_801D06B0[0] >= 0) {
        D_800EA6B0(&g_bgm_sound_channel, D_801D06B0[0], 10);
    }
    if (D_801D06B0[1] >= 0) {
        D_800EA6B0(&D_800EB100, D_801D06B0[1], 10);
    }
    if (D_801D06B0[2] >= 0) {
        D_800EA604(&D_800EB150, D_801D06B0[2]);
    }
    if (D_801D06B0[3] >= 0) {
        D_800EA604(&D_800EB1A0, D_801D06B0[3]);
    }
    if (D_801D06B0[4] >= 0) {
        D_800EA604(&D_800EB1F0, D_801D06B0[4]);
    }
    if (D_801D06B0[5] >= 0) {
        D_800EA604(&g_func_0015DF10_match, D_801D06B0[5]);
    }
    if (D_801D06B0[6] >= 0) {
        D_800EA604(&g_func_0015DF10_default, D_801D06B0[6]);
    }
}
