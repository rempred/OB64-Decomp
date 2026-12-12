#include "common/mus_channel.h"

typedef struct {
    u16 wave;
    u16 envelope;
    u8 pan;
    u8 note;
} MusDrum;

typedef struct {
    u8 pad00[4];
    s32 count;
    s32 unk08;
    u32 *channels;
    u32 *volumes;
    u32 *pitchbends;
    u8 *envelopes;
    MusDrum *drums;
    u16 *wavetable;
    u32 master;
    s32 relocated;
} MusSong;

typedef struct {
    s32 unk00;
    s32 count;
    u8 pad08[4];
    s32 flags;
    void *ptrbank;
    u32 unk14;
    struct {
        u32 ptr;
        u32 unk4;
    } entries[1];
} MusFxBank;

extern s32 D_800B1804;
extern MusChannel *D_800B180C;
extern s32 D_800B1814;
extern const double D_800AE4B8;
extern const double D_800AE4C0;
extern const double D_800AE4C8;
extern const double D_800AE4D0;
extern const double D_800AE4D8;
extern s32 D_800B1830;
extern s32 D_800B1840;

s32 func_00013aa4(s32 range);
s32 func_00013f24(MusFxBank *bank, s32 number, s32 volume, s32 pan, s32 priority);
s32 func_00015560(s32 fx);

u8 *func_00014530(MusChannel *cp, u8 *ptr) {
    s32 tempo, calc, i;
    MusChannel *cp2;
    tempo = (*ptr++ * 0x6000 / 120) / D_800B1814;
    calc = (tempo * cp->unk98) >> 7;
    if (cp->unk78 != 0) {
        cp->unk9C = tempo;
    } else {
        cp2 = D_800B180C;
        for (i = 0; i < D_800B1804; i++, cp2++) {
            if (cp2->unk74 == cp->unk74) {
                cp2->unkA8 = tempo;
                cp2->unk9C = calc;
            }
        }
    }
    return ptr;
}

unsigned char *func_00014614(void *state, unsigned char *cursor)
{
    unsigned char value = *cursor;

    *(short *)((unsigned char *)state + 0xB2) = 0;
    *(short *)((unsigned char *)state + 0xB4) = value;
    return cursor + 1;
}

void *func_00014628(void *arg0, unsigned char *arg1) {
    unsigned char high_byte;
    unsigned char low_byte;

    high_byte = *arg1;
    arg1 += 1;
    low_byte = *arg1;
    arg1 += 1;
    (*(signed short *)((signed char *)(arg0) + 0xB4)) = 0;
    (*(signed short *)((signed char *)(arg0) + 0xB2)) = (signed short)(low_byte | (high_byte << 8));
    return arg1;
}

u8 *func_0001464c(MusChannel *channel, u8 *cursor)
{
    channel->vib_delay = *cursor++;
    channel->vib_speed = *cursor++;
    channel->vib_amount = (float)*cursor++ / D_800AE4B8;
    channel->vib_precalc = D_800AE4C0 / (float)channel->vib_speed;
    return cursor;
}

u8 *func_000146bc(MusChannel *channel, u8 *cursor)
{
    volatile u8 *speed = &channel->vib_speed;
    double rate;
    float amount;
    channel->vib_delay = *cursor++;
    *speed = *cursor++;
    rate = D_800AE4C8 / (float)*speed;
    amount = -(float)*cursor++;
    channel->vib_precalc = rate;
    channel->vib_amount = amount / D_800AE4D0;
    return cursor;
}

int func_00014730(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD5) = 0;
    *(int *)((unsigned char *)state + 0x68) = 0;
    return value;
}

u8 *func_00014740(MusChannel *cp, u8 *ptr) {
    s32 v = *ptr++;
    if (v >= 0x80) {
        v &= 0x7F;
        v <<= 8;
        v |= *ptr++;
    }
    cp->length = v;
    return ptr;
}

int func_00014770(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xB7) = 1;
    return value;
}

unsigned char *func_00014780(void *state, unsigned char *cursor)
{
    *(unsigned char *)((unsigned char *)state + 0xB9) = *cursor;
    return cursor + 1;
}

int func_00014790(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xBA) = 1;
    return value;
}

u8 *func_000147a0(MusChannel *channel, u8 *cursor)
{
    s32 value = *cursor++;
    float offset;
    if (value & 0x80) {
        value |= ~0xFF;
    }
    offset = (float)value / D_800AE4D8;
    channel->unk30 = channel->unk30 - channel->unk90 + offset;
    channel->unk90 = offset;
    return cursor;
}

int func_000147f8(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD6) = 1;
    return value;
}

int func_00014808(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD6) = 0;
    return value;
}

int func_00014814(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD7) = 1;
    return value;
}

int func_00014824(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD7) = 0;
    return value;
}

u8 *func_00014830(MusChannel *cp, u8 *ptr) {
    s32 i = cp->depth;
    cp->loopcount[i] = *ptr++;
    cp->loopptr[i] = ptr;
    cp->loopvol[i] = cp->pvolume;
    cp->looppb[i] = cp->ppitchbend;
    cp->loopBC[i] = cp->unkBC;
    cp->loop70[i] = cp->unk70;
    cp->loopA2[i] = cp->unkA2;
    cp->loopA4[i] = cp->unkA4;
    cp->depth++;
    return ptr;
}

