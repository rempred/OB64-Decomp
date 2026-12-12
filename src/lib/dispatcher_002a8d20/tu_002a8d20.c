#include "game/cutscene_scene.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/camera_f63_view.h"
#include "game/resource_dispatcher.h"
#include "game/resource_dispatcher_types.h"
#include "game/combat_draw_commands.h"
#include "game/class_field_lookups.h"

typedef float f32;

enum {
    SCENE_SLOT_COUNT = 28,
    UNASSIGNED_ROW = 0xFF,
    SECONDARY_ANIMATION_BASE = 50
};

/* Partial views of the scene slots and deployed rows used by 2AAC60. */
struct SceneActor;

typedef int (*DrawActor)(struct SceneActor *, u8, u8);

typedef struct Actor {
    u8 pad_000[0xE0];
    DrawActor descriptor;
    s32 slot;
    s32 classId;
    s32 variant;
    s32 sequence;
    s32 sequenceTimer;
    s32 sequenceFlags;
    u8 pad_0FC[0x2C];
    s32 field_128;
    s32 field_12C;
    f32 field_130;
    s16 state;
    u8 pad_136[2];
    s16 animation;
    s16 field_13A;
    u8 field_13C;
    u8 active;
    u8 pad_13E[7];
    u8 field_145;
    u8 field_146;
    u8 unitIndex;
    u8 field_148;
    u8 sourceIndex;
} Actor;

/* Local view of the pose fields queried through the scene's actor slots. */
typedef struct PoseActor {
    u8 pad_000[0xE8];
    s32 sourceArt;
    s32 ownerContext;
    u32 recordIndex;
    s32 countdown;
    u8 pad_0F8[0x3C];
    s16 pose;
    u8 pad_136[4];
    s16 field_13A;
    u8 pad_13C[0xA];
    u8 field_146;
} PoseActor;

typedef struct {
    unsigned char pad000[0x11C];
    float x, y, z;
} DispatchPosition;

extern s16 D_8022A994;
extern u8 D_8018FC19;
extern DispatchMatrix *D_801969B0;
extern CamF63 D_8022A720;
extern const double D_8023EBE0;
extern const double D_8023EBE8;
extern f32 D_801CE8CC;
extern f32 D_801CE8D0;
extern f32 D_801CE8D4;
extern f32 D_801CE8D8;
extern f32 D_801CE8DC;
extern f32 D_801CE8E0;
extern f32 D_801CE8E8;
extern f32 D_8022A734;
extern f32 D_8022A738;
extern f32 D_8022A73C;
extern f32 D_8022A740;
extern f32 D_8022A744;
extern f32 D_8022A748;
extern s32 D_801CE8FC;
extern const double D_8023EBF0;
extern const double D_8023EBF8;
extern const double D_8023EC00;
extern const double D_8023EC08;

void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void D_801C22D0(s32 a);
void D_801C45E0(void);
void D_8020B098(void);
void D_801CBD48(void);
void D_801BD1F4(void);
void D_801707F4(void);
void D_80227FD8(s16 a, s32 b);
void D_8022D120(void);
void D_80227010(void);
s32 D_801C8C90(u8 *actor_bytes);
void func_000228d0(void *, unsigned short *, float, float, float, float, float);
void func_000210c0(void *, float, float, float, float, float, float, float, float, float);
void guScale(void *, float, float, float);
void guTranslate(void *, float, float, float);
void func_00028740(void *, void *, void *);
int func_0029EAFC(struct SceneActor *, u8, u8);
s32 battle_actor_secondary_class_is_10_25_or_123(void *unit);
void *func_0002CD70(void *destination, s32 value, u32 count);
void func_00023780(void *destination, s32 count);
s32 equipment_find_weapon(s32 item0, s32 item1, s32 item2, s32 item3);
void func_00207658(s32 *, s32 *, s32 *, s32 *, s32 *, u32 count);
void func_8022E9E8(Actor *actor);
u8 D_801C1AA4(s32 a, s32 b, u8 c, s16 d, s16 e, s32 f, u8 *g, u8 *h, u8 *i);
u32 func_00204F34(s32 sourceArt, s32 ownerContext,
                         s32 field146, s32 field13A, u32 pose, u32 index,
                         u8 *out0, u8 *out1, u8 *out2);
float func_0002d3b0(float slope);

void cutscene_camera_init_transform(void);

