typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
extern u8 g_army_legion_order[];
void func_000badd4(void) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 6; i++) {
        s32 sq = g_army_legion_order[i];
        u8 *b;
        u8 *g;
        if (sq == 0xFF) {
            continue;
        }
        b = g_army_org_workspace;
        g = b + sq * 0xE;
        if (g[0x10DC] != 0) {
            (b + n)[0x1AB0] = sq;
            n++;
        }
    }
}
