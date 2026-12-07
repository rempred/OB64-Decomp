typedef unsigned char u8;
typedef unsigned short u16;
extern u8 *g_army_org_workspace;
typedef struct {
    u8 b[0x36];
} OrgSquad;
int func_000bd154(int sq);
void func_000b7910(u16 sq, u16 v) {
    OrgSquad *q = &((OrgSquad *)(g_army_org_workspace + 0x117C))[sq];
    if (q->b[4 + v] != 0xFF) {
        q->b[3] = v;
    }
    q->b[0x1D] = func_000bd154(sq);
}
