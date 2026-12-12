#include "common/types.h"
#include "game/battle_clash.h"
#include "game/character_record.h"
#include "game/map_unit.h"
#include "game/ovl03_terrain_height.h"
#include "game/sound_channel_table.h"
#include "game/sound_channel.h"
#include "game/stage_map_camera.h"
#include "game/stage_map_events.h"
#include "game/stage_map_site.h"
#include "game/stage_site.h"
#include "game/unit_cleanup.h"

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

extern u8 overlay_a_bss_start[];
extern u8 overlay_a_bss_end[];
extern u8 overlay_a_icache_text_start[];
extern u8 overlay_a_icache_data_start[];
extern u8 overlay_a_dcache_data_start[];
extern u8 overlay_a_dcache_bss_start[];
extern u8 overlay_a_dma_rom_start[];
extern u8 overlay_a_dma_rom_end[];
extern u8 overlay_a_dma_text_start[];
extern u8 overlay_b_bss_start[];
extern u8 overlay_b_bss_end[];
extern u8 overlay_b_icache_text_start[];
extern u8 overlay_b_icache_data_start[];
extern u8 overlay_b_dcache_data_start[];
extern u8 overlay_b_dcache_bss_start[];
extern u8 overlay_b_dma_rom_start[];
extern u8 overlay_b_dma_rom_end[];
extern u8 overlay_b_dma_text_start[];
extern u8 overlay_c_bss_start[];
extern u8 overlay_c_bss_end[];
extern u8 overlay_c_icache_text_start[];
extern u8 overlay_c_icache_data_start[];
extern u8 overlay_c_dcache_data_start[];
extern u8 overlay_c_dcache_bss_start[];
extern u8 overlay_c_dma_rom_start[];
extern u8 overlay_c_dma_rom_end[];
extern u8 overlay_c_dma_text_start[];
extern u8 D_800EB0DC[];
extern u8 D_8018F481;
extern void *volatile D_8018F58C;
extern u32 g_player_goth;
extern f32 D_801F0D80;
extern u8 D_801F0DE0[];
extern s32 D_801F0DE8;
extern u8 D_801F365D;
extern f32 D_801F369C;
extern s32 D_8021C744;
extern u32 *D_801F0D28;
extern u32 *D_801F0D2C;
extern u16 D_801952A4;
extern s32 D_801F1070;
extern u8 D_8018F481_check1;
extern CharacterRecord56 D_80193BC0_copy[];
extern CharacterRecord D_80195560_copy[];
extern u8 D_801975DA;
extern u16 g_stage_clock_hour;
extern u8 g_stage_clock_minute;
extern u8 D_801F0E0C;
extern u8 D_801F0E0D;

extern void func_0002de50(u32 rom_address, u8 *destination, u32 bytes);
extern void func_0005c090(s32, s32);
extern s32 func_0005c110(s32);
extern void func_00121DA8(RuntimeUnit *unit);
extern void func_00127154(s32, s32, s32);
extern s32 stage_site_sum_liberated_base(void);
extern s32 func_00130C2C(void);
extern void func_00130E60(u16, u8);
extern void func_800EA6C8(SoundChannel *);
extern void memset_00023780(void *, s32);
extern void os_inval_dcache(void *, s32);
extern void os_inval_icache(void *, s32);

static s32 stage_site_is_hq_liberated(void);
s32 stage_is_protagonist_alive(void);
static s32 func_00139D74(void);

