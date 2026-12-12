#include "common/types.h"
#include "game/battle_effect_updates.h"
#include "game/combat_draw_commands.h"

typedef float f32;

typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    u16 link;
    u16 next;
    u16 prev;
    u16 unk06;
    s32 kind;
    s32 group;
    s32 unk10;
    s32 y;
    s32 floor;
    s32 speed;
    s16 state;
    u8 unk22[0x62];
} Fx224;

typedef struct {
    s32 state;
    s32 a;
    s32 b;
    f32 sx;
    f32 sy;
    u32 k;
} Anim224;

typedef struct {
    f32 x;
    f32 y;
} Scale224;

typedef struct {
    f32 x;
    f32 y;
    s16 dx;
    s16 dy;
} Step224;

typedef struct {
    s32 mode;
    s32 dx;
    s32 dy;
    f32 x;
    f32 y;
    u32 step;
} Walk224;

typedef struct {
    s32 a;
    s32 b;
} Key224;

typedef struct {
    u16 c[4];
} Col224;

typedef struct {
    s32 mode;
    u8 c[4];
    u8 b8;
    u8 b9;
    u8 bA;
    u8 bB;
    u8 padC[0x3C];
    u32 step;
} Glow224;

typedef struct {
    s32 unk0;
    s32 timer;
    u8 alpha;
} FxCtl224;

extern u16 g_battle_effect_active_head;
extern Fx224 *g_battle_effect_pool;
extern s32 D_801D06F8;
extern s32 *D_801D0708;
extern s16 D_801D07F4[4];

static u32 D_801E659C = 0;
static Gfx D_801E65A0[12] = {
    { 0xE7000000, 0x00000000 },
    { 0xE7000000, 0x00000000 },
    { 0xE3000A01, 0x00000000 },
    { 0xE7000000, 0x00000000 },
    { 0xD7000002, 0x80008000 },
    { 0xE3000C00, 0x00000000 },
    { 0xE3001201, 0x00002000 },
    { 0xE3001001, 0x00008000 },
    { 0xFC119623, 0xFF2FFFFF },
    { 0xE200001C, 0x00504240 },
    { 0xDF000000, 0x00000000 },
};

extern void (*D_801E6550[])(u8 *o, s32 x, s32 y);
extern Scale224 D_801E60E0[];
extern Step224 D_801E614C[];
extern Key224 D_801E61E8[];
extern Col224 D_801E6228[];

u8 *D_801C8FE8(u32);
s32 D_801CA29C(s32 group);
u8 D_801BE0F4(s32 a, s32 b);
void bzero(void *memory, unsigned int bytes);
void func_002272F8(u8 *p, s32 a, s32 b);
void func_00227870(u8 *p, s32 a, s32 b);

void battle_effect_draw_all(void) {
    s32 i;
    Fx224 *o;
    D_801D06F8 = 0;
    {
        CombatDrawCommand *_g = g_display_list_cursor++;
        _g->first = 0xDE000000;
        _g->second = (u32)D_801E65A0;
    }
    for (i = 0; i < 20; i++) {
        u8 *u = D_801C8FE8(i);
        s32 *p;
        if (u == ((void *)0)) {
            continue;
        }
        p = (s32 *)(i * 8 + (s32)D_801D0708);
        p[0] = (*(s32 *)((u8 *)(u) + (0x98))) + D_801D07F4[0] / 4;
        p[1] = (*(s32 *)((u8 *)(u) + (0x9C))) + D_801D07F4[1] / 4 - 30;
        p[0] += (160 - (*(s32 *)((u8 *)(u) + (0x98)))) * -D_801D07F4[2] / 1280;
        p[1] += (120 - (*(s32 *)((u8 *)(u) + (0x9C)))) * -D_801D07F4[3] / 960;
        if (p[1] < 20) {
            p[1] = 20;
        }
    }
    for (o = (Fx224 *)(u32)g_battle_effect_active_head; (u32)o != 0xFFFF; o = (Fx224 *)(u32)o->next) {
        s32 s;
        o = &g_battle_effect_pool[(u32)o];
        s = D_801CA29C(o->group);
        if (s == -1) {
            continue;
        }
        if ((*(s32 *)((u8 *)(o->group) + (0x48))) == 0) {
            continue;
        }
        D_801E6550[o->kind]((u8 *)o, D_801D0708[s * 2], D_801D0708[s * 2 + 1] + o->y);
    }
}

