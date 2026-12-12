#include "common/os_message_queue.h"
#include "common/task_framebuffer.h"
#include "game/boot_memory_copy.h"

typedef struct {
    u8 unk00[0x7E];
    u8 step;
} Seq1ED;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx1ED;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} BgTile1ED;

typedef struct {
    u8 unk00[0x68];
    void *img;
    u8 unk6C[0xC];
    s16 w;
    s16 h;
} BgState1ED;

typedef struct {
    u8 unk0[2];
    u8 type;
    u8 count;
    u16 w;
    u16 h;
} BgHdr1ED;

typedef struct BgPart1ED {
    u8 unk0[2];
    u8 type;
    u8 unk3;
    u16 w;
    u16 h;
    s32 size;
    struct BgPart1ED *next;
} BgPart1ED;

typedef struct {
    u8 unk00[0x60];
    void *tiles;
    u8 unk64[4];
    void *img;
    u8 unk6C[8];
    u8 *out;
    u8 unk78[6];
    u8 step;
    u8 unk7F[2];
    u8 n;
    u8 own;
    u8 unk83;
    u8 *data[65];
    s32 size;
} BgSeq1ED;

typedef struct {
    u8 unk00[0x84];
    u8 *data;
    u8 unk88[0x100];
    s32 size;
} BgJob;

static Seq1ED *D_801BA6D0;

extern NUScTask D_800E7D90[];
extern OSMesgQueue D_800E9BA8;
extern OSMesgQueue D_800E8B4C;
extern u64 D_8009ECB0[];
extern u64 D_8009ED80[];
/* The boot image ends where the task microcode begins. */
extern u64 rspbootTextEnd[];
extern u64 D_8009F540[];
extern u64 D_800AC050[];
extern u64 D_800AC140[];
extern volatile u32 D_800E79A4;
extern u8 D_801B9998[];
extern u64 D_800A5110[];
extern u64 D_800A69D0[];
extern u64 D_800AD590[];
extern u64 D_800AD920[];
extern u64 D_800E8710[];
extern u64 D_800C7970[];
extern u64 D_800C6D70[];
extern u32 D_800A9E70;
extern u8 D_801B9980[];
extern u8 D_800E7A0C;
extern void *D_800C4BB8;
extern void *D_800A8204[3];

unsigned int cpu_set_int_mask(unsigned int mask);
void os_writeback_dcache_all(void);
extern u32 osSetIntMask(u32 mask);
extern void osWritebackDCacheAll(void);
void func_00019e10(void);
void *func_00001330(u32 size);
void *resource_alloc_mode1_wrapper(u32 size);
void *func_000016C4(void *allocation);
void bzero(void *destination, s32 bytes);
void func_0001b650(void *src, void *dst);
void func_0001b3a0(NUScTaskCallback callback);

static void func_001ED1D0(s8 mode, void *data, signed short width, signed short height)
{
    int blocks = (width / 16) * (height / 16);
    NUScTask *task = (NUScTask *)D_801BA6D0;
    unsigned int mask;
    task->state = 1;
    task->next = D_800E7D90;
    task->msgQ = &D_800E9BA8;
    task->msg = D_801B9998;
    task->flags = 2;
    task->list.type = 4;
    task->list.flags = 0;
    task->list.ucode_boot = D_8009ECB0;
    task->list.ucode_boot_size = (u32)rspbootTextEnd - (u32)D_8009ECB0;
    task->list.ucode = D_8009ED80;
    task->list.ucode_size = (u32)D_8009F540 - (u32)D_8009ED80;
    task->list.ucode_data = D_800AC050;
    task->list.ucode_data_size = (u32)D_800AC140 - (u32)D_800AC050;
    task->list.dram_stack = 0;
    task->list.dram_stack_size = 0;
    task->list.output_buff = 0;
    task->list.output_buff_size = 0;
    task->list.data_ptr = data;
    task->list.data_size = blocks;
    task->list.yield_data_ptr = 0;
    task->list.yield_data_size = mode;
    task->framebuffer = *(void **)((u8 *)task + 0x64);
    mask = cpu_set_int_mask(1);
    D_800E79A4++;
    cpu_set_int_mask(mask);
    os_writeback_dcache_all();
    D_801BA6D0->step++;
    osSendMesg(&D_800E8B4C, D_801BA6D0, 1);
}

