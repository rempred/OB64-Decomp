#include "game/cold_boot_task.h"

extern void *D_801F0530;
extern u16 D_801F0534;
extern Task23 *D_801F0560;
extern s32 D_801F0538;

void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void *func_000016C4(void *p);

void func_0023B3E0(void) {
    Task23 *p;
    s32 i;
    D_801F0538 = 3;
    D_801F0534 = 0;
    D_801F0530 = func_00001330(0x90);
    bzero(D_801F0530, 0x90);
    D_801F0560 = D_801F0530;
    for (i = 0; i < D_801F0538; i++) {
        D_801F0560[i].fn = ((void *)0);
    }
    p = D_801F0560;
    for (i = 1; i < D_801F0538; i++) {
        p->next = i;
        p++;
    }
    p->next = 0xFFFF;
}

void func_0023B498(void) {
    func_000016C4(D_801F0530);
}

void func_0023B4BC(void) {
    Task23 *t = D_801F0560;
    s32 i;
    for (i = 0; i < D_801F0538; t++, i++) {
        if (t->fn == ((void *)0)) {
            continue;
        }
        if (t->state >= 0x10) {
            t->fn(t->state, t);
            continue;
        }
        if (t->state != 0) {
            continue;
        }
        if (t->hC == -1) {
            continue;
        }
        if (--t->hC > 0) {
            continue;
        }
        t->state = t->nextState;
    }
}

Task23 *func_0023B588(Task23Callback fn) {
    Task23 *t = ((void *)0);
    if (D_801F0534 != 0xFFFF) {
        t = &D_801F0560[D_801F0534];
        D_801F0534 = t->next;
    }
    if (t != ((void *)0)) {
        t->fn = fn;
        t->hE = 0;
        fn(0x10, t);
    }
    return t;
}

void func_0023B5FC(Task23 *t) {
    t->fn = ((void *)0);
    t->hE = 0;
    t->next = D_801F0534;
    D_801F0534 = t - D_801F0560;
}

void func_0023B650(void *arg0, signed short arg1) {
    (*(signed short *)((signed char *)(arg0) + (0xC))) = -1;
    (*(signed short *)((signed char *)(arg0) + (0xA))) = arg1;
    (*(signed short *)((signed char *)(arg0) + (8))) = 0;
    (*(signed short *)((signed char *)(arg0) + (0xE))) = 1;
}

void func_0023B66C(Task23 *task)
{
    task->hC = 0;
    task->hE = 0;
}
