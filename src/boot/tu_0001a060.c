#include "common/event_message.h"
#include "common/os_message_queue.h"
#include "game/nu_si_message.h"
#include "common/os_thread.h"
#include "game/nu_sc_client.h"

typedef unsigned char u8;

typedef unsigned short u16;

typedef signed int s32;

typedef void *OSMesg;

typedef struct {
    u16 type;
    u8 status;
    u8 error;
} OSContStatus;

typedef MessageQueue OSMesgQueue;

extern MessageQueue D_800E9B88;
extern OSMesg D_800BBE60[];
extern Thread D_800BBE80;
extern MessageQueue D_800BE030;
extern OSMesgQueue D_800E7988;
extern NUCallBackList *D_800A9EA0;

s32 func_00020870(MessageQueue *mq, u8 *bitpattern, OSContStatus *status);
void func_00024f40(Thread *thread);

void func_0001a19c(void *arg);

u8 func_0001a060(void) {
    u8 pattern;
    OSContStatus status[4];
    osCreateMesgQueue(&D_800E9B88, D_800BBE60, 8);
    osSetEventMesg(5, &D_800E9B88, 0);
    func_00020870(&D_800E9B88, &pattern, status);
    osCreateThread(&D_800BBE80, 5, func_0001a19c, ((void *)0), &D_800BE030, 0x73);
    osStartThread(&D_800BBE80);
    return pattern;
}

s32 func_0001a0f8(NUScMsg mesg, void *dataPtr) {
    OSMesgQueue rtnMesgQ;
    NUSiCommonMesg siCommonMesg;
    OSMesg rtnMesgBuf;
    siCommonMesg.mesg = mesg;
    siCommonMesg.dataPtr = dataPtr;
    siCommonMesg.rtnMesgQ = &rtnMesgQ;
    osCreateMesgQueue(&rtnMesgQ, &rtnMesgBuf, 1);
    func_00023C10(&D_800E7988, (OSMesg)&siCommonMesg, 1);
    func_00023AE0(&rtnMesgQ, ((void *)0), 1);
    return siCommonMesg.error;
}

void func_0001a15c(void) {
    func_0001a0f8(0x7F00, ((void *)0));
}

void func_0001a17c(void) {
    osStartThread(&D_800BBE80);
}

void func_0001a19c(void *arg) {
    NUScClient siClient;
    OSMesg mesgBuf[8];
    OSMesg siMesg;
    NUCallBackList **siCallBackListPtr;
    s32 ret;
    u16 majorNo;
    u16 minorNo;
    osCreateMesgQueue(&D_800E7988, mesgBuf, 8);
    func_00019454(&siClient, &D_800E7988, 1);
    while (1) {
        func_00023AE0(&D_800E7988, &siMesg, 1);
        siCallBackListPtr = &D_800A9EA0;
        switch (((NUSiCommonMesg *)siMesg)->mesg) {
            case 1:
                if (*siCallBackListPtr == ((void *)0)) {
                    continue;
                }
                while (*siCallBackListPtr) {
                    if ((*siCallBackListPtr)->func[0]) {
                        ret = (*(*siCallBackListPtr)->func[0])(siMesg);
                    }
                    if (ret) {
                        break;
                    }
                    siCallBackListPtr = &(*siCallBackListPtr)->next;
                }
                break;
            case 0x7F00:
                func_00023C10(((NUSiCommonMesg *)siMesg)->rtnMesgQ, ((void *)0), 1);
                func_000194e4(&siClient, 0);
                func_00024f40(((void *)0));
                func_000194e4(&siClient, 1);
                break;
            default:
                majorNo = ((NUSiCommonMesg *)siMesg)->mesg & 0xFF00;
                minorNo = ((NUSiCommonMesg *)siMesg)->mesg & 0x00FF;
                while (*siCallBackListPtr) {
                    if ((*siCallBackListPtr)->majorNo == majorNo) {
                        if ((*siCallBackListPtr)->funcNum > minorNo) {
                            ((NUSiCommonMesg *)siMesg)->error = (*(*siCallBackListPtr)->func[minorNo])(siMesg);
                        }
                        if (((NUSiCommonMesg *)siMesg)->rtnMesgQ != ((void *)0)) {
                            func_00023C10(((NUSiCommonMesg *)siMesg)->rtnMesgQ, ((void *)0), 1);
                        }
                        break;
                    }
                    siCallBackListPtr = &(*siCallBackListPtr)->next;
                }
                break;
        }
    }
}
