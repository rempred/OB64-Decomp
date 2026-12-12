#include "game/loader_scene.h"
#include "common/types.h"

typedef float f32;

typedef struct {
    void *field00;
    u8 pad04[0x2C];
    u16 left, top;
    s16 right, bottom;
} SpriteRect;

extern f32 e09_byte_80220F68;
extern f32 e09_pointer_80220F6C;
extern f32 e09_u16_80220F70;
extern u8 D_80220EE0[];
extern u8 g_func_0015DF10_match[];
extern u8 g_func_0015DF10_default[];
extern u8 D_8020F390[];
extern s32 D_80239130[2];
extern f32 e09_byte_80220F74;
extern u8 D_801CFC70;
extern u8 D_80239140[];
extern u8 D_8023914C[];
extern s32 D_80239158[2];
extern s32 D_80239160[2];

void D_8020DFB8(void);
void D_8020DC80(short state);
void D_8020E0B4(s32 a, s32 b);
u8 *D_80214BE8(s32 id);
u8 *D_80214C84(s32 id, void (*fn)(u16, u8 *));
u8 *D_80216018(s32 id);
void D_8020A4A8(u8 *a, u8 *b);
void D_8020A5A0(u8 *a, u8 *b);
void D_8020D86C(u8 *o, s32 a, s32 b);
void D_8020D884(u8 *o);
void D_801C5938(void *bank, s32 se);
void D_8020D814(u8 *o);
void D_8020E0E4(u8 *o, s32 a, s32 b);
s32 D_8020DF00(s32 (*fn)(u16, u8 *));
void D_8020DCAC(s32 h, u16 msg);
u8 *D_802158AC(s32 id);
void D_8020B538(s32 a, u8 *s);

void func_002A73B4(u16 msg, u8 *ctx);
s32 func_002A7A6C(u16 msg);
void func_002A7B3C(u16 msg, u8 *ctx);

s32 func_002A7060(u16 msg, u8 *ctx) {
    switch (msg) {
        case 0x101:
            D_8020DFB8();
            break;
        case 0x100:
            (*(f32 *)((u8 *)(ctx) + (0))) = e09_byte_80220F68;
            (*(f32 *)((u8 *)(ctx) + (4))) = e09_pointer_80220F6C;
            (*(f32 *)((u8 *)(ctx) + (8))) = e09_u16_80220F70;
            (*(s32 *)((u8 *)(ctx) + (0xC))) = 0;
            D_8020DC80(0x1000);
            break;
        case 0x1000:
            D_8020A4A8(D_80220EE0, ctx + 0x10);
            D_8020A5A0(ctx + 0x10, ctx);
            D_801C5938(g_func_0015DF10_match, 0x1F2);
        case 0x1001:
            (*(u8 * *)((u8 *)(ctx) + (0x50))) = D_80214C84(0x1A8, func_002A73B4);
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x50)))) + (0xA))) |= 0x8000;
            D_8020D86C((*(u8 * *)((u8 *)(ctx) + (0x50))), 0x96, 0xAA);
            D_8020A4A8(ctx + 0x10, (*(u8 * *)((u8 *)(ctx) + (0x50))) + 0x1C);
            D_8020E0B4(4, 0x1002);
            break;
        case 0x1002: {
            u8 *o = D_80214BE8(0x1A9);
            (*(u16 *)((u8 *)(o) + (0xA))) |= 0x8000;
            D_8020A4A8(ctx + 0x10, o + 0x1C);
            D_8020E0B4(0x49, 0x1003);
            break;
        }
        case 0x1003:
            (*(u8 * *)((u8 *)(ctx) + (0x54))) = D_80214BE8(0x1A6);
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x54)))) + (0xA))) |= 0x1000;
            D_8020D86C((*(u8 * *)((u8 *)(ctx) + (0x54))), 0x48, 0x5C);
            (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x54)))) + (0xC))) = -10000;
            D_8020A4A8(ctx + 0x10, (*(u8 * *)((u8 *)(ctx) + (0x54))) + 0x1C);
            D_801C5938(g_func_0015DF10_default, 0x1F3);
            D_8020DC80(0x1004);
            break;
        case 0x1004:
            if ((*(s32 *)((u8 *)(ctx) + (0xC))) != 0) {
                D_8020D884((*(u8 * *)((u8 *)(ctx) + (0x50))));
                D_8020D884((*(u8 * *)((u8 *)(ctx) + (0x54))));
                D_8020DC80(0x1005);
            }
            break;
        case 0x1005:
            if ((*(s32 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x50)))) + (0x10))) >= 0xAA) {
                D_801C5938(g_func_0015DF10_default, 0x1F4);
                D_8020E0B4(0x8D, 0x1006);
            }
            break;
        case 0x1006: {
            u8 *o = D_80216018(0x1A4);
            (*(f32 *)((u8 *)(o) + (0x1C))) = (*(f32 *)((u8 *)(ctx) + (0)));
            (*(f32 *)((u8 *)(o) + (0x20))) = (*(f32 *)((u8 *)(ctx) + (4)));
            (*(f32 *)((u8 *)(o) + (0x24))) = (*(f32 *)((u8 *)(ctx) + (8)));
            D_801C5938(g_func_0015DF10_default, 0x1F5);
            D_8020E0B4(0x1C, 0x1007);
            break;
        }
        case 0x1007: {
            u8 *o = D_80216018(0x1A7);
            (*(f32 *)((u8 *)(o) + (0x1C))) = (*(f32 *)((u8 *)(ctx) + (0)));
            (*(f32 *)((u8 *)(o) + (0x20))) = (*(f32 *)((u8 *)(ctx) + (4)));
            (*(f32 *)((u8 *)(o) + (0x24))) = (*(f32 *)((u8 *)(ctx) + (8)));
            D_8020E0B4(0x1A, 0x1008);
            break;
        }
        case 0x1008: {
            u8 *o = D_80216018(0x1A5);
            (*(u16 *)((u8 *)(o) + (0xA))) |= 0x8000;
            (*(f32 *)((u8 *)(o) + (0x1C))) = (*(f32 *)((u8 *)(ctx) + (0)));
            (*(f32 *)((u8 *)(o) + (0x20))) = (*(f32 *)((u8 *)(ctx) + (4)));
            (*(f32 *)((u8 *)(o) + (0x24))) = (*(f32 *)((u8 *)(ctx) + (8)));
            D_8020E0B4(0x3C, 0x101);
            break;
        }
        case 0x1009:
            (*(s32 *)((u8 *)(ctx) + (0xC))) = 1;
            break;
    }
    return 0;
}

