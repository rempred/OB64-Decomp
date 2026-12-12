#include "game/actor_queries.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/boot_display_frame_buffers.h"
#include "game/boot_memory_copy.h"
#include "game/camera_f63_view.h"
#include "game/class_comparison.h"
#include "game/combat_draw.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_panels.h"
#include "game/cutscene_scene.h"
#include "game/loader_scene.h"
#include "game/resource_dispatcher.h"
#include "game/resource_dispatcher_types.h"

typedef struct {
    u8 pad00[0x20];
    int fixed[3][16];
    u8 padE0[4];
    int slot;
    u8 padE8[0x1C];
    float scale[3], rotation[3], x, y, z, alternate_y, angle, height_scale;
    u8 pad134[0x11];
    u8 flags;
} ProjectedActor;

typedef float Matrix[4][4];

typedef float f32;

typedef struct {
    f32 fovy;
    f32 unk04[4];
    f32 eye[3];
    f32 at[3];
} BattleCam2A8;

typedef struct { int x, y, z, depth; short kind, index; } DrawEntry;

typedef struct DrawObject { void (*draw)(struct DrawObject *); } DrawObject;

/* Local partial views: offsets come from this owner's accesses, not a complete
 * description of the scene or deployed-unit records. */
typedef struct BodySource {
    u8 pad_00[0x28];
    s16 x, y, z;
} BodySource;

typedef struct BodyActor BodyActor;

typedef struct BodyUnit {
    BodySource *sources[3];
    u8 pad0C[0x3C];
    s32 sourceArt;
    s32 ownerContext;
    u8 pad50[0xA8];
} BodyUnit;

/* Bit-preserving compiler view, not a floating-point interpretation of a slot. */
typedef union SlotWord {
    s32 value;
    f32 floatView;
} SlotWord;

struct SceneActor;

typedef int (*DrawActor)(struct SceneActor *, u8, u8);

typedef struct SceneBody {
    u8 pad_000[0xE0];
    DrawActor descriptor;
    SlotWord slot;
    s32 source;
    s32 variant;
    s32 sequence;
    s32 sequenceTimer;
    s32 sequenceFlags;
    u8 pad_0FC[0x08];
    f32 scale[3];
    s32 rotate[3];
    f32 x, y, z;
    s32 field_128;
    s32 field_12C;
    f32 field_130;
    s16 state;
    u8 pad_136[0x02];
    s16 animation;
    s16 field_13A;
    u8 field_13C;
    u8 active;
    u8 pad_13E[0x03];
    u8 facing;
    u8 field_142[3];
    u8 field_145;
    u8 field_146;
    u8 field_147;
    u8 pad_148;
    u8 field_149;
    u8 pad_14A[0x06];
} SceneBody;

typedef struct { u8 *img; } ImgRef1F8;

typedef struct StoryOverride {
    u8 profile;
    u8 artKey;
} StoryOverride;

typedef BattleRosterRecord RosterRow;

typedef struct BodyFilterRow {
    u8 pad00[0xF6];
    u8 member_index;
} BodyFilterRow;

extern float D_801D0768;
extern float D_801D0814;
extern float D_801D0718;
extern float D_801D06F0;
extern float D_801D0764;
extern float D_801D0740;
extern const double D_8023EC10;
extern const double D_8023EC18;
extern const double D_8023EC20;
extern const double D_8023EC28;
extern float D_801CE8EC;
extern float D_801CE8F0;
extern float D_801CE8F4;
extern const double D_8023EC30;
extern const double D_8023EC38;
extern const double D_8023EC40;
extern const double D_8023EC48;
extern BattleCam2A8 D_8022A720;
extern f32 D_801D06FC;
extern DispatchMatrix *D_801969B0;
extern u8 D_8022AB18[];
extern u8 D_8022AA90[];
extern ImgRef1F8 D_801D0770;
extern s8 D_801CFC70;
extern s16 D_801D071C;
extern s16 D_801D0820;
extern s32 D_801CEAB0;
extern s8 D_8022AC80;
extern u8 D_8022A980;
extern const double D_8023EC50;
extern s32 D_801CE8FC;
extern s16 D_8022A994;    /* current scenario id */
extern u8 D_8022A981;
extern u8 D_80196AED;
extern u16 D_80197B60;
extern u8 D_8022A7F0;
extern u16 D_80193BD8[];
extern u8 D_80193BF3[];
extern u16 gCardMatrixCount;
extern u16 D_800E79E0;
extern CombatDrawVertex *D_80197178;
extern u8 D_800A81F0;
extern u8 D_8022A996;
extern u8 D_801CEAA8;
extern u8 D_801CEAA9;
extern u8 D_801CEAAA;
extern u8 D_801CEAAB;
extern u16 D_80220E70[15];
extern ImgRef1F8 D_801D07A0;
extern u8 D_80193BD4[];
extern u8 D_80195574[];
extern StoryOverride table_002868F0[];
extern u16 D_8019532C[];
extern u8 D_80195480[];
extern u8 D_801971F2[][25];
extern u16 g_player_soldier_hp_table[];
extern u8 D_80191010[];
extern u16 D_80195578[];
extern u8 D_80195593[];

float func_0002d3b0(float);
float func_001FF7EC(s16, s16);
void guScaleF(Matrix, float, float, float), guTranslateF(Matrix, float, float, float);
void func_00022e90(Matrix, float, float, float);
void guMtxCatF(Matrix, Matrix, Matrix), guMtxF2L(Matrix, void *);
float func_0002d3e0(float, float);
float __builtin_sqrtf(float);
s32 D_801C8C90(u8 *u);
void func_00028F60(f32 mf[4][4], f32 x, f32 y, f32 z);
void guScale(void *, float, float, float);
void func_002ADF9C(u8 *actor);
void guTranslate(void *, float, float, float);
void func_00028740(void *, void *, void *);
void func_8007337C(void), func_0025FCB4(void), func_001FFE80(void);
short func_0029D634(void);
void func_0029B87C(u8 *);
void *func_00001330(unsigned int size);
void *resource_alloc(u32 bytes);
void *resource_free(void *pointer);
void *resource_load_decompressed(u32 key);
void *func_0002CD70(void *destination, s32 value, u32 count);
s32 battle_actor_secondary_class_is_10_25_or_123(void *unit);
f32 battle_art_get_movement_speed_0(s32 classId, s32 variant);
void cutscene_start_actor_motion(s32 slot, f32 startX, f32 startY, f32 targetX,
                         f32 targetY, s32 duration, s32 scaledDuration);
s32 func_002A9364(s32 slot, s32 classId, s32 variant, s32 animation,
                        s32 firstLeaderValue, s32 secondLeaderValue, u8 keep145, u8 keepUnit);
f32 battle_art_get_movement_speed_1(s32 sourceArt, s32 ownerContext);
void D_80227B80(void);
s32 D_801C8B68(u8 *u);
s32 D_801C8C58(u8 *u);
int func_0029EAFC(struct SceneActor *, u8, u8);
void func_00023780(void *destination, s32 size);
s32 func_0029E70C(void *scene_body);
void func_801BE71C(void);
void *func_80070F30(u32 size);
void func_80093380(void *pointer, s32 size);
void func_801C1D90(void);
void func_801C1A94(void);
void func_801C2310(void);
void func_801BC5FC(void);
void func_801BC640(void);
void func_801B7E9C(void);
void func_801C5CE0(void);
void func_801AECA4(u8 selector);
void func_8020B29C(void);
void *func_000016C4(void *p);
int func_001F8DC4(void), func_001F8DD0(void);
void func_001FC3BC(u8 *), func_001FEA1C(ImgRef1F8 *), func_001FED0C(ImgRef1F8 *);
void func_001F8BDC(u8);
void func_0029A930(s16, u8), func_0029B660(void), func_002A2AD0(void);
u8 class_get_leadership(s32, s32);
void battle_scene_append_primary_node(void *record);
void battle_scene_append_secondary_node(void *record);
void *battle_roster_lookup_actor(unsigned int index);
u16 battle_actor_find_weapon(void *);
s32 func_002015C8(s32, s32, s32, s32);
void func_00207658(s32 *, s32 *, s32 *, s32 *, s32 *, u32);
void battle_actor_advance_child_poses(void *);
void func_00207C08(s32 handle);
void func_001F0F90(void *primary_child);
void battle_scene_remove_secondary_node(void *primary_child);
s32 func_002A98C4(s32 slot);
s32 cutscene_actor_get_motion_remaining(s32 slot);

