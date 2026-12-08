#include "game/cutscene_scene.h"

extern u8 *D_8022A970;
void func_002B3754(u8 k) {
    if (k == 1) {
        g_cutscene_scene_manager->field_1C04[1] = (*(void **)((u8 *)(D_8022A970) + (0x4C)));
    } else {
        g_cutscene_scene_manager->field_1C04[1] = (*(void **)((u8 *)(D_8022A970) + (0x50)));
    }
}
