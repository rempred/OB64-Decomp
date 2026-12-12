#include "common/types.h"
#include "game/cutscene_audio_envelope.h"
#include "game/cutscene_scene.h"
#include "game/effect_presentation_p04.h"
#include "game/sound_channel.h"
#include "game/sound_channel_services.h"
#include "game/sound_channel_table.h"
#include "game/sound_mix_calls.h"

typedef float f32;

typedef struct AudioGainEntry {
    s32 gain;
    u8 unk04[4];
} AudioGainEntry;

/* The request loop uses three slots beginning at field_1CB2. */
typedef struct CutscenePendingAudio {
    u8 unk00[0x1CB2];
    u8 requests[3];
} CutscenePendingAudio;

extern s32 D_8022A990;
extern u8 D_8018FC19;
extern s32 D_8022A720;
extern s32 D_8022A734;
extern s32 D_8022A738;
extern s32 D_8022A73C;
extern s32 D_8022A740;
extern s32 D_8022A744;
extern s32 D_8022A748;
extern s32 D_8022A778;
extern s32 D_8022A78C;
extern s32 D_8022A790;
extern s32 D_8022A794;
extern s32 D_8022A798;
extern s32 D_8022A79C;
extern s32 D_8022A7A0;
extern s16 D_8022A994;
extern SoundChannel D_800EB0B0;
extern AudioGainEntry D_800EB2E0[];
extern SoundChannel D_800EB100, D_800EB150, D_800EB1A0;
extern SoundChannel D_800EB1F0, D_800EB240, D_800EB290;

static SoundChannel *cutscene_channels[] = {
    &D_800EB0B0, &D_800EB100, &D_800EB150, &D_800EB1A0,
    &D_800EB1F0, &D_800EB240, &D_800EB290
};
static CutsceneAudioEnvelope *audio_envelope = 0;

s32 func_00284288(void);
s32 func_00011f08(s32 handle);
void D_800EA6C8(SoundChannel *channel);
void D_800EA714(void);
void D_801C5938(void *channel, s32 sound_id);
void D_800EA838(SoundChannel *p, s32 gain);
void D_800EA884(SoundChannel *p, s32 gain);
void *func_00070F30(u32 size);
void bzero(void *memory, s32 size);
void *func_000016C4(void *p);
void *resource_free(void *memory);
s32 D_8016FEF4(s16 flag);
void D_800EA7E4(SoundChannel *channel, s32 gain);

void func_00282FE0(void) {
    if (!D_8018FC19) {
        D_8022A740 = 0;
        D_8022A744 = 0;
        D_8022A748 = 0;
        D_8022A738 = 0;
        D_8022A73C = 0;
        D_8022A798 = 0;
        D_8022A79C = 0;
        D_8022A7A0 = 0;
        D_8022A78C = 0;
        D_8022A790 = 0;
        *(f32 *)&D_8022A734 = 360.0f;
        *(f32 *)&D_8022A720 = 38.0f;
        *(f32 *)&D_8022A794 = 360.0f;
        *(f32 *)&D_8022A778 = 38.0f;
    }
    D_8022A990 = 0;
    func_00284288();
}

void cutscene_sound_handle_request(s32 channel_index, s32 command, s32 sound_id)
{
    if (channel_index == 7) {
        if (command == 1) {
            D_800EA714();
        }
        return;
    }

    if (command == 0) {
        if (channel_index < 3 && func_00011f08(cutscene_channels[channel_index]->handle) != 0) {
            ((CutscenePendingAudio *)g_cutscene_scene_manager)->requests[channel_index] = sound_id;
            D_800EA6C8(cutscene_channels[channel_index]);
            return;
        }
        if (D_8022A994 == 0) {
            D_800EA6B0(cutscene_channels[channel_index], sound_id, 5);
            return;
        }
        D_801C5938(cutscene_channels[channel_index], sound_id);
        return;
    }

    if (command == 1) {
        D_800EA6C8(cutscene_channels[channel_index]);
        return;
    }

    if (channel_index != 5) {
        D_800EA6B0(cutscene_channels[channel_index], sound_id, 0xA);
        return;
    }

    D_800EA604(cutscene_channels[5], sound_id);
}

void func_002831E0(s32 channel_index, s32 gain) {
    if (channel_index == 7) {
        D_800EA838(&D_800EB0B0, gain);
    } else {
        D_800EA884(cutscene_channels[channel_index], gain);
    }
}

