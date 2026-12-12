#include "game/battle_callbacks.h"

extern BattleCallbacks D_801E5AA0;

void func_00213B10(void) {
    D_801D0810 = &D_801E5AA0;
}

int func_00213B24(BattleRosterRecord *actor) {
    if (actor->primary_class_id.word == 0x101) {
        return actor->element;
    }
    return actor->unknown98[0x0C];
}
