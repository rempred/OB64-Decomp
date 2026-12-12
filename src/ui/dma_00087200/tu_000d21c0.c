#include "common/bcopy.h"
#include "game/army_org.h"
#include "game/army_org_list_checks.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_window.h"
#include "game/army_org_window_calls.h"
#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/menu_cursor_stack.h"

extern u8 D_801939D4;
extern u8 D_80190F81;
extern u8 D_801939D5;

void func_0009a8bc(s32 unused, s32 window_address, u8 page);
void func_000a0560(s32 unused, s32 window_address, u8 page);
void func_000b851c(u16 squad);
void func_000b4a70(s32 message);
void guTranslate(void *matrix, float x, float y, float z);
void func_000BA2C0(s32 type, s32 mode);
u8 *func_000b8e70(s32 id);
void func_000b8a94(void);
void func_000bc7e4(s32 clear, s32 keep);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000b89ec(void);
void func_000b9234(s32 id);
void func_000b4700(s16 *x, s16 *y, s16 *w, s16 *h);
void func_000b90e4(u8 *slot, ArmyOrgWindowCallback draw, s32 left, s32 top, s32 right, s32 bottom);
void func_000b3210(s32);
void func_000c8afc(s32 selection);
s32 func_000b3448(u16 squad);
void army_org_commit_squad(s32 selected);
void func_000c8858(u16 squad);
void func_000b1f24(u8 first, u8 second);
s32 func_000b246c(void);
void func_000c8438(u8);
void func_000b7c7c(u16 squad, u16 slot, u16 replacement);
void func_000c4a40(void *object, s32 request);
void func_000b7b5c(s32 squad, s32 from, s32 to);
void func_000b74c4(void);
void func_000b4bb8(void);
u16 func_000bc8b0(void);
u8 func_000c27bc(u8 *message);
void func_000bc828(s32 clear, s32 keep);
void func_000b78ac(u16 squad);
s32 army_org_find_squad_legion(s32 squad);
u8 func_000bbb9c(u8 legion);
s32 func_000bd26c(s32 legion);
s32 func_000bd318(s32 legion);
void army_org_compact_squad_order(void);
void army_org_compact_legion_order(void);
void func_000badd4(void);
u16 func_000bacec(void);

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

static inline s16 eligible_slot(u8 id) { return (id >= 100u) & (id != 255u); }

