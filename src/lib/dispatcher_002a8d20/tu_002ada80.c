#include "game/battle_roster_record.h"
#include "game/battle_scene.h"
#include "game/boot_memory_copy.h"
#include "game/class_comparison.h"
#include "game/class_field_lookups.h"
#include "game/combat_draw_commands.h"
#include "game/cutscene_scene.h"
#include "game/dispatch_view.h"
#include "game/loader_scene.h"
#include "game/resource_dispatcher.h"
#include "game/resource_dispatcher_types.h"

typedef float f32;

extern float D_801D06FC;
extern u8 D_8022AB18[];
extern s32 D_801CEAB0;
extern u8 *D_801D06F4;
extern u8 D_80193BD1[][0x38];
extern u8 D_80193BD2[][0x38];

void *resource_alloc(unsigned int);
void guScale(void *, float, float, float);
int func_002AA608(u8 *);

void func_00205760(int);
void func_00205778(int);
void *resource_free(void *);
void battle_art_free_scene_tables(void);
void func_001FF108(void);
void func_002091F4(void);
void battle_scene_release_cached_resources(void);
void func_00205228(void);
void func_00204F2C(void);
void func_002057DC(void);

void func_002ADF9C(u8 *obj);

void func_002ADA80(void)
{
    DispatchCounter *counter = resource_alloc(sizeof(*counter));

    g_cutscene_scene_manager->field_1CAC = counter;
    counter->duration = 60;
    counter->elapsed = 0;
}

void func_002ADAB4(void)
{
    DispatchCounter *counter;
    if (g_cutscene_scene_manager != 0) {
        counter = (DispatchCounter *)g_cutscene_scene_manager->field_1CAC;
        if (counter != 0 && counter->elapsed < counter->duration) {
            ++counter->elapsed;
        }
    }
}

#define ACTOR(index) ((DispatchActor *)g_cutscene_scene_manager->actors[index])
#define ACTOR_FADE ((struct SceneTransition *)g_cutscene_scene_manager->field_1CA4)

void func_002ADAF4(void)
{
    DispatchCounter *counter = (DispatchCounter *)g_cutscene_scene_manager->field_1CAC;
    DispatchActor *actor;
    struct SceneTransition *fade;
    int index, alpha;
    u8 saved_alpha;

    if (counter == 0) return;
    alpha = counter->elapsed < counter->duration ? counter->elapsed * 255 / counter->duration : 255;
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE3000A01, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xD9C0F9FA, 0);
    COMBAT_DRAW_PAIR(0xFA000000, alpha & 255);
    COMBAT_DRAW_PAIR(0xFCFFFFFF, 0xFFFDF6FB);
    COMBAT_DRAW_PAIR(0xE200001C, 0x005041C8);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE44FC3BC, 0);
    COMBAT_DRAW_PAIR(0xE1000000, 0);
    COMBAT_DRAW_PAIR(0xF1000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    COMBAT_DRAW_PAIR(0xE7000000, 0);
    cutscene_camera_emit_view();
    for (index = 0; index < 28; index++) {
        actor = ACTOR(index);
        if (actor == 0 || (u8)func_002AA608((u8 *)actor) != 1) continue;
        guScale(D_801969B0, D_801D06FC, D_801D06FC, D_801D06FC);
        COMBAT_DRAW_PAIR(0xDA380003, (u32)D_801969B0++);
        COMBAT_DRAW_PAIR(0xDE000000, (u32)D_8022AB18);
        memcpy_aligned(D_801969B0, &actor->transforms[2], sizeof(DispatchMatrix));
        COMBAT_DRAW_PAIR(0xDA380002, (u32)D_801969B0++);
        func_002ADF9C((u8 *)actor);
        if (ACTOR_FADE && ACTOR_FADE->mode == 4) {
            func_00205760(1);
            actor->draw(actor, 255, 0);
            func_00205778(1);
        }
        saved_alpha = actor->alpha;
        fade = ACTOR_FADE;
        actor->alpha = 255;
        if (fade && fade->mode == 4) {
            actor->alpha = 255 - (u8)(fade->elapsed * 255 / fade->duration);
        }
        actor->draw(actor, 255, 1);
        actor->alpha = saved_alpha;
        COMBAT_DRAW_PAIR(0xE7000000, 0);
        COMBAT_DRAW_PAIR(0xD8380002, 0x40);
        break;
    }
}

void func_002ADF30(void)
{
    if (g_battle_scene_context != 0) {
        battle_art_free_scene_tables();
        func_001FF108();
        func_002091F4();
        battle_scene_release_cached_resources();
        func_00205228();
        func_00204F2C();
        func_002057DC();
        resource_free(g_battle_scene_context);
        g_battle_scene_context = 0;
    }
}

void func_002ADF9C(u8 *obj) {
    const struct BodyActor *actor = (const struct BodyActor *)obj;
    f32 y = actor->x + 152.0f + actor->z + 38.0f;
    u8 *colors = &D_801D06F4[D_801CEAB0 * 6];
    f32 distance;
    f32 red;
    f32 green;
    f32 blue;
    CombatDrawCommand *gfx;
    if (y < 0.0f) {
        y = 0.0f;
    } else if (380.0f < y) {
        y = 380.0f;
    }
    distance = 380.0f - y;
    red = distance * (colors[3] - (f32)colors[0]) / 380.0f + colors[0];
    green = distance * (colors[4] - (f32)colors[1]) / 380.0f + colors[1];
    blue = distance * (colors[5] - (f32)colors[2]) / 380.0f + colors[2];
    gfx = g_display_list_cursor++;
    gfx->first = 0xFB000000;
    gfx->second = ((u32)red << 24) | (((u32)green & 0xFF) << 16) | (((u32)blue & 0xFF) << 8) | 1;
}

int func_002AE1A4(u8 class_id, BattleRosterRecord *actor)
{
    u8 member, primary_class, alternate_class;

    for (member = 0; member < 100; member++) {
        if (class_ids_are_equivalent(D_80193BD1[member][0], class_id) == 1) {
            break;
        }
    }
    if (member >= 100) {
        return 1;
    }
    primary_class = D_80193BD1[member][0];
    alternate_class = D_80193BD2[member][0];
    battle_roster_init_actor_from_army_member(actor, member);
    if (actor->equipment_slot_0 == 0) {
        actor->equipment_slot_0 = class_get_default_equipment_slot_0(primary_class, alternate_class);
    }
    if (actor->equipment_slot_1 == 0) {
        actor->equipment_slot_1 = class_get_default_equipment_slot_1(primary_class, alternate_class);
    }
    if (actor->equipment_slot_2 == 0) {
        actor->equipment_slot_2 = class_get_default_equipment_slot_2(primary_class, alternate_class);
    }
    if (actor->equipment_slot_3 == 0) {
        actor->equipment_slot_3 = class_get_default_equipment_slot_3(primary_class, alternate_class);
    }
    if (actor->equipment_slot_0 == 0xE9) {
        actor->equipment_slot_0 += actor->element;
    }
    if (actor->equipment_slot_1 == 0xE9) {
        actor->equipment_slot_1 += actor->element;
    }
    if (actor->equipment_slot_2 == 0xE9) {
        actor->equipment_slot_2 += actor->element;
    }
    if (actor->equipment_slot_3 == 0xE9) {
        actor->equipment_slot_3 += actor->element;
    }
    return 0;
}
