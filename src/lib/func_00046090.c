typedef unsigned char u8;
typedef signed int s32;
typedef struct { u8 unk0; u8 flags; u8 members[5]; u8 pos[5]; u8 harmony; u8 items[10]; u8 strategy; u8 legion; } SquadRec;
extern SquadRec g_squad_records[];
u8 func_00046090(s32 squad, s32 i) {
    return g_squad_records[squad].members[i];
}
