#include "common/mus_bank.h"
#include "game/sound_loader_calls.h"
#include "game/sound_request_queue.h"

extern SoundChannel D_800EB1F0, D_800EB240, D_800EB290;
extern u8 D_800EB700[];
extern MusBank D_80104710;

s32 func_00011f08(s32 handle);
s32 func_00011b70(s32 id);
s32 func_00011e54(s32 handle, s32 frames);

static void func_000400D0(u8 command, u8 channel, u16 value, u16 priority, u8 flags);
static s32 func_000405B8(u8 command, u16 limit);

void func_0003fe70(void)
{
    int slot;
    for (slot = 15; slot >= 0; slot--)
        D_800EB8F0[slot].command = 0;
    for (slot = 15; slot >= 0; slot--)
        D_800EB970[slot].state = 0;
    D_800EBAF0 = 0;
}

s32 func_0003feb4(SoundChannel *channel, s32 command, u16 value, s32 priority)
{
    if (channel == &D_800EB1F0)
        func_0003ff4c(command, 4, value, priority, 0);
    else if (channel == &D_800EB240)
        func_0003ff4c(command, 5, value, priority, 0);
    else if (channel == &D_800EB290)
        func_0003ff4c(command, 6, value, priority, 2);
    else if (channel == 0)
        func_0003ff4c(command, 7, value, priority, 1);
    else
        return 0;
    return 1;
}

void func_0003ff4c(u8 command, u8 channel, u16 value, u16 priority, u8 flags)
{
    s32 i;

    switch (command) {
    case 1:
        if (!(flags & 2)) {
            for (i = 0; i < 16; i++) {
                if (D_800EB8F0[i].command == 1 && value == D_800EB8F0[i].value) {
                    if (D_800EB8F0[i].priority < priority)
                        D_800EB8F0[i].priority = priority;
                    return;
                }
            }
        }
        break;
    case 2:
        if (value == 0) {
            for (i = 0; i < 16; i++) {
                if (D_800EB8F0[i].command == 1 && D_800EB8F0[i].channel == channel)
                    D_800EB8F0[i].command = 0;
            }
        }
        for (i = 0; i < 16; i++) {
            if (D_800EB8F0[i].command == 2 && channel == D_800EB8F0[i].channel) {
                D_800EB8F0[i].value = value;
                if (D_800EB8F0[i].priority < priority)
                    D_800EB8F0[i].priority = priority;
                return;
            }
        }
        break;
    }
    func_000400D0(command, channel, value, priority, flags);
}

static void func_000400D0(u8 command, u8 channel, u16 value, u16 priority, u8 flags)
{
    int i, lowest = 0;

    for (i = 0; i < 16; i++) {
        if (D_800EB8F0[i].command == 0) {
            D_800EB8F0[i].command = command;
            D_800EB8F0[i].channel = channel;
            D_800EB8F0[i].value = value;
            D_800EB8F0[i].priority = priority;
            D_800EB8F0[i].flags = flags;
            return;
        }
        if (D_800EB8F0[i].priority < D_800EB8F0[lowest].priority)
            lowest = i;
    }
    if (D_800EB8F0[lowest].priority < priority) {
        D_800EB8F0[lowest].command = command;
        D_800EB8F0[lowest].channel = channel;
        D_800EB8F0[lowest].value = value;
        D_800EB8F0[lowest].priority = priority;
        D_800EB8F0[lowest].flags = flags;
    }
}

void func_000401b4(void)
{
    s32 available = 8;
    s32 i, request;
    s32 voice_usage;
    u16 priority;

    D_800EBAF0 = 0;
    for (i = 0; i < 16; i++) {
        if (D_800EB970[i].state) {
            voice_usage = func_00011f08(D_800EB970[i].handle);
            if (!voice_usage)
                D_800EB970[i].state = 0;
            else {
                available -= D_800EB970[i].cost;
                D_800EB970[i].state = 2;
            }
        }
    }
    priority = 0xFFFF;
    while ((request = func_000405B8(2, priority)) >= 0) {
        priority = D_800EB8F0[request].priority;
        for (i = 0; i < 16; i++) {
            if (D_800EB970[i].state && D_800EB970[i].channel == D_800EB8F0[request].channel) {
                D_800EB9F0[D_800EBAF0].handle = &D_800EB970[i].handle;
                D_800EB9F0[D_800EBAF0].value = D_800EB8F0[request].value;
                D_800EB9F0[D_800EBAF0].command = 2;
                D_800EBAF0++;
            }
        }
        D_800EB8F0[request].command = 0;
    }
    priority = 0xFFFF;
    while ((request = func_000405B8(1, priority)) >= 0) {
        u16 value = D_800EB8F0[request].value;
        priority = D_800EB8F0[request].priority;
        voice_usage = (D_800EB700[value >> 1] >> ((~value & 1) * 4)) & 15;
        if (available < voice_usage && !(D_800EB8F0[request].flags & 1))
            break;
        for (i = 0; i < 16; i++) {
            if (!D_800EB970[i].state) {
                D_800EB970[i].state = 1;
                D_800EB970[i].channel = D_800EB8F0[request].channel;
                D_800EB970[i].cost = voice_usage;
                D_800EB9F0[D_800EBAF0].handle = &D_800EB970[i].handle;
                D_800EB9F0[D_800EBAF0].value = D_800EB8F0[request].value;
                D_800EB9F0[D_800EBAF0].command = 1;
                D_800EBAF0++;
                D_800EB8F0[request].command = 0;
                available -= voice_usage;
                break;
            }
        }
        if (i >= 16)
            break;
    }
    D_800EBAF0 |= 0x80000000;
}

static void func_000404AC(void)
{
    u32 i;

    if ((s32)D_800EBAF0 < 0) {
        D_800EBAF0 &= 0x7FFFFFFF;
        for (i = 0; i < D_800EBAF0; i++) {
            switch (D_800EB9F0[i].command) {
            case 1:
                func_000121f0(&D_80104710);
                *D_800EB9F0[i].handle = func_00011b70(D_800EB9F0[i].value);
                break;
            case 2:
                func_00011e54(*D_800EB9F0[i].handle,
                              D_800EB9F0[i].value < 2 ? 2 : D_800EB9F0[i].value);
                break;
            }
        }
    }
}

static s32 func_000405B8(u8 command, u16 limit)
{
    s32 selected = -1;
    /* Retail leaves this flag clear throughout the scan. */
    s32 found = 0;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (D_800EB8F0[i].command == command && D_800EB8F0[i].priority <= limit) {
            if (!found)
                selected = i;
            else if (D_800EB8F0[selected].priority < D_800EB8F0[i].priority)
                selected = i;
        }
    }
    return selected;
}