static void func_002AB558(void);
u8 func_002AD574(void *actor);

static inline float angle_to(ProjectedActor *actor, float x, float z, double degrees, double pi)
{
    float angle;
    if (actor->z < z) {
        angle = func_0002d3b0((actor->x - x) / (actor->z - z)) * degrees / pi;
    } else if (actor->z > z) {
        angle = func_0002d3b0((actor->x - x) / (actor->z - z)) * degrees / pi + degrees;
    } else {
        angle = actor->x < x ? 90.0f : -90.0f;
    }
    if (angle < 0.0f) angle += 360.0f;
    return angle;
}

static inline float height_scale(float height)
{
    float result;
    if (height < 0.0f) result = 1.0f;
    else if (height > 100.0f) result = 0.5f;
    else result = (100.0f - height) * D_8023EC20 + D_8023EC28;
    return result;
}

void cutscene_actor_build_matrices(Matrix rotation, Matrix scale, u8 *record)
{
    ProjectedActor *actor = (ProjectedActor *)record;
    Matrix out, local, temp, base;
    short *offset = (short *)(&g_cutscene_scene_manager->actors[28])[actor->slot];
    short depth_offset = 0;
    float y, angle, height, unit_scale;
    short index;
    if (offset != 0) {
        depth_offset = *offset;
    }
    guScaleF(out, actor->scale[0], actor->scale[1], actor->scale[2]);
    if (actor->flags & 1) {
        y = func_001FF7EC((short)(int)actor->x, (short)(int)actor->z);
    } else if (actor->flags & 4) {
        y = actor->alternate_y + actor->y;
    } else if (actor->flags & 2) {
        y = actor->alternate_y;
    } else {
        y = actor->y;
    }
    guTranslateF(local, actor->x, y, actor->z + depth_offset);
    guMtxCatF(out, local, base);
    guTranslateF(local, actor->x, actor->y, actor->z + depth_offset);
    guMtxCatF(out, local, out);
    func_00022e90(local, actor->rotation[0], actor->rotation[1], actor->rotation[2]);
    guMtxCatF(base, local, base);
    guMtxCatF(out, local, out);
    guMtxCatF(base, scale, base);
    guMtxCatF(out, scale, temp);
    guMtxCatF(rotation, temp, out);
    guMtxF2L(out, actor->fixed[2]);
    if (*(float *)&g_cutscene_scene_manager->field_0008 == 0.0f && actor->angle == 0.0f && actor->height_scale == 1.0f) {
        double degrees = D_8023EC10;
        double pi = D_8023EC18;
        for (index = 0; index < 2; index++) {
            if (index == 0) {
                angle = angle_to(actor, D_801D0768, D_801D0814, degrees, pi);
                height = height_scale(D_801D0718);
            } else {
                angle = angle_to(actor, D_801D06F0, D_801D0764, degrees, pi);
                height = height_scale(D_801D0740);
            }
            if ((150.0f <= angle) & (angle < 330.0f)) {
                guScaleF(out, -1.0f, height, 1.0f);
            } else {
                unit_scale = 1.0f;
                guScaleF(out, unit_scale, height, unit_scale);
            }
            func_00022e90(local, -90.0f, angle, 0.0f);
            guMtxCatF(out, local, out);
            guMtxCatF(out, base, out);
            guMtxF2L(out, actor->fixed[index]);
        }
    } else {
        if (actor->angle != 0.0f || actor->height_scale != 1.0f) {
            angle = actor->angle;
            height = actor->height_scale;
        } else {
            angle = func_0029D158((u8 *)actor, (float *)&g_cutscene_scene_manager->field_0004);
            height = func_0029D1B8((u8 *)actor, (float *)&g_cutscene_scene_manager->field_0004);
        }
        if ((150.0f <= angle) & (angle < 330.0f)) {
            guScaleF(out, -1.0f, height, 1.0f);
        } else {
            unit_scale = 1.0f;
            guScaleF(out, unit_scale, height, unit_scale);
        }
        func_00022e90(local, -90.0f, angle, 0.0f);
        guMtxCatF(out, local, out);
        guMtxCatF(out, base, out);
        guMtxF2L(out, actor->fixed[0]);
        guMtxF2L(out, actor->fixed[1]);
    }
}

void func_002AA1EC(void *record)
{
    CamF63 *camera = record;
    float eye_minus_at_y, dx, dz;
    float at_minus_eye_y;
    float eye_z = camera->eye[2];

    D_801CE8F4 = 0.0f;
    if (eye_z < 0.0f) {
        at_minus_eye_y = camera->at[1] - camera->eye[1];
        dx = camera->at[0] - camera->eye[0];
        dz = camera->at[2] - eye_z;
        D_801CE8EC = func_0002d3e0(
            __builtin_sqrtf(at_minus_eye_y * at_minus_eye_y + dx * dx), dz) * 180.0f / D_8023EC30 + D_8023EC38;
        D_801CE8F0 = (float)(func_0002d3e0(dx, dz) * 180.0f / D_8023EC30) - 180.0f;
    } else {
        D_801CE8F4 = 0.0f;
        eye_minus_at_y = camera->eye[1] - camera->at[1];
        dx = camera->eye[0] - camera->at[0];
        dz = eye_z - camera->at[2];
        D_801CE8EC = func_0002d3e0(
            __builtin_sqrtf(eye_minus_at_y * eye_minus_at_y + dx * dx), dz) * 180.0f / D_8023EC40 + D_8023EC48;
        D_801CE8F0 = func_0002d3e0(dx, dz) * 180.0f / D_8023EC40;
    }
}

static inline s32 func_002A8E44(u8 *o, u8 *b)
{
  BattleRosterRecord *u;
  s32 r;
  if (o == ((void *) 0))
  {
    return 0;
  }
  if (o[0x147] == 0xFF)
  {
    return 0;
  }
  if (o[0x147] != b[0x147])
  {
    return 0;
  }
  u = &g_battle_scene_context->roster[o[0x147]];
  if (u->primary_class_id.word == 0)
  {
    return 0;
  }
  r = D_801C8C90((u8 *)u);
  if (r == 1)
  {
    if (o[0x149] != r)
    {
      return 1;
    }
    return r = 2;
  }
  return 0;
}

static inline u8 MountState2A8(u8 *o) {
    BattleRosterRecord *u;
    if (o == 0 || o[0x147] == 0xFF) {
        return 0;
    }
    u = &g_battle_scene_context->roster[o[0x147]];
    if (u->primary_class_id.word == 0) {
        return 0;
    }
    if (D_801C8C90((u8 *)u) == 1) {
        if (o[0x149] == 1) {
            return 2;
        }
        return 1;
    }
    return 0;
}

static void func_002AA3B0(void) {
    f32 rotation[4][4];
    f32 scale[4][4];
    s16 slot;
    s16 otherSlot;
    u8 *actor;
    u8 *other;
    func_002AA1EC((u8 *)&D_8022A720);
    func_00022e90(rotation, D_801CE8EC, D_801CE8F0, D_801CE8F4);
    func_00028F60(scale, D_801D06FC, D_801D06FC, D_801D06FC);
    for (slot = 0; slot < 28; slot++) {
        actor = (u8 *)g_cutscene_scene_manager->actors[slot];
        if (actor == 0) {
            continue;
        }
        if (MountState2A8(actor) == 2) {
            for (otherSlot = 0; otherSlot < 28; otherSlot++) {
                other = (u8 *)g_cutscene_scene_manager->actors[otherSlot];
                if (func_002A8E44(other, actor) == 1) {
                    break;
                }
            }
            if (otherSlot < 28) {
                if (((SceneBody *)actor)->field_13A == 1) {
                    ((SceneBody *)actor)->x = ((SceneBody *)other)->x + 8.0f;
                    ((SceneBody *)actor)->z = ((SceneBody *)other)->z - 8.0f;
                } else {
                    ((SceneBody *)actor)->x = ((SceneBody *)other)->x - 8.0f;
                    ((SceneBody *)actor)->z = ((SceneBody *)other)->z + 8.0f;
                }
                ((SceneBody *)actor)->y = ((SceneBody *)other)->y;
            }
        }
        cutscene_actor_build_matrices(rotation, scale, actor);
    }
}

