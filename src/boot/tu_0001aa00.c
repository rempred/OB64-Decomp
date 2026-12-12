#include "common/bcopy.h"

typedef signed char s8;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
typedef signed short s16;
typedef unsigned int u32;

typedef struct {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 errno;
} OSContPad;

typedef s16 NUScMsg;

extern OSContPad D_800C4BF0[4];
extern void (*D_800A9FE0)(u32);

void D_8008A354(void);
void func_0001a77c(void);
s32 func_0001a0f8(NUScMsg mesg, void *dataPtr);
u32 osSetIntMask(u32 mask);

void func_0001aa00(OSContPad *contdata) {
    D_8008A354();
    bcopy(D_800C4BF0, contdata, sizeof(OSContPad) * 4);
    func_0001a77c();
}

void func_0001aa40(void) {
    func_0001a0f8(0x103, ((void *)0));
}

void func_0001aa60(void (*func)(u32)) {
    u32 mask;
    mask = osSetIntMask(1);
    D_800A9FE0 = func;
    osSetIntMask(mask);
}
