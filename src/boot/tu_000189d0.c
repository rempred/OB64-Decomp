#include "common/mus_effect.h"
#include "common/mus_synth.h"
#include "common/mus_voice.h"

typedef struct {
    u32 w0;
    u32 w1;
} Acmd;

typedef struct ALPlayer_s {
    struct ALPlayer_s *next;
    void *clientData;
    s32 (*handler)(void *);
    s32 callTime;
    s32 samplesLeft;
} ALPlayer;

typedef struct {
    ALPlayer *head;
    ALLink pFreeList;
    ALLink pAllocList;
    ALLink pLameList;
    s32 paramSamples;
    s32 curSamples;
    ALDMANew dma;
    void *heap;
    ALParam *paramList;
    struct {
        u8 pad00[4];
        void *handler;
    } *mainBus;
    struct {
        u8 pad00[0x14];
        s32 sourceCount;
        s32 maxSources;
        N_PVoice **sources;
        void *fx;
    } *auxBus;
    s32 numPVoices;
    u8 pad3C[4];
    s32 outputRate;
    s32 maxOutSamples;
    s32 sv_dramout;
    s32 sv_first;
} N_ALSynthFull;

extern AlGlobalsLike *D_800A9E54;
extern const double D_800AE600;
extern const double D_800AE608;

void *alHeapDBAlloc(void *file, s32 line, void *hp, s32 num, s32 size);
Acmd *func_00017990(s32 sampleOffset, Acmd *p);
Acmd *func_00016100(s32 sampleOffset, Acmd *p);
Acmd *func_00018f30(s32 sampleOffset, Acmd *p);

static void func_00018dec(void);
static int func_00018e84(int arg0);

void func_000189d0(ALSynConfig *c) {
    s32 i;
    N_PVoice *pv;
    N_PVoice *pvoices;
    ALParam *params;
    void *hp = c->heap;
    ((N_ALSynthFull *)D_800A9E54)->head = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->numPVoices = c->maxPVoices;
    ((N_ALSynthFull *)D_800A9E54)->curSamples = 0;
    ((N_ALSynthFull *)D_800A9E54)->paramSamples = 0;
    ((N_ALSynthFull *)D_800A9E54)->outputRate = c->outputRate;
    ((N_ALSynthFull *)D_800A9E54)->maxOutSamples = 184;
    ((N_ALSynthFull *)D_800A9E54)->dma = c->dmaproc;
    ((N_ALSynthFull *)D_800A9E54)->sv_dramout = 0;
    ((N_ALSynthFull *)D_800A9E54)->sv_first = 1;
    ((N_ALSynthFull *)D_800A9E54)->auxBus = alHeapDBAlloc(0, 0, (hp), (1), (0x44));
    ((N_ALSynthFull *)D_800A9E54)->auxBus->sourceCount = 0;
    ((N_ALSynthFull *)D_800A9E54)->auxBus->maxSources = c->maxPVoices;
    ((N_ALSynthFull *)D_800A9E54)->auxBus->sources = alHeapDBAlloc(0, 0, (hp), (c->maxPVoices), (4));
    ((N_ALSynthFull *)D_800A9E54)->mainBus = alHeapDBAlloc(0, 0, (hp), (1), (0x14));
    if (c->fxType != 0) {
        ((N_ALSynthFull *)D_800A9E54)->auxBus->fx = func_00018f80(0, c, hp);
        ((N_ALSynthFull *)D_800A9E54)->mainBus->handler = func_00017990;
    } else {
        ((N_ALSynthFull *)D_800A9E54)->mainBus->handler = func_00016100;
    }
    ((N_ALSynthFull *)D_800A9E54)->pFreeList.next = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->pFreeList.prev = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->pLameList.next = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->pLameList.prev = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->pAllocList.next = ((void *)0);
    ((N_ALSynthFull *)D_800A9E54)->pAllocList.prev = ((void *)0);
    pvoices = alHeapDBAlloc(0, 0, (hp), (c->maxPVoices), (sizeof(N_PVoice)));
    for (i = 0; i < c->maxPVoices; i++) {
        pv = &pvoices[i];
        alLink(&pv->node, &((N_ALSynthFull *)D_800A9E54)->pFreeList);
        pv->vvoice = ((void *)0);
        func_0001658c(pv, ((N_ALSynthFull *)D_800A9E54)->dma, hp);
        ((N_ALSynthFull *)D_800A9E54)->auxBus->sources[((N_ALSynthFull *)D_800A9E54)->auxBus->sourceCount++] = pv;
    }
    params = alHeapDBAlloc(0, 0, (hp), (c->maxUpdates), (sizeof(ALParam)));
    ((N_ALSynthFull *)D_800A9E54)->paramList = ((void *)0);
    for (i = 0; i < c->maxUpdates; i++) {
        params[i].next = ((N_ALSynthFull *)D_800A9E54)->paramList;
        ((N_ALSynthFull *)D_800A9E54)->paramList = &params[i];
    }
    ((N_ALSynthFull *)D_800A9E54)->heap = hp;
}

