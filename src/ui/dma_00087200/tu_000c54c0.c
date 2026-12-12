#include "common/types.h"
#include "game/sound_channel_services.h"

extern u16 D_801EF7B0[];
extern u8 g_func_0015DF10_default[];
extern u8 g_func_0015DF10_match[];
extern u16 D_800E8100;

void army_org_play_sound_effect(s32 k) {
    u32 i;
    void *p;
    for (i = 0; i < 4; i++) {
        if (k == D_801EF7B0[i]) {
            p = g_func_0015DF10_default;
            goto play;
        }
    }
    p = g_func_0015DF10_match;
play:
    D_800EA604(p, k);
}

s32 func_000c5518(u8 *w) {
    s32 r = 0;
    if (w != ((void *)0) && (*(u16 *)((u8 *)(w) + (0xEA))) == 0) {
        r = D_800E8100 >> 15;
    }
    return r;
}
