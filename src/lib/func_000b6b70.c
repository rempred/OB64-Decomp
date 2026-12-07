typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
void D_801CC7D4(s32 a);
void func_000b6b70(void) {
    D_801CC7D4(0x400);
    D_801CC7D4(3);
    D_801CC7D4(5);
    g_army_org_workspace[0xA1] = 0;
}