void func_000d31d0(void) {
    u8 *message_menu;

    u8 *window;
    s16 bounds[4];
    u8 sp28;
    u8 sp29;
    u8 *phase_owner;
    u8 *transition_menu;
    s32 temp_v1_14;
    s16 temp_v1_320;
    s16 var_v0_175;
    s16 var_v0_40;
    s16 var_v0_84;
    s32 temp_a0_485;
    s32 temp_s0_811;
    s32 temp_s0_892;
    s32 temp_v0_1113;
    s32 temp_v0_367;
    s32 var_a0_38;
    s32 var_a1_158;
    s32 var_a1_460;
    s32 var_s0_865;
    s32 var_s2_853;
    u8 phase_changed;
    s32 var_v1_184;
    s32 var_v1_409;
    s32 var_v1_679;
    u16 temp_a0_56;
    u16 temp_a1_852;
    u16 temp_a3_706;
    u16 temp_s0_479;
    u16 temp_v1_151;
    u16 temp_v1_386;
    u16 var_a0_169;
    u16 var_a0_846;
    u16 var_a1_848;
    u16 *temp_s0_15;
    u8 *var_a0_154;
    u8 temp_a0_718;
    u8 shared_member;
    u8 temp_v0_1110;
    u8 temp_v0_787;
    u8 var_v0_641;
    void *temp_a1_715;
    void *temp_s1_901;

    temp_v1_14 = (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122)));
    temp_s0_15 = (u16 *)(g_army_org_workspace + 0x134);
    if ((u32) temp_v1_14 >= 0x64U) {
        goto block_162;
    }
    switch (temp_v1_14) {
    case 0x0: goto case_1_0x0;
    case 0x1: goto case_1_0x1;
    case 0x2: goto case_1_0x2;
    case 0x3: goto case_1_0x3;
    case 0x4: goto case_1_0x4;
    case 0x5: goto case_1_0x5;
    case 0x6: goto case_1_0x6;
    case 0x7: goto case_1_0x7;
    case 0x8: goto case_1_0x8;
    case 0x9: goto case_1_0x9;
    case 0xA: goto case_1_0xA;
    case 0xB: goto case_1_0xB;
    case 0xC: goto case_1_0xC;
    case 0xD: goto case_1_0xD;
    case 0xE: goto case_1_0xE;
    case 0xF: goto case_1_0xF;
    case 0x10: goto case_1_0x10;
    case 0x11: goto case_1_0x11;
    case 0x63: goto case_1_0x63;
    case 0x12: goto case_1_0x12;
    case 0x13: goto case_1_0x13;
    case 0x14: goto case_1_0x14;
    case 0x15: goto case_1_0x15;
    case 0x16: goto case_1_0x16;
    case 0x17: goto case_1_0x17;
    case 0x18: goto case_1_0x18;
    case 0x19: goto case_1_0x19;
    case 0x1A: goto case_1_0x1A;
    case 0x1B: goto case_1_0x1B;
    case 0x1C: goto case_1_0x1C;
    case 0x1D: goto case_1_0x1D;
    case 0x1E: goto case_1_0x1E;
    case 0x1F: goto case_1_0x1F;
    case 0x20: goto case_1_0x20;
    case 0x21: goto case_1_0x21;
    case 0x22: goto case_1_0x22;
    case 0x23: goto case_1_0x23;
    case 0x24: goto case_1_0x24;
    case 0x25: goto case_1_0x25;
    case 0x26: goto case_1_0x26;
    case 0x27: goto case_1_0x27;
    case 0x28: goto case_1_0x28;
    case 0x29: goto case_1_0x29;
    case 0x2A: goto case_1_0x2A;
    case 0x2B: goto case_1_0x2B;
    case 0x2C: goto case_1_0x2C;
    case 0x2D: goto case_1_0x2D;
    case 0x2E: goto case_1_0x2E;
    case 0x2F: goto case_1_0x2F;
    case 0x30: goto case_1_0x30;
    case 0x31: goto case_1_0x31;
    case 0x32: goto case_1_0x32;
    case 0x33: goto case_1_0x33;
    case 0x34: goto case_1_0x34;
    case 0x35: goto case_1_0x35;
    case 0x36: goto case_1_0x36;
    case 0x37: goto case_1_0x37;
    case 0x38: goto case_1_0x38;
    case 0x39: goto case_1_0x39;
    case 0x3A: goto case_1_0x3A;
    case 0x3B: goto case_1_0x3B;
    case 0x3C: goto case_1_0x3C;
    case 0x3D: goto case_1_0x3D;
    case 0x3E: goto case_1_0x3E;
    case 0x3F: goto case_1_0x3F;
    case 0x40: goto case_1_0x40;
    case 0x41: goto case_1_0x41;
    case 0x42: goto case_1_0x42;
    case 0x43: goto case_1_0x43;
    case 0x44: goto case_1_0x44;
    case 0x45: goto case_1_0x45;
    case 0x46: goto case_1_0x46;
    case 0x47: goto case_1_0x47;
    case 0x48: goto case_1_0x48;
    case 0x49: goto case_1_0x49;
    case 0x4A: goto case_1_0x4A;
    case 0x4B: goto case_1_0x4B;
    case 0x4C: goto case_1_0x4C;
    case 0x4D: goto case_1_0x4D;
    case 0x4E: goto case_1_0x4E;
    case 0x4F: goto case_1_0x4F;
    case 0x50: goto case_1_0x50;
    case 0x51: goto case_1_0x51;
    case 0x52: goto case_1_0x52;
    case 0x53: goto case_1_0x53;
    case 0x54: goto case_1_0x54;
    case 0x55: goto case_1_0x55;
    case 0x56: goto case_1_0x56;
    case 0x57: goto case_1_0x57;
    case 0x58: goto case_1_0x58;
    case 0x59: goto case_1_0x59;
    case 0x5A: goto case_1_0x5A;
    case 0x5B: goto case_1_0x5B;
    case 0x5C: goto case_1_0x5C;
    case 0x5D: goto case_1_0x5D;
    case 0x5E: goto case_1_0x5E;
    case 0x5F: goto case_1_0x5F;
    case 0x60: goto case_1_0x60;
    case 0x61: goto case_1_0x61;
    case 0x62: goto case_1_0x62;
    }
