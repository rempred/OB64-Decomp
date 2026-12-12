#include "common/mus_effect.h"
#include "common/mus_synth.h"
#include "common/mus_voice.h"

extern AlGlobalsLike *D_800A9E54;
extern void *D_800A9E50;

void func_00018630(void);

void func_00018380(void *g, void *c) {
    if (!D_800A9E50) {
        D_800A9E50 = g;
        if (!D_800A9E54) {
            D_800A9E54 = g;
            func_000189d0(c);
        }
    }
}

void func_000183c4(void) {
    if (D_800A9E50) {
        func_00018630();
        D_800A9E50 = ((void *)0);
        D_800A9E54 = ((void *)0);
    }
}
