typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef struct {
    u8 unk00[1];
    u8 flags;
    u8 members[5];
    u8 unk07[0x12];
} SquadRec;
extern u8 g_battle_side0_source;
extern SquadRec g_squad_records[];
inline s32 func_0027a020(s16 slot) {
    SquadRec *sq = &g_squad_records[g_battle_side0_source];
    u8 m = sq->members[slot];
    if (m < 100) {
        return 0;
    }
    return m - 99;
}
