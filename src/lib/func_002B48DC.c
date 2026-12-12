#include "common/types.h"

extern void memset_00023780(void *destination, s32 bytes);

void func_002B48DC(s16 *pixels, s16 width, s16 height)
{
    s16 *edge;
    s32 row;

    edge = pixels;
    memset_00023780(edge, height * 2);
    edge = pixels + (height - 1) * width;
    memset_00023780(edge, height * 2);

    edge = pixels;
    for (row = 0; row < height; row++) {
        *edge = 0;
        edge += width - 1;
        *edge++ = 0;
    }
}
