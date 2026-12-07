typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
extern u8 g_scenario_character_records[][0x34];
extern u16 D_801953F4[];
extern u8 g_squad_records[][0x19];
extern u8 g_legion_records[][0xB];
/* Clear transient character rows, special-slot values and related deployment entries. */
void func_00045f30(void) {
    s16 index;
    for (index = 1; index < 99; index++) {
        bzero(g_scenario_character_records[index], 0x34);
    }
    for (index = 0; index < 120; index++) {
        D_801953F4[index] = 0;
    }
    for (index = 30; index < 50; index++) {
        bzero(g_squad_records[index], 0x19);
    }
    for (index = 0; index < 10; index++) {
        if (g_legion_records[index][1] & 0x80) {
            bzero(g_legion_records[index], 0xB);
        }
    }
}
