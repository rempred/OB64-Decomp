#include "common/types.h"
#include "game/ovl08_effect_record.h"
#include "game/ovl08_map_effect.h"
#include "game/ovl08_matrix_sprite.h"

struct Ovl08ScaledSprite;

typedef struct {
    u8 initial_radius, pad;
    s16 angle;
} ParticleStart;

typedef struct {
    u8 phase, radius;
} ParticleState;

typedef struct {
    u8 start, count;
    ParticleState particles[8];
    Ovl08PointSprite sprite;
} ParticleAnimation;

typedef struct {
    u8 next, kind, state, pad;
    Ovl08EffectOwner *owner;
    ParticleAnimation animation;
} ParticleSlot;

typedef struct {
    u8 timer, pad[3];
    s32 callback[2];
    u8 *image, *palette;
    float x, y, scale_x, scale_y;
    u8 *layer;
} ScaleEffect;

typedef struct {
    u8 next, kind, state, pad;
    u8 *owner;
    ScaleEffect animation;
} ScaleEffectSlot;

typedef struct {
    s16 t;
    u16 kind;
    s32 cb[2];
    s8 dy;
    u8 alpha;
    u8 frame;
    u8 b0F;
} Fade149;

typedef struct {
    u8 next;
    u8 kind;
    u8 payload[0x8A];
} MapEffectSlot;

extern ParticleStart D_801FD1B0[];
extern u8 D_801FD190[];

static s16 D_801FDA40;
static u8 D_801FDA42;
static void *D_801FDA44;

s32 rand(void);
float sinf(float angle);
float func_00020bf0(float angle);
void func_0014C004(Ovl08PointSprite *sprite);
void func_0014BCE4(struct Ovl08ScaledSprite *sprite);
void bzero(void *p, s32 n);
void *func_000016C4(void *ptr);
void *resource_alloc(u32 bytes);

void func_00149A80(Rec149 *entry)
{
    ParticleSlot *slot = (ParticleSlot *)entry;
    ParticleAnimation *anim = &slot->animation;
    s32 index;
    u32 angle_index, completed;
    switch (slot->state) {
    case 2: {
        u32 index;
        u32 angle_index;
        {
            u32 initial;
            do {
                u32 first = rand();
                u32 second = rand();
                u32 bits = ((first << 18) & 0x0C000000U) | (second << 15) | (u32)rand();
                initial = bits >> 5;
                initial &= 15;
            } while (initial >= 12);
            anim->start = initial;
        }
        anim->count = 0;
        angle_index = anim->start;
        for (index = 0; index < 8; index++) {
            anim->particles[index].phase = 0;
            anim->particles[index].radius = D_801FD1B0[angle_index].initial_radius;
            if (++angle_index >= 12)
                angle_index = 0;
        }
        func_00145DC8(&anim->sprite.base.callback, (s32)func_0014C004);
        func_00145DD0(&anim->sprite, (s32)slot->owner + 0x10);
        slot->owner->callback = &anim->sprite.base.callback;
        {
            u32 index;
            for (index = 0; index < 8; index++) {
                anim->sprite.points[index].alpha = 0;
                anim->sprite.points[index].x = anim->sprite.points[index].y = 0;
            }
        }
        anim->sprite.palette = D_801FD190;
        anim->sprite.image = (Ovl08Image *)func_001457B0(0x0216BBE2, 1, 1);
        slot->state = 3;
    }
        /* fall through */
    case 3: {
        float angle_scale = 57.295776f;
        angle_index = anim->start;
        completed = 0;
        for (index = 0; index < anim->count; index++) {
            ParticleAnimation *point_base =
                (ParticleAnimation *)((u32)anim + index * sizeof(Ovl08SpritePoint));
            ParticleAnimation *state_base =
                (ParticleAnimation *)((u32)anim + index * sizeof(ParticleState));
            if (state_base->particles[0].phase != 2) {
                float angle;
                s32 alpha = point_base->sprite.points[0].alpha;
                switch (state_base->particles[0].phase) {
                case 0:
                    alpha += 32;
                    if (alpha >= 255) {
                        alpha = 255;
                        state_base->particles[0].phase++;
                    }
                    point_base->sprite.points[0].alpha = alpha;
                    break;
                case 1:
                    alpha -= 32;
                    if (alpha <= 0) {
                        alpha = 0;
                        state_base->particles[0].phase++;
                    }
                    point_base->sprite.points[0].alpha = alpha;
                    break;
                }
                angle = D_801FD1B0[angle_index].angle * angle_scale;
                point_base->sprite.points[0].x = func_00020bf0(angle) * state_base->particles[0].radius;
                point_base->sprite.points[0].y = sinf(angle) * state_base->particles[0].radius + 16;
                state_base->particles[0].radius += 2;
            }
            if (++angle_index >= 12)
                angle_index = 0;
        }
        if (completed < 8) {
            if (anim->count < 8)
                anim->count++;
        } else {
            anim->start = 0;
            if (slot->owner->callback == &anim->sprite.base.callback)
                slot->owner->callback = 0;
            slot->state = 4;
        }
        break;
    }
    case 4:
        if (++anim->start >= 4) {
            func_00145290(anim->sprite.image);
            slot->state = 1;
        }
        break;
    }
}