case_1_0x0:
    guTranslate(g_army_org_workspace + 0x1B0, 52.5f, -12.5f, 0.0f);
    func_000b851c(0x1EU);
    var_a0_38 = 0x5000A;
    message_menu = g_army_org_workspace;
    var_v0_40 = *(u16 *)(message_menu + 0x122) + 1;
    goto block_112;
case_1_0x1:
    {u8 *menu = g_army_org_workspace, *active;
    menu[0x14D] = 2U;
    active = g_army_org_workspace;
    *(u16 *)(menu+0x136) = 0xCU;
    *(u16 *)(active+0x130) = 0xC;}
    func_000BA2C0(0, 3);
    temp_a0_56 = (*(u16 *)((s8 *)(g_army_org_workspace) + (0x186)));
    if ((s16)temp_a0_56 <= 0) {
        goto block_6;
    }
    if ((s16)temp_a0_56 % 2 != 1) {
        goto block_6;
    }
    (*(u16 *)((s8 *)(g_army_org_workspace) + (0x186))) = (u16) (temp_a0_56 - 1);
block_6:
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x97))) = 1;
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x609))) = 0;
    phase_owner = g_army_org_workspace;
    *(s16 *)(phase_owner + 0x122) = 3;
    goto case_1_0x3;
case_1_0x2:
    {u8 *menu = g_army_org_workspace, *active;
    menu[0x14D] = 2U;
    active = g_army_org_workspace;
    *(u16 *)(menu+0x136) = 0xCU;
    *(u16 *)(active + 0x156) = 0;
    *(u16 *)(active+0x130) = 0xC;}
    func_000BA2C0(0, 3);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x609))) = 0;
    phase_owner = g_army_org_workspace;
    var_v0_84 = *(u16 *)(phase_owner + 0x122) + 1;
block_8:
    *(s16 *)(phase_owner + 0x122) = var_v0_84;
case_1_0x3:
    if (func_000b8e70(0) != 0) {
        goto block_11;
    }
    func_000b8a94();
block_11:
    if (func_000b8e70(0x12) != 0) {
        goto block_134;
    }
    func_000b94b0(0x12U, 0xAU, func_0009a8bc, 0x18, 0xA9, 0xB4, 0xE0);
    goto block_134;
case_1_0x4:
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    func_000c0a30(1U, 9, 0);
    goto block_129;
case_1_0x5:
    if (!(D_800E8100 & 0x1000)) {
        goto block_17;
    }
    temp_v1_151 = (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)));
    if (temp_v1_151 >= 0x80U) {
        goto block_154;
    }
    D_801939D5 = (u8) temp_v1_151;
    var_a0_154 = g_army_org_workspace + 0x610;
    var_a1_158 = 2;
    goto block_146;
block_17:
    if (!(D_800E8100 & 0x4000)) {
        goto block_19;
    }
    army_org_play_sound_effect(1);
    func_000bc828(0x80, 2);
    func_000b9234(0x12);
    *(s16 *)(g_army_org_workspace + 0x122) = 99;
    func_000ae30c(10, 0, 0);
    return;
block_19:
    if (!(D_800E8100 & 0x8000)) {
        goto block_29;
    }
    var_v1_184 = func_000bfeec((*(u8 *)((s8 *)(g_army_org_workspace) + (0x18D))), 9U, 0U);
    if (var_v1_184 == 1) {
        goto block_28;
    }
    if (var_v1_184 >= 2) {
        goto block_24;
    }
    if (var_v1_184 == -1) {
        goto block_26;
    }
    return;
block_24:
    if (var_v1_184 == 4) {
        goto block_154;
    }
    return;
block_26:
    army_org_play_sound_effect(6);
    func_000bc828(0x80, 2);
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (s16) ((u16) (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) + 1);
    if ((*(u8 *)((s8 *)(g_army_org_workspace) + (0x9E))) == 0) {
        goto block_162;
    }
    (*(u8 *)((s8 *)(g_army_org_workspace) + (0x9E))) = 0U;
    func_000b4a70(0x50001);
    return;
block_28:
    func_000b4a70(0x40053);
    return;
block_29:
    func_000b1f24(0U, 0U);
    return;
