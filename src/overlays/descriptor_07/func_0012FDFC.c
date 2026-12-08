#include "game/stage_site.h"
extern u8 g_chaos_frame;
void func_0012FDFC(s32 loc) {
    s32 v;
    if (g_stage_site_records[loc].rate != 0xFF) {
        v = g_chaos_frame - 2;
        if (v > 100) {
            v = 100;
        } else if (v < 0) {
            v = 0;
        }
        g_chaos_frame = v;
    }
}
