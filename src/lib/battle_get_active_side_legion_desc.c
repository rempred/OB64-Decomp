#include "game/army_records.h"

extern u8 g_battle_side1_source[];
u8 *battle_find_side_legion_desc(s32 enemy);

inline u8 *battle_get_active_side_legion_desc(s32 side) {
    u8 *p = g_battle_side1_source;
    if (!side) {
        p -= 12;
    }
    if (p[1] & 1) {
        return (u8 *)(LegionRecord *)battle_find_side_legion_desc(side);
    }
    return ((void *)0);
}