s32 func_002AA608(u8 *record) {
    s32 source = ((SceneBody *)record)->source;
    s32 matches;
    if ((u32)(source - 0x51) < 3) {
        matches = 1;
    } else {
        matches = source == 0xA3;
    }
    return matches;
}

#define ACTOR(index) ((DispatchActor *)g_cutscene_scene_manager->actors[index])

static inline void emit_transform(void)
{
    DispatchMatrix scale, translation;
    DispatchTransform *transform = (DispatchTransform *)g_cutscene_scene_manager->transform;
    guScale(&scale, transform->scale_x, transform->scale_y, 1.0f);
    guTranslate(&translation, transform->offset_x, transform->offset_y, -100.0f);
    func_00028740(&scale, &translation, &scale);
    memcpy_aligned(D_801969B0, &scale, sizeof(scale));
    COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
}

static inline void emit_scale(void)
{
    guScale(D_801969B0, D_801D06FC, D_801D06FC, D_801D06FC);
    COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
}

void func_002AA62C(void)
{
    int index;
    int count;
    DrawEntry *entry;
    DispatchActor *actor;
    DrawObject *object;

    if (!g_cutscene_scene_manager->field_1CB1) {
        if (D_801CFC70 >= 0) {
            func_8007337C();
            func_0025FCB4();
        }
        func_001FFE80();
    }
    cutscene_camera_emit_view();
    func_002AA3B0();
    COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8022AA90);
    count = func_0029D634();
    for (index = 0; index < count; index++) {
        entry = &((DrawEntry *)&g_cutscene_scene_manager->field_0248[0x38])[index];
        if (entry->kind == 1) {
            actor = ACTOR(entry->index);
            if (actor != 0 && actor->flags < 2) {
                memcpy_aligned(D_801969B0, &actor->transforms[0], sizeof(DispatchMatrix));
                COMBAT_DRAW_PAIR(0xDA380002, (u32)D_801969B0++);
                if (D_801D071C != 0) actor->draw(actor, (u8)D_801D071C, 1);
                COMBAT_DRAW_PAIR(0xD8380002, 0x40);
                memcpy_aligned(D_801969B0, &actor->transforms[1], sizeof(DispatchMatrix));
                COMBAT_DRAW_PAIR(0xDA380002, (u32)D_801969B0++);
                if (D_801D0820 != 0) actor->draw(actor, (u8)D_801D0820, 1);
                COMBAT_DRAW_PAIR(0xD8380002, 0x40);
            }
        }
    }
    emit_scale();
    for (index = 0; index < count; index++) {
        entry = &((DrawEntry *)&g_cutscene_scene_manager->field_0248[0x38])[index];
        if (entry->kind == 0) {
            object = ((DrawObject **)g_battle_scene_context->field_52C0)[entry->index];
            object->draw(object);
        } else if (entry->kind == 2) {
            object = ((DrawObject **)g_battle_scene_context->field_52C0)[entry->index];
            object->draw(object);
            cutscene_camera_emit_view();
            emit_scale();
        } else if (entry->kind == 3) {
            func_001FC3BC((u8 *)&D_801D0770);
            emit_transform();
            object = ((DrawObject **)g_battle_scene_context->field_52C0)[entry->index];
            object->draw(object);
            cutscene_camera_emit_view();
            emit_scale();
        } else if (entry->kind == 1) {
            actor = ACTOR(entry->index);
            if (!(actor->flags & 1)) {
                COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8022AB18);
                memcpy_aligned(D_801969B0, &actor->transforms[2], sizeof(DispatchMatrix));
                COMBAT_DRAW_PAIR(0xDA380002, (u32)D_801969B0++);
                func_0029BBD8((u8 *)actor);
                func_0029B87C((u8 *)actor);
                func_002ADF9C((u8 *)actor);
                actor->draw(actor, 255, 0);
                COMBAT_DRAW_PAIR(0xE7000000, 0);
                COMBAT_DRAW_PAIR(0xD8380002, 0x40);
            }
        }
    }
}

s16 func_002AAB88(s32 id, s32 mode) {
    s32 r = -1;
    s32 i;
    u8 *o;
    for (i = 0; i < 28; i++) {
        o = (u8 *)g_cutscene_scene_manager->actors[i];
        if (o == 0) {
            if (mode != 1) {
                r = i;
            }
        } else if (o[0x147] == id) {
            if (mode == 1) {
                return i;
            }
            return -1;
        }
    }
    return r;
}

u8 *func_002AABF4(void) {
    u8 *p = g_cutscene_scene_manager->states;
    u8 i;
    if (p == 0) {
        p = func_00001330(0x1D);
        g_cutscene_scene_manager->states = p;
        for (i = 0; i < 28; i++) {
            p[i] = 4;
        }
    }
    return p;
}

/* A unit already represented in the scene is rejected; otherwise retain the
 * last free slot. The signed-short result preserves the retail narrowing. */
static __inline__ s16 find_free_slot(s32 unitIndex)
{
    s16 lastFree = -1;
    s32 k;
    BodyActor *scan;
    for (k = 0; k < 28; k++) {
        scan = (BodyActor *)g_cutscene_scene_manager->actors[k];
        if (scan == 0) {
            lastFree = k;
        } else if (scan->unitIndex == unitIndex) {
            return -1;
        }
    }
    return lastFree;
}

void func_002AAC60(s32 commandWord)
{
    u8 *initialStates;
    BodyActor *actor;
    BattleRosterRecord *unit;
    BodySource *sub;
    void *block;
    s16 *entry;
    /* Coordinates occupy the first four words; the returned slot list uses
     * the last four. Keep one array and the declaration/lifetime order for KMC. */
    s32 work[8];
    s32 i, u;
    s32 state, isLeader, seenLeader;
    u8 *states;
    s32 startX, startY, row;
    s32 x0, y0, x1, y1;

    /* KMC hoists this load ahead of the prologue, including the original
     * AAC60/AAC64 preamble in this complete owner. */
    initialStates = g_cutscene_scene_manager->states;
    seenLeader = 0;
    if (initialStates == 0) {
        u8 n;
        initialStates = resource_alloc(0x1D);
        g_cutscene_scene_manager->states = initialStates;
        for (n = 0; n < 0x1C; n++) {
            initialStates[n] = 4;
        }
    }
    states = initialStates;
    states[0x1C] = 1;
    row = D_801CEAB0;
    block = resource_load_decompressed(0x01A9045A);
    entry = (s16 *)((u8 *)block + row * 8);
    /* Loading all four scalars before the stores retains retail scheduling. */
    x0 = entry[0];
    y0 = entry[1];
    x1 = entry[2];
    y1 = entry[3];
    work[0] = x0;
    work[1] = y0;
    work[2] = x1;
    work[3] = y1;
    resource_free(block);
    D_8022A980 = 0x80;

    for (i = 0; i < 0x1C; i++) {
        actor = (BodyActor *)g_cutscene_scene_manager->actors[i];
        if (actor == 0) continue;
        if (actor->unitIndex == 0xFF) continue;
        state = 9;
        unit = &g_battle_scene_context->roster[actor->unitIndex];
        isLeader = battle_actor_is_side_one(unit) != 0;
        if (battle_actor_secondary_class_is_10_25_or_123(unit) == 1 && actor->sourceIndex == 1) {
            state = 0x3B;
        } else if (unit->primary_class_id.word == 0x87) {
            states[i] = 4;
            continue;
        } else if (unit->primary_class_id.word == 0xA1) {
            states[i] = 4;
            continue;
        } else if (unit->primary_class_id.word == 0x88) {
            states[i] = 4;
            continue;
        }
        func_002A9364(i, unit->primary_class_id.word, unit->secondary_class_id.word, state,
                      isLeader, isLeader, 0, 1);
        sub = unit->primary_children[actor->sourceIndex];
        if ((s16)func_002A0A68(actor, actor->x, actor->z, sub->x, sub->z) == 3) {
            states[i] = 5;
        } else {
            states[i] = 1;
        }
    }
    for (u = 0; u < 20; u++) {
        func_0002CD70(&work[4], 0xFF, 0x10);
        unit = &g_battle_scene_context->roster[u];
        if (unit->primary_class_id.word == 0) continue;
        if ((D_8022AC80 == -3 || D_8022AC80 == -10) &&
            func_002AD574(unit) == 1) continue;
        i = find_free_slot(u);
        if (i == -1) continue;
        if (battle_actor_is_side_one(unit)) {
            startX = work[0];
            startY = work[1];
            /* Keep this after both loads: moving it earlier swaps KMC's
             * saved-register roles in the naturally indexed inner loop. */
            isLeader = 1;
        } else {
            startX = work[2];
            startY = work[3];
            isLeader = 0;
        }
        func_002AB810(&work[4], unit, u, isLeader,
                      unit->primary_class_id.word, unit->secondary_class_id.word, seenLeader);
        if (unit->primary_class_id.word == 0x87) seenLeader = 1;
        for (isLeader = 0; work[isLeader + 4] != -1; isLeader++) {
            i = work[isLeader + 4];
            actor = (BodyActor *)g_cutscene_scene_manager->actors[i];
            states[i] = 2;
            cutscene_start_actor_motion(i, startX, startY, actor->x, actor->z, 0,
                          (s32)(555.0f * battle_art_get_movement_speed_0(unit->primary_class_id.word, unit->secondary_class_id.word)));
            if (actor->animation == 10) {
                func_002A9364(i, -1, -1, 5, -1, -1, 0, 1);
            } else {
                func_002A9364(i, -1, -1, 0x37, -1, -1, 0, 1);
            }
        }
    }
}