void func_00149DB0(Rec149 *entry)
{
    ScaleEffectSlot *slot = (ScaleEffectSlot *)entry;
    ScaleEffect *anim = &slot->animation;
    s32 count;
    switch (slot->state) {
    case 2:
        func_00145DC8(anim->callback, (s32)func_0014BCE4);
        func_00145DD0(anim->callback, (s32)(slot->owner + 0x10));
        anim->palette = D_801FD190;
        anim->x = anim->scale_x = anim->scale_y = 0;
        anim->y = 13;
        anim->image = func_001457B0(0x0216BBE2, 0, 0);
        *(s32 **)(slot->owner + 0x2C) = anim->callback;
        anim->layer = slot->owner + 0x68;
        anim->layer[0x13] = anim->layer[0x14] = anim->layer[0x15] = 0;
        anim->timer = 0;
        slot->state = 3;
        /* fall through */
    case 3:
        count = 0;
        anim->scale_x += 0.1f;
        if (anim->scale_x > 1.5f) {
            anim->scale_x = 1.5f;
            count++;
        }
        anim->scale_y += 0.1f;
        if (anim->scale_y > 1.5f) {
            anim->scale_y = 1.5f;
            count++;
        }
        if (anim->layer[0x16] < 24)
            anim->layer[0x16] = 0;
        else
            anim->layer[0x16] -= 24;
        if (anim->layer[0x13] >= 232)
            anim->layer[0x13] = 255;
        else
            anim->layer[0x13] += 24;
        anim->layer[0x14] = anim->layer[0x15] = anim->layer[0x13];
        if ((anim->timer == 0) | (anim->timer == 6))
            func_0014A7D8(2, (s32)slot->owner);
        anim->timer++;
        if (count == 2) {
            anim->layer[0x16] = 0;
            anim->layer[0x13] = anim->layer[0x14] = anim->layer[0x15] = 255;
            anim->timer = 0;
            slot->state = 4;
        }
        break;
    case 4:
        if (++anim->timer >= 4) {
            *(u16 *)(slot->owner + 4) |= 0x10;
            anim->layer[0x16] = 255;
            anim->timer = 0;
            slot->state = 5;
        }
        break;
    case 5: {
        s32 finished;
        finished = 0;
        anim->scale_x -= 0.1f;
        if (anim->scale_x < 0) {
            anim->scale_x = 0;
            finished++;
        }
        anim->scale_y -= 0.1f;
        if (anim->scale_y < 0) {
            anim->scale_y = 0;
            finished++;
        }
        if (anim->layer[0x16] < 24)
            anim->layer[0x16] = 0;
        else
            anim->layer[0x16] -= 24;
        if (finished) {
            anim->timer = 0;
            anim->scale_x = anim->scale_y = 0;
            if (*(s32 **)(slot->owner + 0x2C) == anim->callback)
                *(s32 **)(slot->owner + 0x2C) = 0;
            slot->state = 6;
        }
        break;
    }
    case 6:
        if (++anim->timer >= 4) {
            *(u16 *)(slot->owner + 4) |= 4;
            func_00145290(anim->image);
            slot->state = 1;
        }
        break;
    }
}