case_1_0x6:
    {
        u8 *menu = g_army_org_workspace;
        u16 y = *(u16 *)(menu + 0x136);
        u16 last, first;
        u8 *active;
        menu[0x16D] = menu[0x14D];
        active = g_army_org_workspace;
        *(u16 *)(menu+0x156) = y;
        last = *(u16 *)(active+0x13A);
        first = *(u16 *)(active+0x134);
        *(u16 *)(active+0x136) = 210;
        active[0x14D] = 0;
        *(u16 *)(active+0x15A) = last;
        *(u16 *)(active+0x158) = first;
        *(u16 *)(active+0x154) = first;
    }
    func_000BA2C0(0, 2);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x609))) = 3;
    func_000b876c(0x1E, 0x8C, 1);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x97))) = 1;
    (*(u16 *)((s8 *)(g_army_org_workspace) + (0x186))) = 0U;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x130))) = 0xD2;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (s16) ((u16) (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) + 1);
    return;
case_1_0x7:
    (*(s32 *)((s8 *)(g_army_org_workspace) + (0x10AC))) = 0x309;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C4))) = 1;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x130))) = 0xD2;
    (*(u16 *)((s8 *)(g_army_org_workspace) + (0x136))) = 0xD2U;
    if ((s16) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x186))) >= 0) {
        goto block_33;
    }
    (*(u16 *)((s8 *)(g_army_org_workspace) + (0x186))) = 0U;
block_33:
    func_000b1f4c(0, 0U, 2U);
    func_000b851c(0x1EU);
    memcpy(g_army_org_workspace + (((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) * 0x36) + 0x117C), g_army_org_workspace + 0x17D0, 0x36U);
    func_000c0a30(0U, 0x100, 8);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    goto block_129;
case_1_0x8:
    if (!(D_800E8100 & 0x1000)) {
        goto block_38;
    }
    temp_v1_320 = (*(s16 *)((s8 *)(g_army_org_workspace) + (0x18A)));
    if (temp_v1_320 == 0xFF) {
        goto block_154;
    }
    var_a0_154 = g_army_org_workspace + 0x610;
    if ((u16) *temp_s0_15 < 2U) {
        goto block_154;
    }
    shared_member = temp_v1_320; D_801939D4 = shared_member;
    var_a1_158 = 0;
    goto block_146;
block_38:
    if (!(D_800E8100 & 0x4000)) {
        goto block_40;
    }
    army_org_play_sound_effect(1);
    army_org_commit_squad((s32) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))));
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C4))) = 0;
    func_000b876c(0, 0, 0);
    func_000bc7e4(0x80, 0);
    goto block_124;
block_40:
    if (!(D_800E8100 & 0x8000)) {
        goto block_65;
    }
    temp_v0_367 = func_000bfeec((*(u8 *)((s8 *)(g_army_org_workspace) + (0x18D))), ((0 - (*temp_s0_15 != 1)) & 9) | 8, 0U);
    if (temp_v0_367 == 1) {
        goto block_62;
    }
    if (temp_v0_367 >= 2) {
        goto block_45;
    }
    if (temp_v0_367 == -1) {
        goto block_47;
    }
    return;
block_45:
    if (temp_v0_367 == 4) {
        goto block_91;
    }
    return;
block_47:
    temp_v1_386 = *temp_s0_15;
    if (temp_v1_386 != 1) {
        goto block_49;
    }
    army_org_play_sound_effect(6);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = 0xF;
    return;
block_49:
    shared_member = (*(u8 *)((s8 *)(g_army_org_workspace) + (0x18B)));
    if (temp_v1_386 == 0) {
        goto block_51;
    }
    var_v1_409 = func_000c01dc(shared_member, 0x100U, 8U);
    goto block_52;
block_51:
    var_v1_409 = -1;
block_52:
    if (var_v1_409 == 9) {
        goto block_61;
    }
    if (var_v1_409 >= 0xA) {
        goto block_56;
    }
    if (var_v1_409 == -1) {
        goto block_58;
    }
    return;
block_56:
    if (var_v1_409 == 0xA) {
        goto block_154;
    }
    return;