void func_001ED348(void *data_ptr, u32 data_size, s32 unused, u32 flags) {
    NUScTask *t = (NUScTask *)D_801BA6D0;
    u32 mask;
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_801B9998;
    t->list.type = 1;
    t->list.ucode_boot = D_8009ECB0;
    t->list.ucode_boot_size = (s32)D_8009ED80 - (s32)D_8009ECB0;
    t->list.ucode = D_800A5110;
    t->list.ucode_size = (s32)D_800A69D0 - (s32)D_800A5110;
    t->list.data_ptr = data_ptr;
    t->flags = flags;
    t->list.flags = 0;
    t->list.ucode_data = D_800AD590;
    t->list.ucode_data_size = (s32)D_800AD920 - (s32)D_800AD590;
    t->list.dram_stack = D_800E8710;
    t->list.dram_stack_size = 0x400;
    t->list.output_buff = D_800C7970;
    t->list.data_size = data_size;
    t->list.output_buff_size = (u64 *)(D_800A9E70 + (u32)D_800C7970);
    t->list.yield_data_ptr = D_800C6D70;
    t->list.yield_data_size = 0xC00;
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    func_00023C10(&D_800E8B4C, D_801BA6D0, 1);
}

static void func_001ED490(Gfx1ED **gp) {
    Gfx1ED *g = *gp;
    u8 *img;
    u8 i;
    u8 j;
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xDB060000;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3000A01;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3000800;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xFF10013F;
        _g->w1 = (*(u32 *)((u8 *)(D_801BA6D0) + (0x64)));
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xED000000;
        _g->w1 = 0x005003C0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3000C00;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3000F00;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3001001;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3000D01;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3001402;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xEC15FD5D;
        _g->w1 = 0x3B78E42A;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3001201;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xFC17FE2F;
        _g->w1 = 0x77FCF87C;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3001700;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE200001C;
        _g->w1 = 0x0F0A4000;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE2001E01;
        _g->w1 = 0;
    }
    {
        Gfx1ED *_g = g++;
        _g->w0 = 0xE3001801;
        _g->w1 = 0xC0;
    }
    img = (*(u8 * *)((u8 *)(D_801BA6D0) + (0x68)));
    for (i = 0; i < (*(s16 *)((u8 *)(D_801BA6D0) + (0x7A))) / 16; i++) {
        for (j = 0; j < (*(s16 *)((u8 *)(D_801BA6D0) + (0x78))) / 16; j++) {
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xFD30000F;
                _g->w1 = (u32)img;
            }
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xF5300400;
                _g->w1 = 0x07080200;
            }
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xE6000000;
                _g->w1 = 0;
            }
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xF4000000;
                _g->w1 = 0x0703C03C;
            }
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xDC070002;
                _g->w1 = (u32)&(*(Gfx1ED * *)((u8 *)(D_801BA6D0) + (0x60)))[i * ((*(s16 *)((u8 *)(D_801BA6D0) + (0x78))) / 16) + j];
            }
            {
                Gfx1ED *_g = g++;
                _g->w0 = 0xDA000000;
                _g->w1 = (u32)D_801B9980;
            }
            img += 0x300;
        }
    }
    *gp = g;
}

void func_001ED888(NUScTask *task) {
    if (D_801BA6D0->step == 1) {
        D_801BA6D0->step++;
    }
    if (D_801BA6D0->step == 4) {
        D_801BA6D0->step++;
    }
}