static s32 func_002AB0F8(BodyActor *actor, BodyUnit *unit)
{
    BodySource *source;
    s32 x, z;
    s16 animation;
    u8 isLeader;
    f32 scale, work;
    s32 scaledDuration;
    s32 paired;

    isLeader = battle_actor_is_side_one(unit) != 0;
    source = unit->sources[actor->sourceIndex];
    x = source->x;
    z = source->z;
    if (isLeader == 1) {
        animation = actor->x < (f32)x ? 5 : 11;
    } else {
        animation = (f32)x < actor->x ? 5 : 11;
    }

    if (animation == 5) {
        scale = battle_art_get_movement_speed_0(unit->sourceArt, unit->ownerContext);
    } else {
        scale = battle_art_get_movement_speed_1(unit->sourceArt, unit->ownerContext);
    }
    /* Reuse the floating temporary for the multiplier and the Z argument.
     * KMC then keeps the product in the floating return register. */
    work = 555.0f;
    scaledDuration = (s32)(scale * work);
    work = z;
    cutscene_start_actor_motion(actor->slot, -1.0f, -1.0f, x, work, 0, scaledDuration);
    paired = battle_actor_secondary_class_is_10_25_or_123(unit);
    if (paired == 1 && actor->sourceIndex == paired) {
        animation += 0x32;
    }
    func_002A9364(actor->slot, unit->sourceArt, unit->ownerContext, animation,
                  isLeader, isLeader, 0, 1);
    return 1;
}

#define TRANSFORM ((DispatchTransform *)g_cutscene_scene_manager->transform)

static inline void set_transform_steps(float x, float y, float sx, float sy, int duration)
{
    DispatchTransform *transform = TRANSFORM;
    transform->duration = duration;
    transform->offset_step_x = (x - transform->offset_x) / duration;
    transform->offset_step_y = (y - transform->offset_y) / duration;
    transform->scale_step_x = (sx - transform->scale_x) / duration;
    transform->scale_step_y = (sy - transform->scale_y) / duration;
}

short func_002AB2A8(short duration)
{
    short frames = 0;
    short scale_frames, offset_frames;
    float scale, scale_x, scale_y;
    DispatchTransform *transform = TRANSFORM;
    D_8022A980 = 0x80;
    if ((double)transform->offset_x == 0.0 && (double)transform->offset_y == 0.0 &&
        (double)transform->scale_x == D_8023EC50 && (double)transform->scale_y == D_8023EC50) {
        D_8022A980 = 0x81;
    }
    if ((D_8022A980 | 1) != D_8022A980) {
        if (duration == 0) {
            /* KMC reuses this float for the squared offset and the larger scale. */
            scale = transform->offset_x * transform->offset_x + transform->offset_y * transform->offset_y;
            offset_frames = (int)(scale / 80.0f);
            frames = offset_frames;
            scale_x = transform->scale_x;
            scale_y = transform->scale_y;
            scale = scale_x > scale_y ? scale_x : scale_y;
            scale -= 1.0f;
            scale_frames = (int)(scale * 100.0f);
            if (frames < scale_frames) {
                frames = scale_frames;
            }
            set_transform_steps(0.0f, 0.0f, 1.0f, 1.0f, frames);
        } else {
            set_transform_steps(0.0f, 0.0f, 1.0f, 1.0f, duration);
        }
    }
    return frames;
}

s32 func_002AB4DC(void) {
    s16 v = (*(s16 *)((u8 *)(g_cutscene_scene_manager->transform) + (0x48)));
    s32 r = 0;
    if (v != 0) {
        r = v;
    }
    return r;
}

void func_002AB4FC(signed char value)
{
    *(signed char *)0x8022A980 = value;
}

void func_002AB508(s32 f) {
    if (f == 0) {
        D_8022A980 = 0xD7;
    } else {
        D_8022A980 = 0;
        D_80227B80();
    }
}

void func_002AB53C(void) {
    func_002AB558();
}

static void func_002AB558(void) {
    int count = 0;

repeat:
    count++;
    if (count < 0x1C) {
        goto repeat;
    }
}

static void func_002AB574(void)
{
    s32 i;
    BodyActor *actor;
    BattleRosterRecord *unit;

    for (i = 0; i < 0x1C; i++) {
        actor = (BodyActor *)g_cutscene_scene_manager->actors[i];
        if (actor == 0) {
            continue;
        }
        unit = &g_battle_scene_context->roster[actor->unitIndex];
        if (battle_actor_secondary_class_is_10_25_or_123(unit) == 1 && actor->animation >= 0x32) {
            continue;
        }
        if (battle_actor_has_flag_9(unit) == 0) {
            continue;
        }

        /* Keep temporaries local to each swap for KMC register allocation. */
        if (battle_actor_is_side_one(unit) != 0) {
            CutsceneSceneManager *scene;
            s32 slot;
            BodyActor *moving;
            BodyActor *displaced;

            if (i == 1) {
                continue;
            }
            scene = g_cutscene_scene_manager;
            slot = (u8)i;
            moving = (BodyActor *)scene->actors[slot];
            displaced = (BodyActor *)scene->actors[1];
            scene->actors[1] = moving;
            scene->actors[slot] = displaced;
            if (displaced != 0) {
                displaced->slot = slot;
            }
            if (moving != 0) {
                moving->slot = 1;
            }
        } else {
            CutsceneSceneManager *scene;
            s32 slot;
            BodyActor *moving;
            BodyActor *displaced;

            if (i == 0) {
                continue;
            }
            scene = g_cutscene_scene_manager;
            slot = (u8)i;
            moving = (BodyActor *)scene->actors[slot];
            displaced = (BodyActor *)scene->actors[0];
            scene->actors[0] = moving;
            scene->actors[slot] = displaced;
            if (displaced != 0) {
                displaced->slot = slot;
            }
            if (moving != 0) {
                moving->slot = 0;
            }
        }
    }
}

s32 func_002AB6BC(s32 id, s32 *pa, s32 *pb, u8 *u) {
    s32 a = *pa;
    s32 b = *pb;
    if (a == -1 && D_801C8B68(u)) {
        return 0;
    }
    if (b == -1 && !D_801C8B68(u)) {
        return 0;
    }
    if (a == -2 && D_801C8B68(u) && D_801C8C58(u)) {
        return 0;
    }
    if (b == -2 && !D_801C8B68(u) && D_801C8C58(u)) {
        return 0;
    }
    if (a == 0 && D_801C8B68(u)) {
        return 1;
    }
    if (b == 0 && !D_801C8B68(u)) {
        return 1;
    }
    if (D_8016FF5C(a, id)) {
        *pa = 0;
        return 0;
    }
    if (D_8016FF5C(b, id)) {
        *pb = 0;
        return 0;
    }
    return 1;
}

