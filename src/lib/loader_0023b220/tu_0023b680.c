#include "game/cold_boot_task.h"
#include "common/bcopy.h"
#include "game/effect_math_e04.h"
#include "game/battle_roster_record.h"
#include "game/class_field_lookups.h"
#include "game/battle_callbacks.h"
#include "game/battle_scene.h"
#include "game/combat_selector.h"

typedef float f32;

typedef struct MotionTriplet {
    float values[3];
} MotionTriplet;

typedef struct {
    BattleRosterRecord *actor, *target;
    u8 first[2], second[2], unused[4];
} ActorPair;

typedef struct {
    u8 action, classId, pose, delay;
} PoseEntry;

extern float D_801EFCD8[3];
static const float D_801EFCDC[2] = { 0.5f, 1.0f };
static const float D_801EFCE4[3] = { 0.0f, 30.0f, 45.0f };
static const float D_801EFCF0[7] = { 0.0f, 1.0f / 6.0f, 1.0f / 3.0f, 0.5f, 2.0f / 3.0f, 5.0f / 6.0f, 1.0f };
static const float D_801EFD0C[7] = { 0.0f, 20.0f, 25.0f, 20.0f, 15.0f, 10.0f, 0.0f };
static const u8 pad_801EFD28[8] = { 0 };
extern const MotionTriplet D_801F0470;
extern const MotionTriplet D_801F047C;
extern u8 D_8018AA81[];
extern PoseEntry D_801EFCD0[];

u8 *D_801F0564;
u8 *D_801F0568;

extern int D_801F0400;

float func_00201670(int sourceArt, int ownerContext);
float func_0002d3b0(float slope);
double cos(double angle);
double sin(double angle);
void *resource_alloc(unsigned int bytes);
void memset_00023780(void *destination, int bytes);
unsigned char func_00201838(int, int);
unsigned char func_002018A0(int, int);
float func_0002d3e0(float, float);
float vec3_distance(const float *, const float *);
unsigned char D_8016DBD8(int, int);
f32 D_8021802C(f32 t, s32 n, void *a, void *b, void *c);
u16 D_801C8FB8(u8 *u);
int D_8016E230(int, int, int);
int D_8016E458(int);
int D_8016F5E0(int);
unsigned char D_8016E50C(unsigned char *, int, int, int, unsigned char, unsigned short, unsigned short, unsigned short, unsigned short);
s32 D_801BDFBC(u8 cls);
int func_00201798(int, int, int, int);
void func_0020BDCC(short, int);
int func_0020C120(void *);
int func_0022257C(void *, int, int *);
void func_0023B650(void *, short);
void func_0025FC94(int, u8 *, u8 *, u8 *);
void *resource_free(void *);

static s32 func_0023BE34(u8 *u);
static u8 func_0023BFE4(u8 *u);

int func_0023B680(int value) {
    int match = 0;

    if (((((unsigned int)(value - 0x20) < 2U) | (value == 0x22)) != 0) ||
        (((value == 0x23) | (value == 0x67)) != 0)) {
        match = 1;
    }
    return match;
}

