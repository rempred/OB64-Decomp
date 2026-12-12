#include "common/mus_synth.h"
#include "common/mus_effect.h"
#include "common/mus_voice.h"
#include "common/audio_filter.h"

typedef struct {
    u32 w0;
    u32 w1;
} Acmd;

extern AlGlobalsLike *D_800A9E54;
extern const double D_800AE5E0;

Acmd *func_00016100(s32 sampleOffset, Acmd *p);
void _init_lpfilter(L4Lowpass *filter);
float func_0001fa3c(L4Delay *delay, int count);
u32 osVirtualToPhysical(void *address);

static Acmd *func_00017e90(ALFx *effect, ALDelay *delay, int output, Acmd *commands);
static Acmd *func_000180a0(ALFx *r, s16 *curr_ptr, s32 buff, s32 count, Acmd *p);
static Acmd *func_000181c8(ALFx *r, s16 *curr_ptr, s32 buff, Acmd *p);
static Acmd *func_000182e0(ALLowPass *lp, s32 buff, Acmd *p);

Acmd *func_00017990(s32 sampleOffset, Acmd *p) {
    Acmd *ptr = p;
    ALFx *r = D_800A9E54->unk34->unk20;
    s16 i, buff1, buff2, input, output;
    s16 *in_ptr, *out_ptr, *prev_out_ptr = 0;
    ALDelay *d;
    ptr = func_00016100(sampleOffset, p);
    input = 0x7C0;
    output = 0x930;
    buff1 = 0;
    buff2 = 0x170;
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(12) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(0) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)(0xDA83) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(0x7C0) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(input) & ((0x01 << (16)) - 1)) << (0))); };
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(12) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(0) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)(0x5A82) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(0x930) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(input) & ((0x01 << (16)) - 1)) << (0))); };
    ptr = func_000181c8(r, r->input, input, ptr);
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(2) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(output) & ((0x01 << (24)) - 1)) << (0))); _a->w1 = (u32)(184 << 1); };
    for (i = 0; i < r->section_count; i++) {
        d = &r->delay[i];
        in_ptr = &r->input[-d->input];
        out_ptr = &r->input[-d->output];
        if (in_ptr == prev_out_ptr) {
            { s16 t = buff2; buff2 = buff1; buff1 = t; };
        } else {
            ptr = func_000180a0(r, in_ptr, buff1, 184, ptr);
        }
        ptr = func_00017e90(r, d, buff2, ptr);
        if (d->ffcoef) {
            { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(12) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(0) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)((u16)d->ffcoef) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(buff1) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(buff2) & ((0x01 << (16)) - 1)) << (0))); };
            if (!d->rs && !d->lp) {
                ptr = func_000181c8(r, out_ptr, buff2, ptr);
            }
        }
        if (d->fbcoef) {
            { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(12) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(0) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)((u16)d->fbcoef) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(buff2) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(buff1) & ((0x01 << (16)) - 1)) << (0))); };
            ptr = func_000181c8(r, in_ptr, buff1, ptr);
        }
        if (d->lp) {
            ptr = func_000182e0(d->lp, buff2, ptr);
        }
        if (!d->rs) {
            ptr = func_000181c8(r, out_ptr, buff2, ptr);
        }
        if (d->gain) {
            { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(12) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(0) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)((u16)d->gain) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(buff2) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(output) & ((0x01 << (16)) - 1)) << (0))); };
        }
        prev_out_ptr = &r->input[d->output];
    }
    r->input += 184;
    if (r->input > &r->base[r->length]) {
        r->input -= r->length;
    }
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(10) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(output) & ((0x01 << (24)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(0x7C0) & ((0x01 << (16)) - 1)) << (16))) | ((u32)(((u32)(184 << 1) & ((0x01 << (16)) - 1)) << (0))); };
    return ptr;
}

int func_00017ca0(L4Effect *effect, int selector, int *value)
{
    int parameter = (selector - 2) % 8;
    int setting;
    selector = (selector - 2) / 8;
    setting = *value;
    switch (parameter) {
    case 0: effect->delays[selector].input = setting & ~7; break;
    case 1: effect->delays[selector].output = setting & ~7; break;
    case 3: effect->delays[selector].field08 = setting; break;
    case 2: effect->delays[selector].field0a = setting; break;
    case 4: effect->delays[selector].field0c = setting; break;
    case 5:
        effect->delays[selector].rate = 2.0 * ((float)setting / 1000.0f) / D_800A9E54->outputRate;
        break;
    case 6:
        effect->delays[selector].depth = ((float)setting / 173123.404906676) *
            (effect->delays[selector].output - effect->delays[selector].input);
        break;
    case 7:
        if (effect->delays[selector].lowpass) {
            effect->delays[selector].lowpass->cutoff = setting;
            _init_lpfilter(effect->delays[selector].lowpass);
        }
        break;
    }
    return 0;
}