s32 func_001390F0(void) {
    f32 position[3];
    f32 event_position[3];
    f32 denominator;
    f32 y_delta;
    f32 negative_offset;
    f32 positive_offset;
    f32 x_delta;
    f32 x_base;
    f32 y_base;
    f32 zero_float;
    s32 site_index;
    s32 timer_step;
    u32 event_state;
    s32 eligibility;
    s32 signed_invalid;
    s8 *slot_unit_ptr;
    s32 slot_val;
    u16 *slot_timer_ptr;
    s32 slot_check;
    u16 stage_reward_id;
    u32 new_money;
    u32 slot_idx;
    u32 *money;
    BattleSoldierPool *reward_pair;
    u8 *slot_flag_ptr;
    s32 bonus_soldiers;
    s32 total_soldiers, soldier_limit;
    u8 dispatch_stage;
    u32 event_dispatch_index;
    s32 member_count;
    u8 stage_id;
    u8 defeat_mode;
    u8 victory_mode;
    MapUnit *leader_unit;
    s8 *event_owner;
    u8 *state_base;
    u16 invalid_timer;

    if (*(s32 *)0x801F3610 != 0 && *(s32 *)0x801F0DE0 != 0) {
        goto check_defeat;
    }
    if (*(u8 *)0x801F365D & 2) {
        goto check_defeat;
    }
    stage_id = *(u8 *)0x8018F481;
    if (stage_id == 2) {
        if (func_0005c110(0) == 0) {
            goto scan_slots;
        }
        if ((g_map_unit_ptrs[30]->flags & 0x11) != 0x10) {
            goto scan_slots;
        }
        leader_unit = g_map_unit_ptrs[30];
        leader_unit->eset_node_id = 1;
        func_00121DA8((RuntimeUnit *)leader_unit);
        os_inval_icache(overlay_a_icache_text_start, overlay_a_icache_data_start - overlay_a_icache_text_start);
        os_inval_dcache(overlay_a_dcache_data_start, overlay_a_dcache_bss_start - overlay_a_dcache_data_start);
        func_0002de50((u32)overlay_a_dma_rom_start, overlay_a_dma_text_start,
            (u32)overlay_a_dma_rom_end - (u32)overlay_a_dma_rom_start);
        if (&overlay_a_bss_start[0] != &overlay_a_bss_end[0]) {
            memset_00023780(overlay_a_bss_start, overlay_a_bss_end - overlay_a_bss_start);
        }
        func_802173B0(0);
        if (!(*(u16 *)0x801952C8 & 2)) {
            return 1;
        }
        member_count = *(u8 *)0x801952C1;
        if (member_count == 0) {
            return 1;
        }
        for (slot_idx = 0; (s32)slot_idx < (s32)*(u8 *)0x801952C1; slot_idx++) {
            u8 *member = (u8 *)*(s32 *)0x801952C4 + slot_idx;
            s32 member_id = *member;
            if (member_id >= 0) {
                func_001072B8(g_map_unit_ptrs[member_id]);
                func_00127154(0x1E, member_id, 0);
            }
        }
        return 1;
    }
    if (stage_id == 0xD && func_0005c110(0x11) == 0) {
        if (func_0005c110(0xE) != 0) {
            goto scan_slots;
        }
        if (!(*(u16 *)0x801F0EBA & 8)) {
            goto scan_slots;
        }
        x_delta = *(f32 *)0x801F0DA0;
        x_base = *(f32 *)0x801F0D98;
        x_delta -= x_base;
        x_delta *= 217.0f;
        denominator = 256.0f;
        x_delta /= denominator;

        y_base = *(f32 *)0x801F0D9C;
        y_delta = (*(f32 *)0x801F0DA4 - y_base) * 153.0f / denominator;
        x_base += x_delta;
        y_base += y_delta;
    } else {
        if (*(u8 *)0x8018F481 != 0x11 || func_0005c110(0x11) != 0 ||
            func_0005c110(0xF) != 0 || !(*(u16 *)0x801951CC & 2) ||
            *(s32 *)0x801F0DFC != 0) {
            goto scan_slots;
        }
        x_delta = *(f32 *)0x801F0DA0;
        x_base = *(f32 *)0x801F0D98;
        x_delta -= x_base;
        x_delta *= 145.0f;
        denominator = 256.0f;
        x_delta /= denominator;

        y_base = *(f32 *)0x801F0D9C;
        y_delta = (*(f32 *)0x801F0DA4 - y_base) * 32.0f / denominator;
        x_base += x_delta;
        y_base += y_delta;
    }
    position[0] = x_base;
    position[2] = y_base;
    position[1] = func_000F315C(*(u8 *)0x800E7AB9, x_base, y_base);
    func_0010D484(position[0], position[1], position[2], D_8018F58C, 0x2A);
    D_801F365D = (u8)(D_801F365D | 1);
    return 1;
scan_slots:
    if (*(void **)0x801F3610 != 0) {
        goto check_defeat;
    }
    state_base = D_801F0DE0;
    if (*(s32 *)state_base != 0) {
        goto check_defeat;
    }
    if (*(void **)0x801F0DFC != 0) {
        goto check_defeat;
    }
    slot_idx = 0;
    signed_invalid = -1;
    invalid_timer = 0xFFFF;
    negative_offset = -0.8f;
    positive_offset = 0.8f;
    slot_flag_ptr = state_base + 0x272;
    event_state = (u32)(state_base + 0x262);
    slot_timer_ptr = (u16 *)event_state;
    slot_unit_ptr = (s8 *)(state_base + 0x259);
scan_slot:
    slot_val = *slot_unit_ptr;
    if (slot_val == signed_invalid) {
        goto next_slot;
    }
    slot_check = *(s32 *)(0x801F0CB0 + (slot_val * 4));
    state_base = *(u8 **)0x801F361C;
    state_base += ((MapUnit *)slot_check)->map_cell;
    slot_val = *state_base;
    slot_check = *slot_flag_ptr;
    if (slot_check != slot_val) {
        goto clear_slot;
    }
    slot_check = *slot_timer_ptr;
    timer_step = (*(u8 *)0x800E9C13 + 1) * 2;
    *slot_timer_ptr = ((s32) slot_check < timer_step)
        ? 0
        : (slot_val = slot_check - timer_step);
    if (*slot_timer_ptr != 0) {
        goto next_slot;
    }
    zero_float = 0.0f;
    D_801F369C = zero_float;
    D_801F0D80 = zero_float;
    *slot_unit_ptr = signed_invalid;
    *slot_timer_ptr = invalid_timer;
    *slot_flag_ptr = 0;
    func_00139DC0(slot_idx, event_position);
    func_0010D484(event_position[0], event_position[1], event_position[2], D_8018F58C, 0x2C);
    event_owner = *(s8 **)0x801AB850;
    (*(u32 *)((s8 *)event_state + (-0x23E))) = slot_idx;
    event_owner[4] = 0;

    dispatch_stage = *(u8 *)0x8018F481;
    event_dispatch_index = dispatch_stage - 0x27;
    switch (event_dispatch_index) {
    case 0:
        *(s32 *)0x801F0E00 = slot_idx + 1;
        goto reset_offset;
    case 8:
    case 9:
    case 21:
    case 22: {
        s32 dispatch_word;

        switch (slot_idx) {
        case 0:
            *(s32 *)0x801F0E00 = 4;
            goto reset_offset;
        case 1:
            dispatch_word = 5;
            goto set_negative_offset;
        case 2:
            dispatch_word = 7;
            goto set_positive_offset;
        case 3:
            *(s32 *)0x801F0E00 = 6;
            goto reset_offset;
        case 4:
            dispatch_word = 8;
        set_negative_offset:
            *(s32 *)0x801F0E00 = dispatch_word;
            *(f32 *)0x801F0D80 = negative_offset;
            goto event_started;
        case 5:
            dispatch_word = 0xA;
        set_positive_offset:
            *(s32 *)0x801F0E00 = dispatch_word;
            *(f32 *)0x801F0D80 = positive_offset;
            goto event_started;
        case 6:
            *(s32 *)0x801F0E00 = 9;
            goto reset_offset;
        default:
            goto event_started;
        }
    }
    case 12: {
        /* Define the shared result before either test to preserve the retail
         * return-value sets on the two half-unit paths. */
        s32 result;
        *(s32 *)0x801F0E00 = slot_idx + 0xB;
        result = 1;
        if (slot_idx == 0) {
            *(f32 *)0x801F0D80 = -0.5f;
            return result;
        }
        if (slot_idx == result) {
            *(f32 *)0x801F0D80 = 0.5f;
            return result;
        }
        break;
    }
    default:
        goto event_started;
    }
/* Keep this exit shared until late scheduling; a direct return gives the
 * bounds checks an earlier equivalent return stub instead of the retail one. */
reset_offset:
    *(f32 *)0x801F0D80 = 0.0f;
    goto event_started;
clear_slot:
    *slot_unit_ptr = signed_invalid;
    *slot_timer_ptr = invalid_timer;
    *slot_flag_ptr = 0;
next_slot:
    slot_flag_ptr += 1;
    slot_timer_ptr += 1;
    slot_idx += 1;
    slot_unit_ptr += 1;
    if ((s32)slot_idx < 8) {
        goto scan_slot;
    }
check_defeat:
    defeat_mode = *(u8 *)0x801F1037;
    event_state = 0;
    if (defeat_mode != 1) {
        if (defeat_mode != 2) {
            goto check_defeat_result;
        }
        event_state = (0 - (func_00139D74() == 0)) & 3;
    }
    if (stage_site_is_hq_liberated() == 0) {
        event_state = 2;
    }
    if (stage_is_protagonist_alive() == 0) {
        event_state = 1;
    }
check_defeat_result:
    if (event_state != 0) {
        if (event_state == 1) {
            os_inval_icache(overlay_b_icache_text_start, overlay_b_icache_data_start - overlay_b_icache_text_start);
            os_inval_dcache(overlay_b_dcache_data_start, overlay_b_dcache_bss_start - overlay_b_dcache_data_start);
            func_0002de50((u32)overlay_b_dma_rom_start, overlay_b_dma_text_start,
                (u32)overlay_b_dma_rom_end - (u32)overlay_b_dma_rom_start);
            if (&overlay_b_bss_start[0] != &overlay_b_bss_end[0]) {
                memset_00023780(overlay_b_bss_start, overlay_b_bss_end - overlay_b_bss_start);
            }
            *(s32 *)0x801F0DE0 = 0x1C;
            *(s32 *)0x801F0DE8 = -1;
            D_801F365D = (u8)(D_801F365D | 1);
        } else {
            if (event_state == 2) {
                func_0012EA80(-1, position);
            } else if (event_state == 3) {
                func_0012EA80(func_00130C2C(), position);
            } else {
                goto finish_defeat;
            }
            func_0010D484(position[0], position[1], position[2], D_8018F58C, 0x29);
        }
    finish_defeat:
        func_0005c090(0x21, 1);
        D_801F365D = (u8)(D_801F365D & 0xFD);
        return 1;
    }

    victory_mode = *(u8 *)0x801F1036;
    switch (victory_mode) {
    case 1:
        event_state = stage_is_boss_defeated();
        break;
    case 2:
        if (*(u8 *)0x801F0FDE == 0) {
            event_state = 1;
        }
        break;
    }
    if (func_0005c110(0x11) != 0) {
        return 0;
    }
    eligibility = (*(u8 *)0x8018F481 != 0x3F) & (event_state != 0);
    if (eligibility == 0) {
        goto no_event;
    }
    func_0005c090(0x21, 1);
    site_index = func_00130C2C();
    if (site_index != -1) {
        s32 site_offset = site_index * sizeof(StageSiteRecord);
        ((StageSiteRecord *)(site_offset + 0x801951CC))->flags =
            (((StageSiteRecord *)(site_offset + 0x801951CC))->flags & 0xFFFB) | 2;
    }
    os_inval_icache(overlay_c_icache_text_start, overlay_c_icache_data_start - overlay_c_icache_text_start);
    os_inval_dcache(overlay_c_dcache_data_start, overlay_c_dcache_bss_start - overlay_c_dcache_data_start);
    func_0002de50((u32)overlay_c_dma_rom_start, overlay_c_dma_text_start,
        (u32)overlay_c_dma_rom_end - (u32)overlay_c_dma_rom_start);
    if (&overlay_c_bss_start[0] != &overlay_c_bss_end[0]) {
        memset_00023780(overlay_c_bss_start, overlay_c_bss_end - overlay_c_bss_start);
    }
    stage_reward_id = *(u16 *)0x801936B8;
    *(s8 *)0x8021C74C = 1;
    if (stage_reward_id != 0) {
        *(u16 *)0x8021C740 = stage_reward_id;
    } else {
        *(u16 *)0x8021C740 = *(u16 *)0x801936BA;
    }
    {
        s32 amount;
        s32 threshold_value;
        s32 base_value;
        *(u8 *)0x8021C748 = stage_site_calc_bonus_soldiers();
        amount = stage_site_sum_liberated_base();
        threshold_value = *(u8 *)0x801936A9;
        base_value = *(u16 *)(0x801E7E1A + (*(u8 *)0x8018F481 * 0xC));
        if (threshold_value < 50) {
            D_8021C744 = (((50 - threshold_value) > 0 ? (50 - threshold_value) : (threshold_value - 50)) * amount / 25) + base_value;
        } else {
            D_8021C744 = (((threshold_value - 50) > 0 ? (threshold_value - 50) : (50 - threshold_value)) * amount / 50) + base_value;
        }
    }
    if (*(u8 *)0x8018F481 != 0x36) {
        money = &g_player_goth;
        new_money = *money + *(s32 *)0x8021C744;
        *money = new_money;
        if (new_money > 0x98967FU) {
            *money = 0x98967F;
        }
        func_00130E60(*(u16 *)0x8021C740, 0);
    }
    *(u16 *)0x801936B8 = 0;
    soldier_limit = 200;
    if (*(u8 *)0x8018F481 != 0x36) {
        reward_pair = &g_player_soldier_pool;
        total_soldiers = reward_pair->total_count;
        bonus_soldiers = *(u8 *)0x8021C748;
        /* Keep the byte view in this comparison and the integer view below.
         * Earlier commoning otherwise reuses the comparison subtraction. */
        if ((soldier_limit - (u8)total_soldiers) < (s32)bonus_soldiers) {
            s32 reserve;
            reserve = g_player_soldier_pool.reserve_count;
            reserve += soldier_limit - total_soldiers;
            reward_pair->total_count = 0xC8;
            g_player_soldier_pool.reserve_count = reserve;
        } else {
            reward_pair->total_count = total_soldiers + bonus_soldiers;
            g_player_soldier_pool.reserve_count += bonus_soldiers;
        }
    }
    {
        u8 flags;
        u8 *final_state;
        s32 final_word;
        flags = D_801F365D;
        final_state = D_800EB0DC;
        final_word = *(s32 *)final_state;
        *(s32 *)D_801F0DE0 = 0x1B;
        D_801F0DE8 = -1;
        D_801F365D = (u8)(flags | 1);
        if (final_word != 0xB) {
            func_800EA6B0((SoundChannel *)(final_state - 0x2C), 0xA, 0xA);
        }
        if (D_8018F481 != 0x36) {
            return 1;
        }
        func_800EA6C8((SoundChannel *)(final_state - 0x2C));
    }
event_started:
    return 1;
no_event:
    return 0;
}

