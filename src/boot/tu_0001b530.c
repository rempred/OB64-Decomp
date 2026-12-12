#include "game/nu_si_message.h"

typedef signed int s32;
typedef unsigned int u32;

extern NUCallBackList *D_800A9EA0;

u32 osSetIntMask(u32 mask);

void func_0001b530(NUCallBackList *list) {
    NUCallBackList **siCallBackListPtr;
    s32 cnt;
    u32 mask;
    siCallBackListPtr = &D_800A9EA0;
    while (*siCallBackListPtr) {
        if ((*siCallBackListPtr)->majorNo == list->majorNo) {
            return;
        }
        siCallBackListPtr = &(*siCallBackListPtr)->next;
    }
    for (cnt = 1; list->func[cnt] != ((void *)0); cnt++) {
    }
    mask = osSetIntMask(1);
    *siCallBackListPtr = list;
    list->next = ((void *)0);
    list->funcNum = cnt;
    osSetIntMask(mask);
}

void func_0001b5d0(NUCallBackList *list) {
    NUCallBackList **siCallBackListPtr;
    NUCallBackList *siCallBackPtr;
    u32 mask;
    siCallBackListPtr = &D_800A9EA0;
    while (*siCallBackListPtr) {
        siCallBackPtr = (*siCallBackListPtr)->next;
        if (siCallBackPtr == list) {
            mask = osSetIntMask(1);
            (*siCallBackListPtr)->next = siCallBackPtr->next;
            siCallBackPtr->next = ((void *)0);
            osSetIntMask(mask);
            break;
        }
        siCallBackListPtr = &(*siCallBackListPtr)->next;
    }
}
