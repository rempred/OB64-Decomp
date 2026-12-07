#include "game/army_records.h"

extern u8 g_battle_side0_source[];

u8 *battle_find_side_legion_desc(s32 side)
{
    u8 *descriptor = g_battle_side0_source + 12;
    s32 legion_index;
    u8 *first_squad;
    LegionRecord *legion;
    u8 *base;
    s32 offset;
    if (!side)
        descriptor -= 12;

    legion_index = 0;
    base = g_legion_records[0].squads;
    legion = (LegionRecord *)(base - 2);
    first_squad = base;
    offset = 0;
    for (; legion_index < 10; legion_index++) {
        if (((u8 *)0x801969B9)[offset] & 1) {
            int group_index = descriptor[0];
            LegionRecord *result = legion;
            u8 *slot = first_squad;
            do {
                if (*slot == group_index)
                    return (u8 *)result;
            } while (++slot < first_squad + 5);
        }
        legion++;
        first_squad += sizeof(LegionRecord);
        offset += sizeof(LegionRecord);
    }
    return 0;
}
