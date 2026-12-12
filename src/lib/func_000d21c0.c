#include "game/army_org.h"
#include "game/army_org_window_calls.h"
#include "game/army_org_list_cursor.h"
#include "game/class_field_lookups.h"
#include "game/character_record.h"

void func_0009a8bc(s32, s32, u8);
void func_000a0560(s32, s32, u8);

void func_000b851c(u16);
void func_000b4a70(s32);
void guTranslate(void *, float, float, float);
void func_000BA2C0(s32, s32);
u16 func_000c0a30(u8, u16, u8);
u8 *func_000b8e70(s32);
void func_000b8a94(void);
void func_000b1f4c(s32, u8, u8);
void func_000bc7e4(s32, s32);
s32 func_000c01dc(u8, u16, u8);
void func_000b876c(s16, s16, s8);
void func_000b89ec(void);
void func_000b9234(s32);
void func_000b4700(s16 *, s16 *, s16 *, s16 *);
void func_000b90e4(u8 *, ArmyOrgWindowCallback, s32, s32, s32, s32);
void func_000b3210(s32);
void func_000c8afc(s32);
s32 func_000b3448(u16);
void army_org_commit_squad(s32);
void func_000c8858(u16);
void func_000b1f24(u8, u8);
s32 func_000b246c(void);
void func_000c8438(u8);
void func_000b7c7c(u16, u16, u16);
void func_000ae30c(u16, u16, u16);
void func_000c4a40(void *, s32);
void func_000b7b5c(s32, s32, s32);
void func_000b74c4(void);
void func_000b4bb8(void);

extern u8 D_801939D4;
u16 func_000bc8b0(void);
u8 func_000c27bc(u8 *message);

extern u8 D_80190F81;

#define MENU g_army_org_workspace
#define FIELD(type, base, offset) (*(type *)((u8 *)(base) + (offset)))

