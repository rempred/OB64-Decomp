#include "common/bcopy.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
extern u8 *g_army_org_workspace;
void func_000b848c(u16 i) {
    bcopy(g_army_org_workspace + 0x117C + i * 0x36, g_army_org_workspace + 0x1806, 0x36);
}