block_58:
    if ((u16) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) >= 0x80U) {
        goto block_91;
    }
    army_org_play_sound_effect(6);
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) != 2) {
        goto block_129;
    }
    ARMY_ORG_WORKSPACE->members[shared_member].flags = 1;
    goto block_129;
block_61:
    func_000b4a70(0x40073);
    return;
block_62:
    var_a1_460 = 0x56;
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) != 2) {
        goto block_64;
    }
    var_a1_460 = 0x53;
block_64:
    func_000b4a70(var_a1_460 | 0x40000);
    return;
block_65:
    func_000b1f24(0U, 0U);
    if (func_000b246c() >= 0) {
        goto block_162;
    }
    temp_s0_479 = (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)));
    func_000b1f4c(1, 0U, 1U);
    temp_a0_485 = temp_s0_479 & 0xFFFF;
    if (temp_a0_485 == (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)))) {
        goto block_162;
    }
    army_org_commit_squad(temp_a0_485);
    func_000b851c(0x1EU);
    memcpy(g_army_org_workspace + (((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) * 0x36) + 0x117C), g_army_org_workspace + 0x17D0, 0x36U);
    return;
case_1_0x9:
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 9;
    {
        u8 *p = g_army_org_workspace;
        u8 *q;
        p[0x9A] = 1;
        q = g_army_org_workspace;
        *(s32 *)(p + 0x10BC) = 0x309;
        *(s16 *)(p + 0x10C6) = 1;
        *(u16 *)(q + 0x19A) = 4U;
        *(s32 *)(q + 0x10BC) = 0x309;
        *(s16 *)(q + 0x10C6) = 1;
        if (*(u16 *)(q + 0x182) == 0) {
            q[0x10A9] = 0;
            (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C4))) = 0;
            (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10B9))) = 2;
            func_000c0a30(0U, 9, 0);
            func_000b876c(0, 0, 0);
        } else {
            *(s16 *)(q + 0x130) = 0x12;
            q[0x10B9] = 0;
            func_000b876c(0x11A, 0xB4, 1);
        }
    }
    phase_owner = g_army_org_workspace;
    *(u16 *)(phase_owner + 0x136) = 0x12U;
    phase_owner[0xA2] = 1;
    func_000c8858(0x1EU);
    goto block_133;
case_1_0xA:
    if (D_800E8100 & 0x1000) {
        goto block_145;
    }
    if (D_800E8100 & 0x4000) {
        goto block_75;
    }
    goto block_77;
block_75:
    army_org_play_sound_effect(1);
    window = func_000b8e70(0);
    func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
    func_000b9234(2);
    func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
    func_000b78ac((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))));
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    (*(s32 *)((s8 *)(g_army_org_workspace) + (0x10AC))) = 0x309;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C4))) = 1;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C6))) = 0;
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    func_000b876c(0x20, 0x8C, 1);
    *(s16 *)(g_army_org_workspace + 0x122) = 7;
    func_000ae30c(17, 0, 0);
    return;
block_77:
    if (!(D_800E8100 & 0x8000)) {
        goto block_95;
    }
    sp28 = 0;
    var_v1_184 = func_000bfeec((*(u8 *)((s8 *)(g_army_org_workspace) + (0x18D))), 9U, 0U);
    if (var_v1_184 == 1) {
        goto block_92;
    }
    if (var_v1_184 >= 2) {
        goto block_24;
    }
    if (var_v1_184 != -1) {
        goto block_162;
    }
    if (func_000c27bc(&sp28)) {
        goto block_83;
    }
    var_v0_641 = sp28;
    goto test_message;
block_83:
    if (sp28 & 0x80) {
        switch (sp28) {
        case 0x80:
            sp28 = 0x59;
            break;
        case 0x81:
            sp28 = 0x75;
            break;
        }
        var_v0_641 = sp28;
        goto block_155;
    }
block_90:
    if ((u16) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) < 0x80U) {
        (*(u16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (u16) ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x122))) + 1);
        return;
    }
block_91:
    func_000b4a70(0x40063);
    return;
block_92:
    var_v1_679 = 0x56;
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) == 0) {
        goto block_94;
    }
    var_v1_679 = 0x53;
block_94:
    func_000b4a70(var_v1_679 | 0x40000);
    return;
block_95:
    func_000c8afc(0x1E);
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) == 0) {
        goto block_162;
    }
    if (func_000b246c() >= 0) {
        goto block_162;
    }
    func_000b1f24(0U, 1U);
    return;
