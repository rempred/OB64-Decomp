typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
u8 func_000da66c(void) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if ((g_army_org_workspace + i * 0xE)[0x10DC] == 0) {
            break;
        }
    }
    return i;
}
