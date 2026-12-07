typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
void func_000bc86c(s32 clear, s32 keep) {
    s32 i;
    for (i = 0; i < 0xA; i++) {
        u8 *p = &g_army_org_workspace[0x10D4 + i * 0xE];
        s32 v = p[1];
        if ((keep & v) == 0) {
            p[1] = v & ~clear;
        }
    }
}