case_1_0xB:
    temp_a3_706 = (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)));
    temp_a1_715 = g_army_org_workspace + (((temp_a3_706 & 0xFFFF) * 0x36) + 0x117C);
    temp_a0_718 = (*(u8 *)((s8 *)((temp_a1_715 + (*(u16 *)((s8 *)(g_army_org_workspace) + (0x19A))))) + (4)));
    phase_changed = 0;
    if ((temp_a0_718 != 0xFF) & ((*(u8 *)((s8 *)((temp_a1_715 + (*(u8 *)((s8 *)(temp_a1_715) + (3))))) + (4))) == temp_a0_718)) {
        if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) != 0) {
            goto block_106;
        }
        if (((*(u8 *)((s8 *)(temp_a1_715) + (1))) & 8)) {
            u8 slot = army_org_find_squad_legion(temp_a3_706 & 0xFF);
            if (ARMY_ORG_WORKSPACE->legions[slot].squads[0] == (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)))) {
                (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (s16) ((u16) (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) + 1);
                func_000b4a70(0x4002B);
                phase_changed = 1;
            }
        }
        if ((u8)phase_changed != 0) {
            goto block_162;
        }
        army_org_play_sound_effect(0);
        var_a0_38 = 0x4002C;
        message_menu = g_army_org_workspace;
        var_v0_40 = *(u16 *)(message_menu + 0x122) + 1;
        goto block_112;
    }
block_105:
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) == 0) {
        goto block_108;
    }
block_106:
    if ((*(s16 *)((s8 *)(g_army_org_workspace) + (0x18A))) != 0) {
        goto block_108;
    }
    army_org_play_sound_effect(0);
    *(s16 *)(g_army_org_workspace + 0x122) = 13;
    return;
block_108:
    temp_v0_787 = (*(u8 *)((s8 *)((temp_a1_715 + (*(u16 *)((s8 *)(g_army_org_workspace) + (0x19A))))) + (4)));
    if (!(eligible_slot(temp_v0_787))) goto block_113;
    if (!(army_org_is_legion_commander_squad((*(u8 *)((s8 *)(g_army_org_workspace) + (0x18D)))) & 0xFF)) {
        goto block_113;
    }
    temp_s0_811 = (func_000bbb9c(army_org_find_squad_legion((s32) (*(u8 *)((s8 *)(g_army_org_workspace) + (0x18D)))) & 0xFF) & 0xFF) - 1;
    if (temp_s0_811 != (army_org_count_squad_soldier_slots((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)))) & 0xFF)) {
        goto block_113;
    }
    message_menu = g_army_org_workspace;
    var_a0_38 = 0x40059;
    var_v0_40 = 0xA;
block_112:
    *(s16 *)(message_menu+0x122) = var_v0_40;
    func_000b4a70(var_a0_38);
    return;
block_113:
    army_org_play_sound_effect(0);
    *(s16 *)(g_army_org_workspace + 0x122) = 13;
    return;
case_1_0xC:
    if ((*(u8 *)((s8 *)(g_army_org_workspace) + (0x9B))) != 0) {
        goto block_117;
    }
    (*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) = (u8) ((*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) | 0x80);
block_116:
    transition_menu = g_army_org_workspace;
write_failure_phase:
    *(s16 *)(transition_menu + 0x122) = 13;
    return;
block_117:
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = 0xA;
    var_a0_846 = 0xA;
    var_a1_848 = 0;
    goto block_147;
case_1_0xD:
    temp_a1_852 = (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)));
    var_s2_853 = 0;
    {
        u8 *ws = g_army_org_workspace;
        u32 off = (u32)temp_a1_852 * 0x36;
        shared_member = ws[0x18B];
        var_s0_865 = 0;
        if (((u8 *)((u32)ws + off))[0x117D] & 8) {
            var_s0_865 = 1;
            var_s2_853 = army_org_find_squad_legion(temp_a1_852 & 0xFF) & 0xFF;
        }
    }
