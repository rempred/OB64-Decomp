#include "common/os_message_queue.h"
#include "common/task_framebuffer.h"
#include "game/boot_memory_copy.h"
#include "game/ovl00_image.h"

typedef struct {
    u32 w0;
    u32 w1;
} Gfx680;

typedef struct {
    u8 unk00[0x7E];
    u8 step;
} Seq680;

typedef struct {
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} BgTile680;

typedef struct {
    u8 unk00[0x68];
    void *img;
    u8 unk6C[0xC];
    s16 w;
    s16 h;
} BgState680;

typedef struct {
    u8 unk0[2];
    u8 type;
    u8 count;
    u16 w;
    u16 h;
} BgHdr680;

typedef struct BgPart680 {
    u8 unk0[2];
    u8 type;
    u8 unk3;
    u16 w;
    u16 h;
    s32 size;
    struct BgPart680 *next;
} BgPart680;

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
} BgSeq680;

typedef struct {
    u8 unk00[0x84];
    u8 *data;
    u8 unk88[0x100];
    s32 size;
} BgJob_680F0;

extern u8 *D_8019A660;
extern NUScTask D_800E7D90[];
extern OSMesgQueue D_800E9BA8;
extern OSMesgQueue D_800E8B4C;
extern u8 D_8019A388[];
extern volatile u32 D_800E79A4;
extern u64 D_8009ECB0[];
extern u64 rspbootTextEnd[];
extern u64 D_8009ED80[];
extern u64 D_8009F540[];
extern u64 D_800AC050[];
extern u64 D_800AC140[];
extern u64 D_800A5110[];
extern u64 D_800A69D0[];
extern u64 D_800AD590[];
extern u64 D_800AD920[];
extern u64 D_800E8710[];
extern u64 D_800C7970[];
extern u64 D_800C6D70[];
extern u32 D_800A9E70;
extern u8 D_8019A370[];
extern u8 D_800E7A0C;
extern void *D_800C4BB8;
extern void *D_800A8204[3];

void osWritebackDCacheAll(void);
u32 osSetIntMask(u32 mask);
void func_00019e10(void);
void *func_00001330(unsigned int size);
extern void * resource_alloc_mode1_wrapper(unsigned int);
void *func_000016C4(void *ptr);
void bzero(void *p, s32 n);
void func_0001b650(void *src, void *dst);
void func_0001b3a0(void (*func)(NUScTask *));
void func_00089A10(void);

void func_000680f0(s8 mode, s32 data, s16 width, s16 height)
{
    NUScTask *task;
    s32 tile_count = (width / 16) * (height / 16);
    u32 mask;

    for (;;) {
        if (D_800E79A4 != 0) {
            continue;
        }
        task = (NUScTask *)D_8019A660;
        task->framebuffer = *(void **)(D_8019A660 + 0x64);
        task->state = 1;
        task->next = D_800E7D90;
        task->msgQ = &D_800E9BA8;
        task->msg = D_8019A388;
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
        task->list.data_ptr = (u64 *)data;
        task->list.data_size = tile_count;
        task->list.yield_data_ptr = 0;
        task->list.yield_data_size = mode;
        osWritebackDCacheAll();
        mask = osSetIntMask(1);
        D_800E79A4++;
        osSetIntMask(mask);
        D_8019A660[0x7E]++;
        osSendMesg(&D_800E8B4C, D_8019A660, 1);
        break;
    }
}

void func_00068268(void *data_ptr, u32 data_size, s32 unused, u32 flags) {
    NUScTask *t = (NUScTask *)D_8019A660;
    u32 mask;
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_8019A388;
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
    func_00023C10(&D_800E8B4C, D_8019A660, 1);
}

