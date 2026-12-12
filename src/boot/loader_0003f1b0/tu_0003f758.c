#include "common/mus_bank.h"
#include "game/sound_channel_services.h"
#include "game/sound_loader_calls.h"
#include "game/sound_mix_calls.h"

typedef struct {
    u32 start, end;
} SoundRomRange;

typedef struct {
    s32 volume, pan;
} SoundMix;

extern SoundChannel D_800EB0B0, D_800EB100, D_800EB150, D_800EB1A0;
extern SoundChannel D_800EB1F0, D_800EB240, D_800EB290;
extern SoundChannel g_bgm_sound_channel[];
extern SoundRomRange D_800EB4F0[];
extern SoundMix D_800EB2E0[];
extern MusBank D_80104710;
extern s32 D_80164760;

s32 func_00011f08(s32 handle);
s32 func_00011e54(s32 handle, s32 frames);
void func_00011d08(u32 flags, s32 speed);
s32 func_0001212c(s32 handle, s32 pan);
s32 func_000120a0(s32 handle, s32 tempo);
s32 func_00012030(s32 handle, float value);
void func_0001a380(u32 rom_address, u8 *destination, u32 size);
s32 func_000118f0(void *song);
s32 func_00011b70(s32 a);

void func_0003f758(SoundChannel *channel)
{
    switch (channel->saved[1]) {
    case 1:
        if (!func_00011f08(channel->handle))
            *(s32 *)&channel->unk10[0x10] = 0;
        break;
    case 2:
        func_000118c4(2, channel->param);
        break;
    case 3:
        func_00011f60(channel->handle, channel->param);
        break;
    case 4:
        channel->saved[0] = 0;
        channel->saved[2] = 0;
        func_00011e54(channel->handle, 0);
        break;
    case 5:
        channel->saved[0] = 0;
        func_00011e54(channel->handle, channel->param);
        break;
    case 6:
        D_800EB0B0.saved[0] = 0;
        D_800EB100.saved[0] = 0;
        D_800EB150.saved[0] = 0;
        D_800EB1A0.saved[0] = 0;
        func_00011d08(2, channel->saved[2]);
        break;
    case 7:
        D_800EB1F0.saved[0] = 0;
        D_800EB240.saved[0] = 0;
        D_800EB290.saved[0] = 0;
        func_00011d08(1, channel->saved[2]);
        break;
    case 8:
        D_800EB0B0.saved[0] = 0;
        D_800EB100.saved[0] = 0;
        D_800EB150.saved[0] = 0;
        D_800EB1A0.saved[0] = 0;
        D_800EB1F0.saved[0] = 0;
        D_800EB240.saved[0] = 0;
        D_800EB290.saved[0] = 0;
        func_00011d08(3, channel->saved[2]);
        break;
    case 9:
        func_00011fc0(channel->handle, channel->param);
        break;
    case 10:
        func_0001212c(channel->handle, channel->saved[2]);
        *(s32 *)&channel->unk40[4] = channel->saved[2];
        break;
    case 11:
        func_000120a0(channel->handle, channel->param);
        break;
    case 12:
        func_00012030(channel->handle, (u32)channel->param / 32768.0 - 1.0);
        break;
    }
}

static void func_0003F94C(SoundChannel *channel)
{
    channel->saved[0] = channel->request;
    channel->saved[1] = channel->command;
    channel->saved[2] = channel->fade;
    channel->request = 0;
    channel->command = 0;
    channel->fade = 0;
}

void func_0003f974(SoundChannel *ch)
{
    if (!func_00011f08(ch->handle)) {
        g_bgm_sound_channel[0].unk38 = 0;
        func_0003fa18(ch);
        return;
    }
    if (ch->unk38 == 0) {
        if (ch->saved[2] != 0) {
            func_00011e54(ch->handle, ch->saved[2]);
            (*(s32 *)((u8 *)(ch) + (0x3C))) = ch->saved[2] + 3;
        } else {
            func_00011e54(ch->handle, 1);
            (*(s32 *)((u8 *)(ch) + (0x3C))) = 3;
        }
        ch->unk38 = 2;
        (*(s32 *)((u8 *)(ch) + (0x40))) = ch->saved[0];
    } else {
        (*(s32 *)((u8 *)(ch) + (0x40))) = ch->saved[0];
    }
}

static inline void start_channel(SoundChannel *channel, u32 index)
{
    if (&channel->handle == &D_800EB150.handle)
        func_000121f0(&D_80104710);
    channel->handle = func_000118f0(*(u8 **)&channel->unk40[8]);
    /* KMC recomputes this byte offset after reloading the newly stored handle.
     * The mask drops only bits lost when scaling the index on the 32-bit target. */
    func_0001212c(*(volatile s32 *)&channel->handle,
                  D_800EB2E0[index & (~0U / sizeof(SoundMix))].pan);
}

