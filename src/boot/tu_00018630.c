#include "common/mus_synth.h"
#include "common/mus_effect.h"
#include "common/mus_voice.h"

extern AlGlobalsLike *D_800A9E54;

ALParam *func_00018da8(void);
s32 func_00016c38(void *filter, s32 paramID, void *param);

void func_00018630(void)
{
    D_800A9E54->head = 0;
}

void func_00018640(N_ALVoice *v, u8 fxmix) {
    ALParam *update;
    if (v->pvoice) {
        update = func_00018da8();
        if (update) {
            update->delta = D_800A9E54->paramSamples + v->pvoice->offset;
            update->type = 16;
            if (fxmix > 127) {
                fxmix = 127;
            }
            update->data.i = fxmix;
            update->next = 0;
            func_00016c38(v->pvoice, 3, update);
        }
    }
}
