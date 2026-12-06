#include "game/scenario_graphics_request.h"

void bzero(void *p, s32 size);
void func_001459A4(u8 a) {
    u8 msg[8];
    u8 *p = msg;
    bzero(p, 8);
    p[0] = a;
    func_00145538(6, p);
}
