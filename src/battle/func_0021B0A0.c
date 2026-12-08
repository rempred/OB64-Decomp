#include "game/battle_scene_steps.h"
#include "game/cutscene_panels.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"

typedef float f32;

s32 func_0020BFE4(void);
void *battle_roster_lookup_actor(unsigned int index);

extern u8 *g_battle_scene_context;
extern s32 D_801CE8C4;
extern u16 g_player_soldier_hp_table[];
extern u16 D_8019532C[];

void func_0021B0A0(void)
{
    f32 camera_step;
    Panel *panel_b;
    Panel *panel_c;
    Panel *panel_a;
    s32 squad_source_index;
    s32 actor_index;
    s32 uses_army_roster;
    u8 army_member_index;
    u8 scenario_member_index;
    u8 timer_b;
    u8 timer_c;
    u8 timer_a;
    void *scene_ctx_b;
    void *scene_ctx_c;
    void *scene_ctx_a;
    BattleRosterRecord *actor;
    u16 *army_special_member_hp;
    u16 *scenario_special_member_hp;

    actor_index = 0;
    army_special_member_hp = g_player_soldier_hp_table;
    scenario_special_member_hp = D_8019532C;
    do {
        actor = battle_roster_lookup_actor(actor_index);
        if ((actor != 0) && (battle_actor_has_flag_12(actor) == 0) &&
            (actor->member_index != 0)) {
            if (battle_actor_is_side_zero(actor) != 0) {
                squad_source_index = *(u8 *)0x801976DC;
                uses_army_roster = squad_source_index < 0x1E;
            } else {
                squad_source_index = *(u8 *)0x801976E8;
                uses_army_roster = squad_source_index < 0x1E;
            }
            if (uses_army_roster != 0) {
                army_member_index = actor->member_index;
                if (army_member_index < 0x64U) {
                    *(u16 *)((s8 *)((army_member_index * 0x38) + 0x80190000) + 0x3BD8) =
                        actor->hp;
                } else {
                    army_special_member_hp[army_member_index] =
                        actor->hp;
                }
            } else {
                scenario_member_index = actor->member_index;
                if (scenario_member_index < 0x64U) {
                    *(u16 *)((s8 *)((scenario_member_index * 0x34) + 0x80190000) + 0x5578) =
                        actor->hp;
                } else {
                    scenario_special_member_hp[scenario_member_index] =
                        actor->hp;
                }
            }
        }
        actor_index += 1;
    } while (actor_index < 0x14);

    scene_ctx_a = g_battle_scene_context;
    timer_a = *(u8 *)((s8 *)scene_ctx_a + 0x5744);
    if (timer_a != 0) {
        *(u8 *)((s8 *)scene_ctx_a + 0x5744) = timer_a - 1;
    } else {
        panel_a = *(Panel **)((s8 *)scene_ctx_a + 0x5748);
        if (panel_a != 0) {
            func_000521fc(panel_a);
            *(s32 *)((s8 *)g_battle_scene_context + 0x5748) = 0;
        }
    }

    scene_ctx_b = g_battle_scene_context;
    timer_b = *(u8 *)((s8 *)scene_ctx_b + 0x5745);
    if (timer_b != 0) {
        *(u8 *)((s8 *)scene_ctx_b + 0x5745) = timer_b - 1;
    } else {
        panel_b = *(Panel **)((s8 *)scene_ctx_b + 0x574C);
        if (panel_b != 0) {
            func_000521fc(panel_b);
            *(s32 *)((s8 *)g_battle_scene_context + 0x574C) = 0;
        }
    }

    scene_ctx_c = g_battle_scene_context;
    timer_c = *(u8 *)((s8 *)scene_ctx_c + 0x57D0);
    if (timer_c != 0) {
        *(u8 *)((s8 *)scene_ctx_c + 0x57D0) = timer_c - 1;
    } else {
        panel_c = *(Panel **)((s8 *)scene_ctx_c + 0x57D4);
        if (panel_c != 0) {
            func_000521fc(panel_c);
            *(s32 *)((s8 *)g_battle_scene_context + 0x57D4) = 0;
        }
    }

    if (D_801CE8C4 != 0) {
        if (func_0020BFE4() != 0) {
            camera_step = 1.0f;
        } else {
            camera_step = 1.6f;
        }
    } else {
        camera_step = 0.0f;
    }
    func_0021AE6C(camera_step, 0);
}