void func_0003fa18(SoundChannel *channel)
{
    s32 index = channel->saved[0] - 1;

    if (func_00011f08(channel->handle))
        func_00011e54(channel->handle, 0);
    func_0001a380(D_800EB4F0[index].start, *(u8 **)&channel->unk40[8],
                  D_800EB4F0[index].end - D_800EB4F0[index].start + 4);
    func_000118c4(2, D_800EB2E0[index].volume);
    start_channel(channel, index);
    *(s32 *)&channel->unk10[0x10] = channel->saved[0];
}

void func_0003faf8(SoundChannel *ch)
{
    if ((*(s32 *)((u8 *)(ch) + (0x18))) != 0) {
        if (func_00011f08(ch->handle)) {
            func_00011e54(ch->handle, 0);
        }
    } else if (ch->unk28 != -1 && func_00011f08(ch->unk28)) {
        func_00011e54(ch->unk28, 0);
    }
    ch->unk28 = ch->handle;
    func_000121f0(&D_80104710);
    ch->handle = func_00011b70(ch->saved[0] - 1);
    (*(s32 *)((u8 *)(ch) + (0x20))) = ch->saved[0];
}

void func_0003fb94(SoundChannel *ch, s32 id)
{
    if (ch == &D_800EB1F0 || ch == &D_800EB240 || ch == ((void *)0)) {
        D_800EA924(ch, 1, id, 0x4000);
    } else if (ch == &D_800EB290) {
        D_800EA924(ch, 2, 0, 0x4000);
        D_800EA924(ch, 1, id, 0x4000);
    } else {
        ch->request = id + 1;
        ch->fade = 4;
        ch->pending = 1;
    }
}

static void func_0003FC40(SoundChannel *ch, s32 id, s32 fade)
{
    ch->request = id + 1;
    ch->fade = fade;
    ch->pending = 1;
}

void func_0003fc58(SoundChannel *ch)
{
    if (!D_800EA924(ch, 2, 0, 0x4000)) {
        ch->command = 5;
        ch->param = 4;
        ch->pending = 1;
    }
}

void func_0003fca4(void)
{
    g_bgm_sound_channel[0].saved[0] = 0;
    g_bgm_sound_channel[1].saved[0] = 0;
    g_bgm_sound_channel[2].saved[0] = 0;
    g_bgm_sound_channel[3].saved[0] = 0;
    g_bgm_sound_channel[4].saved[0] = 0;
    g_bgm_sound_channel[5].saved[0] = 0;
    g_bgm_sound_channel[6].saved[0] = 0;
    func_00011d08(3U, 0);
}

void func_0003fcfc(void)
{
    g_bgm_sound_channel[0].saved[0] = 0;
    g_bgm_sound_channel[1].saved[0] = 0;
    g_bgm_sound_channel[2].saved[0] = 0;
    g_bgm_sound_channel[3].saved[0] = 0;
    func_00011d08(2U, 0);
}

void func_0003fd3c(void)
{
    g_bgm_sound_channel[4].saved[0] = 0;
    g_bgm_sound_channel[5].saved[0] = 0;
    g_bgm_sound_channel[6].saved[0] = 0;
    func_00011d08(1U, 0);
}

void func_0003fd74(SoundChannel *ch, s32 v)
{
    if (!D_800EA924(ch, 2, v, 0x4000)) {
        ch->command = 5;
        ch->param = v;
        ch->pending = 1;
    }
}

static void func_0003FDC8(SoundChannel *ch, s32 param)
{
    ch->command = 2;
    ch->param = param;
    ch->pending = 1;
}

void func_0003fde0(SoundChannel *ch)
{
    func_00011f08(ch->handle);
}

static void func_0003FDFC(SoundChannel *ch, s32 param)
{
    ch->command = 11;
    ch->param = param;
    ch->pending = 1;
}

static void func_0003FE14(SoundChannel *ch, s32 param)
{
    ch->command = 3;
    ch->param = param;
    ch->pending = 1;
}

static void func_0003FE2C(SoundChannel *ch, s32 param)
{
    ch->command = 9;
    ch->param = param;
    ch->pending = 1;
}

static void func_0003FE44(SoundChannel *ch, s32 param)
{
    ch->command = 12;
    ch->param = param;
    ch->pending = 1;
}

static void func_0003FE5C(s32 v)
{
    D_80164760 = v;
}
