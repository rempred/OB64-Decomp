#include "common/mus_voice.h"

#define MOVE_BUFFER(packet, in, out, length)                                                       \
    {                                                                                              \
        Acmd *command = (packet);                                                                  \
        command->w0 = 0x0A000000U | ((in) & 0xFFFFFFU);                                            \
        command->w1 = ((u32)(u16)(out) << 16) | ((length) & 0xFFFFU);                              \
    }

#define CLEAR_BUFFER(packet, address, length)                                                      \
    {                                                                                              \
        Acmd *command = (packet);                                                                  \
        command->w0 = 0x02000000U | ((address) & 0xFFFFFFU);                                       \
        command->w1 = (length);                                                                    \
    }

typedef struct {
    u32 w0, w1;
} Acmd;

void mem_byte_copy(const void *src, void *dest, s32 len);

static Acmd *func_00017664(Acmd *ptr, N_PVoice *f, s32 tsam, s32 nbytes, s16 outp, s16 inp, u32 flags);

Acmd *func_00017090(N_PVoice *source, s16 *output, s32 count, Acmd *commands)
{
    N_PVoice *voice;
    s16 input_buffer;
    s32 decoded_partial, looping, chunk_samples, buffered_samples, decode_samples, frames,
        compressed_bytes, overflow, missing_samples;
    s32 temporary_offset, destination;
    Acmd *packet;
    decoded_partial = 0;
    packet = commands;
    voice = source;
    if (!count)
        return commands;
    commands++;
    packet->w0 = 0x0B000000U | (voice->dc_bookSize & 0xFFFFFF);
    packet->w1 = (u32)voice->dc_table->waveInfo.adpcmWave.book->book & 0x1FFFFFFF;
    input_buffer = 0;
    looping = 0;
    if (count + voice->dc_sample > voice->dc_loop.end)
        looping = voice->dc_loop.count > 0;
    chunk_samples = count;
    if (looping)
        chunk_samples = voice->dc_loop.end - voice->dc_sample;
    if (voice->dc_lastsam)
        buffered_samples = 16 - voice->dc_lastsam;
    else
        buffered_samples = 0;
    decode_samples = chunk_samples - buffered_samples;
    if (decode_samples < 0)
        decode_samples = 0;
    frames = (decode_samples + 15) >> 4;
    compressed_bytes = frames * 9;
    if (looping) {
        commands = func_00017664(commands, voice, decode_samples, compressed_bytes, *output,
                                 input_buffer, voice->dc_first);
        if (voice->dc_lastsam)
            *output += voice->dc_lastsam * 2;
        else
            *output += 32;
        voice->dc_lastsam = voice->dc_loop.start & 15;
        voice->dc_memin = (int)(voice->dc_table->base + ((voice->dc_loop.start >> 4) + 1) * 9);
        voice->dc_sample = voice->dc_loop.start;
        destination = *output;
        while (chunk_samples < count) {
            temporary_offset = (destination + ((frames + 1) << 5) + 16) & ~31;
            count -= chunk_samples;
            destination += chunk_samples << 1;
            if (voice->dc_loop.count != (u32)-1 && voice->dc_loop.count != 0)
                voice->dc_loop.count--;
            chunk_samples = (u32)count < voice->dc_loop.end - voice->dc_loop.start
                                ? count
                                : voice->dc_loop.end - voice->dc_loop.start;
            decode_samples = chunk_samples - 16 + voice->dc_lastsam;
            if (decode_samples < 0)
                decode_samples = 0;
            frames = (decode_samples + 15) >> 4;
            compressed_bytes = frames * 9;
            commands = func_00017664(commands, voice, decode_samples, compressed_bytes,
                                     temporary_offset, input_buffer, voice->dc_first | 2);
            MOVE_BUFFER(commands++, temporary_offset + (voice->dc_lastsam << 1), destination,
                        chunk_samples << 1);
        }
        voice->dc_lastsam = (count + voice->dc_lastsam) & 15;
        voice->dc_sample += count;
        voice->dc_memin += frames * 9;
        return commands;
    } else {
        overflow = (u8 *)voice->dc_memin + compressed_bytes -
                   (voice->dc_table->base + voice->dc_table->len);
        if (overflow < 0)
            overflow = 0;
        chunk_samples = frames << 4;
        missing_samples = (overflow / 9) << 4;
        if (missing_samples > chunk_samples + buffered_samples)
            missing_samples = chunk_samples + buffered_samples;
        compressed_bytes -= overflow;
        if (missing_samples - (missing_samples & 15) < count) {
            decoded_partial = 1;
            commands = func_00017664(commands, voice, chunk_samples - missing_samples,
                                     compressed_bytes, *output, input_buffer, voice->dc_first);
            if (voice->dc_lastsam)
                *output += voice->dc_lastsam * 2;
            else
                *output += 32;
            voice->dc_lastsam = (count + voice->dc_lastsam) & 15;
            voice->dc_sample += count;
            voice->dc_memin += frames * 9;
        } else {
            voice->dc_lastsam = 0;
            voice->dc_memin += frames * 9;
        }
        if (missing_samples) {
            voice->dc_lastsam = 0;
            if (decoded_partial)
                decode_samples = (buffered_samples + chunk_samples - missing_samples) << 1;
            else
                decode_samples = 0;
            CLEAR_BUFFER(commands++, decode_samples + *output, missing_samples << 1);
        }
    }

    return commands;
}