Acmd *func_00018c40(Acmd *cmdList, s32 *cmdLen, s16 *outBuf, s32 outLen) {
    ALPlayer *client;
    Acmd *cmdlEnd = cmdList;
    Acmd *cmdPtr;
    s32 nOut;
    s16 *lOutBuf = outBuf;
    if (((N_ALSynthFull *)D_800A9E54)->head == ((void *)0)) {
        *cmdLen = 0;
        return cmdList;
    }
    client = ((N_ALSynthFull *)D_800A9E54)->head;
    while (client->samplesLeft - ((N_ALSynthFull *)D_800A9E54)->curSamples < outLen) {
        ((N_ALSynthFull *)D_800A9E54)->paramSamples = client->samplesLeft & ~0xF;
        client->samplesLeft += func_00018e84((*client->handler)(client));
    }
    ((N_ALSynthFull *)D_800A9E54)->paramSamples &= ~0xF;
    while (outLen > 0) {
        nOut = (((((N_ALSynthFull *)D_800A9E54)->maxOutSamples) < (outLen)) ? (((N_ALSynthFull *)D_800A9E54)->maxOutSamples) : (outLen));
        cmdPtr = cmdlEnd;
        ((N_ALSynthFull *)D_800A9E54)->sv_dramout = (s32)lOutBuf;
        cmdlEnd = func_00018f30(((N_ALSynthFull *)D_800A9E54)->curSamples, cmdPtr);
        outLen -= nOut;
        lOutBuf += nOut << 1;
        ((N_ALSynthFull *)D_800A9E54)->curSamples += nOut;
    }
    *cmdLen = (s32)(cmdlEnd - cmdList);
    func_00018dec();
    return cmdlEnd;
}

ALParam *func_00018da8(void) {
    ALParam *update = 0;
    if (((N_ALSynthFull *)D_800A9E54)->paramList) {
        update = ((N_ALSynthFull *)D_800A9E54)->paramList;
        ((N_ALSynthFull *)D_800A9E54)->paramList = ((N_ALSynthFull *)D_800A9E54)->paramList->next;
        update->next = 0;
    }
    return update;
}

void func_00018dd4(int *node) {
    unsigned char *pool = *(unsigned char **)0x800A9E54;

    *(void **)node = *(void **)(pool + 0x2C);
    *(void **)(pool + 0x2C) = node;
}

static void func_00018dec(void) {
    ALLink *dl;
    while ((dl = ((N_ALSynthFull *)D_800A9E54)->pLameList.next) != 0) {
        alUnlink(dl);
        alLink(dl, &((N_ALSynthFull *)D_800A9E54)->pFreeList);
    }
}

void func_00018e4c(N_PVoice *pvoice) {
    alUnlink(&pvoice->node);
    alLink(&pvoice->node, &((N_ALSynthFull *)D_800A9E54)->pLameList);
}

static int func_00018e84(int arg0) {
    return (int) (float) (((double) ((float) arg0 * (float) (*(int *)((signed char *)(*(void **)0x800A9E54) + (0x40)))) / *(double *)0x800AE5F0) + *(double *)0x800AE5F8);
}

s32 func_00018ed4(s32 time)
{
    float samples = (float)time * D_800A9E54->outputRate;
    return (s32)(float)(samples / D_800AE600 + D_800AE608) & ~15;
}