void func_0023B6C4(TerminalMotionState *state, int x, int z)
{
    float dx;
    float dz;
    float speed;
    float angle;
    float incrementX;
    float incrementZ;
    int duration;
    int count;
    int i;

    state->destinationX = (float)x;
    state->destinationZ = (float)z;
    dx = (float)(int)((unsigned int)x - state->currentX);
    dz = (float)(int)((unsigned int)z - state->currentZ);
    speed = func_00201670(state->actor->primary_class_id.word, state->actor->secondary_class_id.word);
    incrementX = dx;
    if (dx != 0.0f) {
        angle = func_0002d3b0(dz / dx);
        /* Retain repeated retail calls and narrow the double conditional. */
        incrementX = (float)((cos((double)angle) * (double)speed > 0.0)
            ? cos((double)angle) * (double)speed
            : -(cos((double)angle) * (double)speed));
        incrementZ = (float)((sin((double)angle) * (double)speed > 0.0)
            ? sin((double)angle) * (double)speed
            : -(sin((double)angle) * (double)speed));
    } else {
        incrementZ = speed;
    }
    state->incrementX = incrementX;
    state->incrementZ = incrementZ;
    if (dx < 0.0f) {
        state->incrementX = -state->incrementX;
    }
    if (dz < 0.0f) {
        state->incrementZ = -state->incrementZ;
    }
    state->phaseX = 0.0f;
    state->phaseZ = 0.0f;
    state->startX = (float)state->currentX;
    state->startZ = (float)state->currentZ;

    if (class_get_movement_type(state->actor->primary_class_id.word & 0xFF,
                     state->actor->secondary_class_id.word & 0xFF) == 1) {
        duration = func_00222190(state->actor,
            state->currentX, state->currentZ, x, z);
        duration++;
        state->profile = resource_alloc(0x84);
        memset_00023780(state->profile, 0x84);
        if (battle_actor_secondary_class_is_71_or_72(state->actor)) {
            count = 3;
            bcopy(D_801EFCD8, state->profile->first, sizeof(D_801EFCD8));
            duration -= 15;
            bcopy(D_801EFCE4, state->profile->second, sizeof(D_801EFCE4));
        } else {
            count = 7;
            bcopy(D_801EFCF0, state->profile->first, sizeof(D_801EFCF0));
            bcopy(D_801EFD0C, state->profile->second, sizeof(D_801EFD0C));
        }
        for (i = 0; i < count; i++) {
            state->profile->first[i] *= (float)duration;
        }
        state->profile->index = 0;
        state->profile->count = count;
        state->profile->duration = duration;
        func_0026C9CC(state->profile->count, state->profile->first,
                     state->profile->second, state->profile->output);
    }
}

static inline float travel_steps(BattleRosterRecord *owner, BattleRosterRecord *target, int startX,
                                 int startZ)
{
    MotionTriplet origin, destination;
    int endX = target->world_x, endZ = target->world_z;
    unsigned char sourceRadius =
        func_00201838(owner->primary_class_id.word, owner->secondary_class_id.word);
    unsigned char targetRadius =
        func_002018A0(target->primary_class_id.word, target->secondary_class_id.word);
    int adjustment = (int)sourceRadius + (int)targetRadius;
    float distance;
    origin.values[0] = startX;
    origin.values[1] = 0.0f;
    origin.values[2] = startZ;
    destination.values[0] = endX;
    destination.values[1] = 0.0f;
    destination.values[2] = endZ;
    distance = vec3_distance(origin.values, destination.values);
    distance -= (float)adjustment;
    return distance / func_00201670(owner->primary_class_id.word, owner->secondary_class_id.word);
}

void func_0023BA34(TerminalMotionState *state, BattleRosterRecord *target)
{
    BattleRosterRecord *actor = state->actor;
    int x = state->currentX;
    int z = state->currentZ;
    float dx, dz, angle, speed, incrementX, incrementZ;

    int duration, steps;
    unsigned int i;

    state->destinationX = (float)(int)target->world_x;
    state->destinationZ = (float)(int)target->world_z;
    dx = (float)(int)(target->world_x - x);
    dz = (float)(int)(target->world_z - z);
    speed = 2.0f * func_00201670(actor->primary_class_id.word, actor->secondary_class_id.word);
    incrementX = dx;
    if (dx != 0.0f) {
        angle = func_0002d3e0(dz, dx);
        incrementX = cos(angle) * speed > 0.0 ? cos(angle) * speed : -(cos(angle) * speed);
        incrementZ = sin(angle) * speed > 0.0 ? sin(angle) * speed : -(sin(angle) * speed);
    } else {
        incrementZ = speed;
    }
    state->incrementX = incrementX;
    state->incrementZ = incrementZ;
    if (dx < 0.0f)
        state->incrementX = -state->incrementX;
    if (dz < 0.0f)
        state->incrementZ = -state->incrementZ;
    state->phaseX = 0.0f;
    state->phaseZ = 0.0f;
    state->startX = state->currentX;
    state->startZ = state->currentZ;
    steps = travel_steps(state->actor, target, state->currentX, state->currentZ);
    {
        MotionTriplet origin = D_801F0470;
        MotionTriplet destination = D_801F047C;
        duration = steps / 2;
        duration++;
        state->profile = resource_alloc(sizeof(*state->profile));
        memset_00023780(state->profile, sizeof(*state->profile));
        bcopy(&origin, state->profile->first, sizeof(origin));
        bcopy(&destination, state->profile->second, sizeof(destination));
    }
    for (i = 0; i < 3; i++)
        state->profile->first[i] *= (float)duration;
    state->profile->index = 0;
    state->profile->count = 3;
    state->profile->duration = duration;
    func_0026C9CC(state->profile->count, state->profile->first, state->profile->second,
                  state->profile->output);
}

