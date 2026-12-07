typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
extern u8 *g_army_org_workspace;
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];
u16 func_000b86f8(u8 i);
void func_000b74c4(void) {
    u8 *slots = g_army_org_workspace + 0x17D0;
    s32 i;
    u8 u;
    u8 *p;
    for (i = 0; i < 9; i++) {
        u = (slots + i)[4];
        if (u == 0xFF) {
            continue;
        }
        p = g_army_org_workspace + (u * 2 + 0x1872);
        if (u < 100) {
            if (*p & 2) {
                *p &= ~2;
            }
        } else {
            if (*p & 2) {
                *p &= ~0x42;
            }
            ((u8 *)g_player_soldier_hp_table)[0xC5] += func_000b86f8(u);
            g_player_soldier_hp_table[u] = 0;
            D_80191010[u] = 0;
        }
    }
}
