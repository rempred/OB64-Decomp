#include "common/types.h"
#include "game/battle_effect_updates.h"
#include "game/battle_roster_types.h"
#include "game/combat_draw_commands.h"

typedef float f32;

typedef struct {
    u8 reserved_00[0x98];
    s32 x, y;
} EffectPosition;

typedef struct {
    u16 link;
    u16 next;
    u16 prev;
    u16 unk06;
    s32 kind;
    BattleRosterRecord *group;
    s32 unk10;
    s32 y;
    s32 floor;
    s32 speed;
    u16 state;
    u8 unk22[0x62];
} Fx224;

typedef struct {
    s32 state;
    s32 a;
    s32 b;
    f32 sx;
    f32 sy;
    u32 step;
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
static CombatDrawCommand D_801E65A0[12] = {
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
    Fx224 *effect;
    D_801D06F8 = 0;
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_801E65A0);
    for (i = 0; i < 20; i++) {
        EffectPosition *position = (EffectPosition *)D_801C8FE8(i);
        s32 *screen;
        if (position == 0) {
            continue;
        }
        screen = (s32 *)(i * 8 + (s32)D_801D0708);
        screen[0] = position->x + D_801D07F4[0] / 4;
        screen[1] = position->y + D_801D07F4[1] / 4 - 30;
        screen[0] += (160 - position->x) * -D_801D07F4[2] / 1280;
        screen[1] += (120 - position->y) * -D_801D07F4[3] / 960;
        if (screen[1] < 20) {
            screen[1] = 20;
        }
    }
    for (effect = (Fx224 *)(u32)g_battle_effect_active_head; (u32)effect != 0xFFFF; effect = (Fx224 *)(u32)effect->next) {
        s32 slot;
        effect = &g_battle_effect_pool[(u32)effect];
        slot = D_801CA29C((s32)effect->group);
        if (slot == -1) {
            continue;
        }
        if (effect->group->primary_class_id.word == 0) {
            continue;
        }
        D_801E6550[effect->kind]((u8 *)effect, D_801D0708[slot * 2], D_801D0708[slot * 2 + 1] + effect->y);
    }
}

void func_002282A4(u16 cmd, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
#define animation ((Anim224 *)animation_data)
    switch (cmd) {
        case 0:
            animation->b = 0;
            animation->a = 0;
            animation->sx = animation->sy = 0.0f;
            if (D_801BE0F4(effect->group->primary_class_id.word, effect->group->secondary_class_id.word)) {
                animation->state = 0;
            } else {
                animation->state = 1;
            }
            animation->step = 0;
            break;
        case 0x80:
            animation->sx = D_801E60E0[animation->step].x;
            animation->sy = D_801E60E0[animation->step].y;
            animation->step++;
            if (animation->step >= 10) {
                animation->step = 20;
                effect->state = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
#undef animation
}

void func_002283A8(u16 cmd, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
    Anim224 *animation = animation_data;
    switch (cmd) {
        case 0:
            animation->b = 0;
            animation->a = 0;
            animation->sy = 0.0f;
            animation->sx = 0.0f;
            if (D_801BE0F4(effect->group->primary_class_id.word, effect->group->secondary_class_id.word)) {
                animation->state = 0;
            } else {
                animation->state = 1;
            }
            animation->step = 0;
            break;
        case 0x80:
            animation->sx = D_801E60E0[animation->step].x;
            animation->sy = D_801E60E0[animation->step].y;
            animation->step++;
            if (animation->step >= 10) {
                animation->step = 20;
                effect->state = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
    animation->state = 10;
}

void func_002284B0(u16 cmd, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
    Anim224 *animation = animation_data;
    switch (cmd) {
        case 0:
            animation->b = 0;
            animation->a = 0;
            animation->sy = 0.0f;
            animation->sx = 0.0f;
            if (D_801BE0F4(effect->group->primary_class_id.word, effect->group->secondary_class_id.word)) {
                animation->state = 0;
            } else {
                animation->state = 1;
            }
            animation->step = 0;
            break;
        case 0x80:
            animation->sx = D_801E60E0[animation->step].x;
            animation->sy = D_801E60E0[animation->step].y;
            animation->step++;
            if (animation->step >= 10) {
                animation->step = 20;
                effect->state = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
    animation->state = 0x12;
}

void func_002285B8(u16 msg, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
    Walk224 *animation = animation_data;
    switch (msg) {
        case 0:
            animation->mode = 3;
            animation->dy = 0;
            animation->dx = 0;
            animation->step = 0;
            animation->x = animation->y = 0.0f;
            break;
        case 0x80:
            effect->state = 0x81;
            animation->x = D_801E614C[animation->step].x;
            animation->y = D_801E614C[animation->step].y;
            animation->dx = D_801E614C[animation->step].dx;
            animation->dy = D_801E614C[animation->step].dy;
            if (++animation->step >= 13) {
                animation->step = 10;
                effect->state = 0x8A;
            }
            break;
        case 0x81:
            effect->state = 0x80;
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
}

void func_002286EC(u16 cmd, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
    Anim224 *animation = animation_data;
    switch (cmd) {
        case 0:
            animation->state = 2;
            animation->b = 0;
            animation->a = 0;
            animation->step = 0;
            animation->sy = 1.0f;
            animation->sx = 1.0f;
            break;
        case 0x80:
        case 0x81:
            animation->a = D_801E61E8[animation->step].a;
            animation->b = D_801E61E8[animation->step].b;
            animation->step++;
            if (animation->step >= 8) {
                if (cmd == 0x81) {
                    animation->step = 10;
                    effect->state = 0x8A;
                } else {
                    animation->step = 0;
                    effect->state++;
                }
            }
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
}

void func_002287D8(u16 msg, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
#define animation ((Glow224 *)animation_data)
    u32 i;
    switch (msg) {
        case 0:
            bzero(animation, 0x4C);
            for (i = 0; i < 5; i++) {
                ((s32 *)animation)[i * 3] = -1;
            }
            animation->mode = 5;
            animation->bA = 0x38;
            animation->b8 = 0;
            animation->b9 = 0;
            animation->bB = 8;
            animation->step = 0;
            break;
        case 0x80:
            animation->c[0] = D_801E6228[animation->step].c[0];
            animation->c[1] = D_801E6228[animation->step].c[1];
            animation->c[2] = D_801E6228[animation->step].c[2];
            animation->c[3] = D_801E6228[animation->step].c[3];
            if (++animation->step >= 29) {
                animation->step = 10;
                effect->state = 0x8A;
            }
            break;
        case 0x8A:
            if ((s32)--animation->step < 0) {
                effect->state = 1;
            }
            break;
    }
#undef animation
}

void func_0022891C(u16 k, void *effect_data, void *animation_data) {
    Fx224 *effect = effect_data;
    FxCtl224 *s = animation_data;
    s32 t;
    switch (k) {
        case 0:
            t = effect->unk10;
            s->timer = 0;
            s->alpha = 0xFF;
            s->unk0 = t;
            break;
        case 0x80:
            if (s->timer++ >= 20) {
                s->timer = 10;
                effect->state = 0x8A;
            }
            break;
        case 0x8A:
            s->timer--;
            s->alpha -= 25;
            if (s->timer < 0) {
                s->alpha = 0;
                effect->state = 1;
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
