#include "common/task_framebuffer.h"
#include "game/boot_memory_copy.h"

typedef struct {
    u8 unk00[0x7E];
    u8 step;
} Seq20F;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx20F;

typedef struct {
    u8 unk00[0x68];
    void *img;
    u8 unk6C[0xC];
    s16 w;
    s16 h;
} BgState20F;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} BgTile20F;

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
} BgSeq20F;

typedef struct {
    u8 unk0[2];
    u8 type;
    u8 count;
    u16 w;
    u16 h;
} BgHdr20F;

typedef struct BgPart20F {
    u8 unk0[2];
    u8 type;
    u8 unk3;
    u16 w;
    u16 h;
    s32 size;
    struct BgPart20F *next;
} BgPart20F;

typedef struct {
    u8 unk00[0x84];
    u8 *data;
    u8 unk88[0x100];
    s32 size;
} BgJob_20FDC0;

extern u64 D_8009ECB0[];
extern NUScTask D_800E7D90[];
extern OSMesgQueue D_800E9BA8;
extern u8 D_801F0468[];
extern u64 D_8009ED80[];
extern volatile u32 D_800E79A4;
extern OSMesgQueue D_800E8B4C;
extern Seq20F *D_801F0550;
extern u64 rspbootTextEnd[];
extern u64 D_8009F540[];
extern u64 D_800AC050[];
extern u64 D_800AC140[];
extern u64 D_800A5110[];
extern u64 D_800A69D0[];
extern u32 D_800A9E70;
extern u64 D_800AD590[];
extern u64 D_800AD920[];
extern u64 D_800E8710[];
extern u64 D_800C7970[];
extern u64 D_800C6D70[];
extern u8 D_801F0450[];
extern u8 D_800E7A0C;
extern void *D_800C4BB8;
extern void *D_800A8204[3];

void osWritebackDCacheAll(void);
unsigned int osSetIntMask(unsigned int);
void func_00019e10(void);
void * func_00001330(unsigned int);
void * resource_alloc_mode1_wrapper(u32);
void *func_000016C4(void *ptr);
void bzero(void *p, s32 n);
void func_0001b650(void *src, void *dst);
void func_0001b3a0(void (*)(struct NUScTask_s *));

static void func_00242B70(s8 mode, void *data_ptr, signed short width, signed short height)
{
    s32 blocks = (width / 16) * (height / 16);
    NUScTask *task = (NUScTask *)D_801F0550;
    u32 mask;
    task->framebuffer = *(void **)((u8 *)task + 0x64);
    task->state = 1;
    task->next = D_800E7D90;
    task->msgQ = &D_800E9BA8;
    task->msg = D_801F0468;
    task->flags = 2;
    task->list.type = 4;
    task->list.flags = 0;
    task->list.ucode_boot = D_8009ECB0;
    task->list.ucode_boot_size = (u32)rspbootTextEnd - (u32)D_8009ECB0;
    task->list.ucode = D_8009ED80;
    task->list.ucode_size = (s32)D_8009F540 - (s32)D_8009ED80;
    task->list.ucode_data = D_800AC050;
    task->list.ucode_data_size = (s32)D_800AC140 - (s32)D_800AC050;
    task->list.dram_stack = 0;
    task->list.dram_stack_size = 0;
    task->list.output_buff = 0;
    task->list.output_buff_size = 0;
    task->list.data_ptr = data_ptr;
    task->list.data_size = blocks;
    task->list.yield_data_ptr = 0;
    task->list.yield_data_size = mode;
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    D_801F0550->step++;
    func_00023C10(&D_800E8B4C, D_801F0550, 1);
}

void func_00242CE8(void *data_ptr, u32 data_size, s32 unused, u32 flags) {
    NUScTask *t = (NUScTask *)D_801F0550;
    u32 mask;
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_801F0468;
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
    func_00023C10(&D_800E8B4C, D_801F0550, 1);
}