void func_0014A0E4(Rec149 *entry)
{
    Ovl08MapEffect *effect = (Ovl08MapEffect *)entry;
    Ovl08EffectAnimation *anim = &effect->animation;
    u32 i;
    switch (effect->state) {
    case 2:
        for (i = 0; i < 3; i++) {
            func_001457B0(0x0218E9B4, 5, D_801FD1E0[i]);
        }
        anim->layer = &effect->owner->layer;
        func_00145DC8(anim->callback, (s32)func_0014C354);
        func_00145DD0(anim->callback, (s32)effect->owner + 0x10);
        anim->alpha = 255;
        anim->x = 0;
        anim->y = 13;
        effect->owner->callback = anim->callback;
        anim->timer = 0;
        {
            Ovl08EffectOwner *owner = effect->owner;
            anim->layer->alpha = 0;
            owner->alpha = 0;
        }
        effect->state = 3;
        /* fall through */
    case 3:
        if (anim->alpha < 10)
            anim->alpha = 0;
        else
            anim->alpha -= 10;
        {
            s32 frame = ++anim->timer;
            Ovl08FrameSequence sequence = D_801FD9D4;
            s32 lo = 0, hi = 4;
            while (lo < hi) {
                s32 mid = (lo + hi) / 2;
                if (frame < sequence.keys[mid + 1].threshold)
                    hi = mid;
                else
                    lo = mid + 1;
            }
            anim->image = func_00145818(0x0218E9B4, 5, sequence.keys[lo].image);
        }
        if (anim->timer == 9) {
            Ovl08EffectOwner *owner = effect->owner;
            anim->layer->alpha = 255;
            owner->alpha = 255;
        }
        if (!anim->alpha) {
            if (effect->owner->callback == anim->callback)
                effect->owner->callback = 0;
            anim->timer = 0;
            effect->state = 4;
        }
        break;
    case 4:
        if (++anim->timer >= 5) {
            for (i = 0; i < 3; i++) {
                func_00145290(func_00145818(0x0218E9B4, 5, D_801FD1E0[i]));
            }
            effect->owner->flags |= 0x20;
            effect->state = 1;
        }
        break;
    }
}

void func_0014A368(Rec149 *entry)
{
    Ovl08MapEffect *effect = (Ovl08MapEffect *)entry;
    Ovl08EffectAnimation *anim = &effect->animation;
    u32 i;
    switch (effect->state) {
    case 2:
        for (i = 0; i < 3; i++) {
            func_001457B0(0x0218E9B4, 5, D_801FD1E0[i]);
        }
        anim->layer = &effect->owner->layer;
        func_00145DC8(anim->callback, (s32)func_0014C354);
        func_00145DD0(anim->callback, (s32)effect->owner + 0x10);
        anim->alpha = 255;
        anim->x = 0;
        anim->y = 13;
        effect->owner->callback = anim->callback;
        anim->timer = 0;
        effect->owner->alpha = anim->layer->alpha;
        effect->state = 3;
        /* fall through */
    case 3:
        if (anim->alpha < 10)
            anim->alpha = 0;
        else
            anim->alpha -= 10;
        {
            s32 frame = ++anim->timer;
            Ovl08FrameSequence sequence = D_801FD9D4;
            s32 lo = 0, hi = 4;
            while (lo < hi) {
                s32 mid = (lo + hi) / 2;
                if (frame < sequence.keys[mid + 1].threshold)
                    hi = mid;
                else
                    lo = mid + 1;
            }
            anim->image = func_00145818(0x0218E9B4, 5, sequence.keys[lo].image);
        }
        if (anim->timer == 9) {
            Ovl08EffectOwner *owner = effect->owner;
            anim->layer->alpha = 0;
            owner->alpha = 0;
        }
        if (!anim->alpha) {
            if (effect->owner->callback == anim->callback)
                effect->owner->callback = 0;
            anim->timer = 0;
            effect->state = 4;
        }
        break;
    case 4:
        if (++anim->timer >= 5) {
            for (i = 0; i < 3; i++) {
                func_00145290(func_00145818(0x0218E9B4, 5, D_801FD1E0[i]));
            }
            effect->owner->flags |= 0x40;
            effect->state = 1;
        }
        break;
    }
}