static void func_000683b0(Gfx680 **gp) {
    Gfx680 *g = *gp;
    u8 *img;
    u8 i;
    u8 j;
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xDB060000;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3000A01;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3000800;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xFF10013F;
        _g->w1 = (*(u32 *)((u8 *)(D_8019A660) + (0x64)));
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xED000000;
        _g->w1 = 0x005003C0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3000C00;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3000F00;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3001001;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3000D01;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3001402;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xEC15FD5D;
        _g->w1 = 0x3B78E42A;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3001201;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xFC17FE2F;
        _g->w1 = 0x77FCF87C;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3001700;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE200001C;
        _g->w1 = 0x0F0A4000;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE2001E01;
        _g->w1 = 0;
    }
    {
        Gfx680 *_g = g++;
        _g->w0 = 0xE3001801;
        _g->w1 = 0xC0;
    }
    img = (*(u8 * *)((u8 *)(D_8019A660) + (0x68)));
    for (i = 0; i < (*(s16 *)((u8 *)(D_8019A660) + (0x7A))) / 16; i++) {
        for (j = 0; j < (*(s16 *)((u8 *)(D_8019A660) + (0x78))) / 16; j++) {
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xFD30000F;
                _g->w1 = (u32)img;
            }
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xF5300400;
                _g->w1 = 0x07080200;
            }
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xE6000000;
                _g->w1 = 0;
            }
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xF4000000;
                _g->w1 = 0x0703C03C;
            }
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xDC070002;
                _g->w1 = (u32)&(*(Gfx680 * *)((u8 *)(D_8019A660) + (0x60)))[i * ((*(s16 *)((u8 *)(D_8019A660) + (0x78))) / 16) + j];
            }
            {
                Gfx680 *_g = g++;
                _g->w0 = 0xDA000000;
                _g->w1 = (u32)D_8019A370;
            }
            img += 0x300;
        }
    }
    *gp = g;
}

void func_000687bc(struct NUScTask_s *task)
{
    (void)task;
    if (D_8019A660[0x7E] == 1) {
        D_8019A660[0x7E]++;
    }
    if (D_8019A660[0x7E] == 4) {
        D_8019A660[0x7E]++;
    }
}

static void func_00068808(u8 last) {
    NUScTask *t;
    Gfx680 *gp;
    Gfx680 *start;
    Gfx680 *end;
    u32 mask;
    if (!last) {
        gp = (*(Gfx680 * *)((u8 *)(D_8019A660) + (0x5C)));
        func_000683b0(&gp);
        {
            Gfx680 *_g = gp++;
            _g->w0 = 0xE9000000;
            _g->w1 = 0;
        }
        {
            Gfx680 *_g = gp++;
            _g->w0 = 0xDF000000;
            _g->w1 = 0;
        }
        D_8019A660[0x7E]++;
        (*(Gfx680 * *)((u8 *)(D_8019A660) + (0x58))) = gp;
        return;
    }
    D_8019A660[0x7E]++;
    t = (NUScTask *)D_8019A660;
    end = (*(Gfx680 * *)((u8 *)(t) + (0x58)));
    start = (*(Gfx680 * *)((u8 *)(t) + (0x5C)));
    t->framebuffer = (*(void * *)((u8 *)(t) + (0x64)));
    t->state = 1;
    t->next = D_800E7D90;
    t->msgQ = &D_800E9BA8;
    t->msg = D_8019A388;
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
    t->list.data_size = (end - start) * sizeof(Gfx680);
    t->list.yield_data_ptr = D_800C6D70;
    t->list.yield_data_size = 0xC00;
    mask = osSetIntMask(1);
    D_800E79A4++;
    osSetIntMask(mask);
    osWritebackDCacheAll();
    func_00023C10(&D_800E8B4C, D_8019A660, 1);
}

static void func_000689ec(void) {
    u8 *src;
    s32 row;
    s16 y;
    func_00019e10();
    if (D_8019A660[0x7E] == 0) {
        if (D_8019A660[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_8019A660) + (0x70))) = (*(u8 * *)((u8 *)(D_8019A660) + (0x74))) + 8;
        } else {
            (*(u8 * *)((u8 *)(D_8019A660) + (0x70))) = (*(u8 * *)((u8 *)(D_8019A660) + (0x74)));
        }
        func_000680f0((*(s8 *)((u8 *)(D_8019A660) + (0x7D))), (*(s32 *)((u8 *)(D_8019A660) + (0x68))),
                                 (*(s16 *)((u8 *)(D_8019A660) + (0x78))), (*(s16 *)((u8 *)(D_8019A660) + (0x7A))));
        while (D_8019A660[0x7E] != 2) {
            func_00019e10();
        }
        func_00019e10();
        func_00068808(0);
    } else if (D_8019A660[0x7E] == 3) {
        func_00068808(1);
        while (D_8019A660[0x7E] != 5) {
            func_00019e10();
        }
        src = (*(u8 * *)((u8 *)(D_8019A660) + (0x64)));
        row = (*(s16 *)((u8 *)(D_8019A660) + (0x78))) * 2;
        for (y = 0; y < (*(s16 *)((u8 *)(D_8019A660) + (0x7A))); y++) {
            memcpy_aligned((*(u8 * *)((u8 *)(D_8019A660) + (0x70))), src,
                          (*(s16 *)((u8 *)(D_8019A660) + (0x78))) * 2);
            (*(u8 * *)((u8 *)(D_8019A660) + (0x70))) += row;
            src += 0x280;
        }
        if (D_8019A660[0x80] == 0) {
            (*(u8 * *)((u8 *)(D_8019A660) + (0x74)))[0] = '6';
            (*(u8 * *)((u8 *)(D_8019A660) + (0x74)))[1] = '4';
            (*(u8 * *)((u8 *)(D_8019A660) + (0x74)))[2] = 0;
            (*(u8 * *)((u8 *)(D_8019A660) + (0x74)))[3] = 2;
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_8019A660) + (0x74)))) + (4))) = (*(s16 *)((u8 *)(D_8019A660) + (0x78)));
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(D_8019A660) + (0x74)))) + (6))) = (*(s16 *)((u8 *)(D_8019A660) + (0x7A)));
        }
        D_8019A660[0x7E]++;
    }
}

