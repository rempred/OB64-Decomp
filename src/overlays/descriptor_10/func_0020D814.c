#include "game/battle_roster_types.h"

#include "game/battle_record_flag.h"

typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
extern struct { u8 b[12]; } g_battle_side0_source[];
extern u8 *g_battle_scene_context;
typedef struct {
    u8 unk0[0xD];
    u8 items[10];
    u8 unk17[2];
} SquadRec;
extern SquadRec g_squad_records[];
extern inline int battle_actor_is_side_zero(void *record) {
    if (record == ((void *)0)) {
        return 0;
    }

    return ((((const BattleRosterRecord *)record)->battle_flags >> 8) ^ 1) & 1;
}
s32 func_0020D814(void *record) {
    if (battle_actor_is_side_zero(record)) {
        return *(s32 *)(g_battle_scene_context + 0x1C0);
    }
    return g_squad_records[g_battle_side0_source[1].b[0]].unk17[0];
}