void func_000d21c0(void)
{
    s16 window_x;
    s16 window_y;
    s16 window_w;
    s16 window_h;
    u8 selection_message;
    u8 slot_message;
    s16 selected_member;
    s16 phase;
    s16 current_member;
    u8 *window;
    u8 *workspace;
    s32 selection_result;
    s32 slot_result;
    s32 swap_result;
    s32 member_index;
    s32 message_code;
    s32 panel_mode;
    s32 keep_window;
    s32 skip_close;
    s32 check;
    u8 *member_flags;
    s32 selection;
    s32 list_mode;
    u16 transition;
    u16 transition_mode;
    u8 *state;
    u8 *panel;
    u8 slot_member;
    u8 message;
    CharacterRecord56 *character;
    ArmyOrgSquad *squad;

    phase = FIELD(s16, MENU, 0x122);
    switch (phase) {
    case 0:
        func_000b851c(0x1EU);
        if (ARMY_ORG_WORKSPACE->squad_count < 0x1D) {
            goto check_slots;
        }
        FIELD(s16, MENU, 0x122) = 99;
        func_000b4a70(0x4000B);
        return;
check_slots:
        if (func_000bc8b0() & 0xFFFF) {
            goto open_menu;
        }
        {
            u8 *menu = MENU;
            *(s16 *)(menu + 0x122) = 99;
            func_000b4a70(0x40011);
            return;
        }
open_menu:
        guTranslate(MENU + 0x1B0, 52.5f, -12.5f, 0.0f);
        FIELD(u16, MENU, 0x122)++;
        func_000b4a70(0x50000);
        return;

    case 1:
        FIELD(s16, MENU, 0x136) = 2;
        func_000BA2C0(0, 2);
        FIELD(s16, MENU, 0x130) = 2;
        FIELD(u16, MENU, 0x18C) = 0x1EU;
        func_000b851c(0x1EU);
        FIELD(u16, MENU, 0x122)++;
        /* fall through */
    case 2:
        func_000c0a30(0U, 0x160, 3);
        {
            u8 *current;
            u8 *next;
            current = MENU;
            FIELD(s8, current, 0x10A9) = 5;
            next = MENU;
            FIELD(s32, current, 0x10AC) = 0x309;
            FIELD(s16, current, 0x10C4) = 1;
            FIELD(s8, next, 0x9A) = 0;
        }
        if (func_000b8e70(0) == 0) {
            func_000b8a94();
        }
        func_000b1f4c(0, 0U, 2U);
        FIELD(u16, MENU, 0x122)++;
        func_000ae30c(0xA, 0, 0);
        return;

    case 3:
        if (!(D_800E8100 & 0x1000)) {
            goto check_member_cancel;
        }
        selected_member = FIELD(s16, MENU, 0x18A);
        if (selected_member == 0xFF) {
            goto reject_selection;
        }
        D_801939D4 = (u8) selected_member;
        panel = MENU + 0x610;
        panel_mode = 0;
        goto open_panel;
check_member_cancel:
        if (!(D_800E8100 & 0x4000)) {
            goto check_member_accept;
        }
        army_org_play_sound_effect(1);
        func_000bc7e4(0x80, 2);
        FIELD(s16, MENU, 0x122) = 99;
        return;
check_member_accept:
        if (!(D_800E8100 & 0x8000)) {
            goto move_list;
        }
        if (FIELD(u16, MENU, 0x134) != 2) {
            goto reject_selection;
        }
        selection = FIELD(u8, MENU, 0x18B);
        selection_result = func_000c01dc(selection, 0x160U, 3U);
        switch (selection_result) {
        case -1:
            army_org_play_sound_effect(6);
            ARMY_ORG_WORKSPACE->members[selection & 0xFF].flags = 1;
            {
                u8 *current;
                u8 *next;
                current = MENU;
                FIELD(s8, current, 0x9A) = 1;
                next = MENU;
                FIELD(u16, current, 0x19A) = 4U;
                FIELD(s8, next, 0x10A9) = 9;
            }
            FIELD(s8, MENU, 0x97) = 1;
            func_000b876c(0x11A, 0xB4, 1);
            {
                u8 *current;
                u8 *next;
                current = MENU;
                FIELD(s8, current, 0x10B9) = 5;
                next = MENU;
                FIELD(s32, current, 0x10BC) = 0x309;
                FIELD(s16, current, 0x10C6) = 1;
                FIELD(s16, next, 0x130) = 0x12;
            }
            func_000b93d4(0x12U, 0xAU, func_0009a8bc, 0x18, 0xD8, 0x20, 0xE0, 0x18, 0xA9, 0xB4, 0xE0);
            FIELD(s8, MENU, 0xA2) = 1;
            func_000b89ec();
            FIELD(u16, MENU, 0x122)++;
            func_000ae30c(0xA, 0, 0);
            return;
        case 10:
            func_000b4a70(0x40078);
            return;
        case 6:
        case 7:
        case 9:
            goto show_slot_error;
        default:
            return;
        }

    case 4:
        if (!(D_800E8100 & 0x1000)) {
            goto check_slot_cancel;
        }
        panel = MENU;
        if (FIELD(u16, panel, 0x18C) >= 0x80U) {
            goto reject_selection;
        }
        panel += 0x610;
        panel_mode = 0xA;
        goto open_panel;
check_slot_cancel:
        if (!(D_800E8100 & 0x4000)) {
            goto check_slot_accept;
        }
        army_org_play_sound_effect(1);
        {
            u8 *current;
            u8 *next;
            current = MENU;
            FIELD(s8, current, 0x10A9) = 5;
            next = MENU;
            FIELD(s32, current, 0x10AC) = 0x309;
            FIELD(s16, current, 0x10C4) = 1;
            FIELD(s8, next, 0x9A) = 0;
            {
                u8 *flags = MENU;
                FIELD(s16, next, 0x10C6) = 0;
                FIELD(s8, flags, 0x97) = 0;
            }
        }
        func_000b876c(0, 0, 0);
        FIELD(s16, MENU, 0x130) = 2;
        func_000b9234(0x12);
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        FIELD(u16, MENU, 0x122)--;
        func_000ae30c(0x11, 0, 0);
        return;
check_slot_accept:
        if (!(D_800E8100 & 0x8000)) {
            goto move_slot;
        }
        slot_result = func_000c01dc(FIELD(u8, MENU, 0x18B), 0x160U, 3U);
        if (slot_result >= 8) {
            goto check_slot_error;
        }
        if (slot_result >= 6) {
            goto show_slot_error;
        }
        if (slot_result == -1) {
            goto assign_member;
        }
        return;
check_slot_error:
        if (slot_result == 9) {
            goto show_slot_error;
        }
        return;
assign_member:
        army_org_play_sound_effect(6);
        workspace = MENU;
        selection = FIELD(u8, workspace, 0x18B);
        squad = &((ArmyOrgWorkspace *)workspace)->squads[FIELD(u16, workspace, 0x18C)];
        squad->members[FIELD(u16, workspace, 0x19A)] = selection;
        member_index = selection & 0xFF;
        squad->leader = (u8)FIELD(u16, MENU, 0x19A);
        member_flags = &((ArmyOrgWorkspace *)workspace)->members[member_index].flags;
        character = &g_player_character_records[member_index];
        func_000b876c(0, 0, 0);
        squad->field_1D = class_get_movement_type(character->record.primary_class_id,
            character->record.secondary_class_id);
        func_000bc7e4(0x80, 2);
        ARMY_ORG_WORKSPACE->members[0].flags = (u8)((D_80190F81 == 0) << 7);
        *member_flags = 0x82;
        selection = FIELD(u16, MENU, 0x18C);
        func_000b3210(selection);
        FIELD(s8, MENU, 0x9A) = 0;
        FIELD(s8, MENU, 0x10A9) = 0;
        FIELD(s16, MENU, 0x10C6) = 0;
        FIELD(s8, MENU, 0x10B9) = 0;
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        FIELD(u16, MENU, 0x122)++;
        func_000ae30c(0x11, 0, 0);
        return;
show_slot_error:
        func_000b4a70(0x4000F);
        return;
move_slot:
        func_000c8afc(FIELD(u16, MENU, 0x18C));
        goto update_cursor;

    case 5:
        if (FIELD(u8, MENU, 0x9E) == 0) {
            goto reset_lists;
        }
        FIELD(u8, MENU, 0x9E) = 0U;
        func_000b4a70(0x50001);
reset_lists:
        FIELD(s16, MENU, 0x136) = 0xC2;
        FIELD(s16, MENU, 0x130) = 0xD2;
        FIELD(s32, MENU, 0x10AC) = 0x309;
        FIELD(s16, MENU, 0x10C4) = 1;
        FIELD(u16, MENU, 0x122)++;
        return;

    case 6:
        if (!(D_800E8100 & 0x1000)) {
            goto check_list_cancel;
        }
        current_member = FIELD(s16, MENU, 0x18A);
        if (current_member == 0xFF) {
            goto reject_selection;
        }
        panel = MENU + 0x610;
        if (FIELD(u16, MENU, 0x134) < 2U) {
            goto reject_selection;
        }
        D_801939D4 = (u8) current_member;
        panel_mode = 0;
        goto open_panel;
check_list_cancel:
        if (!(D_800E8100 & 0x4000)) {
            goto check_list_accept;
        }
        army_org_play_sound_effect(1);
        FIELD(s8, MENU, 0x10A9) = 0;
        FIELD(s16, MENU, 0x10C4) = 0;
        FIELD(s16, MENU, 0x122) = 12;
        func_000b876c(0, 0, 0);
        if (func_000b3448(0x1EU) == 0) {
            goto done;
        }
        FIELD(u8, MENU, 0xA0) = (u8) (FIELD(u8, MENU, 0xA0) | 0x80);
        army_org_commit_squad(0x1E);
        squad = &ARMY_ORG_WORKSPACE->squads[30];
        D_801939D4 = squad->members[squad->leader];
        func_000b4a70(0x5001B);
        return;
check_list_accept:
        if (!(D_800E8100 & 0x8000)) {
            goto move_list;
        }
        list_mode = FIELD(u16, MENU, 0x134);
        if (list_mode != 1) {
            goto check_selection;
        }
        army_org_play_sound_effect(6);
        func_000b876c(0, 0, 0);
        FIELD(s16, MENU, 0x122) = 9;
        return;
check_selection:
        if (list_mode == 2) {
            check = func_000c01dc(FIELD(u8, MENU, 0x18B), 0x100U, 8U);
        } else {
            check = -1;
        }
        if (check == 9) {
            goto show_list_error;
        }
        if (check >= 0xA) {
            goto check_rejection;
        }
        if (check == -1) {
            goto open_slots;
        }
        return;
check_rejection:
        if (check == 0xA) {
            goto reject_selection;
        }
        return;
open_slots:
        army_org_play_sound_effect(6);
        {
            u8 *current;
            u8 *next;
            current = MENU;
            FIELD(s8, current, 0x9A) = 1;
            next = MENU;
            FIELD(u16, current, 0x19A) = 4U;
            FIELD(s32, next, 0x10BC) = 0x309;
            FIELD(s16, next, 0x10C6) = 1;
        }
        if (FIELD(u16, MENU, 0x134) != 0) {
            goto show_list_cursor;
        }
        FIELD(s16, MENU, 0x10C4) = 0;
        FIELD(s8, MENU, 0x10B9) = 2;
        func_000b876c(0, 0, 0);
        goto refresh_slots;
show_list_cursor:
        FIELD(s16, MENU, 0x136) = 2;
        FIELD(s16, MENU, 0x130) = 0x12;
        FIELD(s8, MENU, 0x10A9) = 9;
        func_000b876c(0x11A, 0xB4, 1);
        FIELD(s8, MENU, 0x10B9) = 0;
refresh_slots:
        FIELD(s8, MENU, 0xA2) = 1;
        func_000c8858(0x1EU);
        func_000b89ec();
        FIELD(u16, MENU, 0x122)++;
        func_000ae30c(0x11, 0, 0);
        return;
show_list_error:
        func_000b4a70(0x40073);
        return;
move_list:
        func_000b1f24(0U, 0U);
        return;

    case 7:
        if (D_800E8100 & 0x1000) {
            goto set_panel_mode;
        }
        if (!(D_800E8100 & 0x4000)) {
            goto check_new_slot;
        }
        army_org_play_sound_effect(1);
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        func_000b876c(0, 0, 0);
        FIELD(s8, MENU, 0x9A) = 0;
        FIELD(s8, MENU, 0x10A9) = 0;
        FIELD(s16, MENU, 0x10C6) = 0;
        FIELD(u16, MENU, 0x122) = 5;
        func_000ae30c(0x11, 0, 0);
        return;
check_new_slot:
        if (!(D_800E8100 & 0x8000)) {
            goto move_new_slot;
        }
        selection_message = 0;
        if (func_000c27bc(&selection_message)) {
            goto decode_message;
        }
        message = selection_message;
        goto check_message;
decode_message:
        if (!(selection_message & 0x80)) {
            goto accept_slot;
        }
        message_code = selection_message & 0xFF;
        switch (message_code) {
        case 0x80:
            selection_message = 0x59;
            break;
        case 0x81:
            selection_message = 0x75;
            break;
        default:
            goto show_mapped_message;
        }
show_mapped_message:
        message = selection_message;
        goto show_message;
accept_slot:
        army_org_play_sound_effect(0);
        FIELD(u16, MENU, 0x122)++;
        return;
move_new_slot:
        func_000c8afc(0x1E);
        if (FIELD(u16, MENU, 0x134) == 0) {
            goto done;
        }
update_cursor:
        if (func_000b246c() >= 0) {
            goto done;
        }
        func_000b1f24(0U, 1U);
        func_000c8438(FIELD(u8, MENU, 0x18D));
        return;

    case 8:
        keep_window = 0;
        func_000b7c7c(FIELD(u16, MENU, 0x18C), FIELD(u16, MENU, 0x19A), (u16) FIELD(s16, MENU, 0x18A));
        if (func_000b3448(FIELD(u16, MENU, 0x18C)) != 0) {
            goto check_window;
        }
        func_000b9234(0x12);
        FIELD(s16, MENU, 0x122) = 1;
        func_000b4a70(0x50000);
        goto check_result;
check_window:
        state = MENU;
        if (FIELD(u16, state, 0x182) != 0) {
            goto reset_selection;
        }
        keep_window = 1;
        FIELD(u16, state, 0x122)--;
        goto check_result;
reset_selection:
        func_000bc7e4(0x80, 2);
        ARMY_ORG_WORKSPACE->members[0].flags = (u8)((D_80190F81 == 0) << 7);
        state = MENU;
        FIELD(s16, state, 0x122) = 5;
check_result:
        skip_close = keep_window & 0xFF;
        if (skip_close != 0) {
            goto done;
        }
        FIELD(s8, MENU, 0x9A) = 0;
        FIELD(s8, MENU, 0x10A9) = 0;
        func_000b876c(0, 0, 0);
        FIELD(s8, MENU, 0x10B9) = 0;
        FIELD(s16, MENU, 0x10C6) = 0;
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        transition = 0x11;
        transition_mode = 0;
        goto apply_transition;

    case 9:
        FIELD(s8, MENU, 0x10A9) = 0;
        {
            u8 *current;
            u8 *next;
            current = MENU;
            FIELD(s8, current, 0x10B9) = 1;
            next = MENU;
            FIELD(s16, current, 0x10C4) = 0;
            FIELD(s32, next, 0x10BC) = 0x309;
            FIELD(s16, next, 0x10C6) = 1;
            FIELD(u16, next, 0x19A) = 4U;
        }
        func_000b876c(0, 0, 0);
        FIELD(s8, MENU, 0xA2) = 1;
        func_000b89ec();
        FIELD(u16, MENU, 0x122)++;
        func_000ae30c(0xA, 0, 0);
        return;

    case 10:
        if (D_800E8100 & 0x1000) {
            goto set_panel_mode;
        }
        if (!(D_800E8100 & 0x4000)) {
            goto check_swap;
        }
        army_org_play_sound_effect(1);
        FIELD(s8, MENU, 0x10B9) = 0;
        FIELD(s16, MENU, 0x10C6) = 0;
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        FIELD(u16, MENU, 0x122) = 5;
        func_000ae30c(0x11, 0, 0);
        return;
check_swap:
        if (!(D_800E8100 & 0x8000)) {
            goto move_swap_cursor;
        }
        slot_member = ARMY_ORG_WORKSPACE->squads[FIELD(u16, MENU, 0x18C)].members[FIELD(u16, MENU, 0x19A)];
        FIELD(s16, MENU, 0x18A) = (s16) slot_member;
        swap_result = func_000c01dc(slot_member, 0x80U, 0U);
        if (swap_result == -1) {
            goto start_swap;
        }
        if (swap_result == 8) {
            goto reject_selection;
        }
        return;
start_swap:
        army_org_play_sound_effect(6);
        {
            u8 *current;
            u8 *next;
            current = MENU;
            FIELD(s8, current, 0x9A) = 1;
            next = MENU;
            FIELD(u16, current, 0x19C) = FIELD(u16, current, 0x19A);
            FIELD(u16, next, 0x122)++;
        }
        return;

    case 11:
        if (!(D_800E8100 & 0x1000)) {
            goto check_swap_cancel;
        }
set_panel_mode:
        panel = MENU;
        panel_mode = 0xA;
        panel += 0x610;
open_panel:
        func_000c4a40(panel, panel_mode);
        transition = 0xD;
        transition_mode = 1;
apply_transition:
        func_000ae30c(transition, transition_mode, 0U);
        return;
check_swap_cancel:
        if (!(D_800E8100 & 0x4000)) {
            goto check_swap_accept;
        }
        army_org_play_sound_effect(1);
        goto end_swap;
check_swap_accept:
        if (!(D_800E8100 & 0x8000)) {
            goto move_swap_cursor;
        }
        if (func_000c27bc(&slot_message)) {
            goto swap_members;
        }
        message = slot_message;
check_message:
        if (message != 0) {
            goto show_message;
        }
reject_selection:
        army_org_play_sound_effect(7);
        return;
show_message:
        func_000b4a70(message | 0x40000);
        return;
swap_members:
        army_org_play_sound_effect(0);
        func_000b7b5c(FIELD(u16, MENU, 0x18C), FIELD(u16, MENU, 0x19C), FIELD(u16, MENU, 0x19A));
end_swap:
        FIELD(s8, MENU, 0x9A) = 0;
        FIELD(u16, MENU, 0x122)--;
        return;
move_swap_cursor:
        func_000c8afc(0x1E);
        return;

    case 12:
        FIELD(u8, MENU, 0xA0) = (u8) (FIELD(u8, MENU, 0xA0) & 0x7F);
        func_000b851c(0x1EU);
        FIELD(s16, MENU, 0x122) = 99;
        /* fall through */
    case 99:
        {
            u8 *menu = MENU;
            u16 *cursor = (u16 *)(menu + 0x134);
            if (cursor[2] == 0) {
                cursor[2] = 2;
                cursor[0] = 2;
                cursor[3] = *(u16 *)(menu + 0x186);
                func_000b1f4c(0, 0, 2);
            } else if (cursor[2] == 1) {
                u16 row;
                if (*(s32 *)(menu + 0x5D4) >= 7) {
                    row = *(u16 *)(menu + 0x186) + 6;
                } else {
                    row = *(u16 *)(menu + 0x186);
                }
                cursor[3] = row;
                cursor[2] = 2;
                cursor[0] = 2;
                func_000b1f4c(0, 0, 2);
            }
        }
        func_000b74c4();
        func_000b9234(0x12);
        func_000b4bb8();
        /* fall through */
    default:
        break;
    }
done:
    return;
}