void func_002A73B4(u16 msg, u8 *ctx) {
    u32 i;
    u8 *o;
    switch (msg) {
        case 0:
            for (i = 0; i < 2; i++) {
                (*(void * *)((u8 *)((*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239130[i]]) + (0))) = D_8020F390;
                {
                    u8 *p = (*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239130[i]];
                    (*(u16 *)((u8 *)(p) + (0x30))) = 0;
                    (*(u16 *)((u8 *)(p) + (0x32))) = 0;
                    (*(s16 *)((u8 *)(p) + (0x38))) = 0;
                    (*(s16 *)((u8 *)(p) + (0x34))) = (*(u16 *)((u8 *)(p) + (0x30))) + 15;
                    (*(s16 *)((u8 *)(p) + (0x36))) = (*(u16 *)((u8 *)(p) + (0x32))) + 15;
                }
            }
            break;
        case 1:
            break;
        case 2:
            for (i = 0; i < 2; i++) {
                o = (*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239130[i]];
                (*(u16 *)((u8 *)(o) + (0x38))) = ((*(u16 *)((u8 *)(o) + (0x38))) + 1) & 1;
                if ((*(u16 *)((u8 *)(o) + (0x38))) != 0) {
                    (*(s16 *)((u8 *)(o) + (0x34))) = (*(s16 *)((u8 *)(o) + (0x30)))-- + 14;
                }
            }
            break;
    }
}

s32 func_002A74C0(u16 msg, u8 *ctx) {
    u8 *o;
    u8 *p;
    switch (msg) {
        case 0x101:
            if ((*(u8 * *)((u8 *)(ctx) + (0xC))) != ((void *)0)) {
                D_8020D814((*(u8 * *)((u8 *)(ctx) + (0xC))));
            }
            D_8020DFB8();
            break;
        case 0x100:
            (*(f32 *)((u8 *)(ctx) + (0))) = e09_byte_80220F68;
            (*(f32 *)((u8 *)(ctx) + (4))) = e09_pointer_80220F6C;
            (*(f32 *)((u8 *)(ctx) + (8))) = e09_u16_80220F70;
            (*(void * *)((u8 *)(ctx) + (0xC))) = ((void *)0);
            (*(s32 *)((u8 *)(ctx) + (0x10))) = 0;
            D_8020DC80(0x1000);
            break;
        case 0x1000:
            o = D_80214C84(0x1AA, func_002A7B3C);
            (*(u8 * *)((u8 *)(ctx) + (0xC))) = o;
            p = o + 0x1C;
            D_8020A4A8(D_80220EE0, p);
            D_8020A5A0(p, ctx);
            D_801C5938(g_func_0015DF10_match, 0x1F8);
            D_8020E0E4((*(u8 * *)((u8 *)(ctx) + (0xC))), 0x146, 0x1001);
            break;
        case 0x1001:
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0xC)))) + (0xA))) |= 0x2000;
            D_8020DC80(0x1002);
        case 0x1002:
            if ((*(s32 *)((u8 *)(ctx) + (0x10))) != 0) {
                D_801C5938(g_func_0015DF10_match, 0x1F9);
                D_8020DC80(0x1004);
            }
            break;
        case 0x1003:
            (*(s32 *)((u8 *)(ctx) + (0x10))) = 1;
            break;
        case 0x1004:
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0xC)))) + (0xA))) &= ~0x2000;
            D_8020D86C((*(u8 * *)((u8 *)(ctx) + (0xC))), 0x158, 0x166);
            D_8020DC80(0x1005);
            break;
    }
    return 0;
}

