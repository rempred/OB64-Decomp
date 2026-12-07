#include "game/formation_panel.h"

extern void * volatile g_battle_command_stream;
extern u8 g_battle_side0_source;
extern u8 g_battle_side1_source;

void func_00201108(void);

void func_002013D0(void)
{
    func_00201108();
    func_00209774(0, (u8 *)g_battle_command_stream + 0x82F, g_battle_side0_source);
    func_00209774(1, (u8 *)g_battle_command_stream + 0x848, g_battle_side1_source);
}