s32 stage_is_boss_defeated(void)
{
    u32 stage = D_8018F481;
    u32 *unit;

    if (stage == 0x2D || stage == 0x2E) {
        /* KMC reuses the stage test register for the first unit flag. */
        stage = *D_801F0D28;
        stage &= 0x10;
        if (stage) {
            return 0;
        }
        unit = D_801F0D2C;
    } else {
        if ((u8)stage == 8 && (D_801952A4 & 2)) {
            return 1;
        }
        unit = D_801F0D28;
    }
    if (*unit & 0x10) {
        return 0;
    }
    return 1;
}

static s32 stage_site_is_hq_liberated(void) {
    s32 i;
    for (i = 0; i < D_801F1070; i++) {
        u16 f = g_stage_site_records[i].flags;
        if (f & 0x10) {
            if (!(f & 2)) {
                break;
            }
            return 1;
        }
    }
    return 0;
}

s32 stage_is_protagonist_alive(void) {
    s32 r = 0;
    if (D_80193BC0_copy[1].record.hp != 0) {
        u32 v = D_80193BC0_copy[1].record.status_flags & 4;
        r = v == 0;
    }
    if (r == 1 && D_8018F481_check1 == 4) {
        r = 0;
        if (D_80195560_copy[D_801975DA].hp != 0) {
            u32 v = D_80195560_copy[D_801975DA].status_flags & 4;
            r = v == 0;
        }
    }
    return r;
}

static s32 func_00139D74(void) {
    return g_stage_clock_hour * 60 + g_stage_clock_minute < D_801F0E0C * 60 + D_801F0E0D;
}