static __inline__ void initialize_fields(SceneBody *record, s32 state,
                                        s32 flip, DrawActor descriptor,
                                        s32 fill_size, s32 *scene_word)
{
    s32 sceneValue;

    record->active = 1;
    sceneValue = *scene_word;
    record->state = state;
    record->sequence = -1;
    record->sequenceTimer = 0;
    record->sequenceFlags = 0;
    record->field_12C = 0;
    record->descriptor = descriptor;
    record->field_13A = flip;
    record->field_12C = 0;
    record->field_130 = 1.0f;
    record->field_128 = 0;
    record->field_145 = 1;
    record->field_13C = sceneValue;
    func_0002CD70(record, 0xFF, fill_size);
}

static __inline__ void initialize_body(SceneBody *record, s32 state,
                                      s32 primary_class_id, s32 secondary_class_id, s32 flip,
                                      DrawActor descriptor, s32 fill_size, s32 *scene_word,
                                      s32 kind)
{
    /* KMC barrier: 4-deep loop weight preserves constant and cursor register allocation. */
    do { do { do {
        do {
            if (primary_class_id != -1) record->source = primary_class_id;
        } while (0);
    } while (0); } while (0); } while (0);
    record->animation = state;
    /* KMC barrier: 2-deep loop weight preserves body initialization register allocation. */
    do {
        do {
            if (secondary_class_id != -1) record->variant = secondary_class_id;
        } while (0);
        /* Keep both inline expansions for pre-reload argument scheduling.
         * KMC's late jump pass merges their identical emitted bodies. */
        if (kind) {
            initialize_fields(record, state, flip, descriptor, fill_size, scene_word);
        } else {
            initialize_fields(record, state, flip, descriptor, fill_size, scene_word);
        }
        func_00023780((u8 *)record + 0x10, 0x10);
    } while (0);
}

s32 func_002AB810(s32 *slots, BattleRosterRecord *actor, s32 actor_index, s32 flip,
                  s32 primary_class_id, s32 secondary_class_id, u8 seen_leader)
{
    SceneBody *record;
    s32 first_body_slot;
    s32 kind;
    s32 i;
    s32 slot;
    s32 state;
    DrawActor descriptor = func_0029EAFC;
    u8 stored_actor_index;
    s32 special_body_kind;
    s32 fill_size;
    SlotWord slotBits;
    s32 *scene_word;

    first_body_slot = 0;
    kind = 0;
    if (battle_actor_secondary_class_is_one(actor) == 1) {
        kind = 1;
    } else if (battle_actor_secondary_class_is_10_25_or_123(actor) == 1) {
        kind = 2;
    } else if (primary_class_id == 0x87) {
        if (seen_leader == 1) kind = 4;
    } else if (primary_class_id == 0xA1) {
        kind = 2;
    } else if (primary_class_id == 0x88) {
        kind = 2;
    }

    scene_word = &D_801CE8FC;
    fill_size = 0x10;
    i = 0;
    do {
        if (actor->primary_children[i] != 0) {
            for (slot = 0; slot < 0x1C; slot++) {
                if (g_cutscene_scene_manager->actors[slot] == 0) {
                    break;
                }
            }
            slots[i] = slot;
            if (i == 0) {
                first_body_slot = slot;
            }
            record = g_cutscene_scene_manager->actors[slot] = resource_alloc(0x150);
            func_00023780(record, 0x150);
            if (i == 1 && kind == 2) {
                record->slot.value = slot & 0xFF;
                state = 0x3C;
            } else {
                special_body_kind = 4;
                if (kind == special_body_kind) {
                    /* Preserve the word bits through the alternate union view.
                     * KMC otherwise merges this arm with the earlier state-60 arm.
                     * This is a compiler-shape workaround, not a floating slot. */
                    slotBits.value = slot & 0xFF;
                    record->slot.floatView = slotBits.floatView;
                    state = 0x3C;
                } else {
                    record->slot.value = slot & 0xFF;
                    state = 0xA;
                }
            }
            initialize_body(record, state, primary_class_id, secondary_class_id, flip, descriptor,
                            fill_size, scene_word, kind);
            record->field_146 = flip;
            record->facing = 0;
            record->x = ((BodySource *)actor->primary_children[i])->x;
            record->z = ((BodySource *)actor->primary_children[i])->z;
            /* KMC barrier: preserves constant reload ahead of kind comparison. */
            do { special_body_kind = 4; } while (0);
            if (kind != special_body_kind) {
                record->y = (s16)func_001FF7EC(record->x, record->z);
            } else {
                record->y = ((BodySource *)actor->primary_children[i])->y;
            }
            for (slot = 0; slot < 3; slot++) {
                record->scale[slot] = 1.0f;
                record->rotate[slot] = 0;
                record->field_142[slot] = 0xFF;
            }
            stored_actor_index = actor_index;
            record->field_147 = stored_actor_index;
            record->field_149 = i;
        }
    } while (++i < 3);
    return first_body_slot;
}

/*
 * Director roster placement. Walks the 20 deployed units, decides per unit
 * whether it takes part (leader/member class filters -1 = any, -2 = any with
 * the extra check, 0 = none, otherwise a class match that is consumed),
 * asks func_002AB810 for the slot list, and places each slot. Names for the
 * unit fields and callee semantics are structural observations.
 */
s32 func_002ABB3C(s32 bit8_class_filter, s32 other_class_filter, s32 flagC)
{
    /* Keep retail reloads when reading the slots written by func_002AB810. */
    union {
        s32 write[4];
        volatile s32 read[4];
    } slots;
    s32 want[2];
    BattleRosterRecord *actor;
    u8 *scene_body;
    s32 actor_index;
    s32 j;
    s32 primary_class_id;
    s32 skip;
    s32 flip;
    s32 bit8_filter;
    s32 other_filter;
    u8 classByte;
    s32 mode;
    s32 isNine;
    s32 seen_leader;
    s32 isSix;
    s32 child_index;

    want[1] = other_class_filter;
    want[0] = bit8_class_filter;
    mode = D_8022AC80;
    isNine = mode == -9;
    seen_leader = 0;
    for (actor_index = 0; actor_index < 20; actor_index++) {
        actor = &g_battle_scene_context->roster[actor_index];
        if (actor->primary_class_id.word == 0) {
            continue;
        }
        bit8_filter = want[0];
        other_filter = want[1];
        primary_class_id = actor->primary_class_id.word;
        if (bit8_filter == -1 && battle_actor_is_side_one(actor)) {
            skip = 0;
        } else if (other_filter == -1 && !battle_actor_is_side_one(actor)) {
            skip = 0;
        } else if (bit8_filter == -2 && battle_actor_is_side_one(actor) && battle_actor_has_flag_9(actor)) {
            skip = 0;
        } else if (other_filter == -2 && !battle_actor_is_side_one(actor) && battle_actor_has_flag_9(actor)) {
            skip = 0;
        } else if (bit8_filter == 0 && battle_actor_is_side_one(actor)) {
            skip = 1;
        } else if (other_filter == 0 && !battle_actor_is_side_one(actor)) {
            skip = 1;
        } else {
            classByte = primary_class_id;
            if (class_ids_are_equivalent(bit8_filter, classByte)) {
                want[0] = 0;
                skip = 0;
            } else if (class_ids_are_equivalent(other_filter, classByte)) {
                want[1] = 0;
                skip = 0;
            } else {
                skip = 1;
            }
        }
        if (skip == 1) {
            continue;
        }
        if ((D_8022AC80 == -3 || D_8022AC80 == -10) && func_002AD574(actor) == 1) {
            continue;
        }
        /* Retail retains this 28-step loop. The dead assignment prevents KMC
         * from reversing it to a count-down; its original purpose is unknown. */
        for (j = 0; j < 28; j++) {
            flip = j;
        }
        flip = actor->formation_row < 4;
        func_0002CD70(slots.write, 0xFF, 0x10);
        func_002AB810(slots.write, actor, actor_index, flip, actor->primary_class_id.word, actor->secondary_class_id.word, seen_leader);
        if (actor->primary_class_id.word == 0x87) {
            seen_leader = 1;
        }
        /* Separate arms preserve the constant's KMC allocation priority.
         * Combining all six cases into one test swaps saved registers. */
        if (D_8022A994 == 0x3D9 || D_8022A994 == 0x21F || D_8022A994 == 0xC6 || D_8022A994 == 0xF5) {
            flip = 1 - flip;
        } else if (D_8022A994 == 0x1E4 || D_8022A994 == 0x1E5) {
            flip = 1 - flip;
        }
        if (slots.read[0] == -1) continue;
        /* Compute this in the outer body so KMC keeps the saved mode live. */
        isSix = mode == -6;
        child_index = 0;
        do {
            /* A separate initial value keeps KMC from hoisting the flag
             * comparison. Assigning in the condition retains the direct
             * failure edge to default placement. */
            s32 allow = 0;
            if (battle_actor_has_flag_1(actor) && (!battle_actor_is_side_one(actor) || !battle_actor_has_flag_9(actor))) {
                scene_body = (u8 *)g_cutscene_scene_manager->actors[slots.read[child_index]];
                func_002A9364(slots.read[child_index], -1, -1, ((SceneBody *)scene_body)->animation + 0x1C, -1, -1, 0, 1);
                func_0029E70C(scene_body);
            } else if ((isNine || isSix) && (allow = ((flip == 1) & (flagC == 0))) != 0) {
                scene_body = (u8 *)g_cutscene_scene_manager->actors[slots.read[child_index]];
                func_002A9364(slots.read[child_index], -1, -1, ((SceneBody *)scene_body)->animation + 0x1A, -1, -1, 0, 1);
                func_0029E70C(scene_body);
            } else {
                func_002A9364(slots.read[child_index], -1, -1, -1, -1, -1, 0, 1);
            }
            child_index++;
        } while (slots.read[child_index] != -1);
    }
    func_002AB574();
    return 0;
}