block_120:
    func_000b7c7c((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))), (*(u16 *)((s8 *)(g_army_org_workspace) + (0x19A))), shared_member & 0xFF);
    memcpy(g_army_org_workspace + (((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) * 0x36) + 0x117C), g_army_org_workspace + 0x17D0, 0x36U);
    if (!(var_s0_865 & 0xFF)) {
        goto block_122;
    }
    temp_s0_892 = var_s2_853 & 0xFFFF;
    temp_s1_901 = g_army_org_workspace + ((temp_s0_892 * 0xE) + 0x10D4);
    (*(s8 *)((s8 *)(temp_s1_901) + (0xA))) = func_000bd26c(temp_s0_892);
    (*(s8 *)((s8 *)(temp_s1_901) + (0xB))) = func_000bd318(temp_s0_892);
block_122:
    if (func_000b3448((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)))) != 0) {
        goto block_125;
    }
    window = func_000b8e70(0);
    func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
    func_000b9234(2);
    func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    func_000b78ac((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))));
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    {
        u8 *p = g_army_org_workspace;
        u8 *q;
        p[0x9A] = 0;
        q = g_army_org_workspace;
        *(s16 *)(p + 0x10C4) = 0;
        *(s16 *)(p + 0x10C6) = 0;
        q[0x97] = 1;
    }
    func_000b876c(0, 0, 0);
    func_000bc7e4(0x80, 0);
    army_org_compact_squad_order();
    army_org_compact_legion_order();
    func_000badd4();
    func_000bacec();
    (*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) = (u8) ((*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) & 0x7F);
block_124:
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = 2;
    return;
block_125:
    if ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x182))) == 0) {
        goto block_127;
    }
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    goto block_129;
block_127:
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = 0xA;
    return;
block_129:
block_130:
    (*(u16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (u16) ((*(u16 *)((s8 *)(g_army_org_workspace) + (0x122))) + 1);
    return;
case_1_0xE:
    window = func_000b8e70(0);
    func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
    func_000b9234(2);
    func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x10C6))) = 0;
    func_000b876c(0x1E, 0x8C, 1);
    (*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) = (u8) ((*(u8 *)((s8 *)(g_army_org_workspace) + (0xA0))) & 0x7F);
    *(s16 *)(g_army_org_workspace + 0x122) = 7;
    func_000ae30c(17, 0, 0);
    return;
case_1_0xF:
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x10A9))) = 0;
    {
        u8 *p = g_army_org_workspace;
        u8 *q;
        p[0x10B9] = 1;
        q = g_army_org_workspace;
        *(s16 *)(p + 0x10C4) = 0;
        *(s32 *)(q + 0x10BC) = 0x309;
        *(s16 *)(q + 0x10C6) = 1;
        *(u16 *)(q + 0x19A) = 4U;
    }
    func_000b876c(0, 0, 0);
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0xA2))) = 1;
block_133:
    func_000b89ec();
block_134:
    var_v0_175 = *(u16 *)(g_army_org_workspace + 0x122) + 1;
    var_a0_169 = 10;
block_135:
    *(s16 *)(g_army_org_workspace + 0x122) = var_v0_175;
finish_transition:
    func_000ae30c(var_a0_169, 0, 0);
    return;
case_1_0x10:
    if (D_800E8100 & 0x1000) {
        goto block_145;
    }
    if (!(D_800E8100 & 0x4000)) {
        goto block_139;
    }
    army_org_play_sound_effect(1);
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = 0xE;
    return;
block_139:
    if (!(D_800E8100 & 0x8000)) {
        goto block_158;
    }
    {
        u8 *ws = g_army_org_workspace;
        u32 base = (u32)ws + (u32)(*(u16 *)(ws + 0x18C)) * 0x36;
        temp_v0_1110 = *(u8 *)(base + (*(u16 *)(ws + 0x19A)) + 0x1180);
    }
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x18A))) = (s16) temp_v0_1110;
    temp_v0_1113 = func_000c01dc(temp_v0_1110, 0x80U, 0U);
    if (temp_v0_1113 == -1) {
        goto block_143;
    }
    if (temp_v0_1113 == 8) {
        goto block_154;
    }
    return;
block_143:
    army_org_play_sound_effect(6);
    {
        u8 *p = g_army_org_workspace;
        u8 *q;
        u16 slot;
        p[0x9A] = 1;
        slot = *(u16 *)(p + 0x19A);
        q = g_army_org_workspace;
        *(u16 *)(p + 0x19C) = slot;
        *(s16 *)(q + 0x122) = *(u16 *)(q + 0x122) + 1;
    }
    return;