void func_002A8D20(void)
{
    g_cutscene_scene_manager = func_00001330(0x1CB8);
    bzero(g_cutscene_scene_manager, 0x1CB8);
    D_801C22D0(2);
    D_801C45E0();
    D_8020B098();
    D_801CBD48();
    D_801BD1F4();
    D_801707F4();
    D_80227FD8(D_8022A994, 0);
    if (D_8018FC19 == 2) {
        cutscene_camera_init_transform();
    }
    D_8022D120();
    D_80227010();
}

s32 func_002A8DBC(u8 *body)
{
    BattleRosterRecord *actor;
    s32 result;
    if (body == 0 || ((Actor *)body)->unitIndex == 0xFF) {
        return 0;
    }
    actor = &g_battle_scene_context->roster[((Actor *)body)->unitIndex];
    if (actor->primary_class_id.word == 0) {
        return 0;
    }
    result = D_801C8C90((u8 *)actor);
    if (result == 1) {
        if (((Actor *)body)->sourceIndex == result) {
            return 2;
        }
        return 1;
    }
    return 0;
}

s32 func_002A8E44(u8 *body, u8 *other_body)
{
    BattleRosterRecord *actor;
    s32 result;
    if (body == 0) {
        return 0;
    }
    if (((Actor *)body)->unitIndex == 0xFF) {
        return 0;
    }
    if (((Actor *)body)->unitIndex != ((Actor *)other_body)->unitIndex) {
        return 0;
    }
    actor = &g_battle_scene_context->roster[((Actor *)body)->unitIndex];
    if (actor->primary_class_id.word == 0) {
        return 0;
    }
    result = D_801C8C90((u8 *)actor);
    if (result == 1) {
        if (((Actor *)body)->sourceIndex != result) {
            return 1;
        }
        result = 2;
        return result;
    }
    return 0;
}

inline void func_002A8EDC(u8 a, u8 b)
{
    CutsceneSceneManager *ctx = g_cutscene_scene_manager;
    Actor *pa = ctx->actors[a];
    Actor *pb = ctx->actors[b];
    ctx->actors[a] = pb;
    ctx->actors[b] = pa;
    if (pa != 0) {
        pa->slot = b;
    }
    if (pb != 0) {
        pb->slot = a;
    }
}

void cutscene_camera_emit_view(void)
{
    DispatchMatrix scale, translation;
    unsigned short normalize;
    DispatchTransform *transform = (DispatchTransform *)g_cutscene_scene_manager->transform;

    func_000228d0(D_801969B0, &normalize, D_8022A720.fov, 1.33333f, 1.0f, 4000.0f, 1.0f);
    func_000210c0(D_801969B0 + 1, D_8022A720.eye[0], D_8022A720.eye[1], D_8022A720.eye[2],
                  D_8022A720.at[0], D_8022A720.at[1], D_8022A720.at[2], 0.0f, 1.0f, 0.0f);
    guScale(&scale, transform->scale_x, transform->scale_y, 1.0f);
    guTranslate(&translation, transform->offset_x / D_8023EBE0, transform->offset_y / D_8023EBE8, 0.0f);
    func_00028740(&scale, &translation, &translation);
    func_00028740(D_801969B0, &translation, D_801969B0);
    COMBAT_DRAW_PAIR(0xDB0E0000, normalize);
    COMBAT_DRAW_PAIR(0xDA380007, (unsigned int)D_801969B0++);
    COMBAT_DRAW_PAIR(0xDA380005, (unsigned int)D_801969B0++);
}

void cutscene_camera_init_transform(void)
{
    f32 *t;
    D_8022A720.fov = D_801CE8E8;
    D_8022A734 = D_801CE8CC;
    D_8022A738 = D_801CE8D0;
    D_8022A73C = D_801CE8D4;
    D_8022A740 = D_801CE8D8;
    D_8022A744 = D_801CE8DC;
    D_8022A748 = D_801CE8E0;
    t = func_00001330(0x4C);
    g_cutscene_scene_manager->transform = t;
    t[0] = t[9] = 1.0f;
    t[1] = t[10] = 1.0f;
    t[2] = t[11] = 1.0f;
    t[6] = t[15] = 0.0f;
    t[7] = t[16] = 0.0f;
    t[8] = t[17] = 0.0f;
    t[3] = t[12] = 0.0f;
    t[4] = t[13] = 0.0f;
    t[5] = t[14] = -50.0f;
    *(s16 *)&t[18] = 0;
}