s32 func_002A767C(u16 msg, u8 *ctx) {
    u8 *o;
    u8 *p;
    switch (msg) {
        case 0x101:
            if ((*(u8 * *)((u8 *)(ctx) + (0x10))) != ((void *)0)) {
                D_8020D814((*(u8 * *)((u8 *)(ctx) + (0x10))));
            }
            D_8020DFB8();
            break;
        case 0x100:
            (*(f32 *)((u8 *)(ctx) + (0))) = e09_pointer_80220F6C;
            (*(f32 *)((u8 *)(ctx) + (4))) = e09_u16_80220F70;
            (*(f32 *)((u8 *)(ctx) + (8))) = e09_byte_80220F74;
            (*(void * *)((u8 *)(ctx) + (0x10))) = ((void *)0);
            (*(s32 *)((u8 *)(ctx) + (0xC))) = 0;
            D_8020DC80(0x1000);
            break;
        case 0x1000:
            o = D_80214C84(0x1AC, func_002A7C4C);
            (*(u8 * *)((u8 *)(ctx) + (0x10))) = o;
            (*(u16 *)((u8 *)(o) + (0xA))) |= 0x1000;
            (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x10)))) + (0xC))) = -30000;
            p = (*(u8 * *)((u8 *)(ctx) + (0x10))) + 0x1C;
            D_8020A4A8(D_80220EE0, p);
            D_8020A5A0(p, ctx);
            D_8020E0E4((*(u8 * *)((u8 *)(ctx) + (0x10))), 0x1A, 0x1002);
            break;
        case 0x1002:
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x10)))) + (0xA))) |= 0x2000;
            D_8020DC80(0x1003);
        case 0x1003:
            if ((*(s32 *)((u8 *)(ctx) + (0xC))) != 0) {
                D_8020DC80(0x1005);
            }
            break;
        case 0x1004:
            (*(s32 *)((u8 *)(ctx) + (0xC))) = 1;
            break;
        case 0x1005:
            (*(u16 *)((u8 *)((*(u8 * *)((u8 *)(ctx) + (0x10)))) + (0xA))) &= ~0x2000;
            D_8020D86C((*(u8 * *)((u8 *)(ctx) + (0x10))), 0x2C, 0x3A);
            D_8020DC80(0x1006);
            break;
    }
    return 0;
}

