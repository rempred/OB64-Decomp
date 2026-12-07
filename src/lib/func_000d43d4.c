typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
extern u8 *g_army_org_workspace;
void func_000d43d4(void) {
    g_army_org_workspace[0x10B9] = 2;
    (*(s32 *)((u8 *)(g_army_org_workspace) + (0x10BC))) = 0x309;
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x10C6))) = 1;
}