void func_000174d8(void *filter, s32 paramID, void *param) {
    N_PVoice *a = (N_PVoice *)filter;
    switch (paramID) {
        case 5:
            a->dc_table = (ALWaveTable *)param;
            a->dc_memin = (s32)a->dc_table->base;
            a->dc_sample = 0;
            switch (a->dc_table->type) {
                case 0:
                    a->dc_table->len = 9 * ((s32)(a->dc_table->len / 9));
                    a->dc_bookSize = 2 * a->dc_table->waveInfo.adpcmWave.book->order *
                                     a->dc_table->waveInfo.adpcmWave.book->npredictors * 8;
                    if (a->dc_table->waveInfo.adpcmWave.loop) {
                        a->dc_loop.start = a->dc_table->waveInfo.adpcmWave.loop->start;
                        a->dc_loop.end = a->dc_table->waveInfo.adpcmWave.loop->end;
                        a->dc_loop.count = a->dc_table->waveInfo.adpcmWave.loop->count;
                        mem_byte_copy(a->dc_table->waveInfo.adpcmWave.loop->state, a->dc_lstate, 0x20);
                    } else {
                        a->dc_loop.start = a->dc_loop.end = a->dc_loop.count = 0;
                    }
                    break;
                case 1:
                    if (a->dc_table->waveInfo.rawWave.loop) {
                        a->dc_loop.start = a->dc_table->waveInfo.rawWave.loop->start;
                        a->dc_loop.end = a->dc_table->waveInfo.rawWave.loop->end;
                        a->dc_loop.count = a->dc_table->waveInfo.rawWave.loop->count;
                    } else {
                        a->dc_loop.start = a->dc_loop.end = a->dc_loop.count = 0;
                    }
                    break;
                default:
                    break;
            }
            break;
        case 4:
            a->dc_lastsam = 0;
            a->dc_first = 1;
            a->dc_sample = 0;
            if (a->dc_table) {
                a->dc_memin = (s32)a->dc_table->base;
                if (a->dc_table->type == 0) {
                    if (a->dc_table->waveInfo.adpcmWave.loop) {
                        a->dc_loop.count = a->dc_table->waveInfo.adpcmWave.loop->count;
                    }
                } else if (a->dc_table->type == 1) {
                    if (a->dc_table->waveInfo.rawWave.loop) {
                        a->dc_loop.count = a->dc_table->waveInfo.rawWave.loop->count;
                    }
                }
            }
            break;
        default:
            break;
    }
}

static Acmd *func_00017664(Acmd *ptr, N_PVoice *f, s32 tsam, s32 nbytes, s16 outp, s16 inp, u32 flags) {
    s32 dramAlign, dramLoc;
    if (nbytes > 0) {
        dramLoc = (f->dc_dma)(f->dc_memin, nbytes, f->dc_dmaState);
        dramAlign = dramLoc & 0x7;
        nbytes += dramAlign;
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(4) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(nbytes + 8 - (nbytes & 0x7)) & ((0x01 << (12)) - 1)) << (12))) | ((u32)(((u32)(inp) & ((0x01 << (12)) - 1)) << (0))); _a->w1 = (u32)(dramLoc - dramAlign); };
    } else {
        dramAlign = 0;
    }
    if (flags & 2) {
        { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(15) & ((0x01 << (8)) - 1)) << (24))); _a->w1 = (u32)(((u32)(f->dc_lstate) & 0x1FFFFFFF)); };
    }
    { Acmd *_a = (Acmd *)ptr++; _a->w0 = ((u32)(((u32)(1) & ((0x01 << (8)) - 1)) << (24))) | ((u32)(((u32)(f->dc_state) & ((0x01 << (24)) - 1)) << (0))); _a->w1 = ((u32)(((u32)(flags) & ((0x01 << (4)) - 1)) << (28))) | ((u32)(((u32)(tsam << 1) & ((0x01 << (12)) - 1)) << (16))) | ((u32)(((u32)(dramAlign) & ((0x01 << (4)) - 1)) << (12))) | ((u32)(((u32)(outp) & ((0x01 << (12)) - 1)) << (0))); };
    f->dc_first = 0;
    return ptr;
}
