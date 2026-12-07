typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef int s32;

extern u16 g_stage_clock_hour;
extern u8 g_battle_clash_descriptor, D_801976D9, D_801976DA;
extern u8 g_battle_side0_source, D_801976DD, g_battle_side1_source, D_801976E9;
extern u32 D_801976E0, D_801976E4, D_801976EC, D_801976F0;
extern u8 D_80193670;
extern void func_80093380(void *, u32);

void func_00118644(u8 source_index, s32 location)
{
    u16 hours = g_stage_clock_hour;

    g_battle_clash_descriptor = 2;
    D_801976D9 = 0;
    g_battle_side0_source = source_index;
    D_801976DD = 0;
    D_801976E0 = 0;
    D_801976E4 = 0;
    g_battle_side1_source = location;
    D_801976E9 = 0;
    D_801976EC = 0;
    D_801976F0 = 0;
    D_801976DA = hours;
    func_80093380(&D_80193670, 4);
}
