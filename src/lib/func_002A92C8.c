#include "game/cutscene_scene.h"

s32 func_002A92C8(void) {
    s16 v = (*(s16 *)((u8 *)(g_cutscene_scene_manager->transform) + (0x48)));
    s32 r = 0;
    if (v != 0) {
        r = v;
    }
    return r;
}
