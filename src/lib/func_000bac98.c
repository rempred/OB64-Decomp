typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
extern u8 g_army_legion_order[];
u8 func_000bac98(u8 id) {
    s32 i;
    for (i = 0; i < (*(s32 *)((u8 *)(g_army_org_workspace) + (0x5DC))); i++) {
        if (g_army_legion_order[i] == id) {
            return i;
        }
    }
    return 0xFF;
}