s32 func_002A7834(u16 msg, u8 *ctx) {
    switch (msg) {
        case 0x101:
            D_801CFC70 = 0;
            D_8020DFB8();
            break;
        case 0x100:
            (*(f32 *)((u8 *)(ctx) + (0))) = e09_byte_80220F68;
            (*(f32 *)((u8 *)(ctx) + (4))) = e09_pointer_80220F6C;
            (*(f32 *)((u8 *)(ctx) + (8))) = e09_u16_80220F70;
            D_8020DC80(0x1000);
            break;
        case 0x1000:
            e09_byte_80220F68 = (*(f32 *)((u8 *)(ctx) + (0)));
            e09_pointer_80220F6C = (*(f32 *)((u8 *)(ctx) + (4)));
            e09_u16_80220F70 = (*(f32 *)((u8 *)(ctx) + (8)));
            (*(s32 *)((u8 *)(ctx) + (0xC))) = D_8020DF00(func_002A74C0);
            D_8020E0B4(0x105, 0x1003);
            break;
        case 0x1003: {
            u8 *o = D_802158AC(0x1AD);
            u8 *p;
            (*(s32 *)((u8 *)(o) + (0xC))) = 10000;
            (*(u16 *)((u8 *)(o) + (0xA))) |= 0x9000;
            p = o + 0x1C;
            D_8020A4A8(D_80220EE0, p);
            D_8020A5A0(p, ctx);
            D_8020DF00((s32 (*)(u16, u8 *))func_002A7A6C);
            D_801C5938(g_func_0015DF10_match, 0x1F9);
            D_8020E0B4(0x10, 0x1001);
            break;
        }
        case 0x1001: {
            u8 *o = D_80216018(0x1AB);
            (*(u16 *)((u8 *)(o) + (0xA))) |= 0x8000;
            (*(f32 *)((u8 *)(o) + (0x1C))) = (*(f32 *)((u8 *)(ctx) + (0)));
            (*(f32 *)((u8 *)(o) + (0x20))) = (*(f32 *)((u8 *)(ctx) + (4)));
            (*(f32 *)((u8 *)(o) + (0x24))) = (*(f32 *)((u8 *)(ctx) + (8)));
            D_8020E0B4(0x16, 0x1002);
            break;
        }
        case 0x1002:
            e09_pointer_80220F6C = (*(f32 *)((u8 *)(ctx) + (0)));
            e09_u16_80220F70 = (*(f32 *)((u8 *)(ctx) + (4)));
            e09_byte_80220F74 = (*(f32 *)((u8 *)(ctx) + (8)));
            (*(s32 *)((u8 *)(ctx) + (0x10))) = D_8020DF00(func_002A767C);
            D_8020DC80(0x1004);
            break;
        case 0x1005:
            D_8020DCAC((*(s32 *)((u8 *)(ctx) + (0xC))), 0x1003);
            D_8020DCAC((*(s32 *)((u8 *)(ctx) + (0x10))), 0x1004);
            break;
        case 0x1004:
            break;
    }
    return 0;
}

s32 func_002A7A6C(u16 msg) {
    switch (msg) {
        case 0x101:
            D_8020DFB8();
            break;
        case 0x100:
            D_8020DC80(0x1010);
            break;
        case 0x1010:
            D_8020E0B4(10, 0x1100);
            break;
        case 0x1100:
            D_8020B538(4, D_80239140);
            D_8020E0B4(10, 0x1200);
            break;
        case 0x1200:
            D_8020B538(4, D_8023914C);
            D_8020E0B4(10, 0x101);
            break;
    }
    return 0;
}

void func_002A7B3C(u16 msg, u8 *ctx) {
    u32 i;
    switch (msg) {
        case 0:
            for (i = 0; i < 2; i++) {
                (*(void * *)((u8 *)((*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239158[i]]) + (0))) = D_8020F390;
                {
                    u8 *p = (*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239158[i]];
                    (*(u16 *)((u8 *)(p) + (0x30))) = 0;
                    (*(u16 *)((u8 *)(p) + (0x32))) = 0;
                    (*(s16 *)((u8 *)(p) + (0x34))) = (*(u16 *)((u8 *)(p) + (0x30))) + 15;
                    (*(s16 *)((u8 *)(p) + (0x36))) = (*(u16 *)((u8 *)(p) + (0x32))) + 15;
                }
            }
            break;
        case 1:
            break;
        case 2:
            for (i = 0; i < 2; i++) {
                u8 *p = (*(u8 ** *)((u8 *)(ctx) + (0x58)))[D_80239158[i]];
                (*(u16 *)((u8 *)(p) + (0x30)))--;
                (*(u16 *)((u8 *)(p) + (0x32)))++;
                (*(s16 *)((u8 *)(p) + (0x34))) = (*(u16 *)((u8 *)(p) + (0x30))) + 15;
                (*(s16 *)((u8 *)(p) + (0x36))) = (*(u16 *)((u8 *)(p) + (0x32))) + 15;
            }
            break;
    }
}

void func_002A7C4C(u16 message, u8 *context)
{
    u32 index;
    switch (message) {
    case 0:
        for (index = 0; index < 2; index++) {
            (*(SpriteRect ***)(context + 0x58))[D_80239160[index]]->field00 = D_8020F390;
            {
            SpriteRect *rect = (*(SpriteRect ***)(context + 0x58))[D_80239160[index]];
            rect->left = 0;
            rect->top = 0;
            rect->right = rect->left + 15;
            rect->bottom = rect->top + 15;
            }
        }
        break;
    case 1:
        break;
    case 2:
        for (index = 0; index < 2; index++) {
            SpriteRect *rect = (*(SpriteRect ***)(context + 0x58))[D_80239160[index]];
            rect->left -= 1;
            rect->top += 1;
            rect->right = rect->left + 15;
            rect->bottom = rect->top + 15;
        }
        break;
    }
}
