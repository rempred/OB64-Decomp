#include "game/cutscene_scene.h"

typedef struct {
    u8 unk0[0xC];
    s16 hC;
    u8 bE;
} BObj;
s32 func_002A13C4(s32 i) {
    if (g_cutscene_scene_manager->motions[i] == ((void *)0)) {
        return 0;
    }
    return ((BObj *)g_cutscene_scene_manager->motions[i])->hC;
}
