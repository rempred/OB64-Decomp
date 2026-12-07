typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef struct {
    u32 flags;
    u8 unk04[0x6C];
    s32 unk70;
} MapUnit;
extern s32 g_map_unit_active_count;
extern MapUnit *g_map_unit_ptrs[];
s32 func_001461D4(MapUnit *u) {
    s32 n = g_map_unit_active_count;
    s32 i;
    for (i = 0; i < n; i++) {
        if (g_map_unit_ptrs[i] == u) {
            return i;
        }
    }
    for (;;) {
    }
}