static s32 func_0023BE34(u8 *u) {
    u32 i;
    for (i = 0; i < 3; i++) {
        u8 *a;
        u8 *b;
        if (!((u[0xA6] >> i) & 1)) {
            continue;
        }
        a = ((u8 **)u)[i];
        b = ((u8 **)u)[i + 3];
        if ((a != ((void *)0)) & (b != ((void *)0))) {
            if (D_8016DBD8(u[0x4B], u[0x4F]) != 1) {
                (*(f32 *)((u8 *)(a) + (0xA8))) += (*(f32 *)((u8 *)(a) + (0xB0)));
                (*(s16 *)((u8 *)(a) + (0x1C))) = (*(f32 *)((u8 *)(a) + (0xA0))) + (*(f32 *)((u8 *)(a) + (0xA8)));
                (*(s32 *)((u8 *)(a) + (4))) = (*(s16 *)((u8 *)(a) + (0x1C))) * 30;
                (*(s16 *)((u8 *)(b) + (0x1C))) = (*(s16 *)((u8 *)(a) + (0x1C)));
            } else {
                s32 *c;
                s32 n;
                if ((*(s32 *)((u8 *)(u) + (0x8C))) == 1) {
                    *(*(s32 * *)((u8 *)(a) + (0xBC))) = 0;
                    return 1;
                }
                (*(f32 *)((u8 *)(a) + (0xA8))) += (*(f32 *)((u8 *)(a) + (0xB0)));
                (*(s16 *)((u8 *)(a) + (0x1C))) = (*(f32 *)((u8 *)(a) + (0xA0))) + (*(f32 *)((u8 *)(a) + (0xA8)));
                (*(s32 *)((u8 *)(a) + (4))) = (*(s16 *)((u8 *)(a) + (0x1C))) * 30;
                n = (*(*(s32 * *)((u8 *)(a) + (0xBC))))++;
                c = (*(s32 * *)((u8 *)(a) + (0xBC)));
                (*(s16 *)((u8 *)(a) + (0x1E))) = D_8021802C(n, c[1], c + 3, c + 13, c + 23);
                (*(s32 *)((u8 *)(a) + (8))) = (*(s16 *)((u8 *)(a) + (0x1E))) * 30;
                (*(s16 *)((u8 *)(b) + (0x1C))) = (*(s16 *)((u8 *)(a) + (0x1C)));
            }
        }
    }
    return 0;
}

static u8 func_0023BFE4(u8 *u) {
    u8 el[4];
    u8 cls;
    u16 item;
    u8 r;
    s32 msg;
    el[0] = *(u16 *)(u + 0x36);
    el[1] = *(u16 *)(u + 0x38);
    el[2] = *(u16 *)(u + 0x3A);
    el[3] = *(u16 *)(u + 0x3C);
    item = D_801C8FB8(u);
    cls = D_8016E230(u[0x4B], (u8)*(s32 *)(u + 0x4C), *(s32 *)(u + 0x4C) == 0x31);
    r = D_8016E458(cls);
    if (item != 0) {
        u[0xA4] = D_8016F5E0(item);
    } else {
        u[0xA4] = 0;
    }
    if (r < 2) {
        if (r == 0) {
            msg = 0x5D;
        } else {
            msg = 0x5E;
        }
        u[0x78] = r;
        *(s32 *)(u + 0x7C) = cls;
    } else {
        u[0x78] = D_8016E50C(&cls, u[0x4B], u[0x4F], cls, u[0x33], el[0], el[1], el[2], el[3]);
        *(s32 *)(u + 0x7C) = cls;
        msg = D_801BDFBC(cls);
        u[0xA4] = D_8018AA81[*(s32 *)(u + 0x7C) * 16];
    }
    return msg;
}

