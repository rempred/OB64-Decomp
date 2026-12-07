typedef unsigned char u8;
typedef signed int s32;
extern u8 g_battle_side1_source[];
u8 *battle_find_side_legion_desc(s32 enemy);
extern inline u8 *battle_get_active_side_legion_desc(s32 side) {
    u8 *p = g_battle_side1_source;
    if (!side) {
        p -= 12;
    }
    if (p[1] & 1) {
        return battle_find_side_legion_desc(side);
    }
    return ((void *)0);
}
u8 func_00224860(s32 side) {
    u8 *r = battle_get_active_side_legion_desc(side);
    if (r != ((void *)0)) {
        return r[8];
    }
    return 0xFF;
}
