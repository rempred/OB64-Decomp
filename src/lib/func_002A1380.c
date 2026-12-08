#include "game/cutscene_scene.h"

void *func_000016C4(void *p);
void func_002A1380(s32 i) {
    func_000016C4(g_cutscene_scene_manager->motions[i]);
    g_cutscene_scene_manager->motions[i] = ((void *)0);
}