inline void func_00068bec(u8 *o) {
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

static s32 func_00068c88(s32 type, u16 w, u16 h, u8 *data, u8 a, u8 b) {
    u8 o[2];
    s16 n;
    s16 k;
    s16 i;
    s16 j;
    if (D_8019A660 == ((void *)0)) {
        D_8019A660 = func_00001330(0x190);
        bzero(D_8019A660, 0x190);
        ((u8 *)D_8019A660)[0x81] = 0;
    } else if (((u8 *)D_8019A660)[0x81] == 0) {
        return -1;
    }
    n = (w >> 4) * (h >> 4);
    if (b == 0) {
        (*(void * *)((u8 *)(D_8019A660) + (0x74))) = resource_alloc_mode1_wrapper(w * h * 2 + 8);
    } else {
        (*(void * *)((u8 *)(D_8019A660) + (0x74))) = func_00001330(w * h * 2);
    }
    func_00068bec(o);
    (*(void * *)((u8 *)(D_8019A660) + (0x64))) = D_800A8204[o[0]];
    (*(BgTile680 * *)((u8 *)(D_8019A660) + (0x60))) = func_00001330(n * 8);
    (*(void * *)((u8 *)(D_8019A660) + (0x5C))) = D_800A8204[o[1]];
    ((u8 *)D_8019A660)[0x80] = b;
    ((BgState680 *)D_8019A660)->img = func_00001330(n * 0x300);
    ((BgState680 *)D_8019A660)->w = w;
    ((BgState680 *)D_8019A660)->h = h;
    ((Seq680 *)D_8019A660)->step = 0;
    (*(s16 *)((u8 *)(D_8019A660) + (0x7C))) = type;
    (*(u8 * *)((u8 *)(D_8019A660) + (0x6C))) = data;
    ((u8 *)D_8019A660)[0x7F] = a;
    k = 0;
    for (i = 0; i < (h >> 4); i++) {
        for (j = 0; j < (w >> 4); j++) {
            (*(BgTile680 * *)((u8 *)(D_8019A660) + (0x60)))[k].x = j * 64;
            (*(BgTile680 * *)((u8 *)(D_8019A660) + (0x60)))[k].y = i * 64;
            (*(BgTile680 * *)((u8 *)(D_8019A660) + (0x60)))[k].w = 0x400;
            (*(BgTile680 * *)((u8 *)(D_8019A660) + (0x60)))[k].h = 0x400;
            k++;
        }
    }
    func_0001b650((*(u8 * *)((u8 *)(D_8019A660) + (0x6C))), (*(void * *)((u8 *)(D_8019A660) + (0x68))));
    if (((u8 *)D_8019A660)[0x7F] == 1) {
        func_000016C4((*(u8 * *)((u8 *)(D_8019A660) + (0x6C))) - 8);
    }
    func_0001b3a0(D_8019951C);
    return 0;
}

s32 func_00068fb0(void) {
    BgHdr680 hdr;
    BgPart680 parts[64];
    BgSeq680 *s;
    BgHdr680 *file;
    u8 count;
    u8 i;
    s32 bytes;
    s32 sz;
    BgPart680 *blk;
    BgPart680 *last;
    u8 *ret;
    last = ((void *)0);
    ret = ((void *)0);
    while (((BgSeq680 *)D_8019A660)->step != 6) {
        func_00019e10();
        func_000689ec();
    }
    func_0001b3a0(((void *)0));
    func_00019e10();
    func_000016C4(((BgSeq680 *)D_8019A660)->img);
    func_000016C4(((BgSeq680 *)D_8019A660)->tiles);
    file = (BgHdr680 *)((BgSeq680 *)D_8019A660)->out;
    if (((BgSeq680 *)D_8019A660)->n == 0) {
        s = ((BgSeq680 *)D_8019A660);
        D_8019A660 = ((void *)0);
        func_000016C4(s);
        return (s32)file;
    }
    *(u8 **)((s32)((BgSeq680 *)D_8019A660) + (((BgSeq680 *)D_8019A660)->n << 2) + 0x84) = (u8 *)file;
    ((u8 *)D_8019A660)[0x81]++;
    ((u8 *)D_8019A660)[0x7E]++;
    file = (BgHdr680 *)((BgSeq680 *)D_8019A660)->data[0];
    count = file->count;
    if (count < ((BgSeq680 *)D_8019A660)->n) {
        u8 *q;
        memcpy_aligned(&hdr, file, 8);
        q = (u8 *)(file + 1);
        for (i = 0; i < count; i++) {
            last = (BgPart680 *)q;
            memcpy_aligned(&parts[i], q, 16);
            q = (u8 *)last + (last->size + 16);
        }
        if (((BgSeq680 *)D_8019A660)->own == 1) {
            func_000016C4(((BgSeq680 *)D_8019A660)->data[0]);
        }
        sz = 8;
        hdr.type = 1;
        for (i = 0; i < count; i++) {
            bytes = parts[i].w * parts[i].h * 2;
            blk = resource_alloc_mode1_wrapper((sz += 0x10) + bytes);
            if (i == 0) {
                memcpy_aligned(blk, &hdr, 8);
                ret = (u8 *)blk;
                blk = (BgPart680 *)(ret + 8);
                last = blk;
            } else {
                last->next = blk;
                last = blk;
            }
            parts[i].size = bytes;
            memcpy_aligned(blk, &parts[i], 16);
            memcpy_aligned(blk + 1, *(u8 **)((i * 4) + (s32)((BgSeq680 *)D_8019A660) + 0x88), bytes);
            func_000016C4(*(u8 **)((i * 4) + (s32)((BgSeq680 *)D_8019A660) + 0x88));
            sz = 0;
        }
        last->next = ((void *)0);
        func_000016C4(D_8019A660);
        D_8019A660 = ((void *)0);
        return (s32)ret;
    }
    ((BgSeq680 *)D_8019A660)->size = 8;
    ret = (u8 *)(file + 1);
    count = file->count;
    for (i = 0; i < count; i++) {
        s32 type;
        s32 w;
        s32 h;
        last = (BgPart680 *)ret;
        ret += 0x10;
        type = ((BgHdr680 *)ret)->type;
        w = ((BgHdr680 *)ret)->w;
        h = ((BgHdr680 *)ret)->h;
        ((BgSeq680 *)D_8019A660)->size += last->w * last->h * 2 + 0x10;
        ret += 8;
        if (((BgSeq680 *)D_8019A660)->n == i + 1) {
            func_00068c88((s8)type, w, h, ret, 0, 1);
            return 0;
        }
        ret += last->size - 8;
    }
    return 0;
}

s32 func_00069328(u8 *data, u8 a, u8 b) {
    u8 *p = data;
    s8 type = p[2];
    u16 w = *(u16 *)(p + 4);
    u16 h = *(u16 *)(p + 6);
    u8 *q;
    u8 *r;
    func_00019e10();
    p += 8;
    if (*(u16 *)data == 0x4855) {
        func_00068c88(type, w, h, p, a, b);
        return 0;
    } else {
        D_8019A660 = func_00001330(0x190);
        bzero(D_8019A660, 0x190);
        ((u8 *)D_8019A660)[0x7E] = 0;
        ((BgJob_680F0 *)D_8019A660)->data = data;
        ((u8 *)D_8019A660)[0x81] = 1;
        ((BgJob_680F0 *)D_8019A660)->size = 0;
        ((u8 *)D_8019A660)[0x82] = a;
        ((BgJob_680F0 *)D_8019A660)->size = 8;
        r = p;
        p += 0x10;
        ((BgJob_680F0 *)D_8019A660)->size = *(u16 *)(r + 4) * *(u16 *)(r + 6) * 2 + 0x18;
        q = p;
        p += 8;
        func_00068c88((s8)q[2], *(u16 *)(q + 4), *(u16 *)(q + 6), p, 0, 1);
        return 1;
    }
}

void *func_0006947c(void)
{
    int result;
    do {
        func_00089A10();
        result = func_00068fb0();
    } while (result == 0);
    return (void *)result;
}
