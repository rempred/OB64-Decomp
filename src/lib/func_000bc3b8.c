typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
extern u8 *g_army_org_workspace;
typedef struct {
    u16 id;
    u8 equipped;
    u8 count;
} StockEntry;
extern StockEntry g_item_inventory[];
unsigned char D_8016F520(int);
u16 func_000bc3b8(void) {
    s32 i;
    u16 n = 0;
    u16 *out = (u16 *)(g_army_org_workspace + 0x1BEE);
    for (i = 0; i < 0x28; i++) {
        if ((g_item_inventory[i].id != 0) & (g_item_inventory[i].count != 0)) {
            if (D_8016F520(g_item_inventory[i].id) == 0) {
                n++;
                *out++ = i;
            }
        }
    }
    return n;
}
