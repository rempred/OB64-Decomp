void bzero(void *memory, unsigned int bytes);
typedef unsigned char u8;
typedef signed int s32;
extern u8 *g_army_org_workspace;
typedef struct {
    u8 b[0x36];
} SquadRec87;
extern u8 g_army_squad_order[];
typedef struct {
    u8 pad[0x117C];
    SquadRec87 sq[1];
} Save87Squads;
void func_000bafa0(void) {
    u8 seen[30];
    s32 i;
    s32 n;
    bzero(seen, 30);
    n = 0;
    for (i = 0; i < 30; i++) {
        s32 g = g_army_squad_order[i];
        if (g != 0xFF && ((Save87Squads *)g_army_org_workspace)->sq[g].b[3] != 0xFF) {
            if (++seen[g] == 1) {
                g_army_squad_order[n] = g;
                n++;
            }
        } else {
            g_army_squad_order[n] = 0xFF;
        }
    }
    for (i = 0; i < 30; i++) {
        if (((Save87Squads *)g_army_org_workspace)->sq[i].b[3] != 0xFF && seen[i] == 0) {
            g_army_squad_order[n] = i;
            n++;
            seen[i]++;
        }
    }
    if (n < 30) {
        g_army_squad_order[n] = 0xFF;
    }
}