static void func_00242E30(Gfx20F **gp) {
    Gfx20F *g = *gp;
    u8 *img;
    u8 i;
    u8 j;
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xDB060000;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3000A01;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3000800;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xFF10013F;
        _g->w1 = (*(u32 *)((u8 *)(D_801F0550) + (0x64)));
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xED000000;
        _g->w1 = 0x005003C0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3000C00;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3000F00;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3001001;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3000D01;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3001402;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xEC15FD5D;
        _g->w1 = 0x3B78E42A;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3001201;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xFC17FE2F;
        _g->w1 = 0x77FCF87C;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3001700;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE200001C;
        _g->w1 = 0x0F0A4000;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE2001E01;
        _g->w1 = 0;
    }
    {
        Gfx20F *_g = g++;
        _g->w0 = 0xE3001801;
        _g->w1 = 0xC0;
    }
    img = (*(u8 * *)((u8 *)(D_801F0550) + (0x68)));
    for (i = 0; i < (*(s16 *)((u8 *)(D_801F0550) + (0x7A))) / 16; i++) {
        for (j = 0; j < (*(s16 *)((u8 *)(D_801F0550) + (0x78))) / 16; j++) {
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xFD30000F;
                _g->w1 = (u32)img;
            }
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xF5300400;
                _g->w1 = 0x07080200;
            }
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xE6000000;
                _g->w1 = 0;
            }
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xF4000000;
                _g->w1 = 0x0703C03C;
            }
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xDC070002;
                _g->w1 = (u32)&(*(Gfx20F * *)((u8 *)(D_801F0550) + (0x60)))[i * ((*(s16 *)((u8 *)(D_801F0550) + (0x78))) / 16) + j];
            }
            {
                Gfx20F *_g = g++;
                _g->w0 = 0xDA000000;
                _g->w1 = (u32)D_801F0450;
            }
            img += 0x300;
        }
    }
    *gp = g;
}

void func_00243228(struct NUScTask_s *task) {
    if (D_801F0550->step == 1) {
        D_801F0550->step++;
    }
    if (D_801F0550->step == 4) {
        D_801F0550->step++;
    }
}

static void func_00243274(u8 last) {
    NUScTask *t;
    Gfx20F *gp;
    Gfx20F *start;
    Gfx20F *end;
    u32 mask;
    if (!last) {
        gp = (*(Gfx20F * *)((u8 *)(D_801F0550) + (0x5C)));
        func_00242E30(&gp);
        {
            Gfx20F *_g = gp++;
            _g->w0 = 0xE9000000;
            _g->w1 = 0;
        }
        {
            Gfx20F *_g = gp++;
            _g->w0 = 0xDF000000;
            _g->w1 = 0;
        }
        ((u8 *)D_801F0550)[0x7E]++;
        (*(Gfx20F * *)((u8 *)(D_801F0550) + (0x58))) = gp;
        return;
    }
    ((u8 *)D_801F0550)[0x7E]++;
    t = (NUScTask *)D_801F0550;
    end = (*(Gfx20F * *)((u8 *)(t) + (0x58)));
    start = (*(Gfx20F * *)((u8 *)(t) + (0x5C)));
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_801F0468;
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
    t->list.data_size = (end - start) * sizeof(Gfx20F);
    t->list.yield_data_ptr = D_800C6D70;
    t->list.yield_data_size = 0xC00;
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    func_00023C10(&D_800E8B4C, D_801F0550, 1);
}

static void func_00243458(void) {
    u8 *src;
    s32 row;
    s16 y;
    func_00019e10();
    if (((u8 *)D_801F0550)[0x7E] == 0) {
        if (((u8 *)D_801F0550)[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_801F0550) + (0x70))) = (*(u8 * *)((u8 *)(D_801F0550) + (0x74))) + 8;
        } else {
            (*(u8 * *)((u8 *)(D_801F0550) + (0x70))) = (*(u8 * *)((u8 *)(D_801F0550) + (0x74)));
        }
        func_00242B70((*(s8 *)((u8 *)(D_801F0550) + (0x7D))), (*(void * *)((u8 *)(D_801F0550) + (0x68))),
                                 (*(s16 *)((u8 *)(D_801F0550) + (0x78))), (*(s16 *)((u8 *)(D_801F0550) + (0x7A))));
        while (((u8 *)D_801F0550)[0x7E] != 2) {
            func_00019e10();
        }
        func_00019e10();
        func_00243274(0);
    } else if (((u8 *)D_801F0550)[0x7E] == 3) {
        func_00243274(1);
        while (((u8 *)D_801F0550)[0x7E] != 5) {
            func_00019e10();
        }
        src = (*(u8 * *)((u8 *)(D_801F0550) + (0x64)));
        row = (*(s16 *)((u8 *)(D_801F0550) + (0x78))) * 2;
        for (y = 0; y < (*(s16 *)((u8 *)(D_801F0550) + (0x7A))); y++) {
            memcpy_aligned((*(u8 * *)((u8 *)(D_801F0550) + (0x70))), src,
                          (*(s16 *)((u8 *)(D_801F0550) + (0x78))) * 2);
            (*(u8 * *)((u8 *)(D_801F0550) + (0x70))) += row;
            src += 0x280;
        }
        if (((u8 *)D_801F0550)[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_801F0550) + (0x74)))[0] = '6';
            (*(u8 * *)((u8 *)(D_801F0550) + (0x74)))[1] = '4';
            (*(u8 * *)((u8 *)(D_801F0550) + (0x74)))[2] = 0;
            (*(u8 * *)((u8 *)(D_801F0550) + (0x74)))[3] = 2;
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_801F0550) + (0x74)))) + (4))) = (*(s16 *)((u8 *)(D_801F0550) + (0x78)));
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_801F0550) + (0x74)))) + (6))) = (*(s16 *)((u8 *)(D_801F0550) + (0x7A)));
        }
        ((u8 *)D_801F0550)[0x7E]++;
    }
}

