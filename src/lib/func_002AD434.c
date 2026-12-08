#include "game/battle_clash.h"
#include "game/battle_record_flag.h"
#include "game/battle_scene.h"

typedef struct BodyActor {
    u8 pad000[0xE4];
    s32 slot;
    u8 pad0E8[0x50];
    s16 animation;
    u8 pad13A[0xD];
    u8 unitIndex;
} BodyActor;

typedef struct BodyScene {
    u8 pad00[0x18];
    BodyActor *actors[28];
} BodyScene;

extern u8 D_801971F2[][25];
extern BodyScene *g_cutscene_scene_manager;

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
    BodyScene *scene;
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
            moving = scene->actors[j];
            if (moving == 0) {
                continue;
            }
            if (moving->unitIndex != i) {
                continue;
            }
            displaced = scene->actors[destinationSlot];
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
