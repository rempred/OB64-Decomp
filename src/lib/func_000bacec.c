typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
extern u8 *g_army_org_workspace;
extern u8 g_army_squad_order[];
u16 func_000bacec(void) {
    s32 n = 0;
    s32 i;
    for (i = 0; i < 0x1E; i++) {
        s32 l = g_army_squad_order[i];
        u8 *b;
        u8 *g;
        if (l == 0xFF) {
            continue;
        }
        b = g_army_org_workspace;
        g = b + l * 0x36;
        if (g[0x117F] != 0xFF && !(g[0x117D] & 8)) {
            (b + n)[0x1A92] = l;
            n++;
        }
    }
    return n;
}
