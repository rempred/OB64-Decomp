void bzero(void *memory, unsigned int bytes);
typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
typedef struct {
    u8 b[0xE];
} Group87;
extern u8 g_army_legion_order[];
void func_000bb0cc(void) {
    u8 seen[10];
    s32 i;
    s32 n;
    bzero(seen, 10);
    n = 0;
    for (i = 0; i < 10; i++) {
        s32 g = g_army_legion_order[i];
        if (g != 0xFF) {
            u8 *gr = g_army_org_workspace + 0x10D4;
            if (((Group87 *)gr)[g].b[8] != 0) {
                if (++seen[g] == 1) {
                    g_army_legion_order[n] = g;
                    n++;
                }
                continue;
            }
        }
        g_army_legion_order[n] = 0xFF;
    }
    for (i = 0; i < 10; i++) {
        u8 *gr = g_army_org_workspace + 0x10D4;
        if (((Group87 *)gr)[i].b[8] != 0 && seen[i] == 0) {
            g_army_legion_order[n] = i;
            n++;
            seen[i]++;
        }
    }
    if (n < 6) {
        g_army_legion_order[n] = 0xFF;
    }
}