static void func_001ED8D4(u8 last) {
    NUScTask *t;
    Gfx1ED *gp;
    Gfx1ED *start;
    Gfx1ED *end;
    u32 mask;
    if (!last) {
        gp = (*(Gfx1ED * *)((u8 *)(D_801BA6D0) + (0x5C)));
        func_001ED490(&gp);
        {
            Gfx1ED *_g = gp++;
            _g->w0 = 0xE9000000;
            _g->w1 = 0;
        }
        {
            Gfx1ED *_g = gp++;
            _g->w0 = 0xDF000000;
            _g->w1 = 0;
        }
        ((u8 *)D_801BA6D0)[0x7E]++;
        (*(Gfx1ED * *)((u8 *)(D_801BA6D0) + (0x58))) = gp;
        return;
    }
    ((u8 *)D_801BA6D0)[0x7E]++;
    t = (NUScTask *)D_801BA6D0;
    end = (*(Gfx1ED * *)((u8 *)(t) + (0x58)));
    start = (*(Gfx1ED * *)((u8 *)(t) + (0x5C)));
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_801B9998;
    t->flags = 0;
    t->list.type = 1;
    t->list.ucode_boot = D_8009ECB0;
    t->list.ucode_boot_size = (s32)D_8009ED80 - (s32)D_8009ECB0;
    t->list.ucode = D_800A5110;
    t->list.ucode_size = (s32)D_800A69D0 - (s32)D_800A5110;
    t->list.flags = 0;
    t->list.ucode_data = D_800AD590;
    t->list.ucode_data_size = (s32)D_800AD920 - (s32)D_800AD590;
    t->list.dram_stack = D_800E8710;
    t->list.dram_stack_size = 0x400;
    t->list.output_buff = D_800C7970;
    t->list.output_buff_size = (u64 *)(D_800A9E70 + (u32)D_800C7970);
    t->list.data_ptr = (u64 *)start;
    t->list.data_size = (end - start) * sizeof(Gfx1ED);
    t->list.yield_data_ptr = D_800C6D70;
    t->list.yield_data_size = 0xC00;
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    func_00023C10(&D_800E8B4C, D_801BA6D0, 1);
}

static void func_001EDAB8(void) {
    u8 *src;
    s32 row;
    s16 y;
    func_00019e10();
    if (((u8 *)D_801BA6D0)[0x7E] == 0) {
        if (((u8 *)D_801BA6D0)[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x70))) = (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74))) + 8;
        } else {
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x70))) = (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)));
        }
        func_001ED1D0((*(s8 *)((u8 *)(D_801BA6D0) + (0x7D))), (*(void * *)((u8 *)(D_801BA6D0) + (0x68))),
                                 (*(s16 *)((u8 *)(D_801BA6D0) + (0x78))), (*(s16 *)((u8 *)(D_801BA6D0) + (0x7A))));
        while (((u8 *)D_801BA6D0)[0x7E] != 2) {
            func_00019e10();
        }
        func_00019e10();
        func_001ED8D4(0);
    } else if (((u8 *)D_801BA6D0)[0x7E] == 3) {
        func_001ED8D4(1);
        while (((u8 *)D_801BA6D0)[0x7E] != 5) {
            func_00019e10();
        }
        src = (*(u8 * *)((u8 *)(D_801BA6D0) + (0x64)));
        row = (*(s16 *)((u8 *)(D_801BA6D0) + (0x78))) * 2;
        for (y = 0; y < (*(s16 *)((u8 *)(D_801BA6D0) + (0x7A))); y++) {
            memcpy_aligned((*(u8 * *)((u8 *)(D_801BA6D0) + (0x70))), src,
                          (*(s16 *)((u8 *)(D_801BA6D0) + (0x78))) * 2);
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x70))) += row;
            src += 0x280;
        }
        if (((u8 *)D_801BA6D0)[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))[0] = '6';
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))[1] = '4';
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))[2] = 0;
            (*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))[3] = 2;
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))) + (4))) = (*(s16 *)((u8 *)(D_801BA6D0) + (0x78)));
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_801BA6D0) + (0x74)))) + (6))) = (*(s16 *)((u8 *)(D_801BA6D0) + (0x7A)));
        }
        ((u8 *)D_801BA6D0)[0x7E]++;
    }
}

/* GNU89 emits this entry and inlines the same logic in func_001EDD54. */
inline void func_001EDCB8(u8 *o) {
    func_00019e10();
    o[0] = 0;
    o[1] = 1;
    if (D_800E7A0C == 1) {
        if (D_800C4BB8 == D_800A8204[0]) {
            o[0] = 1;
            o[1] = 2;
        } else if (D_800C4BB8 == D_800A8204[1]) {
            o[0] = 0;
            o[1] = 2;
        } else if (D_800C4BB8 == D_800A8204[2]) {
            o[0] = 0;
            o[1] = 1;
        }
    }
}