static inline void queue_resample(u16 pitch, s32 input_offset, s32 output_buffer, Acmd *packet, ALDelay *delay)
{
    packet->w0 = 0x05000000 | (osVirtualToPhysical(delay->rs->state) & 0xFFFFFF);
    packet->w1 = ((u32)delay->rs->first << 30) | (pitch << 14) |
                 ((input_offset | 0x2E0) << 2) | (output_buffer & 3);
}

static Acmd *func_00017e90(ALFx *effect, ALDelay *delay, int output, Acmd *commands)
{
    s32 block_samples = 184;

    if (delay->rs) {
        short *address;
        s32 alignment_samples;
        u16 packed_pitch;
        int length = delay->output - delay->input;
        float modulation = func_0001fa3c((L4Delay *)delay, block_samples) / length;
        int pitch = (s32)(modulation * 32768.0f);
        float ratio = D_800AE5E0 - ((float)pitch / 32768.0f);
        float samples = delay->rs->delta + (float)block_samples * ratio;
        s32 sample_count = (s32)samples;

        delay->rs->delta = samples - sample_count;
        address = effect->input + (delay->rsdelta - delay->output);
        alignment_samples = ((s32)address & 7) >> 1;
        commands = func_000180a0(effect, address - alignment_samples, 0x2E0,
                                 sample_count + alignment_samples, commands);
        packed_pitch = (u16)(s32)(ratio * 32768.0f);
        queue_resample(packed_pitch, alignment_samples * 2, output >> 8, commands++, delay);
        delay->rs->first = 0;
        delay->rsdelta += sample_count - block_samples;
    } else {
        commands = func_000180a0(effect, effect->input - delay->output, output, block_samples, commands);
    }

    return commands;
}

static Acmd *func_000180a0(ALFx *r, s16 *curr_ptr, s32 buff, s32 count, Acmd *p) {
    Acmd *ptr = p;
    s32 after_end, before_end;
    s16 *updated_ptr, *delay_end;
    delay_end = &r->base[r->length];
    if (curr_ptr < r->base) {
        curr_ptr += r->length;
    }
    updated_ptr = curr_ptr + count;
    if (updated_ptr > delay_end) {
        after_end = updated_ptr - delay_end;
        before_end = delay_end - curr_ptr;
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(4) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(before_end << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(curr_ptr)); };
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(4) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(after_end << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff + (before_end << 1)) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(r->base)); };
    } else {
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(4) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(count << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(curr_ptr)); };
    }
    return ptr;
}

static Acmd *func_000181c8(ALFx *r, s16 *curr_ptr, s32 buff, Acmd *p) {
    Acmd *ptr = p;
    s32 after_end, before_end;
    s16 *updated_ptr, *delay_end;
    delay_end = &r->base[r->length];
    if (curr_ptr < r->base) {
        curr_ptr += r->length;
    }
    updated_ptr = curr_ptr + 184;
    if (updated_ptr > delay_end) {
        after_end = updated_ptr - delay_end;
        before_end = delay_end - curr_ptr;
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(6) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(before_end << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(curr_ptr)); };
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(6) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(after_end << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff + (before_end << 1)) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(r->base)); };
    } else {
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(6) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(184 << 1) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(buff) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(curr_ptr)); };
    }
    return ptr;
}

static Acmd *func_000182e0(ALLowPass *lp, s32 buff, Acmd *p) {
    Acmd *ptr = p;
    s32 t = buff >> 8;
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(11) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(32) & ((0x01 << (24)) - 1)) << (0))); _a->w1 = (u32)(osVirtualToPhysical(lp->fcvec.fccoef)); };
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(14) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(lp->first) & ((0x01 << (8)) - 1)) << (16))) | ((u32)(((u32)(lp->fgain) & ((0x01 << (16)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(t) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)((u32)(osVirtualToPhysical(lp->fstate))) & ((0x01 << (24)) - 1)) << (0))); };
    lp->first = 0;
    return ptr;
}
