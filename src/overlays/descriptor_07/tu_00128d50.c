#include "common/types.h"
#include "game/map_unit.h"
#include "game/unit_cleanup.h"

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

extern f32 func_00128050(RuntimeUnit *unit);
extern void func_001289BC(RuntimeUnit *unit);

#define MAP_UNIT(unit) ((MapUnit *)(unit))

void func_00128D50(RuntimeUnit *unit)
{
    if (func_00128050(unit) != -1.0f) {
        u32 flags = MAP_UNIT(unit)->flags;
        f32 x = MAP_UNIT(unit)->pos[0];
        f32 y = MAP_UNIT(unit)->pos[1];
        f32 z = MAP_UNIT(unit)->pos[2];
        s32 cell = MAP_UNIT(unit)->map_cell;
        u8 field91 = MAP_UNIT(unit)->bytes_90[1];
        f32 angle = MAP_UNIT(unit)->angle;

        /* Both +0x88 stores occur in retail, around the +0x20 byte clear. */
        MAP_UNIT(unit)->words_7c[3] = 0x5A;
        MAP_UNIT(unit)->field_20 = 0;
        MAP_UNIT(unit)->words_7c[3] = 0x5A;
        MAP_UNIT(unit)->flags = flags | 0x2000;
        MAP_UNIT(unit)->waypoint_pos[0] = x;
        MAP_UNIT(unit)->waypoint_pos[1] = y;
        MAP_UNIT(unit)->waypoint_pos[2] = z;
        MAP_UNIT(unit)->words_58[0] = cell;
        MAP_UNIT(unit)->byte_98 = field91;
        MAP_UNIT(unit)->float_9c = angle;
    }
}

void func_00128DDC(RuntimeUnit *unit)
{
    if ((s32)MAP_UNIT(unit)->words_7c[3] > 0) {
        func_001289BC(unit);
        MAP_UNIT(unit)->words_7c[3]--;
    } else {
        MAP_UNIT(unit)->words_7c[3] = 0x5A;
        if (func_00128050(unit) == -1.0f) {
            u32 flags;

            func_001072B8(unit);
            flags = MAP_UNIT(unit)->flags;
            MAP_UNIT(unit)->field_20 = 1;
            MAP_UNIT(unit)->word_24 = 1;
            flags &= ~4;
            flags &= ~0x200;
            MAP_UNIT(unit)->flags = flags;
        }
    }
}

void func_00128E78(void)
{
}