#define FIELD(p, type, off) (*(type *)((u8 *)(p) + (off)))
#define WORD(p, off) FIELD(p, int, off)
#define BYTE(p, off) FIELD(p, u8, off)
#define LEVEL(p) FIELD(p, short, 0x34)
#define STEP(p) WORD(p, 0x94)
#define PROFILE(p) FIELD(p, void *, 0xBC)
#define POSE(p) ((Func001F0E64Record *)((u8 *)(p) + 0x44))
#define COUNTER(p) WORD(p, 0x8C)
#define WAIT(p) WORD(p, 0x88)

static inline void init_levels(BattleRosterRecord *actor)
{
    unsigned i;
    for (i = 0; i < 3; i++)
        if (actor->primary_children[i])
            STEP(actor->primary_children[i]) = 255 / WORD(actor, 0x84);
}

static inline void update_levels(BattleRosterRecord *actor, int increasing)
{
    unsigned i;
    for (i = 0; i < 3; i++) {
        void *child = actor->primary_children[i];
        void *other = actor->secondary_children[i];
        if (child && LEVEL(child) != (increasing ? 255 : 0)) {
            if (increasing)
                LEVEL(child) += STEP(child);
            else
                LEVEL(child) -= STEP(child);
            LEVEL(other) = LEVEL(child) / 4;
            if (increasing && LEVEL(child) > 255) {
                LEVEL(child) = 255;
                LEVEL(other) = 63;
            } else if (!increasing && LEVEL(child) < 0) {
                LEVEL(other) = 0;
                LEVEL(child) = 0;
            }
        }
    }
}

static inline void finish_levels(BattleRosterRecord *actor)
{
    unsigned i;
    for (i = 0; i < 3; i++) {
        void *child = actor->primary_children[i];
        if (child && LEVEL(child) != 255) {
            LEVEL(child) = 255;
            LEVEL(actor->secondary_children[i]) = 63;
        }
    }
}

static inline void set_poses(BattleRosterRecord *actor, unsigned int pose)
{
    unsigned i;
    for (i = 0; i < 3; i++)
        if (actor->primary_children[i])
            func_001F0E64(POSE(actor->primary_children[i]), pose);
}

static inline int selected_pose(BattleRosterRecord *actor)
{
    return (u8)func_00201798(actor->primary_class_id.word, actor->secondary_class_id.word,
                             actor->action_id, 0);
}

static inline void update_motion(BattleRosterRecord *actor)
{
    unsigned i;
    if (func_0023BE34((u8 *)actor)) {
        for (i = 0; i < 3; i++) {
            void *child = actor->primary_children[i];
            if (child && PROFILE(child)) {
                resource_free(PROFILE(child));
                PROFILE(actor->primary_children[i]) = 0;
            }
        }
    }
}

static inline void move_child(void *child, BattleRosterRecord *target)
{
    BattleRosterRecord *owner = FIELD(child, BattleRosterRecord *, 0x40);
    float origin[3], destination[3], distance, shortened, dx, dz;
    int x, z;
    u8 sourceRadius = func_00201838(owner->primary_class_id.word, owner->secondary_class_id.word);
    u8 targetRadius = func_002018A0(target->primary_class_id.word, target->secondary_class_id.word);
    int adjustment = (int)sourceRadius + (int)targetRadius;
    origin[0] = FIELD(child, short, 0x1C);
    origin[1] = 0;
    origin[2] = FIELD(child, short, 0x20);
    destination[0] = (int)target->world_x;
    destination[1] = 0;
    destination[2] = (int)target->world_z;
    distance = vec3_distance(origin, destination);
    x = FIELD(child, short, 0x1C);
    z = FIELD(child, short, 0x20);
    shortened = distance - (float)adjustment;
    dx = shortened * (float)(int)(target->world_x - x) / distance;
    dz = shortened * (float)(int)(target->world_z - z) / distance;
    func_0023B6C4(child, (int)((float)x + dx), (int)((float)z + dz));
}

