#include "common/os_message_queue.h"

typedef unsigned char u8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef unsigned short u16;

typedef void *OSMesg;

typedef MessageQueue OSMesgQueue;

typedef struct {
    u32 type;
    u32 flags;
    u64 *ucode_boot;
    u32 ucode_boot_size;
    u64 *ucode;
    u32 ucode_size;
    u64 *ucode_data;
    u32 ucode_data_size;
    u64 *dram_stack;
    u32 dram_stack_size;
    u64 *output_buff;
    u64 *output_buff_size;
    u64 *data_ptr;
    u32 data_size;
    u64 *yield_data_ptr;
    u32 yield_data_size;
} OSTask;

typedef struct NUScTask_s {
    struct NUScTask_s *next;
    u32 state;
    u32 flags;
    void *framebuffer;
    OSTask list;
    OSMesgQueue *msgQ;
    OSMesg msg;
} NUScTask;

typedef Thread OSThread;

typedef s16 NUScMsg;

typedef struct {
    u64 *ucode;
    u64 *ucode_data;
} NUUcode;

extern volatile u32 D_800E79A4;
extern OSMesg D_800BBE40[];
extern OSMesgQueue D_800E9BA8;
extern void (*D_800A9E84)(NUScTask *);
extern void (*D_800A9E88)(NUScTask *);
extern void (*D_800A9E8C)(NUScTask *);
extern u32 D_800C4BD8;
extern NUScTask D_800E7D90[10];
extern NUScTask *D_800B9C80;
extern NUScMsg D_800B9C84;
extern NUScMsg D_800B9C86;
extern OSThread D_800B9C88;
extern u64 D_8009ECB0[];
extern u64 D_8009ED80[];
extern u64 D_800E8710[];
extern u64 D_800C7970[];
extern u64 D_800C6D70[];
extern NUUcode *D_800C4CE0;
extern void *D_800E8210;
extern void **D_800E8290;
extern u32 D_800C4BC4;
extern u32 D_800A9E80;
extern u32 D_800A9E70;
extern u16 D_800A9E90;
extern OSMesgQueue D_800E8B4C;
extern void (*D_800AA090)(u32);

u32 osSetIntMask(u32 mask);
void func_00019fe4(u8 active);
void func_00019fc0(void);
void osWritebackDCacheAll(void);
void func_00019e10(void);

void func_00019940(void *arg) {
    OSMesg taskMessage;
    NUScTask *gfxTask;
    s16 *msgtype;
    u32 mask;
    osCreateMesgQueue(&D_800E9BA8, D_800BBE40, 8);
loop:
    {
        func_00023AE0(&D_800E9BA8, &taskMessage, 1);
        gfxTask = taskMessage;
        msgtype = (s16 *)gfxTask->msg;
        switch (*msgtype) {
            case 4:
                if (D_800A9E84 != ((void *)0)) {
                    D_800A9E84(gfxTask);
                }
                if (D_800C4BD8 & 0x80) {
                    func_00019fe4(0);
                    D_800C4BD8 = 1;
                }
                break;
            case 8:
                if (D_800A9E88 != ((void *)0)) {
                    D_800A9E88(gfxTask);
                }
                break;
            case 0x10:
                if (D_800A9E8C != ((void *)0)) {
                    D_800A9E8C(gfxTask);
                }
                break;
            default:
                goto loop;
        }
        mask = osSetIntMask(1);
        D_800E79A4--;
        osSetIntMask(mask);
    }
    goto loop;
}

void func_00019a60(void) {
    u32 cnt;
    D_800B9C84 = 8;
    D_800B9C86 = 4;
    D_800E79A4 = 0;
    func_00019fc0();
    osCreateThread(&D_800B9C88, 5, func_00019940, ((void *)0), D_800BBE40, 60);
    osStartThread(&D_800B9C88);
    for (cnt = 0; cnt < 10; cnt++) {
        D_800E7D90[cnt].next = &D_800E7D90[cnt + 1];
        D_800E7D90[cnt].msgQ = &D_800E9BA8;
        D_800E7D90[cnt].list.type = 1;
        D_800E7D90[cnt].list.flags = 0;
        D_800E7D90[cnt].list.ucode_boot = D_8009ECB0;
        D_800E7D90[cnt].list.ucode_boot_size = (s32)D_8009ED80 - (s32)D_8009ECB0;
        D_800E7D90[cnt].list.ucode_size = 0x1000;
        D_800E7D90[cnt].list.ucode_data_size = 0x800;
        D_800E7D90[cnt].list.dram_stack = D_800E8710;
        D_800E7D90[cnt].list.dram_stack_size = 0x400;
        D_800E7D90[cnt].list.output_buff = D_800C7970;
        D_800E7D90[cnt].list.yield_data_ptr = D_800C6D70;
        D_800E7D90[cnt].list.yield_data_size = 0xC00;
        D_800E7D90[cnt].msgQ = &D_800E9BA8;
    }
    D_800E7D90[10 - 1].next = &D_800E7D90[0];
    D_800B9C80 = &D_800E7D90[0];
}

void func_00019c04(void *gfxList_ptr, u32 gfxListSize, u32 ucode, u32 flag) {
    u32 mask;
    D_800B9C80->list.data_ptr = gfxList_ptr;
    D_800B9C80->list.data_size = gfxListSize;
    D_800B9C80->list.flags = flag >> 16;
    D_800B9C80->list.ucode = D_800C4CE0[ucode].ucode;
    D_800B9C80->list.ucode_data = D_800C4CE0[ucode].ucode_data;
    D_800B9C80->flags = flag & 0xFFFF;
    D_800B9C80->framebuffer = D_800E8210;
    D_800B9C80->list.output_buff_size = (u64 *)(D_800A9E70 + (u32)D_800C7970);
    if (D_800A9E90 & 4) {
        D_800A9E90 ^= 4;
        D_800B9C80->list.flags |= 2;
    }
    D_800A9E90 = flag;
    if (flag & 1) {
        D_800B9C80->msg = &D_800B9C86;
        D_800C4BC4 = (D_800C4BC4 + 1) % D_800A9E80;
        D_800E8210 = D_800E8290[D_800C4BC4];
    } else {
        D_800B9C80->msg = &D_800B9C84;
    }
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    func_00023C10(&D_800E8B4C, D_800B9C80, 1);
    D_800B9C80 = D_800B9C80->next;
}

void func_00019d90(void *func) {
    u32 mask;
    func_00019e10();
    mask = osSetIntMask(1);
    D_800AA090 = (void (*)(u32))func;
    osSetIntMask(mask);
}
