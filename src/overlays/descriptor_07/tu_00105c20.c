#include "common/bcopy.h"
#include "common/types.h"
#include "game/stage_map_commands.h"
#include "game/stage_map_selection.h"

extern Unit105 D_801F38D8;

void func_00105C20(void *unit) {
    Unit105 *u = unit;
    u->w[0] &= ~0x80000;
    D_801F38D8 = *u;
}

void func_00105C78(Unit105 *u) {
    u32 keep = u->w[0x2A];
    bcopy(&D_801F38D8, u, sizeof(Unit105));
    u->w[0x2A] = keep;
}
