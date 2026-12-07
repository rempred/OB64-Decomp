#include "game/army_records.h"
#include "game/character_display_records.h"

typedef struct BattleSideSource {
    u8 group_index;
    u8 unknown01[7];
    float value_08;
} BattleSideSource;

typedef struct SoldierPool {
    u16 unknown00;
    u16 max_hp;
    u16 hp[120];
    u8 flags[120];
} SoldierPool;

extern u8 g_battle_side0_source[], g_battle_side1_source[];
extern u8 g_player_soldier_pool[], g_scenario_soldier_pool[];
extern const double D_801F6CD0;
extern u8 *battle_get_active_side_legion_desc(int side);
extern int func_0020D444(int hp, int max_hp);

int battle_count_legion_support_soldiers(int side)
{
    BattleSideSource *source;
    SoldierPool *pool;
    LegionRecord *support;
    u8 *member;
    u8 *end;
    int total;

    if (side == 0) {
        source = (BattleSideSource *)g_battle_side0_source;
        pool = (SoldierPool *)g_player_soldier_pool;
    } else {
        source = (BattleSideSource *)g_battle_side1_source;
        pool = (SoldierPool *)g_scenario_soldier_pool;
    }

    support = (LegionRecord *)battle_get_active_side_legion_desc(side);
    if (support && support->squads[0] != source->group_index &&
        __builtin_fabs((double)source->value_08) < D_801F6CD0) {
        total = 0;
        member = D_801971F2[support->squads[0]].members;
        end = member + 5;
        do {
            int index = *member;
            /* Zero is an empty slot. Soldier IDs begin at 100. */
            if (index == 0) {
                continue;
            }
            if (index < 100) {
                continue;
            }
            index -= 100;
            if (pool->hp[index] && !(pool->flags[index] & 4)) {
                total += func_0020D444(pool->hp[index], pool->max_hp);
            }
        } while (++member < end);
        return total;
    }
    return 0;
}