/* Read the battle-side code for the roster entry referenced by this scene body. */
s32 func_002ABF64(s32 body_slot)
{
    QueryActor *scene_body = (QueryActor *)g_cutscene_scene_manager->actors[body_slot];
    u8 battle_roster_index;

    if (scene_body == 0 || (battle_roster_index = scene_body->battle_roster_index) == 0xFF) {
        return 0;
    }

    if (battle_actor_is_side_one(&g_battle_scene_context->roster[battle_roster_index]) == 0) {
        return 1;
    }
    return 2;
}

void func_002ABFD4(s32 commandWord)
{
    u8 *snapshot;
    s32 character_byte_offset;
    s32 index;
    u16 *halfword_cursor;

    if (D_8022A981 != 0) {
        return;
    }

    D_801CEAB0 = D_80196AED;
    func_801BE71C();
    g_battle_scene_context = func_80070F30(sizeof(*g_battle_scene_context));
    func_80093380(g_battle_scene_context, sizeof(*g_battle_scene_context));
    g_battle_command_stream = (BattleCommandStream *)g_battle_scene_context->field_57E0;

    if ((g_battle_clash_descriptor.flags & 8) || (D_80197B60 != 0)) {
        snapshot = func_80070F30(0x298);
        func_80080998(snapshot, &g_player_soldier_pool, 0x16C);
        index = 0;
        character_byte_offset = 0;
        /* Store character HP and status separately after the special-pool snapshot. */
        halfword_cursor = (u16 *)snapshot;
        do {
            u8 *row = snapshot + index;
            index++;
            halfword_cursor[0xB6] =
                *(u16 *)((u8 *)D_80193BD8 + character_byte_offset);
            row[0x234] =
                D_80193BF3[character_byte_offset];
            character_byte_offset += 0x38;
            halfword_cursor++;
        } while (index < 100);
        g_battle_scene_context->field_607C = (s32)snapshot;
    }

    func_801C1D90();
    func_801C1A94();
    func_801C2310();
    func_801BC5FC();
    func_801BC640();
    func_801B7E9C();
    func_801C5CE0();
    func_801AECA4(D_8022A7F0);
    func_8020B29C();
}

void func_002AC11C(void) {
    func_000016C4(g_cutscene_scene_manager->transform);
    g_cutscene_scene_manager->transform = 0;
}

static inline void begin_buffers(void)
{
    D_801969B0 = (DispatchMatrix *)g_active_frame_buffers->matrix_slots + gCardMatrixCount;
    D_80197178 = (CombatDrawVertex *)g_active_frame_buffers->slot4 + D_800E79E0;
}

static inline void finish_buffers(void)
{
    gCardMatrixCount += D_801969B0 - ((DispatchMatrix *)g_active_frame_buffers->matrix_slots + gCardMatrixCount);
    D_800E79E0 += D_80197178 - ((CombatDrawVertex *)g_active_frame_buffers->slot4 + D_800E79E0);
}

void func_002AC14C(void)
{
    D_8022A996 = D_800A81F0;
    begin_buffers();
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    if (func_001F8DC4()) {
        func_001FC3BC((u8 *)&D_801D0770);
        emit_transform();
        COMBAT_DRAW_PAIR(0xFA000000, ((u32)(u8)D_80220E70[0] << 24) | ((u8)D_80220E70[1] << 16) |
                                     ((u8)D_80220E70[2] << 8) | 255);
        func_001FEA1C(&D_801D0770);
        emit_transform();
        func_0029A930(0, 0);
    }
    func_001F8BDC(D_801CEAA8);
    func_002AA62C();
    func_001F8BDC(D_801CEAA9);
    if (func_001F8DD0()) {
        func_001FC3BC((u8 *)&D_801D07A0);
        emit_transform();
        COMBAT_DRAW_PAIR(0xFA000000, ((u32)(u8)D_80220E70[0] << 24) | ((u8)D_80220E70[1] << 16) |
                                     ((u8)D_80220E70[2] << 8) | 255);
        func_001FED0C(&D_801D07A0);
        emit_transform();
        func_0029A930(1, 0);
        guTranslate(D_801969B0, 0.0f, 0.0f, -100.0f);
        COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
        func_0029B660();
    }
    func_001F8BDC(D_801CEAAA);
    g_panel_list->fieldD2 = 0;
    finish_buffers();
    panel_list_draw();
    begin_buffers();
    g_panel_list->fieldD2 = 1;
    func_001F8BDC(D_801CEAAB);
    func_002ADAF4();
    func_002a4044();
    if (g_battle_scene_context != 0) ++g_battle_scene_context->field_6080;
    func_002A2AD0();
    finish_buffers();
}

/* Combine the persistent gender with the actor's alignment band for the profile query. */
s32 func_002AC700(s32 slot)
{
    QueryActor *scene_body = (QueryActor *)g_cutscene_scene_manager->actors[slot];
    BattleRosterRecord *actor_record;
    s32 profile;
    s32 gender;
    s32 override_index;
    s32 primary_class_id;

    if (scene_body == 0) {
        return -1;
    }

    actor_record = &g_battle_scene_context->roster[scene_body->battle_roster_index];
    if (actor_record->primary_class_id.word == 0) {
        return -1;
    }

    profile = actor_record->alignment;
    if (battle_actor_is_side_one(actor_record) == 0) {
        gender = D_80193BD4[actor_record->member_index * 56];
    } else {
        gender = D_80195574[actor_record->member_index * 52];
    }

    if (profile > 98) {
        profile = 98;
    }
    profile = gender * 3 + profile / 33;
    /* Keep the first key test separate so KMC reloads the loop base. */
    if (*(u8 *)0x8022A921 != 0xFF) {
        primary_class_id = actor_record->primary_class_id.word;
        override_index = 0;
        do {
            if (table_002868F0[override_index].artKey == primary_class_id) {
                profile = table_002868F0[override_index].profile;
            }
            override_index++;
        } while (table_002868F0[override_index].artKey != 0xFF);
    }

    return profile;
}

