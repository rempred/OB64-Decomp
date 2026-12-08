#include "common/bcopy.h"
#include "game/battle_clash.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"

void func_0020019C(void);
void func_0020BD5C(s32 selector);
s32 func_0020BFE4(void);
void func_002159D0(void);
void battle_roster_write_back_members(void);
void func_801EFAAC(void);
void *func_80070F30(u32 requested);
void *func_800712C4(void *pointer);

extern u16 D_800E8100;
extern u8 *g_battle_scene_context;
extern u8 *g_battle_command_stream;
extern u8 D_801CEAAB;
extern s8 D_801CEAAC;
extern s8 D_801CEAAD;
extern s8 D_801CEAAE;
extern u16 D_801D0758;
extern s16 D_801D075A;
extern s16 D_801D075C;
extern s16 D_801D075E;
extern s16 D_801D0760;

void func_00217BA8(void)
{
    s32 transition_frame;
    struct RosterRow *side0_leader;
    struct RosterRow *side1_leader;
    s32 frame_count;
    s32 hold_duration;
    u16 right_x;
    u16 left_x;
    u16 *timer_x;
    u8 fade_alpha;
    u8 saved_stream_byte;
    u8 state_byte_side0;
    u8 state_byte_side1;
    void *scene_ctx_fade;
    void *scene_ctx_slide;
    u8 *scene_ctx_copy;
    u8 *snapshot;
    void *scene_ctx_input;
    void *scene_ctx_alt;
    void *scene_ctx_side0;
    void *scene_ctx_side1;
    void *scene_ctx;
    void *state_slot;

    scene_ctx = g_battle_scene_context;
    if ((*(s32 *)((s8 *)(scene_ctx) + (0x6048))) == 0) {
        D_801D0758 = 0x143;
        D_801D075A = 0x10;
        D_801D075C = -0x83;
        D_801D075E = 0x98;
        D_801D0760 = 0;
        D_801CEAAB = 0;
        D_801CEAAE = 0;
        D_801CEAAD = 0;
        D_801CEAAC = 0;
        (*(u8 *)((s8 *)(scene_ctx) + (0x6089))) = 0U;
        g_battle_scene_context[0x608A] = 0U;
        side0_leader = battle_roster_find_first_side_zero_with_flag_9();
        if ((side0_leader != 0) && (battle_actor_has_flag_1(side0_leader) != 0)) {
            scene_ctx_side0 = g_battle_scene_context;
            (*(u8 *)((s8 *)(scene_ctx_side0) + (0x6089))) = (u8)((*(u8 *)((s8 *)(scene_ctx_side0) + (0x6089))) | 4);
        }
        side1_leader = battle_roster_find_first_side_one_with_flag_9();
        if ((side1_leader != 0) && (battle_actor_has_flag_1(side1_leader) != 0)) {
            scene_ctx_side1 = g_battle_scene_context;
            (*(u8 *)((s8 *)(scene_ctx_side1) + (0x608A))) = (u8)((*(u8 *)((s8 *)(scene_ctx_side1) + (0x608A))) | 4);
        }
    }
    frame_count = *(s32 *)(g_battle_scene_context + 0x6048);
    if (frame_count < 0x10) {
        D_801CEAAB = (u8)(frame_count * 0xC);
        goto block_23;
    }
    if (func_0020BFE4() != 0) {
        hold_duration = 0x3C;
    } else {
        hold_duration = 0x1E;
    }
    scene_ctx_slide = g_battle_scene_context;
    timer_x = &D_801D0758;
    left_x = *timer_x;
    left_x += 0xE;
    left_x -= *(s32 *)((s8 *)scene_ctx_slide + 0x6048);
    *timer_x = left_x;
    if ((s16)left_x < 0xAA) {
        *timer_x = 0xAAU;
    }
    right_x = D_801D075C;
    right_x -= 0xE;
    right_x += *(s32 *)((s8 *)scene_ctx_slide + 0x6048);
    D_801D075C = right_x;
    if ((s16)right_x >= 0x17) {
        D_801D075C = 0x16U;
    }
    transition_frame = hold_duration + 0x10;
    (*(s32 *)((s8 *)(scene_ctx_slide) + (0x604C))) = (s32)((*(s32 *)((s8 *)(scene_ctx_slide) + (0x604C))) | 1);
    if ((*(s32 *)((s8 *)(scene_ctx_slide) + (0x6048))) == transition_frame) {
        snapshot = func_80070F30(0x6094);
        scene_ctx_copy = g_battle_scene_context;
        /* Transfer experiment from 158E4: identical real operations in both
         * arms; the owner bit has no inferred meaning. Keep the owner read
         * after allocation.
         */
        if ((u32)scene_ctx_copy & 1) {
            *(s32 *)(g_battle_command_stream + 0x814) = 0;
            func_00023460(scene_ctx_copy, snapshot, 0x6094);
            saved_stream_byte = g_battle_command_stream[0x82E];
        } else {
            *(s32 *)(g_battle_command_stream + 0x814) = 0;
            func_00023460(scene_ctx_copy, snapshot, 0x6094);
            saved_stream_byte = g_battle_command_stream[0x82E];
        }
        func_801EFAAC();
        g_battle_command_stream[0x82E] = saved_stream_byte;
        func_00023460(snapshot + 0x1C4, g_battle_scene_context + 0x1C4, 0x1360);
        func_00023460(snapshot + 0x1524, g_battle_scene_context + 0x1524, 0x3C00);
        func_00023460(snapshot + 0x5124, g_battle_scene_context + 0x5124, 0x19C);
        func_00023460(snapshot + 0x52C0, g_battle_scene_context + 0x52C0, 0x400);
        *(s32 *)(g_battle_scene_context + 0x56C0) = *(s32 *)((s8 *)snapshot + 0x56C0);
        func_800712C4(snapshot);
        battle_roster_write_back_members();
        func_0020019C();
    }
    scene_ctx_fade = g_battle_scene_context;
    if (transition_frame < (*(s32 *)((s8 *)(scene_ctx_fade) + (0x6048)))) {
        fade_alpha = D_801CEAAB;
        (*(s32 *)((s8 *)(scene_ctx_fade) + (0x604C))) = (s32)((*(s32 *)((s8 *)(scene_ctx_fade) + (0x604C))) & ~1);
        D_801D0760 = 1;
        if (fade_alpha < 5U) {
            D_801CEAAB = 0U;
        } else {
            D_801CEAAB = (u8)(fade_alpha - 5);
        }
        if (D_801CEAAB == 0) {
            func_0020BD5C(1);
            return;
        }
        goto block_23;
    }
block_23:
    scene_ctx_input = g_battle_scene_context;
    if ((*(s32 *)((s8 *)(scene_ctx_input) + (0x6048))) >= 0x10) {
        if (D_800E8100 & 0x8010) {
            state_slot = scene_ctx_input + (*(u8 *)((s8 *)(scene_ctx_input) + (0x6072)));
            state_byte_side0 = (*(u8 *)((s8 *)(state_slot) + (0x606E)));
            if (((state_byte_side0 != 2) & (state_byte_side0 != 9)) && (g_battle_side0_source.squad_index < 0x1EU)) {
                (*(u8 *)((s8 *)(state_slot) + (0x606E))) = 1U;
                g_battle_scene_context[0x608B] = 0;
                goto block_31;
            }
        }
        if (D_800E8100 & 0x2020) {
            scene_ctx_alt = g_battle_scene_context;
            state_slot = scene_ctx_alt + (*(u8 *)((s8 *)(scene_ctx_alt) + (0x6072)));
            state_byte_side1 = (*(u8 *)((s8 *)(state_slot) + (0x606E)));
            if ((state_byte_side1 != 2) & (state_byte_side1 != 9)) {
                (*(u8 *)((s8 *)(state_slot) + (0x606E))) = 1U;
                g_battle_scene_context[0x608B] = 1;
block_31:
                func_002159D0();
            }
        }
    }
    *(s32 *)(g_battle_scene_context + 0x6048) = *(s32 *)(g_battle_scene_context + 0x6048) + 1;
}
