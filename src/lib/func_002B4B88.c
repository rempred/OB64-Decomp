#include "game/cutscene_scene.h"

extern u8 *D_8022A970;
extern u8 D_8022A997;
void D_8022B414(s32 i);
void D_8022B414(s32 k);
void func_002B4B88(void) {
    s32 i;
    D_8022A997--;
    (*(u8 *)((u8 *)(D_8022A970) + (0x83F))) = 0;
    for (i = 0; i < 4; i++) {
        g_cutscene_scene_manager->edge_records[29 - i] = ((void **)(D_8022A970 + 0xA8))[i];
        D_8022B414(29 - i);
    }
}
