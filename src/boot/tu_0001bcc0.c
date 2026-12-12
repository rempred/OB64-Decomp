#include "common/os_pi_manager.h"
#include "common/event_message.h"
#include "common/os_pi_handle.h"

static Thread D_800C2380;
static unsigned char D_800C2530[4096];
static MessageQueue D_800C3530;
static void *D_800C3548[1];

extern MessageQueue __osPiAccessQueue;
extern int __osPiAccessQueueEnabled;

extern void __osPiCreateAccessQueue(void);
extern int osGetThreadPri(Thread *);
extern void osSetThreadPri(Thread *, int);
extern unsigned int __osDisableInt(void);
extern void __osRestoreInt(unsigned int);
extern void __osDevMgrMain(void *);
extern int __osPiRawStartDma(int, unsigned int, void *, unsigned int);
extern unsigned int osVirtualToPhysical(void *address);

void func_0001bcc0(int priority, MessageQueue *queue, void **messages, int count)
{
    int oldPriority;
    int currentPriority;
    unsigned int mask;
    if (D_800AA400.active)
        return;
    osCreateMesgQueue(queue, messages, count);
    osCreateMesgQueue(&D_800C3530, D_800C3548, 1);
    if (!__osPiAccessQueueEnabled)
        __osPiCreateAccessQueue();
    osSetEventMesg(8, &D_800C3530, (void *)0x22222222);
    oldPriority = -1;
    currentPriority = osGetThreadPri(0);
    if (currentPriority < priority) {
        oldPriority = currentPriority;
        osSetThreadPri(0, priority);
    }
    mask = __osDisableInt();
    D_800AA400.active = 1;
    D_800AA400.thread = &D_800C2380;
    D_800AA400.command_queue = queue;
    D_800AA400.event_queue = &D_800C3530;
    D_800AA400.access_queue = &__osPiAccessQueue;
    D_800AA400.dma = __osPiRawStartDma;
    D_800AA400.epi_dma = __osEPiRawStartDma;
    osCreateThread(&D_800C2380, 0, __osDevMgrMain, &D_800AA400,
                   D_800C2530 + sizeof(D_800C2530), priority);
    osStartThread(&D_800C2380);
    __osRestoreInt(mask);
    if (oldPriority != -1)
        osSetThreadPri(0, oldPriority);
}

int func_0001be50(OSPiHandle *handle, int direction, unsigned int deviceAddress,
                  void *dramAddress, unsigned int size)
{
    PiTimingState *current;
    unsigned int domain;
    while (*(volatile unsigned int *)0xA4600010 & 3)
        ;
    domain = handle->domain;
    if (__osCurrentHandle[domain]->type != handle->type) {
        current = __osCurrentHandle[domain];
        if (domain == 0) {
            if (current->latency != handle->latency)
                *(volatile unsigned int *)0xA4600014 = handle->latency;
            if (current->pageSize != handle->pageSize)
                *(volatile unsigned int *)0xA460001C = handle->pageSize;
            if (current->releaseDuration != handle->releaseDuration)
                *(volatile unsigned int *)0xA4600020 = handle->releaseDuration;
            if (current->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600018 = handle->pulse;
        } else {
            if (current->latency != handle->latency)
                *(volatile unsigned int *)0xA4600024 = handle->latency;
            if (current->pageSize != handle->pageSize)
                *(volatile unsigned int *)0xA460002C = handle->pageSize;
            if (current->releaseDuration != handle->releaseDuration)
                *(volatile unsigned int *)0xA4600030 = handle->releaseDuration;
            if (current->pulse != handle->pulse)
                *(volatile unsigned int *)0xA4600028 = handle->pulse;
        }
        current->type = handle->type;
        current->latency = handle->latency;
        current->pageSize = handle->pageSize;
        current->releaseDuration = handle->releaseDuration;
        current->pulse = handle->pulse;
    }
    *(volatile unsigned int *)0xA4600000 = osVirtualToPhysical(dramAddress);
    *(volatile unsigned int *)0xA4600004 =
        (handle->baseAddress | deviceAddress) & 0x1FFFFFFF;
    switch (direction) {
    case 0:
        *(volatile unsigned int *)0xA460000C = size - 1;
        break;
    case 1:
        *(volatile unsigned int *)0xA4600008 = size - 1;
        break;
    default:
        return -1;
    }
    return 0;
}
