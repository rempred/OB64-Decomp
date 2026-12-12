#include "common/types.h"

unsigned short D_801794C8(signed char *text);

s32 func_00051400(u8 **cursor)
{
    s16 digit;
    s32 zero;
    u8 *text = *cursor;
    s32 value = 0;
    u8 byte;

    if (*text != 0) {
        do {
            u8 *next = text + 1;
            *cursor = next;
            zero = '0';
            byte = text[1];
            digit = byte - zero;
            if ((u32)digit >= 10) {
                break;
            }
            value = ((value * 10) - zero) + byte;
            text = next;
        } while (byte != 0);
    }
    return value;
}

s32 func_00051450(u8 c) {
    if (c < 0x81 || (u8)(c + 0x60) < 0x40 || c >= 0xFD) {
        return 0;
    }
    return 1;
}

int func_0005148c(void *text)
{
    return D_801794C8(text);
}
