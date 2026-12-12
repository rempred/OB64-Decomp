#include "common/os_message_queue.h"
#include "game/nu_si_message.h"
#include "common/types.h"

typedef void *OSMesg;

typedef MessageQueue OSMesgQueue;

typedef struct {
    u16 type;
    u8 status;
    u8 errno;
} OSContStatus;

typedef struct {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 errno;
} OSContPad;

extern OSMesgQueue D_800C4A00;
extern OSMesg D_800BE190;
extern OSMesgQueue D_800E9BF0;
extern OSMesg D_800BE194;
extern NUCallBackList D_800A9FF8;
extern s32 D_800C6D60;
extern OSContStatus D_800C4B38[4];
extern OSMesgQueue D_800E9B88;
extern u32 D_800C4B30;
extern OSContPad D_800C4BF0[4];
extern void (*D_800A9FE0)(u32);

void func_0001a9d0(void);
void func_0001aa40(void);
s32 func_00020690(void *queue);
void func_00020718(OSContPad *pad);
void D_8008A354(void);
s32 func_000205f0(void *queue);
void func_00020670(void *status);

u8 func_0001a660(void) {
    s32 cnt;
    u8 pattern;
    u8 bitmask;
    func_0001a9d0();
    osCreateMesgQueue(&D_800C4A00, &D_800BE190, 1);
    osCreateMesgQueue(&D_800E9BF0, &D_800BE194, 1);
    func_0001b530(&D_800A9FF8);
    func_0001aa40();
    bitmask = 1;
    pattern = 0;
    D_800C6D60 = 0;
    for (cnt = 0; cnt < 4; cnt++) {
        if (D_800C4B38[cnt].errno) {
            continue;
        }
        if ((D_800C4B38[cnt].type & 0x1F07) == 5) {
            pattern |= bitmask;
            D_800C6D60++;
        }
        bitmask <<= 1;
    }
    return pattern;
}

void func_0001a734(void) {
    func_0001b5d0(&D_800A9FF8);
}

void func_0001a754(void)
{
    func_00023C10(&D_800E9BF0, 0, 1);
}

void func_0001a77c(void) {
    func_00023AE0(&D_800E9BF0, ((void *)0), 1);
}

static s32 func_0001a7a4(OSContPad *pad, u32 lockflag) {
    s32 rtn;
    rtn = func_00020690(&D_800E9B88);
    if (rtn) {
        return rtn;
    }
    func_00023AE0(&D_800E9B88, ((void *)0), 1);
    if (lockflag & D_800C4B30) {
        return rtn;
    }
    D_8008A354();
    func_00020718(pad);
    func_0001a77c();
    return rtn;
}

s32 func_0001a82c(NUSiCommonMesg *mesg) {
    s32 rtn;
    rtn = func_000205f0(&D_800E9B88);
    if (rtn) {
        return rtn;
    }
    func_00023AE0(&D_800E9B88, ((void *)0), 1);
    func_00020670(D_800C4B38);
    return rtn;
}

s32 func_0001a87c(NUSiCommonMesg *mesg) {
    if (D_800C4B30) {
        return 0;
    }
    func_00023AE0(&D_800C4A00, ((void *)0), 0);
    func_0001a7a4(D_800C4BF0, 1);
    if (D_800A9FE0) {
        (*D_800A9FE0)(mesg->mesg);
    }
    func_00023C10(&D_800C4A00, ((void *)0), 0);
    return 0;
}

s32 func_0001a908(NUSiCommonMesg *mesg) {
    return func_0001a7a4(mesg->dataPtr, 0);
}

s32 func_0001a928(NUSiCommonMesg *message)
{
    s32 result;
    osRecvMesg(&D_800C4A00, 0, 0);
    result = func_0001a7a4(D_800C4BF0, 0);
    if (result != 0) {
        return result;
    }
    if (D_800A9FE0) {
        D_800A9FE0(message->mesg);
    }
    return 0;
}