void func_0014A5EC(Rec149 *e) {
    Fade149 *f = (Fade149 *)e->data;
    switch (e->state) {
        case 2:
            func_00145DC8(f->cb, (s32)func_0014DB78);
            func_00145DD0(f->cb, e->key + 0x10);
            (*(s32 * *)((u8 *)(e->key) + (0xB4))) = f->cb;
            f->dy = 0;
            f->alpha = 0;
            f->frame = 0;
            f->t = 0;
            e->state = 3;
            f->b0F = (u16)(f->kind - 6) < 2 ? 3 : 0;
        case 3: {
            s32 a = f->alpha;
            s16 q;
            if (f->t < 16) {
                a += 16;
                if (a >= 255) {
                    a = 255;
                }
            } else if (f->t >= 40) {
                a -= 16;
                if (a <= 0) {
                    a = 0;
                }
            }
            f->alpha = a;
            q = f->t / 3;
            f->frame = q % 4;
            if (f->t < 36) {
                f->dy = -f->t / 3;
            } else {
                f->dy = -12;
            }
            f->t++;
            if (f->t >= 56) {
                e->state = 4;
            }
            break;
        }
        case 4:
            (*(u32 *)((u8 *)((*(u32 * *)((u8 *)(e->key) + (0)))) + (0))) &= ~0x4000000;
            if ((*(s32 * *)((u8 *)(e->key) + (0xB4))) == f->cb) {
                (*(s32 * *)((u8 *)(e->key) + (0xB4))) = ((void *)0);
            }
            e->state = 1;
            break;
    }
}

Rec149 *func_0014A7D8(u8 kind, s32 key) {
    Rec149 *e;
    if (D_801FDA42 == 0xFF) {
        for (;;) {
        }
    }
    e = &((Rec149 *)D_801FDA44)[D_801FDA42];
    D_801FDA42 = e->next;
    e->kind = 0;
    e->state = 0;
    bzero(e->data, 0x84);
    e->state = 2;
    e->kind = kind;
    e->key = key;
    return e;
}

inline Rec149 *func_0014A880(s32 key, u8 kind) {
    s32 i;
    Rec149 *r = ((void *)0);
    Rec149 *e;
    for (i = 0; i < D_801FDA40; i++) {
        e = &((Rec149 *)D_801FDA44)[i];
        if (e->kind == kind && e->key == key) {
            r = e;
            break;
        }
    }
    return r;
}

void func_0014A8E0(s32 key, u8 kind, s32 state) {
    Rec149 *r = func_0014A880(key, kind);
    if (r == ((void *)0)) {
        for (;;) {
        }
    }
    r->state = state;
}

void func_0014A950(void) {
    s32 i;
    Rec149 *e;
    Rec149 *f;
    for (i = 0; i < D_801FDA40; i++) {
        e = (Rec149 *)(i * sizeof(Rec149) + (u32)D_801FDA44);
        if (e->kind != 0) {
            D_801FD1E4[e->kind](e);
            f = (Rec149 *)(i * sizeof(Rec149) + (u32)D_801FDA44);
            if (f->state == 1) {
                f->next = D_801FDA42;
                D_801FDA42 = f - (Rec149 *)D_801FDA44;
                f->kind = 0;
                f->state = 0;
            }
        }
    }
}

void func_0014AA40(void) {
    D_801FDA44 = func_000016C4(D_801FDA44);
}

void func_0014AA6C(void)
{
    s32 index;
    D_801FDA40 = 16;
    D_801FDA44 = resource_alloc(16 * sizeof(MapEffectSlot));
    for (index = 0; index < D_801FDA40 - 1; index++) {
        ((MapEffectSlot *)D_801FDA44)[index].kind = 0;
        ((MapEffectSlot *)D_801FDA44)[index].next = index + 1;
    }
    ((MapEffectSlot *)D_801FDA44)[index].kind = 0;
    ((MapEffectSlot *)D_801FDA44)[index].next = 0xFF;
    D_801FDA42 = 0;
}
