#include "common/ob64_runtime_strings.h"
#include "game/ovl_17_records.h"
extern s32 g_player_goth;
extern signed char D_80196A58[];
extern signed char D_8019C510[];
extern u8 D_80196AE9;
void func_0006df34(void) {
    func_0006d3d0();
    func_0002C950((unsigned char *)D_80196A58, (const unsigned char *)D_8019C510);
    g_player_goth = 1000;
    D_80196AE9 = 0;
}