void func_002AC84C(s32 requested_body_slot, s32 class_word) {
    u8 slot = requested_body_slot;
    u8 class_byte = class_word;
    s32 actor_index;
    s32 body_slot;
    s32 primary_class_id;
    s32 roster_offset;
    CutsceneSceneManager *scene;
    u8 *requested_body;
    u8 *matching_body;
    actor_index = 0;
    roster_offset = 0x1C4;
    do {
        primary_class_id = ((BattleRosterRecord *)((u8 *)g_battle_scene_context + roster_offset))->primary_class_id.word;
        if (primary_class_id != 0 && D_8016FF5C(primary_class_id, class_byte)) {
            break;
        }
        actor_index++;
        roster_offset += 0xF8;
    } while (actor_index < 20);
    if (actor_index < 20) {
        scene = g_cutscene_scene_manager;
        for (body_slot = 0; body_slot < 28; body_slot++) {
            if (scene->actors[body_slot] != 0 && ((u8 *)scene->actors[body_slot])[0x147] == actor_index) {
                matching_body = (u8 *)scene->actors[(u8)body_slot];
                requested_body = (u8 *)scene->actors[slot];
                scene->actors[(u8)body_slot] = requested_body;
                scene->actors[slot] = matching_body;
                if (matching_body != 0) {
                    ((SceneBody *)matching_body)->slot.value = slot;
                }
                if (requested_body != 0) {
                    ((SceneBody *)requested_body)->slot.value = (u8)body_slot;
                }
                return;
            }
        }
    }
}

void func_002AC948(s32 slot_word, s32 cell) {
    u8 slot = slot_word;
    s32 i;
    s32 k;
    CutsceneSceneManager *d;
    u8 *a;
    u8 *b;
    BattleRosterRecord *u;
    s32 row;
    row = cell / 3;
    for (i = 0; i < 20; i++) {
        u = &g_battle_scene_context->roster[i];
        if (u->primary_class_id.word != 0 && u->formation_row == row && u->formation_column == cell - u->formation_row * 3) {
            break;
        }
    }
    if (i < 20) {
        d = g_cutscene_scene_manager;
        for (k = 0; k < 28; k++) {
            if (d->actors[k] != 0 && ((u8 *)d->actors[k])[0x147] == i) {
                b = (u8 *)d->actors[(u8)k];
                a = (u8 *)d->actors[slot];
                d->actors[(u8)k] = a;
                d->actors[slot] = b;
                if (b != 0) {
                    ((SceneBody *)b)->slot.value = slot;
                }
                if (a != 0) {
                    ((SceneBody *)a)->slot.value = (u8)k;
                }
                return;
            }
        }
    }
}

/* The retail frame holds six parallel arrays of 18 words. They collect
 * distinct row descriptors, sort by the returned key, and submit equal-key
 * runs. Names retain offsets where the field meaning is not established. */
static void func_002ACA3C(s32 squad_source_index)
{
    s32 classes[18];
    u32 keys[18];
    s32 tags[18];
    s32 flagsA[18];
    s32 flagsB[18];
    s32 variants[18];
    s32 member_slot;
    s32 free_actor_index;
    s32 final_actor_index;
    s32 child_index;
    s32 special = 0;
    SquadRecord *squad_source = &g_squad_records[squad_source_index];
    /* Separate pointers keep the three phases' register lifetimes distinct. */
    RosterRow *actor;
    RosterRow *candidate;
    RosterRow *current;
    u32 count;
    u32 actor_or_resource_index;
    u32 index;
    u32 shift;
    u32 key;
    s32 tag;
    s32 resource_flag_a;
    s32 resource_flag_b;
    u32 run;

    for (member_slot = 0; member_slot < 5; member_slot++) {
        if (squad_source->members[member_slot] == 0) continue;
        for (free_actor_index = 0; free_actor_index < 20; free_actor_index++) {
            if (g_battle_scene_context->roster[free_actor_index].primary_class_id.word == 0) break;
        }
        actor = &g_battle_scene_context->roster[free_actor_index];
        if (battle_actor_has_flag_9(actor) &&
            class_get_leadership(actor->primary_class_id.bytes.low, actor->secondary_class_id.bytes.low) == 2) {
            special = 1;
        }
        if (squad_source->members[member_slot] < 100U) {
            battle_roster_init_actor_from_scenario_member(actor, squad_source->members[member_slot]);
            actor->formation_column = (u8)(squad_source->positions[member_slot] % 3U);
            actor->formation_row = (u8)(squad_source->positions[member_slot] / 3U);
            battle_roster_setup_actor_at_formation_position(actor, 0);
        } else {
            battle_roster_init_actor_from_scenario_member(actor, 0);
            actor->formation_column = (u8)(squad_source->positions[member_slot] % 3U);
            actor->formation_row = (u8)(squad_source->positions[member_slot] / 3U);
            actor->member_index = squad_source->members[member_slot];
            actor->hp = D_8019532C[actor->member_index];
            if (D_80195480[actor->member_index] & 4) actor->battle_flags |= 2;
            battle_roster_setup_actor_at_formation_position(actor, special);
        }
        for (child_index = 0; child_index < 3; child_index++) {
            if (actor->primary_children[child_index]) battle_scene_append_primary_node(actor->primary_children[child_index]);
            if (actor->secondary_children[child_index]) battle_scene_append_secondary_node(actor->secondary_children[child_index]);
        }
    }

    count = 0;
    for (actor_or_resource_index = 0; actor_or_resource_index < 20; actor_or_resource_index++) {
        candidate = battle_roster_lookup_actor(actor_or_resource_index);
        if (!candidate || battle_actor_is_side_zero(candidate)) continue;
        tag = battle_actor_find_weapon(candidate);
        resource_flag_b = battle_actor_is_side_one(candidate);
        resource_flag_a = resource_flag_b;
        for (index = 0; index < count; index++) {
            if (candidate->primary_class_id.word == classes[index] && tag == tags[index] &&
                resource_flag_a == flagsA[index] && resource_flag_b == flagsB[index]) break;
        }
        if (index < count) continue;
        index = 0;
        key = func_002015C8(candidate->primary_class_id.word, candidate->secondary_class_id.word, resource_flag_a, resource_flag_b);
        for (; index < count; index++) {
            if (key < keys[index]) break;
        }
        for (shift = count; shift > index; shift--) {
            classes[shift] = classes[shift - 1];
            variants[shift] = variants[shift - 1];
            keys[shift] = keys[shift - 1];
            tags[shift] = tags[shift - 1];
            flagsA[shift] = flagsA[shift - 1];
            flagsB[shift] = flagsB[shift - 1];
        }
        classes[shift] = candidate->primary_class_id.word;
        variants[shift] = candidate->secondary_class_id.word;
        keys[shift] = key;
        tags[shift] = tag;
        flagsA[shift] = resource_flag_a;
        flagsB[shift] = resource_flag_b;
        count++;
    }

    if (count) {
        for (actor_or_resource_index = 0; actor_or_resource_index < count; actor_or_resource_index += run) {
            for (run = 1; run < count; run++) {
                if (keys[actor_or_resource_index + run] != keys[actor_or_resource_index]) break;
            }
            func_00207658(&classes[actor_or_resource_index], &variants[actor_or_resource_index],
                &flagsB[actor_or_resource_index], &flagsA[actor_or_resource_index], &tags[actor_or_resource_index], run);
        }
        for (final_actor_index = 0; final_actor_index < 20; final_actor_index++) {
            current = battle_roster_lookup_actor(final_actor_index);
            if (current && !battle_actor_is_side_zero(current)) battle_actor_advance_child_poses(current);
        }
    }
}

#define WORD(p, o) (*(s32 *)((u8 *)(p) + (o)))

/*
 * Director opcode 0x96 roster reset.
 *
 * Walks the twenty Actor-input rows. For each row that battle_actor_is_side_one selects,
 * releases the handle at +0x50, clears and releases the three linked object
 * pairs at +0x0/+0xC, +0x4/+0x10, and +0x8/+0x14, and zeroes the 0xF8-byte row.
 * Then appends deployed unit selector 30 and records it as the current second
 * roster unit (event property FD). Field meanings are structural observations,
 * not verified semantics.
 */
