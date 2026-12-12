#include "game/ovl08_marker.h"
#include "game/ovl08_effect_record.h"

void func_00147FA8(void);

void func_001497D0(Ovl08Marker *marker)
{
}

void func_001497D8(Ovl08Marker *marker) {
    u8 *o = (u8 *)marker;
    switch (o[7]) {
        case 0:
            (*(u16 *)((u8 *)(o) + (4))) = ((*(u16 *)((u8 *)(o) + (4))) & 0xFFEB) | 0x4008;
            D_801F95F8(1, (s32)o);
            o[7] = 1;
            break;
        case 1:
            if (!((*(u16 *)((u8 *)(o) + (4))) & 4)) {
                break;
            }
            *(*(u32 * *)((u8 *)(o) + (0))) &= ~1;
            o[7] = 2;
        case 2:
            o[0x31] &= 0xFE;
            break;
    }
}

void func_00149888(Ovl08Marker *marker) {
    u8 *o = (u8 *)marker;
    switch (o[7]) {
        case 0:
            (*(u16 *)((u8 *)(o) + (4))) = ((*(u16 *)((u8 *)(o) + (4))) & 0xFFDF) | 0x6000;
            D_801F95F8(3, (s32)o);
            func_00147FA8();
            o[7] = 1;
            break;
        case 1:
            if ((*(u16 *)((u8 *)(o) + (4))) & 0x20) {
                o[7] = 2;
            }
            break;
        case 2:
            *(*(u32 * *)((u8 *)(o) + (0))) &= ~0x80000;
            func_00147FA8();
            o[0xB] = 0xFF;
            o[6] = 0;
            (*(u16 *)((u8 *)(o) + (4))) &= 0x9FFF;
            break;
    }
}

void func_00149954(Ovl08Marker *marker) {
    u8 *o = (u8 *)marker;
    switch (o[7]) {
        case 0:
            (*(u16 *)((u8 *)(o) + (4))) = ((*(u16 *)((u8 *)(o) + (4))) & 0xFFBF) | 0x6000;
            D_801F95F8(4, (s32)o);
            o[7] = 1;
            break;
        case 1:
            if (!((*(u16 *)((u8 *)(o) + (4))) & 0x40)) {
                break;
            }
            o[7] = 2;
        case 2:
            o[0x31] &= 0xFE;
            if (*(*(u32 * *)((u8 *)(o) + (0))) & 0x80000) {
                o[6] = 3;
                o[7] = 0;
            }
            break;
    }
}

void func_00149A10(Ovl08Marker *m) {
    s32 r;
    if (m->step == 0) {
        r = 0;
        if (m->unit->unit_kind == 1) {
            u32 t = m->unit->flags & 0x40;
            r = t == 0;
        }
        m->animation.header.fields.mode = r;
        m->animation.header.fields.class_id = func_001460B8(m->unit, r);
        m->state = 0;
        m->flags &= 0xFBFF;
    }
}
