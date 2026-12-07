typedef signed int s32;
typedef unsigned int u32;
void D_801B2B78(u32 *unit);
extern u32 *g_map_unit_ptrs[];
void func_00131050(void) {
    s32 i;
    for (i = 0; i < 50; i++) {
        D_801B2B78(g_map_unit_ptrs[i]);
    }
}