static s32 func_001EDD54(s32 type, u16 w, u16 h, u8 *data, u8 a, u8 b) {
    u8 o[2];
    s16 n;
    s16 k;
    s16 i;
    s16 j;
    if (D_801BA6D0 == ((void *)0)) {
        D_801BA6D0 = func_00001330(0x190);
        bzero(D_801BA6D0, 0x190);
        ((u8 *)D_801BA6D0)[0x81] = 0;
    } else if (((u8 *)D_801BA6D0)[0x81] == 0) {
        return -1;
    }
    n = (w >> 4) * (h >> 4);
    if (b == 0) {
        (*(void * *)((u8 *)(D_801BA6D0) + (0x74))) = resource_alloc_mode1_wrapper(w * h * 2 + 8);
    } else {
        (*(void * *)((u8 *)(D_801BA6D0) + (0x74))) = func_00001330(w * h * 2);
    }
    func_001EDCB8(o);
    (*(void * *)((u8 *)(D_801BA6D0) + (0x64))) = D_800A8204[o[0]];
    (*(BgTile1ED * *)((u8 *)(D_801BA6D0) + (0x60))) = func_00001330(n * 8);
    (*(void * *)((u8 *)(D_801BA6D0) + (0x5C))) = D_800A8204[o[1]];
    ((u8 *)D_801BA6D0)[0x80] = b;
    ((BgState1ED *)D_801BA6D0)->img = func_00001330(n * 0x300);
    ((BgState1ED *)D_801BA6D0)->w = w;
    ((BgState1ED *)D_801BA6D0)->h = h;
    D_801BA6D0->step = 0;
    (*(s16 *)((u8 *)(D_801BA6D0) + (0x7C))) = type;
    (*(u8 * *)((u8 *)(D_801BA6D0) + (0x6C))) = data;
    ((u8 *)D_801BA6D0)[0x7F] = a;
    k = 0;
    for (i = 0; i < (h >> 4); i++) {
        for (j = 0; j < (w >> 4); j++) {
            (*(BgTile1ED * *)((u8 *)(D_801BA6D0) + (0x60)))[k].x = j * 64;
            (*(BgTile1ED * *)((u8 *)(D_801BA6D0) + (0x60)))[k].y = i * 64;
            (*(BgTile1ED * *)((u8 *)(D_801BA6D0) + (0x60)))[k].w = 0x400;
            (*(BgTile1ED * *)((u8 *)(D_801BA6D0) + (0x60)))[k].h = 0x400;
            k++;
        }
    }
    func_0001b650((*(u8 * *)((u8 *)(D_801BA6D0) + (0x6C))), (*(void * *)((u8 *)(D_801BA6D0) + (0x68))));
    if (((u8 *)D_801BA6D0)[0x7F] == 1) {
        func_000016C4((*(u8 * *)((u8 *)(D_801BA6D0) + (0x6C))) - 8);
    }
    func_0001b3a0(func_001ED888);
    return 0;
}