void func_002282A4(u16 cmd, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
#define st ((Anim224 *)animation_data)
    switch (cmd) {
        case 0:
            st->b = 0;
            st->a = 0;
            st->sx = st->sy = 0.0f;
            if (D_801BE0F4((*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x48))), (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x4C))))) {
                st->state = 0;
            } else {
                st->state = 1;
            }
            st->k = 0;
            break;
        case 0x80:
            st->sx = D_801E60E0[st->k].x;
            st->sy = D_801E60E0[st->k].y;
            st->k++;
            if (st->k >= 10) {
                st->k = 20;
                (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--st->k < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
}

#undef st

void func_002283A8(u16 cmd, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
    Anim224 *st = animation_data;
    switch (cmd) {
        case 0:
            st->b = 0;
            st->a = 0;
            st->sy = 0.0f;
            st->sx = 0.0f;
            if (D_801BE0F4((*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x48))), (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x4C))))) {
                st->state = 0;
            } else {
                st->state = 1;
            }
            st->k = 0;
            break;
        case 0x80:
            st->sx = D_801E60E0[st->k].x;
            st->sy = D_801E60E0[st->k].y;
            st->k++;
            if (st->k >= 10) {
                st->k = 20;
                (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--st->k < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
    st->state = 10;
}

void func_002284B0(u16 cmd, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
    Anim224 *st = animation_data;
    switch (cmd) {
        case 0:
            st->b = 0;
            st->a = 0;
            st->sy = 0.0f;
            st->sx = 0.0f;
            if (D_801BE0F4((*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x48))), (*(s32 *)((u8 *)((*(u8 * *)((u8 *)(o) + (0xC)))) + (0x4C))))) {
                st->state = 0;
            } else {
                st->state = 1;
            }
            st->k = 0;
            break;
        case 0x80:
            st->sx = D_801E60E0[st->k].x;
            st->sy = D_801E60E0[st->k].y;
            st->k++;
            if (st->k >= 10) {
                st->k = 20;
                (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--st->k < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
    st->state = 0x12;
}

void func_002285B8(u16 msg, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
    Walk224 *a = animation_data;
    switch (msg) {
        case 0:
            a->mode = 3;
            a->dy = 0;
            a->dx = 0;
            a->step = 0;
            a->x = a->y = 0.0f;
            break;
        case 0x80:
            (*(u16 *)((u8 *)(o) + (0x20))) = 0x81;
            a->x = D_801E614C[a->step].x;
            a->y = D_801E614C[a->step].y;
            a->dx = D_801E614C[a->step].dx;
            a->dy = D_801E614C[a->step].dy;
            if (++a->step >= 13) {
                a->step = 10;
                (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
            }
            break;
        case 0x81:
            (*(u16 *)((u8 *)(o) + (0x20))) = 0x80;
            break;
        case 0x8A:
            if ((s32)--a->step < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
}

void func_002286EC(u16 cmd, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
    Anim224 *st = animation_data;
    switch (cmd) {
        case 0:
            st->state = 2;
            st->b = 0;
            st->a = 0;
            st->k = 0;
            st->sy = 1.0f;
            st->sx = 1.0f;
            break;
        case 0x80:
        case 0x81:
            st->a = D_801E61E8[st->k].a;
            st->b = D_801E61E8[st->k].b;
            st->k++;
            if (st->k >= 8) {
                if (cmd == 0x81) {
                    st->k = 10;
                    (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
                } else {
                    st->k = 0;
                    (*(u16 *)((u8 *)(o) + (0x20)))++;
                }
            }
            break;
        case 0x8A:
            if ((s32)--st->k < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
}

void func_002287D8(u16 msg, void *effect_data, void *animation_data) {
    u8 *o = effect_data;
#define a ((Glow224 *)animation_data)
    u32 i;
    switch (msg) {
        case 0:
            bzero(a, 0x4C);
            for (i = 0; i < 5; i++) {
                ((s32 *)a)[i * 3] = -1;
            }
            a->mode = 5;
            a->bA = 0x38;
            a->b8 = 0;
            a->b9 = 0;
            a->bB = 8;
            a->step = 0;
            break;
        case 0x80:
            a->c[0] = D_801E6228[a->step].c[0];
            a->c[1] = D_801E6228[a->step].c[1];
            a->c[2] = D_801E6228[a->step].c[2];
            a->c[3] = D_801E6228[a->step].c[3];
            if (++a->step >= 29) {
                a->step = 10;
                (*(u16 *)((u8 *)(o) + (0x20))) = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--a->step < 0) {
                (*(u16 *)((u8 *)(o) + (0x20))) = 1;
            }
            break;
    }
}

#undef a

void func_0022891C(u16 k, void *effect_data, void *animation_data) {
    Fx224 *o = effect_data;
    FxCtl224 *s = animation_data;
    s32 t;
    switch (k) {
        case 0:
            t = o->unk10;
            s->timer = 0;
            s->alpha = 0xFF;
            s->unk0 = t;
            break;
        case 0x80:
            if (s->timer++ >= 20) {
                s->timer = 10;
                o->state = 0x8A;
            }
            break;
        case 0x8A:
            s->timer--;
            s->alpha -= 25;
            if (s->timer < 0) {
                s->alpha = 0;
                o->state = 1;
            }
            break;
    }
}

void func_002289C0(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = -1;
    func_00226D18(p + 0x26, a, b);
}

void func_00228A00(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = 0xFF0000FF;
    func_00226D18(p + 0x26, a, b);
}

void func_00228A44(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = 0x00FF00FF;
    func_00226D18(p + 0x24, a, b);
}

void func_00228A88(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = -1;
    func_002272F8(p + 0x24, a, b);
}

void func_00228AC8(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = -1;
    func_002272F8(p + 0x24, a, b);
    func_002272F8(p + 0x38, a, b);
}

void func_00228B3C(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    u32 i;
    u8 *q;
    g->first = 0xFA000000;
    g->second = -1;
    for (i = 0, q = p + 0x24; i < 5; i++, q += 0xC) {
        func_00227870(q, a, b);
    }
}

void func_00228BC4(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = p[0x7F] | 0xFFFFFF00;
    func_002272F8(p + 0x24, a, b);
    func_002272F8(p + 0x38, a, b);
}

void func_00228C40(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = p[0x7F] | 0xFFFFFF00;
    func_002272F8(p + 0x24, a, b);
    func_002272F8(p + 0x38, a, b);
}

void func_00228CBC(u8 *p, s32 a, s32 b) {
    CombatDrawCommand *g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = p[0x7F] | 0xFFFFFF00;
    func_002272F8(p + 0x24, a, b);
    g = g_display_list_cursor++;
    g->first = 0xFA000000;
    g->second = p[0x7F] | 0xF8F0A800;
    func_00226D18(p + 0x54, a, b);
}