void func_002ACF08(s32 commandWord)
{
    s32 actor_index;
    u32 child_index;
    BattleRosterRecord *actor;
    void *primary_child;

    actor_index = 0;
    do {
        actor = battle_roster_lookup_actor(actor_index);
        if (battle_actor_is_side_one(actor) != 0) {
            func_00207C08(actor->body_resource_key);
            /* Indexing from one base keeps the partner access as an offset of
             * the same strength-reduced pointer; a second cursor would need
             * another callee-saved register. */
            child_index = 0;
            do {
                primary_child = actor->primary_children[child_index];
                if (primary_child != 0) {
                    WORD(primary_child, 0x18) = 0;
                    WORD(actor->secondary_children[child_index], 0x18) = 0;
                    func_001F0F90(actor->primary_children[child_index]);
                    battle_scene_remove_secondary_node(actor->secondary_children[child_index]);
                    actor->primary_children[child_index] = 0;
                    actor->secondary_children[child_index] = 0;
                }
                child_index += 1;
            } while (child_index < 3);
            func_00023780(actor, 0xF8);
        }
        actor_index += 1;
    } while (actor_index < 20);
    func_002ACA3C(30);
    g_battle_side1_source.squad_index = 30;
}

void func_002ACFD8(s32 mode)
{
    u8 *states;
    s32 i;
    s32 filter;
    BodyActor *actor;
    BattleRosterRecord *unit;
    BodySource *source;
    s32 isLeader;
    s32 animation;

    /* KMC schedules this global load into the two-word entry preamble. */
    states = g_cutscene_scene_manager->states;
    if (states == 0) {
        u8 n;

        states = resource_alloc(0x1D);
        g_cutscene_scene_manager->states = states;
        for (n = 0; n < 0x1C; n++) {
            states[n] = 4;
        }
    }
    states[0x1C] = 0;
    filter = mode % 3;

    for (i = 0; i < 0x1C; i++) {
        actor = (BodyActor *)g_cutscene_scene_manager->actors[i];
        if (actor == 0) {
            continue;
        }
        if (actor->unitIndex == 0xFF) {
            continue;
        }
        unit = &g_battle_scene_context->roster[actor->unitIndex];
        isLeader = battle_actor_is_side_one(unit) != 0;
        if (mode < 3) {
            if (isLeader == 0) {
                continue;
            }
        } else if (isLeader == 1) {
            continue;
        }
        if (filter == 1) {
            if (battle_actor_has_flag_9(unit) == 0) {
                continue;
            }
        } else if (filter == 2 && battle_actor_has_flag_9(unit) != 0) {
            continue;
        }
        source = unit->primary_children[actor->sourceIndex];
        if ((s16)func_002A0A68(actor, actor->x, actor->z, source->x, source->z) == 3) {
            continue;
        }

        if (battle_actor_secondary_class_is_10_25_or_123(unit) == 1) {
            animation = (actor->sourceIndex == 1 ? 0x3B : 0) | 9;
        } else {
            animation = 9;
        }
        func_002A9364(i, unit->primary_class_id.word, unit->secondary_class_id.word, animation, isLeader, isLeader, 0, 1);
        states[i] = 1;
    }
}

void func_002AD224(void)
{
    u8 *initialStates;
    u8 *states;
    u8 anyActive;
    s16 i;
    s32 slot;
    u8 *state;
    BodyActor *actor;
    BattleRosterRecord *unit;
    s16 animation;

    /* Keep the initial null check separate from the loop's state pointer. */
    initialStates = g_cutscene_scene_manager->states;
    anyActive = 0;
    if (initialStates == 0) {
        return;
    }

    states = initialStates;
    for (i = 0; i < 0x1C; i++) {
        slot = i;
        state = &states[slot];
        if (*state == 4) {
            continue;
        }
        actor = (BodyActor *)g_cutscene_scene_manager->actors[slot];
        anyActive = 1;
        animation = 0;
        unit = &g_battle_scene_context->roster[actor->unitIndex];
        if (battle_actor_secondary_class_is_10_25_or_123(unit) == 1) {
            animation = actor->sourceIndex == 1 ? 0x32 : 0;
        }
        /* Keep both refresh paths explicit for KMC's common-tail merge.
         * The extra animation offset belongs only to state 2. */
        switch (*state) {
            case 5:
                if (func_002A98C4(slot) != 0) {
                    continue;
                }
                func_002A9364(slot, -1, -1, animation, -1, -1, 0, 1);
                *state = 4;
                break;
            case 1:
                if (func_002A98C4(slot) == 0) {
                    *state = 2;
                    func_002AB0F8(actor, (struct BodyUnit *)unit);
                }
                break;
            case 2:
                if (cutscene_actor_get_motion_remaining(slot) != 0) {
                    continue;
                }
                if (states[0x1C] == 0) {
                    animation += 8;
                }
                func_002A9364(slot, -1, -1, animation, -1, -1, 0, 1);
                *state = 4;
                break;
        }
    }
    if (!anyActive) {
        resource_free(states);
        g_cutscene_scene_manager->states = 0;
    }
}

int func_002AD420(void) {
    return (*(int *)((signed char *)(*(void **)0x8022A974) + (0x1CA8))) != 0;
}

void func_002AD434(s32 destination, s32 memberPosition)
{
    u8 roster;
    u8 i;
    s32 destinationSlot;
    s32 rosterOffset;
    u8 *members;
    s32 wantedMember;
    BattleRosterRecord *unit;
    u8 j;
    CutsceneSceneManager *scene;
    BodyActor *moving;
    BodyActor *displaced;

    /* KMC schedules this byte load into the two-word entry preamble. */
    roster = g_battle_side1_source.squad_index;
    i = 0;
    destinationSlot = (u8)destination;
    rosterOffset = roster * 25;
    /* Address arithmetic preserves KMC's separate table-base addition. */
    members = (u8 *)(rosterOffset + (u32)D_801971F2);
    wantedMember = members[memberPosition];

    for (; i < 20; i++) {
        unit = &g_battle_scene_context->roster[i];
        if (battle_actor_is_side_one(unit) == 0) {
            continue;
        }
        if (unit->member_index != wantedMember) {
            continue;
        }
        if (unit->primary_class_id.word == 0) {
            continue;
        }

        scene = g_cutscene_scene_manager;
        for (j = 0; j < 0x1C; j++) {
            moving = (BodyActor *)scene->actors[j];
            if (moving == 0) {
                continue;
            }
            if (moving->unitIndex != i) {
                continue;
            }
            displaced = (BodyActor *)scene->actors[destinationSlot];
            scene->actors[j] = displaced;
            scene->actors[destinationSlot] = moving;
            moving->slot = destinationSlot;
            if (displaced != 0) {
                displaced->slot = j;
            }
            return;
        }
        return;
    }
}

/* Filter battle actors using persistent HP and status. */
u8 func_002AD574(void *actor)
{
    BodyFilterRow *actor_view = actor;
    u8 context;
    u8 excluded;
    s32 uses_army_roster;
    u8 member_index;
    s32 member_byte_offset;
    s32 blocked;

    /* Keep this byte load in the folded entry. */
    context = D_8022A7F0;
    excluded = 0;
    if (context == 1) {
        return 0;
    }
    if (battle_actor_is_side_zero(actor) != 0) {
        uses_army_roster = g_battle_side0_source.squad_index < 30;
    } else {
        uses_army_roster = g_battle_side1_source.squad_index < 30;
    }
    if (uses_army_roster) {
        member_index = actor_view->member_index;
        if (member_index < 100) {
            member_byte_offset = member_index * 0x38;
            if (*(u16 *)((u8 *)D_80193BD8 + member_byte_offset) == 0) {
                excluded = 1;
            }
            blocked = D_80193BF3[member_byte_offset] & 4;
        } else {
            if (g_player_soldier_hp_table[member_index] == 0) {
                excluded = 1;
            }
            blocked = D_80191010[member_index] & 4;
        }
    } else {
        member_index = actor_view->member_index;
        if (member_index < 100) {
            member_byte_offset = member_index * 0x34;
            if (*(u16 *)((u8 *)D_80195578 + member_byte_offset) == 0) {
                excluded = 1;
            }
            blocked = D_80195593[member_byte_offset] & 4;
        } else {
            if (D_8019532C[member_index] == 0) {
                excluded = 1;
            }
            blocked = D_80195480[member_index] & 4;
        }
    }
    if (blocked != 0) {
        excluded = 1;
    }
    return excluded;
}
