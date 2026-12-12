#include "game/army_org_list_cursor.h"
#include "game/army_org_window.h"
#include "game/sound_channel_services.h"

extern u16 D_801EF7B0[];
extern u8 g_func_0015DF10_default[];
extern u8 g_func_0015DF10_match[];

void army_org_play_sound_effect(s32 effect)
{
    u32 i;
    void *table;
    for (i = 0; i < 4; i++) {
        if (effect == D_801EF7B0[i]) {
            table = g_func_0015DF10_default;
            D_800EA604(table, effect);
            return;
        }
    }
    table = g_func_0015DF10_match;
    D_800EA604(table, effect);
}

s32 func_000c5518(u8 *data)
{
    ArmyOrgWindow *window = (ArmyOrgWindow *)data;
    s32 enabled = 0;

    if (window != 0 && window->type == 0) {
        enabled = D_800E8100 >> 15;
    }
    return enabled;
}
