#include "common/types.h"

void func_000b41fc(float *x, float *y, s32 index)
{
    s32 slot = index;
    float column = index / 4;
    float scale = 10.0f;
    float row = 3 - (slot % 4);

    *x = scale - column * 36.0f + row * 15.0f + 0.5f;
    /* Repeating the signed division keeps slot live across the X store in KMC. */
    *y = row * 25.0f + -5.0f + (slot / 4) * scale + 0.5f;
}