void func_002A91E4(float targetX, float targetY, float targetZ, float targetW, int steps)
{
    unsigned char *state = *(unsigned char **)(*(unsigned char **)0x8022A974 + 0x19F0);
    float divisor = (float)steps;

    *(signed short *)(state + 0x48) = (signed short)steps;
    *(float *)(state + 0xC) = (targetX - *(float *)(state + 0x30)) / divisor;
    *(float *)(state + 0x10) = (targetY - *(float *)(state + 0x34)) / divisor;
    *(float *)(state + 0) = (targetZ - *(float *)(state + 0x24)) / divisor;
    *(float *)(state + 4) = (targetW - *(float *)(state + 0x28)) / divisor;
}

void cutscene_camera_update_transform(void)
{
    DispatchTransform *transform = g_cutscene_scene_manager->transform;

    if (transform && transform->duration != 0) {
        transform->duration--;
        transform->offset_x += transform->offset_step_x;
        transform->offset_y += transform->offset_step_y;
        transform->scale_x += transform->scale_step_x;
        transform->scale_y += transform->scale_step_y;
    }
}

s32 cutscene_camera_get_transform_remaining(void)
{
    DispatchTransform *transform = g_cutscene_scene_manager->transform;

    s16 duration = transform->duration;
    s32 remaining = 0;

    if (duration != 0) {
        remaining = duration;
    }
    return remaining;
}

u8 func_002A92E8(void)
{
    u8 id;
    u8 j;
    Actor *other;
    for (id = 0; id < 28; id++) {
        for (j = 0; j < 28; j++) {
            other = g_cutscene_scene_manager->actors[j];
            if (other != 0 && other->unitIndex == id) {
                break;
            }
        }
        if (j >= 28) {
            return id;
        }
    }
    return 0xFF;
}

static __inline__ u8 classify_body(Actor *actor, Actor *parent, s32 checkParent)
{
    BattleRosterRecord *unit;
    s32 kind;
    u8 unitIndex;

    if (actor != 0 && (unitIndex = actor->unitIndex) != UNASSIGNED_ROW) {
        /* Keep this guard separate to preserve KMC's sentinel register allocation. */
        if (checkParent && unitIndex != parent->unitIndex) {
            return 0;
        }
        unit = &g_battle_scene_context->roster[unitIndex];
        if (unit->primary_class_id.word != 0) {
            kind = battle_actor_secondary_class_is_10_25_or_123(unit);
            if (kind == 1) {
                if (actor->sourceIndex == kind) {
                    return 2;
                }
                return 1;
            }
            return 0;
        }
        return 0;
    }
    return 0;
}

static __inline__ u8 find_unused_index(void)
{
    u8 row, scan;
    Actor *other;

    for (row = 0; row < SCENE_SLOT_COUNT; row++) {
        for (scan = 0; scan < SCENE_SLOT_COUNT; scan++) {
            other = (Actor *)g_cutscene_scene_manager->actors[scan];
            if (other != 0 && other->unitIndex == row) {
                break;
            }
        }
        if (scan >= SCENE_SLOT_COUNT) {
            return row;
        }
    }
    return UNASSIGNED_ROW;
}