static s32 func_001EE07C(void) {
    BgHdr1ED hdr;
    BgPart1ED parts[64];
    BgSeq1ED *s;
    BgHdr1ED *file;
    u8 count;
    u8 i;
    s32 bytes;
    s32 sz;
    BgPart1ED *blk;
    BgPart1ED *last;
    u8 *ret;
    last = ((void *)0);
    ret = ((void *)0);
    while (D_801BA6D0->step != 6) {
        func_00019e10();
        func_001EDAB8();
    }
    func_0001b3a0(((void *)0));
    func_00019e10();
    func_000016C4(((BgSeq1ED *)D_801BA6D0)->img);
    func_000016C4(((BgSeq1ED *)D_801BA6D0)->tiles);
    file = (BgHdr1ED *)((BgSeq1ED *)D_801BA6D0)->out;
    if (((BgSeq1ED *)D_801BA6D0)->n == 0) {
        s = ((BgSeq1ED *)D_801BA6D0);
        D_801BA6D0 = ((void *)0);
        func_000016C4(s);
        return (s32)file;
    }
    *(u8 **)((s32)((BgSeq1ED *)D_801BA6D0) + (((BgSeq1ED *)D_801BA6D0)->n << 2) + 0x84) = (u8 *)file;
    ((u8 *)D_801BA6D0)[0x81]++;
    ((u8 *)D_801BA6D0)[0x7E]++;
    file = (BgHdr1ED *)((BgSeq1ED *)D_801BA6D0)->data[0];
    count = file->count;
    if (count < ((BgSeq1ED *)D_801BA6D0)->n) {
        u8 *q;
        memcpy_aligned(&hdr, file, 8);
        q = (u8 *)(file + 1);
        for (i = 0; i < count; i++) {
            last = (BgPart1ED *)q;
            memcpy_aligned(&parts[i], q, 16);
            q = (u8 *)last + (last->size + 16);
        }
        if (((BgSeq1ED *)D_801BA6D0)->own == 1) {
            func_000016C4(((BgSeq1ED *)D_801BA6D0)->data[0]);
        }
        sz = 8;
        hdr.type = 1;
        for (i = 0; i < count; i++) {
            bytes = parts[i].w * parts[i].h * 2;
            blk = resource_alloc_mode1_wrapper((sz += 0x10) + bytes);
            if (i == 0) {
                memcpy_aligned(blk, &hdr, 8);
                ret = (u8 *)blk;
                blk = (BgPart1ED *)(ret + 8);
                last = blk;
            } else {
                last->next = blk;
                last = blk;
            }
            parts[i].size = bytes;
            memcpy_aligned(blk, &parts[i], 16);
            memcpy_aligned(blk + 1, *(u8 **)((i * 4) + (s32)((BgSeq1ED *)D_801BA6D0) + 0x88), bytes);
            func_000016C4(*(u8 **)((i * 4) + (s32)((BgSeq1ED *)D_801BA6D0) + 0x88));
            sz = 0;
        }
        last->next = ((void *)0);
        func_000016C4(D_801BA6D0);
        D_801BA6D0 = ((void *)0);
        return (s32)ret;
    }
    ((BgSeq1ED *)D_801BA6D0)->size = 8;
    ret = (u8 *)(file + 1);
    count = file->count;
    for (i = 0; i < count; i++) {
        s32 type;
        s32 w;
        s32 h;
        last = (BgPart1ED *)ret;
        ret += 0x10;
        type = ((BgHdr1ED *)ret)->type;
        w = ((BgHdr1ED *)ret)->w;
        h = ((BgHdr1ED *)ret)->h;
        ((BgSeq1ED *)D_801BA6D0)->size += last->w * last->h * 2 + 0x10;
        ret += 8;
        if (((BgSeq1ED *)D_801BA6D0)->n == i + 1) {
            func_001EDD54((s8)type, w, h, ret, 0, 1);
            return 0;
        }
        ret += last->size - 8;
    }
    return 0;
}

s32 func_001EE3F4(u8 *data, u8 a, u8 b) {
    u8 *p = data;
    s8 type = p[2];
    u16 w = *(u16 *)(p + 4);
    u16 h = *(u16 *)(p + 6);
    u8 *q;
    u8 *r;
    func_00019e10();
    p += 8;
    if (*(u16 *)data == 0x4855) {
        func_001EDD54(type, w, h, p, a, b);
        return 0;
    } else {
        D_801BA6D0 = func_00001330(0x190);
        bzero(D_801BA6D0, 0x190);
        ((u8 *)D_801BA6D0)[0x7E] = 0;
        ((BgJob *)D_801BA6D0)->data = data;
        ((u8 *)D_801BA6D0)[0x81] = 1;
        ((BgJob *)D_801BA6D0)->size = 0;
        ((u8 *)D_801BA6D0)[0x82] = a;
        ((BgJob *)D_801BA6D0)->size = 8;
        r = p;
        p += 0x10;
        ((BgJob *)D_801BA6D0)->size = *(u16 *)(r + 4) * *(u16 *)(r + 6) * 2 + 0x18;
        q = p;
        p += 8;
        func_001EDD54((s8)q[2], *(u16 *)(q + 4), *(u16 *)(q + 6), p, 0, 1);
        return 1;
    }
}

void *func_001EE548(void) {
    void *result;
    do {
        func_00019e10();
        result = (void *)func_001EE07C();
    } while (result == 0);
    return result;
}
