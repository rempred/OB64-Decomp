#include "game/ovl16_callbacks.h"
#include "game/ovl16_list.h"
#include "game/ovl16_task.h"

typedef struct { s32 words[16]; } ViewMatrix;

typedef struct { float scale[3], translation[3], rotation[3]; } ViewTransform;

const double D_8022D0B0 = 0.5;
const double D_8022D0B8 = 0.5;
static const double D_8022D0C0 = 160.0;
static const double D_8022D0C8 = 120.0;

extern ViewMatrix *D_801969B0;
extern float D_801D06FC;
extern float D_801D0700;
extern float D_801D0704;
extern float D_801D0710;
extern float D_801D0720;
extern float D_801D072C;
extern float D_801D0730;
extern float D_801D0774;
extern float D_801D0778;
extern float D_801D083C;
extern float D_801D07A4;
extern float D_801D07A8;
extern s16 D_8022CB90[];

void func_000228d0(void *, u16 *, float, float, float, float, float);
void func_000210c0(void *, float, float, float, float, float, float, float, float, float);
void func_00028740(void *, void *, void *);
void guScale(void *, float, float, float);
void guTranslate(void *, float, float, float);

void func_002806F8(void)
{
    struct {
        ViewTransform original;
        ViewTransform view;
        u8 padding[8];
    } transforms;
    ViewMatrix scale;
    ViewMatrix translation;
    u16 norm;
    transforms.original.scale[0] = transforms.view.scale[0] = 1.0f;
    transforms.original.scale[1] = transforms.view.scale[1] = 1.0f;
    transforms.original.scale[2] = transforms.view.scale[2] = 1.0f;
    transforms.original.translation[0] = transforms.view.translation[0] = D_801D0774 - 0.0f;
    transforms.original.translation[1] = transforms.view.translation[1] = D_801D0778 + 5.0f;
    transforms.original.translation[2] = transforms.view.translation[2] = -50.0f;
    transforms.original.rotation[0] = transforms.view.rotation[0] = 0.0f;
    transforms.original.rotation[1] = transforms.view.rotation[1] = 0.0f;
    transforms.original.rotation[2] = transforms.view.rotation[2] = 0.0f;
    D_801D07A4 = D_801D0774;
    D_801D07A8 = D_801D0778;
    func_000228d0(D_801969B0, &norm, D_801D0710, 4.0f / 3.0f, 1.0f, 4000.0f, 1.0f);
    func_000210c0(D_801969B0 + 1, D_801D0720, D_801D072C, D_801D0704,
                  D_801D0730, D_801D083C, D_801D0700, 0.0f, 1.0f, 0.0f);
    guScale(&scale, transforms.view.scale[0], transforms.view.scale[1], 1.0f);
    /* Address private doubles directly to keep KMC from emitting a second literal. */
    guTranslate(&translation, transforms.view.translation[0] / *(&D_8022D0C0),
                transforms.view.translation[1] / *(&D_8022D0C8), 0.0f);
    func_00028740(&scale, &translation, &translation);
    func_00028740(D_801969B0, &translation, D_801969B0);
    guScale(D_801969B0 + 2, D_801D06FC, D_801D06FC, D_801D06FC);
    OVL16_GFX(0xDB0E0000, norm);
    OVL16_GFX(0xDA380007, (u32)D_801969B0++);
    OVL16_GFX(0xDA380005, (u32)D_801969B0++);
    OVL16_GFX(0xDA380003, (u32)D_801969B0++);
    if (transforms.view.translation[1] <= 0.0f) {
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xE3000A01, 0);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xD9000000, 0);
        OVL16_GFX(0xFA000000, 0xFF);
        OVL16_GFX(0xFCFFFFFF, 0xFFFDF6FB);
        OVL16_GFX(0xE200001C, 0x005041C8);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xE7000000, 0);
        OVL16_GFX(0xE44FC000 | (((s32)-transforms.view.translation[1] * 4) & 0xFFF), 0);
        OVL16_GFX(0xE1000000, 0);
        OVL16_GFX(0xF1000000, 0);
        OVL16_GFX(0xE7000000, 0);
    }
}

void func_00280B34(void)
{
}

void func_00280B3C(void)
{
}

s32 func_00280B44(u16 message, Task27 *task)
{
    Ovl16Scroll *scroll = (Ovl16Scroll *)((u8 *)task + 0x18);
    s16 next;
    switch (message) {
    case 0x11:
        func_0027CF50(task);
        break;
    case 0x10:
        *(s16 **)task->unk00 = D_8022CB90;
        (*(s16 *)((u8 *)scroll + 0)) = D_801D0774;
        (*(s16 *)((u8 *)scroll + 2)) = D_801D0778;
        D_801D0774 = 25.0f;
        (*(s16 *)((u8 *)scroll + 4)) = 25;
        D_801D0778 = -90.0f;
        (*(s16 *)((u8 *)scroll + 6)) = -90;
        (*(s16 *)((u8 *)scroll + 8)) = 0;
        (*(s16 *)((u8 *)scroll + 10)) = 0;
        (*(s32 *)((u8 *)scroll + 12)) = 0;
        next = 0x103;
        goto set_state;
    case 0x100:
        if ((s16)func_8022BD50(scroll) == 2) {
            task->hE = 9;
            task->hC = 0x105;
            task->state = 0;
        }
        break;
    case 0x101:
        (*(s16 *)((u8 *)scroll + 10)) = 1;
        (*(s16 *)((u8 *)scroll + 4)) = (*(s16 *)((u8 *)scroll + 4));
        (*(s16 *)((u8 *)scroll + 6)) = -90;
        task->state = 0x100;
        break;
    case 0x102:
        (*(s16 *)((u8 *)scroll + 10)) = 0;
        (*(s16 *)((u8 *)scroll + 4)) = 25;
        (*(s16 *)((u8 *)scroll + 6)) = -50;
        task->state = 0x100;
        break;
    case 0x103:
        (*(s16 *)((u8 *)scroll + 10)) = 1;
        (*(s16 *)((u8 *)scroll + 4)) = 25;
        (*(s16 *)((u8 *)scroll + 6)) = -50;
        task->state = 0x100;
        break;
    case 0x104:
        (*(s16 *)((u8 *)scroll + 10)) = 0;
        (*(s16 *)((u8 *)scroll + 4)) = -15;
        (*(s16 *)((u8 *)scroll + 6)) = -10;
        task->state = 0x100;
        break;
    case 0x105:
        break;
    case 0x106:
        task->state = 0x11;
        break;
    }
    return 0;
set_state:
    task->state = next;
    return 0;
}

struct Task27 *func_00280D28(void) {
    return func_0027CEDC(func_00280B44);
}
