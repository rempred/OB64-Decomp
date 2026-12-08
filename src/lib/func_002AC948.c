#include "game/battle_scene.h"

extern u8 *g_cutscene_scene_manager;
void func_002AC948(s32 slot_word, s32 cell) {
    u8 slot = slot_word;
    s32 i;
    s32 k;
    u8 *d;
    u8 *a;
    u8 *b;
    BattleRosterRecord *u;
    s32 row;
    row = cell / 3;
    for (i = 0; i < 20; i++) {
        u = &g_battle_scene_context->roster[i];
        if (u->primary_class_id.word != 0 && u->formation_row == row && u->formation_column == cell - u->formation_row * 3) {
            break;
        }
    }
    if (i < 20) {
        d = g_cutscene_scene_manager;
        for (k = 0; k < 28; k++) {
            if ((*(u8 * *)((u8 *)(d + k * 4) + (0x18))) != ((void *)0) && (*(u8 * *)((u8 *)(d + k * 4) + (0x18)))[0x147] == i) {
                b = (*(u8 * *)((u8 *)(d + (u8)k * 4) + (0x18)));
                a = (*(u8 * *)((u8 *)(d + slot * 4) + (0x18)));
                (*(u8 * *)((u8 *)(d + (u8)k * 4) + (0x18))) = a;
                (*(u8 * *)((u8 *)(d + slot * 4) + (0x18))) = b;
                if (b != ((void *)0)) {
                    (*(s32 *)((u8 *)(b) + (0xE4))) = slot;
                }
                if (a != ((void *)0)) {
                    (*(s32 *)((u8 *)(a) + (0xE4))) = (u8)k;
                }
                return;
            }
        }
    }
}