void cutscene_audio_envelope_start(s32 route, s32 gainIndex, s32 step, s32 duration) {
    s32 halfStep = step / 2;

    if (audio_envelope == 0) {
        /* Retail passes 4 to both calls before writing the four halfwords. */
        audio_envelope = func_00070F30(4);
        bzero(audio_envelope, 4);
        if ((u32)route - 2U < 5U) {
            audio_envelope->gain = 0x7FFF;
        } else {
            audio_envelope->gain = D_800EB2E0[gainIndex].gain;
        }
        if (step > 0) {
            /* The gain adjustment wraps before being stored in a halfword. */
            audio_envelope->gain =
                (u16)audio_envelope->gain - (u32)halfStep * (u32)duration;
        }
    }
    audio_envelope->step = halfStep;
    audio_envelope->remaining = duration;
    audio_envelope->route = route;
}

void cutscene_audio_envelope_clear(void) {
    func_000016C4(audio_envelope);
    audio_envelope = 0;
    func_000118c4(1, 0x7FFF);
}

void cutscene_audio_envelope_update(void) {
    /* Reusing the loop index's register for the unclamped gain matches retail. */
    s32 indexOrGain;
    SoundChannel **context;
    CutsceneAudioEnvelope *toFree;
    CutsceneAudioEnvelope *envelope;
    CutsceneAudioEnvelope *output;
    s16 remaining;
    s32 route;

    if (g_cutscene_scene_manager != 0) {
        indexOrGain = 0;
        context = cutscene_channels;
        do {
            if (((CutscenePendingAudio *)g_cutscene_scene_manager)->requests[indexOrGain] != 0 &&
                func_00011f08((*context)->handle) == 0) {
                func_00208DC8(*context, ((CutscenePendingAudio *)g_cutscene_scene_manager)->requests[indexOrGain]);
                func_000118c4(2, 0x7FFF);
                toFree = audio_envelope;
                if (toFree != 0) {
                    resource_free(toFree);
                    audio_envelope = 0;
                    func_000118c4(1, 0x7FFF);
                }
                ((CutscenePendingAudio *)g_cutscene_scene_manager)->requests[indexOrGain] = 0;
            }
            indexOrGain++;
            context++;
        } while (indexOrGain < 3);
    }

    envelope = audio_envelope;
    if (envelope != 0) {
        remaining = envelope->remaining;
        if (remaining > 0) {
            indexOrGain = envelope->gain + envelope->step;
            envelope->remaining = remaining - 1;
            if (indexOrGain < 0) {
                envelope->gain = 0;
            } else if (indexOrGain > 0x7FFF) {
                envelope->gain = 0x7FFF;
            } else {
                envelope->gain = indexOrGain;
            }

            output = audio_envelope;
            route = output->route;
            if (route == 7) {
                func_000118c4(3, output->gain);
            } else if (route >= 2) {
                func_000118c4(1, output->gain);
            } else {
                func_000118c4(2, output->gain);
            }
        }
    }
}

void func_002834C4(s32 channel_index, s32 gain) {
    s32 index;
    s32 end;
    index = 0;
    if (D_8016FEF4(0xB5) == 1) {
        return;
    }
    if (channel_index == 7) {
        end = 7;
    } else {
        index = channel_index;
        end = channel_index + 1;
    }
    for (; index < end; index++) {
        D_800EA7E4(cutscene_channels[index], gain);
    }
}

void func_00283564(s32 channel_index, s32 first, s32 second, s32 scaled_value) {
    s32 index = 0;
    s32 end;
    if (channel_index == 7) {
        end = 7;
    } else {
        index = channel_index;
        end = channel_index + 1;
    }
    for (; index < end; index++) {
        if (first != -1) {
            D_800EA86C(cutscene_channels[index], first);
        }
        if (second != -1) {
            D_800EA89C(cutscene_channels[index], second);
        }
        if (scaled_value != -1) {
            D_800EA8B4(cutscene_channels[index], scaled_value / 128);
        }
    }
}

void func_0028364C(void)
{
}

void func_00283654(void)
{
    *(int *)0x8022A990 = 1;
}

void func_00283664(void) {
    if ((u32)(D_8022A990 - 1) < 0xFFFFFFE) {
        D_8022A990++;
    }
}

int func_00283694(void)
{
    return *(int *)0x8022A990 - 1;
}

void func_002836A4(void)
{
    *(int *)0x8022A990 = 0;
}