void func_00243658(u8 *o) {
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

static inline void BgFramePair(u8 *o) {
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

static s32 func_002436F4(s32 type, u16 w, u16 h, u8 *data, u8 a, u8 b) {
    u8 o[2];
    s16 n;
    s16 k;
    s16 i;
    s16 j;
    if (D_801F0550 == ((void *)0)) {
        D_801F0550 = func_00001330(0x190);
        bzero(D_801F0550, 0x190);
        ((u8 *)D_801F0550)[0x81] = 0;
    } else if (((u8 *)D_801F0550)[0x81] == 0) {
        return -1;
    }
    n = (w >> 4) * (h >> 4);
    if (b == 0) {
        (*(void * *)((u8 *)(D_801F0550) + (0x74))) = resource_alloc_mode1_wrapper(w * h * 2 + 8);
    } else {
        (*(void * *)((u8 *)(D_801F0550) + (0x74))) = func_00001330(w * h * 2);
    }
    BgFramePair(o);
    (*(void * *)((u8 *)(D_801F0550) + (0x64))) = D_800A8204[o[0]];
    (*(BgTile20F * *)((u8 *)(D_801F0550) + (0x60))) = func_00001330(n * 8);
    (*(void * *)((u8 *)(D_801F0550) + (0x5C))) = D_800A8204[o[1]];
    ((u8 *)D_801F0550)[0x80] = b;
    ((BgState20F *)D_801F0550)->img = func_00001330(n * 0x300);
    ((BgState20F *)D_801F0550)->w = w;
    ((BgState20F *)D_801F0550)->h = h;
    D_801F0550->step = 0;
    (*(s16 *)((u8 *)(D_801F0550) + (0x7C))) = type;
    (*(u8 * *)((u8 *)(D_801F0550) + (0x6C))) = data;
    ((u8 *)D_801F0550)[0x7F] = a;
    k = 0;
    for (i = 0; i < (h >> 4); i++) {
        for (j = 0; j < (w >> 4); j++) {
            (*(BgTile20F * *)((u8 *)(D_801F0550) + (0x60)))[k].x = j * 64;
            (*(BgTile20F * *)((u8 *)(D_801F0550) + (0x60)))[k].y = i * 64;
            (*(BgTile20F * *)((u8 *)(D_801F0550) + (0x60)))[k].w = 0x400;
            (*(BgTile20F * *)((u8 *)(D_801F0550) + (0x60)))[k].h = 0x400;
            k++;
        }
    }
    func_0001b650((*(u8 * *)((u8 *)(D_801F0550) + (0x6C))), (*(void * *)((u8 *)(D_801F0550) + (0x68))));
    if (((u8 *)D_801F0550)[0x7F] == 1) {
        func_000016C4((*(u8 * *)((u8 *)(D_801F0550) + (0x6C))) - 8);
    }
    func_0001b3a0(func_00243228);
    return 0;
}

static s32 func_00243A1C(void) {
    BgHdr20F hdr;
    BgPart20F parts[64];
    BgSeq20F *s;
    BgHdr20F *file;
    u8 count;
    u8 i;
    s32 bytes;
    s32 sz;
    BgPart20F *blk;
    BgPart20F *last;
    u8 *ret;
    last = ((void *)0);
    ret = ((void *)0);
    while (D_801F0550->step != 6) {
        func_00019e10();
        func_00243458();
    }
    func_0001b3a0(((void *)0));
    func_00019e10();
    func_000016C4(((BgSeq20F *)D_801F0550)->img);
    func_000016C4(((BgSeq20F *)D_801F0550)->tiles);
    file = (BgHdr20F *)((BgSeq20F *)D_801F0550)->out;
    if (((BgSeq20F *)D_801F0550)->n == 0) {
        s = ((BgSeq20F *)D_801F0550);
        D_801F0550 = ((void *)0);
        func_000016C4(s);
        return (s32)file;
    }
    *(u8 **)((s32)((BgSeq20F *)D_801F0550) + (((BgSeq20F *)D_801F0550)->n << 2) + 0x84) = (u8 *)file;
    ((u8 *)D_801F0550)[0x81]++;
    ((u8 *)D_801F0550)[0x7E]++;
    file = (BgHdr20F *)((BgSeq20F *)D_801F0550)->data[0];
    count = file->count;
    if (count < ((BgSeq20F *)D_801F0550)->n) {
        u8 *q;
        memcpy_aligned(&hdr, file, 8);
        q = (u8 *)(file + 1);
        for (i = 0; i < count; i++) {
            last = (BgPart20F *)q;
            memcpy_aligned(&parts[i], q, 16);
            q = (u8 *)last + (last->size + 16);
        }
        if (((BgSeq20F *)D_801F0550)->own == 1) {
            func_000016C4(((BgSeq20F *)D_801F0550)->data[0]);
        }
        sz = 8;
        hdr.type = 1;
        for (i = 0; i < count; i++) {
            bytes = parts[i].w * parts[i].h * 2;
            blk = resource_alloc_mode1_wrapper((sz += 0x10) + bytes);
            if (i == 0) {
                memcpy_aligned(blk, &hdr, 8);
                ret = (u8 *)blk;
                blk = (BgPart20F *)(ret + 8);
                last = blk;
            } else {
                last->next = blk;
                last = blk;
            }
            parts[i].size = bytes;
            memcpy_aligned(blk, &parts[i], 16);
            memcpy_aligned(blk + 1, *(u8 **)((i * 4) + (s32)((BgSeq20F *)D_801F0550) + 0x88), bytes);
            func_000016C4(*(u8 **)((i * 4) + (s32)((BgSeq20F *)D_801F0550) + 0x88));
            sz = 0;
        }
        last->next = ((void *)0);
        func_000016C4(D_801F0550);
        D_801F0550 = ((void *)0);
        return (s32)ret;
    }
    ((BgSeq20F *)D_801F0550)->size = 8;
    ret = (u8 *)(file + 1);
    count = file->count;
    for (i = 0; i < count; i++) {
        s32 type;
        s32 w;
        s32 h;
        last = (BgPart20F *)ret;
        ret += 0x10;
        type = ((BgHdr20F *)ret)->type;
        w = ((BgHdr20F *)ret)->w;
        h = ((BgHdr20F *)ret)->h;
        ((BgSeq20F *)D_801F0550)->size += last->w * last->h * 2 + 0x10;
        ret += 8;
        if (((BgSeq20F *)D_801F0550)->n == i + 1) {
            func_002436F4((s8)type, w, h, ret, 0, 1);
            return 0;
        }
        ret += last->size - 8;
    }
    return 0;
}

s32 func_00243D94(u8 *data, u8 a, u8 b) {
    u8 *p = data;
    s8 type = p[2];
    u16 w = *(u16 *)(p + 4);
    u16 h = *(u16 *)(p + 6);
    u8 *q;
    u8 *r;
    func_00019e10();
    p += 8;
    if (*(u16 *)data == 0x4855) {
        func_002436F4(type, w, h, p, a, b);
        return 0;
    } else {
        D_801F0550 = func_00001330(0x190);
        bzero(D_801F0550, 0x190);
        ((u8 *)D_801F0550)[0x7E] = 0;
        ((BgJob_20FDC0 *)D_801F0550)->data = data;
        ((u8 *)D_801F0550)[0x81] = 1;
        ((BgJob_20FDC0 *)D_801F0550)->size = 0;
        ((u8 *)D_801F0550)[0x82] = a;
        ((BgJob_20FDC0 *)D_801F0550)->size = 8;
        r = p;
        p += 0x10;
        ((BgJob_20FDC0 *)D_801F0550)->size = *(u16 *)(r + 4) * *(u16 *)(r + 6) * 2 + 0x18;
        q = p;
        p += 8;
        func_002436F4((s8)q[2], *(u16 *)(q + 4), *(u16 *)(q + 6), p, 0, 1);
        return 1;
    }
}

void func_00243EE8(void) {
    do {
        func_00019e10();
    } while (!func_00243A1C());
}
