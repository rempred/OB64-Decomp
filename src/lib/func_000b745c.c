typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
void func_000b745c(void) {
    u8 *b = g_army_org_workspace + 0x1160;
    s32 i;
    u8 s;
    for (i = 0; i < 5; i++) {
        s = (b + i)[2];
        if (s != 0xFF) {
            u8 *q = g_army_org_workspace + (s * 0x36 + 0x117C);
            q[1] &= 0xFD;
        }
    }
}
