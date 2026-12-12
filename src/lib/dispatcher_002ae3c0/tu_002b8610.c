#include "game/battle_scene.h"
#include "common/types.h"
#include "game/cutscene_scene.h"

typedef struct BriefingRow {
    void *components[3];
    u8 pad0C[0x2A];
    u16 field36;
    u16 field38;
    u16 field3A;
    u16 field3C;
    u8 pad3E[0x0A];
    s32 field48;
    s32 field4C;
    u8 pad50[8];
    s32 field58;
    u8 pad5C[0x9C];
} BriefingRow;

typedef union AnimationSeedWord {
    u32 bits;
    float copyView;
} AnimationSeedWord;

typedef struct BriefingActor {
    u8 pad000[0xE4];
    s32 slot;
    s32 field0E8;
    s32 field0EC;
    s32 field0F0;
    s32 sequenceTimer;
    s32 sequenceFlags;
    u8 pad0FC[0x20];
    float x;
    float y;
    float z;
    u8 pad128[0x0C];
    u16 state;
    u8 pad136[2];
    u16 animation;
    u16 field13A;
    u8 pad13C;
    u8 active;
    u8 pad13E[7];
    u8 field145;
    u8 field146;
    u8 rowIndex;
    u8 pad148;
    u8 sourceIndex;
    u8 pad14A[6];
} BriefingActor;

extern u8 D_8022A7F0;

void *func_00001330(unsigned int size);
void bzero(void *p, s32 n);
void D_801BE71C(void);
void D_801C1D90(void);
void D_801C1A94(void);
void D_801C2310(void);
void D_801AECA4(u8 a);
s32 func_0020C120(void *row);
void *resource_alloc(u32 size);
void func_00023780(void *record, s32 size);
s32 equipment_find_weapon(s32, s32, s32, s32);
void func_00207658(s32 *, s32 *, s32 *, s32 *, s32 *, u32);
void func_8022E9E8(void *actor);
s32 battle_actor_is_side_one(void *row);
s32 battle_actor_has_flag_9(void *row);

void func_002B8610(void) {
    BattleSceneContext *p;
    D_801BE71C();
    p = func_00001330(sizeof(*p));
    g_battle_scene_context = p;
    bzero(p, sizeof(*p));
    g_battle_command_stream = (BattleCommandStream *)g_battle_scene_context->field_57E0;
    D_801C1D90();
    D_801C1A94();
    D_801C2310();
    D_801AECA4(D_8022A7F0);
}

static void func_002B867C(BriefingRow *row, s32 rowIndex, s32 mode, s32 field48,
                  s32 field4C, u8 anchor, s16 initialAnimation)
{
    s32 slots[3];
    s32 tag;
    u32 anchorSlot;
    u32 anchorOffset;
    AnimationSeedWord seed;
    AnimationSeedWord animationWord;
    u16 animation;
    s32 cloneSlot = 0;
    BriefingActor *actor = 0;
    BriefingActor *previous = 0;
    s32 ordinal;

    seed.bits = (u16)initialAnimation;
    if (func_0020C120(row) == 1) {
        CutsceneSceneManager *scene = g_cutscene_scene_manager;

        for (cloneSlot = 0; cloneSlot < 28; cloneSlot++) {
            if (scene->actors[cloneSlot] == 0) {
                break;
            }
        }
    }

    ordinal = 0;
    anchorSlot = (u8)anchor;
    anchorOffset = anchorSlot * sizeof(BriefingActor *);
    /* Preserve the seed bits while giving KMC the retail setup order. */
    animationWord.copyView = seed.copyView;
    animation = (u16)animationWord.bits;
    do {
        if (row->components[ordinal] != 0) {
            s32 actorSlot, rowField48, rowField4C;
            u16 modeHalf;
            u8 modeByte, actorRow;

            if (ordinal == 0) {
                slots[ordinal] = anchorSlot;
                actor = *(BriefingActor **)((u8 *)g_cutscene_scene_manager->actors + anchorOffset);
            } else {
                float x, z;

                slots[ordinal] = cloneSlot;
                actor = resource_alloc(sizeof(*actor));
                /* The retail write uses the scan result even when it reaches 28. */
                g_cutscene_scene_manager->actors[cloneSlot] = actor;
                func_00023780(actor, sizeof(*actor));
                *actor = *previous;
                x = actor->x - 8.0f;
                z = actor->z + 8.0f;
                actor->x = x;
                actor->z = z;
            }

            actorSlot = slots[ordinal];
            rowField48 = field48;
            rowField4C = field4C;
            actor->field145 = 1;
            actor->active = 1;
            modeHalf = (u16)mode;
            modeByte = (u8)mode;
            actorRow = (u8)rowIndex;
            actor->animation = animation;
            actor->state = animation;
            actor->rowIndex = actorRow;
            actor->sourceIndex = ordinal;
            actor->sequenceFlags = 0;
            actor->sequenceTimer = 0;
            actor->slot = actorSlot;
            actor->field0E8 = rowField48;
            actor->field0EC = rowField4C;
            actor->field13A = modeHalf;
            actor->field146 = modeByte;
            tag = (u16)equipment_find_weapon(row->field36, row->field38,
                                    row->field3A, row->field3C);
            func_00207658(&field48, &field4C, &mode, &mode, &tag, 1);
            func_8022E9E8(actor);
            previous = actor;
        }

        animation += 0x32;
        ordinal++;
    } while (ordinal < 3);
}

s32 func_002B88C8(s16 anchor, s16 animation)
{
    s32 rowIndex = 0;
    s32 anchorOffset = anchor * (s32)sizeof(void *);
    u8 anchorByte = (u8)anchor;

    do {
        BriefingRow *row = (BriefingRow *)&g_battle_scene_context->roster[rowIndex];

        if (row->field48 != 0 && battle_actor_is_side_one(row) == 0 &&
            battle_actor_has_flag_9(row) != 0 &&
            *(void **)((u8 *)g_cutscene_scene_manager->actors + anchorOffset) != 0) {
            func_002B867C(row, rowIndex, row->field58 < 4, row->field48,
                          row->field4C, anchorByte, animation);
            return 0;
        }
        rowIndex++;
    } while (rowIndex < 20);

    return 0;
}
