#include "common/mus_effect.h"
#include "common/mus_synth.h"
#include "common/mus_voice.h"

typedef struct {
    u32 w0;
    u32 w1;
} Acmd;

extern AlGlobalsLike *D_800A9E54;

void func_000161a0(void *fx, void *c, void *hp);

void *func_00018f80(s16 bus, ALSynConfig *c, void *hp) {
    func_000161a0(&D_800A9E54->unk34->arr[bus], c, hp);
    return (void *)D_800A9E54->unk34->arr[bus];
}

Acmd *func_00018fd0(s32 sampleOffset, Acmd *p) {
    Acmd *ptr = p;
    Acmd *(*handler)(s32, Acmd *);
    {
        Acmd *_a = ptr++;
        _a->w0 = 0x020004E0;
        _a->w1 = 0x2E0;
    }
    handler = D_800A9E54->mainBus->handler;
    ptr = handler(sampleOffset, ptr);
    {
        Acmd *_a = ptr++;
        _a->w0 = 0x0C007FFF;
        _a->w1 = 0x07C004E0;
    }
    {
        Acmd *_a = ptr++;
        _a->w0 = 0x0C007FFF;
        _a->w1 = 0x09300650;
    }
    return ptr;
}