u8 *func_0001489c(MusChannel *cp, u8 *ptr) {
    s32 i = cp->depth - 1;
    if (cp->loopcount[i] != 0xFF) {
        if (--cp->loopcount[i] == 0) {
            cp->depth = i;
            i = -1;
        }
    }
    if (i >= 0) {
        ptr = cp->loopptr[i];
        cp->pvolume = cp->loopvol[i];
        cp->ppitchbend = cp->looppb[i];
        cp->unkBC = cp->loopBC[i];
        cp->unk70 = cp->loop70[i];
        cp->unkA2 = cp->loopA2[i];
        cp->unkA4 = cp->loopA4[i];
        cp->unk24 = cp->unk70 * cp->unk6C;
    }
    return ptr;
}

u8 *func_00014938(MusChannel *cp, u8 *ptr) {
    cp->unkD8 = *ptr++;
    cp->wobble = *ptr++;
    cp->unkCF = *ptr++;
    return ptr;
}

int func_00014960(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xCE) = 0;
    return value;
}

int func_0001496c(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD2) = 1;
    return value;
}

int func_0001497c(void *state, int value)
{
    *(signed char *)((unsigned char *)state + 0xD2) = 0;
    return value;
}

unsigned char *func_00014988(void *state, unsigned char *cursor)
{
    unsigned char value = *cursor;

    *(signed char *)((unsigned char *)state + 0xD2) = 0;
    *(unsigned char *)((unsigned char *)state + 0xD3) = value;
    return cursor + 1;
}

unsigned char *func_0001499c(void *state, unsigned char *cursor)
{
    *(signed char *)((unsigned char *)state + 0xBD) = *cursor >> 1;
    return cursor + 1;
}

int func_000149b0(int unused, int value)
{
    return value + 2;
}

u8 *func_000149b8(MusChannel *cp, u8 *ptr) {
    s32 v = *ptr++;
    if (v >= 0x80) {
        v &= 0x7F;
        v <<= 8;
        v |= *ptr++;
    }
    cp->unk84 = (s32)&((MusSong *)cp->unk74)->drums[v];
    return ptr;
}

int func_00014a00(void *state, int value)
{
    *(int *)((unsigned char *)state + 0x84) = 0;
    return value;
}

int func_00014a0c(int unused, int value)
{
    return value + 1;
}

u8 *func_00014a14(MusChannel *cp, u8 *ptr)
{
  u32 off1;
  u32 off3;
  off1 = (*(ptr++)) << 8;
  off1 += *(ptr++);
  off3 = (*(ptr++)) << 8;
  off3 += *(ptr++);
  cp->unkA2 = 1;
  cp->pvolume = cp->pvolumebase + off3;
  off3 = (*(ptr++)) << 8;
  off3 += *(ptr++);
  cp->unkA4 = 1;
  cp->ppitchbend = cp->ppitchbendbase + off3;
  return cp->pbase + off1;
}

unsigned char *func_00014a84(void *state, unsigned char *cursor)
{
    *(unsigned char *)((unsigned char *)state + 0xCA) = *cursor;
    return cursor + 1;
}

u8 *func_00014a94(MusChannel *cp, u8 *ptr) {
    cp->unkB9 = func_00013aa4(*ptr++);
    cp->unkB9 += *ptr++;
    return ptr;
}

u8 *func_00014ae4(MusChannel *cp, u8 *ptr) {
    cp->unkBC = func_00013aa4(*ptr++);
    cp->unkBC += *ptr++;
    return ptr;
}

u8 *func_00014b34(MusChannel *cp, u8 *ptr) {
    cp->unkBD = func_00013aa4(*ptr++);
    cp->unkBD += *ptr++;
    return ptr;
}

unsigned char *func_00014b84(void *state, unsigned char *cursor)
{
    *(unsigned char *)((unsigned char *)state + 0xBC) = *cursor;
    return cursor + 1;
}

u8 *func_00014b94(MusChannel *cp, u8 *ptr) {
    s32 v = *ptr++;
    s32 h, i;
    MusChannel *cp2;
    if (v >= 0x80) {
        v = ((v & 0x7F) << 8) + *ptr++;
    }
    cp->unk48++;
    h = func_00013f24(cp->unk78, v, cp->unk9E, cp->unkB0, cp->unk48);
    cp->unk48--;
    if (h != 0) {
        cp2 = D_800B180C;
        for (i = 0; i < D_800B1804; i++, cp2++) {
            if (cp2->handle == h) {
                cp2->handle = cp->handle;
                cp2->unk7C = cp->unk7C;
            }
        }
    }
    return ptr;
}

void *func_00014c64(void *state, unsigned char *cursor) {
    unsigned char *base = (unsigned char *)state;
    float scaled = (float)((double)(float)*cursor * *(double *)0x800AE4E0);

    *(float *)(base + 0x6C) = scaled;
    *(float *)(base + 0x24) = *(float *)(base + 0x70) * scaled;
    return cursor + 1;
}

unsigned char *func_00014ca0(void *state, unsigned char *cursor)
{
    *(unsigned char *)((unsigned char *)state + 0xD4) = *cursor;
    return cursor + 1;
}

u8 *func_00014cb0(MusChannel *cp, u8 *ptr) {
    s32 fx = *ptr++;
    if (D_800B1830 == 1) {
        func_00015560(fx);
    }
    return ptr;
}

u8 *func_00014cf4(MusChannel *cp, u8 *ptr) {
    s32 v = *ptr++;
    s32 len = *ptr++;
    if (len & 0x80) {
        len = ((len & 0x7F) << 8) | *ptr++;
    }
    if ((cp->unk00 & 3) == 2 && D_800B1840 != 0) {
        ((void (*)(s32, s32))D_800B1840)(cp->handle, v);
    }
    return ptr;
}

int func_00014d64(void *state, int value)
{
    *(short *)((unsigned char *)state + 0xAC) = 0;
    return value;
}
