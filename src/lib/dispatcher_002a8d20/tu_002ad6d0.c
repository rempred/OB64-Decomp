#include "game/combat_draw_commands.h"
#include "game/resource_dispatcher.h"
#include "game/resource_dispatcher_types.h"

extern DispatchScissor *D_8022A978;
extern u8 D_8022A980;

void *func_00001330(unsigned int size);
void *resource_free(void *);
int func_00283D94(int end, int start, int step, int duration);

void func_002AD6D0(s32 start_top, s32 start_bottom, s32 top, s32 bottom, s32 duration, s32 hold)
{
    D_8022A980 = 0x80;
    if (D_8022A978 == 0) {
        D_8022A978 = func_00001330(sizeof(*D_8022A978));
    }
    if (start_top == -1 && start_bottom == -1) {
        D_8022A978->start_top = 24;
        D_8022A978->start_bottom = 24;
    } else {
        D_8022A978->start_top = start_top;
        D_8022A978->start_bottom = start_bottom;
    }
    {
        DispatchScissor *state = D_8022A978;
        state->top = top;
        state->bottom = bottom;
        state->elapsed = 0;
        state->duration = duration;
        state->hold = hold;
    }
}

#define COORD(value) ((unsigned int)(int)((float)(value) * 4.0f) & 0xFFF)

int func_002AD7B0(void)
{
    DispatchScissor *state = D_8022A978;
    int top, bottom;
    if (state == 0) {
        return 0;
    }
    if (state->elapsed == state->duration) {
        if (state->hold == 0) {
            resource_free(state);
            D_8022A978 = 0;
            return 0;
        }
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000 | (state->top < 0 ? 0 : COORD(state->top)),
                         0x004FC000 | (239 - D_8022A978->bottom == 240 ? 0x3BC : COORD(239 - D_8022A978->bottom)));
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        return 1;
    } else {
        state->elapsed++;
        top = func_00283D94(state->top, state->start_top, state->elapsed, state->duration);
        bottom = func_00283D94(D_8022A978->bottom, D_8022A978->start_bottom,
                              D_8022A978->elapsed, D_8022A978->duration);
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xED000000 | (top < 0 ? 0 : COORD(top)),
                         0x004FC000 | (239 - bottom == 240 ? 0x3BC : COORD(239 - bottom)));
    }
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    return 1;
}

s32 func_002ADA20(void)
{
    DispatchScissor *state = D_8022A978;
    return state && state->elapsed != state->duration;
}

void func_002ADA48(void)
{
    resource_free(D_8022A978);
    D_8022A978 = 0;
}
