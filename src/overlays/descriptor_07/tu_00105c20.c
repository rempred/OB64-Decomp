#include "common/bcopy.h"
#include "common/types.h"
#include "game/stage_map_commands.h"
#include "game/stage_map_selection.h"

Unit105 D_801F38D8;

void func_00105C20(void *source)
{
    Unit105 *unit = source;
    unit->w[0] &= ~0x80000;
    D_801F38D8 = *unit;
}

void func_00105C78(Unit105 *unit)
{
    u32 saved_word = unit->w[0x2A];
    bcopy(&D_801F38D8, unit, sizeof(*unit));
    unit->w[0x2A] = saved_word;
}