int func_0023C114(int command, Task23 *task)
{
    ActorPair *pair = (ActorPair *)task->unk10;
    unsigned i;
    switch ((u16)command) {
    case 0x11:
        func_0023B5FC(task);
        break;
    case 0x10:
        memset_00023780(pair, sizeof(*pair));
        /* Keep the retail initialization stores in order with KMC GCC. */
        *(BattleRosterRecord *volatile *)&pair->actor = (BattleRosterRecord *)D_801F0564;
        pair->target = (BattleRosterRecord *)D_801F0568;
        pair->first[0] = 1;
        pair->first[1] = 255;
        pair->second[0] = 2;
        pair->second[1] = 255;
        *(volatile u16 *)&task->state = 0x100;
        break;
    case 0x100:
        WORD(pair->actor, 0x84) = 10;
        WORD(pair->target, 0x84) = 10;
        COUNTER(pair->target) = WORD(pair->target, 0x84);
        init_levels(pair->actor);
        init_levels(pair->target);
        func_0023B650(task, 0x102);
        break;
    case 0x102:
        update_levels(pair->actor, 1);
        update_levels(pair->target, 1);
        if (--WORD(pair->actor, 0x84) <= 0) {
            finish_levels(pair->actor);
            finish_levels(pair->target);
            BYTE(pair->target, 0xA5) = 1;
            task->state = 0x101;
        }
        break;
    case 0x101:
        if (D_801F0400 == 2) {
            set_poses(pair->target, 0);
            task->state = 0x103;
        }
        break;
    case 0x103: {
        BattleRosterRecord *actor = pair->actor, *target = pair->target;
        int action = func_0023BFE4((u8 *)actor);
        WORD(actor, 0x80) = action;
        WORD(target, 0x80) = action;
        BYTE(target, 0xA4) = BYTE(actor, 0xA4);
        if (actor->action_kind != 0) {
            task->state = 0x105;
            break;
        }
        if (func_0020C120(actor)) {
            task->state = 0x10A;
            break;
        }
        BYTE(actor, 0xA6) = 255;
        COUNTER(actor) =
            travel_steps(actor, pair->target, (int)actor->world_x, (int)actor->world_z);
        for (i = 0; i < 3; i++) {
            if (actor->primary_children[i]) {
                move_child(actor->primary_children[i], target);
                func_001F0E64(POSE(actor->primary_children[i]), 5);
            }
        }
        if (battle_actor_secondary_class_is_71_or_72(actor))
            COUNTER(actor) -= 13;
        BYTE(actor, 0xA5) = 1;
        task->state = 0x104;
    }
        /* fall through */
    case 0x104:
        update_motion(pair->actor);
        if (--COUNTER(pair->actor) <= 0) {
            if (battle_actor_secondary_class_is_71_or_72(pair->actor)) {
                task->hC = 5;
                task->nextState = 0x108;
                task->state = 0;
            } else
                task->state = 0x105;
        }
        break;
    case 0x108: {
        BattleRosterRecord *actor = pair->actor;
        func_0023BA34(actor->primary_children[0], pair->target);
        func_001F0E64(POSE(actor->primary_children[0]), 0x28);
        COUNTER(actor) = 8;
        task->state = 0x109;
        break;
    }
    case 0x109:
        update_motion(pair->actor);
        if (--COUNTER(pair->actor) <= 0)
            task->state = 0x106;
        break;
    case 0x105: {
        BattleRosterRecord *actor = pair->actor;
        int pose;
        if (actor->action_kind == 4 || actor->action_kind == 5) {
            int *delay = &WAIT(actor);
            unsigned entry;
            for (entry = 0; entry < 2; entry++)
                if (actor->action_id == D_801EFCD0[entry].action &&
                    actor->secondary_class_id.word == D_801EFCD0[entry].classId)
                    break;
            if (entry < 2) {
                *delay = D_801EFCD0[entry].delay;
                pose = D_801EFCD0[entry].pose;
            } else {
                *delay = 0;
                pose = 0;
            }
        } else {
            pose = selected_pose(actor);
            func_0022257C(POSE(actor->primary_children[0]), pose, &WAIT(actor));
        }
        if (pose)
            set_poses(actor, pose);
        BYTE(actor, 0xA5) = 1;
        task->hC = WAIT(actor);
        task->nextState = 0x106;
        task->state = 0;
        break;
    }
    case 0x106:
        WAIT(pair->actor) = 0;
        func_0025FC94((s16)WORD(pair->actor, 0x80), pair->first, pair->second, 0);
        if (WORD(pair->actor, 0x80) == 0x5D)
            func_0020BDCC(pair->second[0], 1);
        if (WORD(pair->actor, 0x80) == 0x5E)
            task->state = 0x107;
        else
            task->state = 0x10D;
        break;
    case 0x107:
        WORD(pair->actor, 0x80) = 0x5D;
        task->fn(0x106, task);
        break;
    case 0x10A: {
        BattleRosterRecord *actor = pair->actor;
        int pose;
        BYTE(actor, 0xA6) = 2;
        pose = selected_pose(actor);
        func_001F0E64(POSE(actor->primary_children[0]), pose);
        func_001F0E64(POSE(actor->primary_children[1]), 7);
        func_0022257C(POSE(actor->primary_children[0]), pose, &WAIT(actor));
        BYTE(actor, 0xA5) = 1;
        task->hC = WAIT(actor);
        task->nextState = 0x10B;
        task->state = 0;
        break;
    }
    case 0x10B: {
        BattleRosterRecord *actor = pair->actor;
        void *child = actor->primary_children[1];
        COUNTER(actor) =
            travel_steps(actor, pair->target, FIELD(child, short, 0x1C), FIELD(child, short, 0x20));
        move_child(actor->primary_children[1], pair->target);
        func_001F0E64(POSE(actor->primary_children[1]), 5);
        task->state = 0x10C;
        break;
    }
    case 0x10C:
        func_0023BE34((u8 *)pair->actor);
        if (--COUNTER(pair->actor) <= 0) {
            int pose = selected_pose(pair->actor);
            func_001F0E64(POSE(pair->actor->primary_children[1]), pose);
            task->state = 0x106;
        }
        break;
    case 0x10D:
        if (WAIT(pair->target) && --WAIT(pair->target) == 0) {
            int id = WORD(pair->target, 0x80);
            int special = 0;
            if (id == 0x20 || id == 0x21 || id == 0x22 || id == 0x23 || id == 0x67)
                special = 1;
            if (!special)
                set_poses(pair->target, 0x12);
            else {
                for (i = 0; i < 3; i++)
                    if (pair->target->primary_children[i])
                        FIELD(pair->target->primary_children[i], BattleChildCallback, 0) = func_001F7148;
            }
        }
        if (BYTE(pair->actor, 0xD0))
            task->state = 0x10F;
        if (WAIT(pair->target) && WAIT(pair->target) == BYTE(pair->target, 0xA7)) {
            g_battle_scene_context->result_code = 1;
            BYTE(pair->actor, 0xA5) = 0;
            BYTE(pair->target, 0xA5) = 0;
            BYTE(pair->target, 0xA7) = 0;
            func_0023B650(task, 0x10E);
        }
        break;
    case 0x10E:
        g_battle_scene_context->result_code = 0;
        BYTE(pair->actor, 0xA5) = 1;
        BYTE(pair->target, 0xA5) = 1;
        WAIT(pair->target) = 0;
        task->state = 0x10D;
        break;
    case 0x10F:
        BYTE(pair->actor, 0xA5) = 0;
        BYTE(pair->target, 0xA5) = 0;
        func_0023B650(task, 0x110);
        break;
    case 0x110:
        update_levels(pair->actor, 0);
        update_levels(pair->target, 0);
        if (--COUNTER(pair->target) <= 0)
            func_0023B650(task, 0x11);
        break;
    case 0x12:
        return task->hE;
    case 0x111:
        task->state = 0x11;
        break;
    }
    return 0;
}

#undef FIELD
#undef WORD
#undef BYTE
#undef LEVEL
#undef STEP
#undef PROFILE
#undef POSE
#undef COUNTER
#undef WAIT

struct Task23 *func_0023D050(u8 *p) {
    D_801F0564 = p;
    D_801F0568 = p + 0xF8;
    return func_0023B588(func_0023C114);
}