s32 func_002A9364(s32 slot, s32 requestedClass, s32 requestedVariant,
                  s32 requestedAnimation, s32 requested13A, s32 requested146,
                  u8 keep145, u8 keepUnit)
{
    s32 classId;
    s32 variant;
    s32 field13A;
    s32 field146;
    s32 equipment;
    Actor *actor;
    BattleRosterRecord *unit;
    s32 animation;
    u8 kind;
    s16 i;
    Actor *other;

    field13A = requested13A;
    animation = requestedAnimation;
    classId = requestedClass;
    equipment = 0;
    variant = requestedVariant;
    field146 = requested146;

    if (slot == -1) {
        goto done;
    }
    actor = (Actor *)g_cutscene_scene_manager->actors[slot];
    if (actor == 0) {
        return slot;
    }
    if (requestedClass == -1) {
        classId = actor->classId;
    }
    if (requestedAnimation == -1) {
        animation = actor->animation;
    }
    if (requested13A == -1) {
        field13A = actor->field_13A;
    }
    if (requestedVariant == -1) {
        variant = actor->variant;
    }

    kind = classify_body(actor, 0, 0);
    if (kind == 2) {
        if (animation >= SECONDARY_ANIMATION_BASE) {
            return slot;
        }
        animation += SECONDARY_ANIMATION_BASE;
    }

    actor->slot = (u8)slot;
    if (classId != -1) {
        actor->classId = classId;
    }
    if (animation != -1) {
        actor->animation = animation;
    }
    if (variant != -1) {
        actor->variant = variant;
    }
    actor->active = 1;
    actor->state = animation;
    actor->sequence = -1;
    actor->sequenceTimer = 0;
    actor->sequenceFlags = 0;
    actor->field_12C = 0;
    actor->descriptor = func_0029EAFC;
    /* Retail repeats the field reset around descriptor initialization. */
    actor->field_12C = 0;
    actor->field_128 = 0;
    actor->field_13A = field13A;
    actor->field_130 = 1.0f;
    actor->field_13C = D_801CE8FC;
    if (keep145 == 0) {
        actor->field_145 = 1;
    }
    func_0002CD70(actor, 0xFF, 0x10);
    func_00023780((u8 *)actor + 0x10, 0x10);
    if (field146 != -1) {
        actor->field_146 = field146;
    }
    field146 = actor->field_146;

    if (keepUnit == 0 && actor->unitIndex == UNASSIGNED_ROW) {
        actor->unitIndex = find_unused_index();
        actor->field_148 = 1;
        unit = &g_battle_scene_context->roster[actor->unitIndex];
        unit->equipment_slot_0 = class_get_default_equipment_slot_0((u8)classId, (u8)variant);
        unit->equipment_slot_1 = class_get_default_equipment_slot_1((u8)classId, (u8)variant);
        unit->equipment_slot_2 = class_get_default_equipment_slot_2((u8)classId, (u8)variant);
        unit->equipment_slot_3 = class_get_default_equipment_slot_3((u8)classId, (u8)variant);
    } else {
        unit = &g_battle_scene_context->roster[actor->unitIndex];
    }
    equipment = (u16)equipment_find_weapon(unit->equipment_slot_0, unit->equipment_slot_1,
                                   unit->equipment_slot_2, unit->equipment_slot_3);
    func_00207658(&classId, &variant, &field13A, &field146, &equipment, 1);
    func_8022E9E8(actor);

    kind = classify_body(actor, 0, 0);
    if (kind == 1) {
        i = 0;
        do {
            other = (Actor *)g_cutscene_scene_manager->actors[i];
            kind = classify_body(other, actor, 1);
            if (kind == 2) {
                /* Each linked slot resolves its own inherited inputs. */
                func_002A9364(i, requestedClass, requestedVariant, requestedAnimation,
                              requested13A, requested146, keep145, keepUnit);
            }
            i++;
        } while (i < SCENE_SLOT_COUNT);
    }
done:
    return slot;
}

u8 func_002A985C(s32 i)
{
    u8 b[3];
    PoseActor *actor = g_cutscene_scene_manager->actors[i];

    return D_801C1AA4(actor->sourceArt, actor->ownerContext, actor->field_146,
                      actor->field_13A, actor->pose, (s32)actor->recordIndex,
                      &b[0], &b[1], &b[2]);
}

s32 func_002A98C4(s32 slot)
{
    PoseActor *actor;
    s32 token;

    actor = (PoseActor *)g_cutscene_scene_manager->actors[slot];
    /* The decoder returns a word. This query uses the low byte of each token. */
    token = (u8)func_00204F34(actor->sourceArt, actor->ownerContext,
                              actor->field_146, actor->field_13A,
                              actor->pose, actor->recordIndex, 0, 0, 0);
    if (token == 0) {
        return 0;
    }
    if (token == 1 &&
        (u8)func_00204F34(actor->sourceArt, actor->ownerContext,
                          actor->field_146, actor->field_13A,
                          actor->pose, actor->recordIndex + 1, 0, 0, 0) == 4 &&
        (u8)func_00204F34(actor->sourceArt, actor->ownerContext,
                          actor->field_146, actor->field_13A,
                          actor->pose, actor->recordIndex + 2, 0, 0, 0) == 0 &&
        actor->countdown < 2) {
        return 0;
    }
    return 1;
}

float func_002A99D0(DispatchPosition *position, float x, float z)
{
    float angle;
    if (position->z < z) {
        angle = func_0002d3b0((position->x - x) / (position->z - z)) * D_8023EBF0 / D_8023EBF8;
    } else if (position->z > z) {
        angle = func_0002d3b0((position->x - x) / (position->z - z)) * D_8023EC00 / D_8023EC08 + D_8023EC00;
    } else {
        angle = position->x < x ? 90.0f : -90.0f;
    }
    if (angle < 0.0f) {
        angle += 360.0f;
    }
    return angle;
}