case_1_0x11:
    if (!(D_800E8100 & 0x1000)) {
        goto block_148;
    }
block_145:
    func_000c4a40(g_army_org_workspace + 0x610, 0xA);
    goto block_146_after;
block_146:
    func_000c4a40(var_a0_154, var_a1_158);
block_146_after:
    var_a0_846 = 0xD;
    var_a1_848 = 1;
block_147:
    func_000ae30c(var_a0_846, var_a1_848, 0U);
    return;
block_148:
    if (!(D_800E8100 & 0x4000)) {
        goto block_150;
    }
    army_org_play_sound_effect(1);
    goto block_157;
block_150:
    if (!(D_800E8100 & 0x8000)) {
        goto block_158;
    }
    if (func_000c27bc(&sp29)) {
        goto block_156;
    }
    var_v0_641 = sp29;
test_message:
    if (var_v0_641 != 0) goto block_155;
block_154:
    army_org_play_sound_effect(7);
    return;
block_155:
    func_000b4a70(var_v0_641 | 0x40000);
    return;
block_156:
    army_org_play_sound_effect(0);
    func_000b7b5c((s32) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))), (s32) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x19C))), (s32) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x19A))));
    memcpy(g_army_org_workspace + (((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))) * 0x36) + 0x117C), g_army_org_workspace + 0x17D0, 0x36U);
block_157:
    (*(s8 *)((s8 *)(g_army_org_workspace) + (0x9A))) = 0;
    (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) = (s16) ((u16) (*(s16 *)((s8 *)(g_army_org_workspace) + (0x122))) - 1);
    return;
block_158:
    func_000c8afc(0x1E);
    return;
case_1_0x63:
    if (func_000b3448((*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C)))) == 0) {
        goto block_161;
    }
    army_org_commit_squad((s32) (*(u16 *)((s8 *)(g_army_org_workspace) + (0x18C))));
block_161:
    func_000b4bb8();
case_1_0x12:
case_1_0x13:
case_1_0x14:
case_1_0x15:
case_1_0x16:
case_1_0x17:
case_1_0x18:
case_1_0x19:
case_1_0x1A:
case_1_0x1B:
case_1_0x1C:
case_1_0x1D:
case_1_0x1E:
case_1_0x1F:
case_1_0x20:
case_1_0x21:
case_1_0x22:
case_1_0x23:
case_1_0x24:
case_1_0x25:
case_1_0x26:
case_1_0x27:
case_1_0x28:
case_1_0x29:
case_1_0x2A:
case_1_0x2B:
case_1_0x2C:
case_1_0x2D:
case_1_0x2E:
case_1_0x2F:
case_1_0x30:
case_1_0x31:
case_1_0x32:
case_1_0x33:
case_1_0x34:
case_1_0x35:
case_1_0x36:
case_1_0x37:
case_1_0x38:
case_1_0x39:
case_1_0x3A:
case_1_0x3B:
case_1_0x3C:
case_1_0x3D:
case_1_0x3E:
case_1_0x3F:
case_1_0x40:
case_1_0x41:
case_1_0x42:
case_1_0x43:
case_1_0x44:
case_1_0x45:
case_1_0x46:
case_1_0x47:
case_1_0x48:
case_1_0x49:
case_1_0x4A:
case_1_0x4B:
case_1_0x4C:
case_1_0x4D:
case_1_0x4E:
case_1_0x4F:
case_1_0x50:
case_1_0x51:
case_1_0x52:
case_1_0x53:
case_1_0x54:
case_1_0x55:
case_1_0x56:
case_1_0x57:
case_1_0x58:
case_1_0x59:
case_1_0x5A:
case_1_0x5B:
case_1_0x5C:
case_1_0x5D:
case_1_0x5E:
case_1_0x5F:
case_1_0x60:
case_1_0x61:
case_1_0x62:
block_162:
    return;
}

void func_000d43d4(void) {
    g_army_org_workspace[0x10B9] = 2;
    (*(s32 *)((u8 *)(g_army_org_workspace) + (0x10BC))) = 0x309;
    (*(s16 *)((u8 *)(g_army_org_workspace) + (0x10C6))) = 1;
}
