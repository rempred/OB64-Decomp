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

typedef struct {
    u8 reserved_00[0x97];
    s8 field_97;
    u8 reserved_98[2];
    s8 field_9A;
    u8 field_9B;
    u8 reserved_9C[2];
    u8 field_9E;
    u8 reserved_9F;
    u8 field_A0;
    u8 reserved_A1;
    s8 field_A2;
    u8 reserved_A3[0x122 - 0xA3];
    u16 phase;
    u8 reserved_124[0x130 - 0x124];
    s16 field_130;
    u8 reserved_132[2];
    ArmyOrgSelectionCursor lists[2];
    u8 reserved_174[0x182 - 0x174];
    u16 field_182;
    u8 reserved_184[2];
    u16 saved_row;
    u8 reserved_188[2];
    u16 member;
    u16 squad;
    u8 reserved_18E[0x19A - 0x18E];
    u16 formation_slot;
    u16 swap_slot;
    u8 reserved_19E[0x609 - 0x19E];
    s8 field_609;
    u8 reserved_60A[0x10A9 - 0x60A];
    s8 field_10A9;
    u8 reserved_10AA[2];
    s32 field_10AC;
    u8 reserved_10B0[9];
    s8 field_10B9;
    u8 reserved_10BA[2];
    s32 field_10BC;
    u8 reserved_10C0[4];
    s16 field_10C4;
    s16 field_10C6;
} SquadMenu;

#define SQUAD_MENU ((SquadMenu *)g_army_org_workspace)

/* Separate current and next pointers preserve the workspace reloads on KMC. */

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
    SquadMenu *state;
    u8 *panel;
    u8 slot_member;
    u8 message;
    CharacterRecord56 *character;
    ArmyOrgSquad *squad;

    phase = (s16)SQUAD_MENU->phase;
    switch (phase) {
    case 0:
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        if (ARMY_ORG_WORKSPACE->squad_count >= 0x1D) {
            SQUAD_MENU->phase = 99;
            func_000b4a70(0x4000B);
            return;
        }
        if (func_000bc8b0() == 0) {
            SQUAD_MENU->phase = 99;
            func_000b4a70(0x40011);
            return;
        }
        guTranslate(MENU + 0x1B0, 52.5f, -12.5f, 0.0f);
        SQUAD_MENU->phase++;
        func_000b4a70(0x50000);
        return;

    case 1:
        SQUAD_MENU->lists[0].active = 2;
        func_000BA2C0(0, 2);
        SQUAD_MENU->field_130 = 2;
        SQUAD_MENU->squad = ARMY_ORG_PLAYER_SQUAD_LIMIT;
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        SQUAD_MENU->phase++;
        /* fall through */
    case 2:
        func_000c0a30(0U, 0x160, 3);
        {
            SquadMenu *current;
            SquadMenu *next;
            current = SQUAD_MENU;
            current->field_10A9 = 5;
            next = SQUAD_MENU;
            current->field_10AC = 0x309;
            current->field_10C4 = 1;
            next->field_9A = 0;
        }
        if (func_000b8e70(0) == 0) {
            func_000b8a94();
        }
        func_000b1f4c(0, 0U, 2U);
        SQUAD_MENU->phase++;
        func_000ae30c(0xA, 0, 0);
        return;

    case 3:
        if (D_800E8100 & 0x1000) {
            selected_member = (s16)SQUAD_MENU->member;
            if (selected_member == ARMY_ORG_EMPTY_SLOT) {
                goto reject_selection;
            }
            D_801939D4 = (u8) selected_member;
            panel = MENU + 0x610;
            panel_mode = 0;
            goto open_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc7e4(0x80, 2);
            SQUAD_MENU->phase = 99;
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_list;
        }
        if (SQUAD_MENU->lists[0].page != 2) {
            goto reject_selection;
        }
        selection = (u8)SQUAD_MENU->member;
        selection_result = func_000c01dc(selection, 0x160U, 3U);
        switch (selection_result) {
        case -1:
            army_org_play_sound_effect(6);
            ARMY_ORG_WORKSPACE->members[selection & 0xFF].flags = 1;
            {
                SquadMenu *current;
                SquadMenu *next;
                current = SQUAD_MENU;
                current->field_9A = 1;
                next = SQUAD_MENU;
                current->formation_slot = 4U;
                next->field_10A9 = 9;
            }
            SQUAD_MENU->field_97 = 1;
            func_000b876c(0x11A, 0xB4, 1);
            {
                SquadMenu *current;
                SquadMenu *next;
                current = SQUAD_MENU;
                current->field_10B9 = 5;
                next = SQUAD_MENU;
                current->field_10BC = 0x309;
                current->field_10C6 = 1;
                next->field_130 = 0x12;
            }
            func_000b93d4(0x12U, 0xAU, func_0009a8bc, 0x18, 0xD8, 0x20, 0xE0, 0x18, 0xA9, 0xB4, 0xE0);
            SQUAD_MENU->field_A2 = 1;
            func_000b89ec();
            SQUAD_MENU->phase++;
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
        if (D_800E8100 & 0x1000) {
            panel = MENU;
            if (((SquadMenu *)panel)->squad >= 0x80U) {
                goto reject_selection;
            }
            panel += 0x610;
            panel_mode = 0xA;
            goto open_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            {
                SquadMenu *current;
                SquadMenu *next;
                current = SQUAD_MENU;
                current->field_10A9 = 5;
                next = SQUAD_MENU;
                current->field_10AC = 0x309;
                current->field_10C4 = 1;
                next->field_9A = 0;
                {
                    SquadMenu *flags = SQUAD_MENU;
                    next->field_10C6 = 0;
                    flags->field_97 = 0;
                }
            }
            func_000b876c(0, 0, 0);
            SQUAD_MENU->field_130 = 2;
            func_000b9234(0x12);
            window = func_000b8e70(0);
            func_000b4700(&window_x, &window_y, &window_w, &window_h);
            func_000b9234(2);
            func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
            SQUAD_MENU->phase--;
            func_000ae30c(0x11, 0, 0);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_slot;
        }
        slot_result = func_000c01dc((u8)SQUAD_MENU->member, 0x160U, 3U);
        if (slot_result < 8) {
            if (slot_result >= 6) {
                goto show_slot_error;
            }
            if (slot_result == -1) {
                goto assign_member;
            }
            return;
        }
        if (slot_result == 9) {
            goto show_slot_error;
        }
        return;
assign_member:
        army_org_play_sound_effect(6);
        workspace = MENU;
        selection = (u8) ((SquadMenu *)workspace)->member;
        squad = &((ArmyOrgWorkspace *)workspace)->squads[((SquadMenu *)workspace)->squad];
        squad->members[((SquadMenu *)workspace)->formation_slot] = selection;
        member_index = selection & 0xFF;
        squad->leader = (u8)SQUAD_MENU->formation_slot;
        member_flags = &((ArmyOrgWorkspace *)workspace)->members[member_index].flags;
        character = &g_player_character_records[member_index];
        func_000b876c(0, 0, 0);
        squad->field_1D = class_get_movement_type(character->record.primary_class_id,
            character->record.secondary_class_id);
        func_000bc7e4(0x80, 2);
        ARMY_ORG_WORKSPACE->members[0].flags = (u8)((D_80190F81 == 0) << 7);
        *member_flags = 0x82;
        selection = SQUAD_MENU->squad;
        func_000b3210(selection);
        SQUAD_MENU->field_9A = 0;
        SQUAD_MENU->field_10A9 = 0;
        SQUAD_MENU->field_10C6 = 0;
        SQUAD_MENU->field_10B9 = 0;
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        SQUAD_MENU->phase++;
        func_000ae30c(0x11, 0, 0);
        return;
show_slot_error:
        func_000b4a70(0x4000F);
        return;
move_slot:
        func_000c8afc(SQUAD_MENU->squad);
        goto update_cursor;

    case 5:
        if (SQUAD_MENU->field_9E != 0) {
            SQUAD_MENU->field_9E = 0U;
            func_000b4a70(0x50001);
        }
        SQUAD_MENU->lists[0].active = 0xC2;
        SQUAD_MENU->field_130 = 0xD2;
        SQUAD_MENU->field_10AC = 0x309;
        SQUAD_MENU->field_10C4 = 1;
        SQUAD_MENU->phase++;
        return;

    case 6:
        if (D_800E8100 & 0x1000) {
            current_member = (s16)SQUAD_MENU->member;
            if (current_member == 0xFF) {
                goto reject_selection;
            }
            panel = MENU + 0x610;
            if (SQUAD_MENU->lists[0].page < 2U) {
                goto reject_selection;
            }
            D_801939D4 = (u8) current_member;
            panel_mode = 0;
            goto open_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            SQUAD_MENU->field_10A9 = 0;
            SQUAD_MENU->field_10C4 = 0;
            SQUAD_MENU->phase = 12;
            func_000b876c(0, 0, 0);
            if (func_000b3448(ARMY_ORG_PLAYER_SQUAD_LIMIT) == 0) {
                return;
            }
            SQUAD_MENU->field_A0 |= 0x80;
            army_org_commit_squad(0x1E);
            squad = &ARMY_ORG_WORKSPACE->squads[ARMY_ORG_PLAYER_SQUAD_LIMIT];
            D_801939D4 = squad->members[squad->leader];
            func_000b4a70(0x5001B);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_list;
        }
        list_mode = SQUAD_MENU->lists[0].page;
        if (list_mode == 1) {
            army_org_play_sound_effect(6);
            func_000b876c(0, 0, 0);
            SQUAD_MENU->phase = 9;
            return;
        }
        if (list_mode == 2) {
            check = func_000c01dc((u8)SQUAD_MENU->member, 0x100U, 8U);
        } else {
            check = -1;
        }
        if (check == 9) {
            goto show_list_error;
        }
        if (check < 0xA) {
            if (check == -1) {
                goto open_slots;
            }
            return;
        }
        if (check == 0xA) {
            goto reject_selection;
        }
        return;
open_slots:
        army_org_play_sound_effect(6);
        {
            SquadMenu *current;
            SquadMenu *next;
            current = SQUAD_MENU;
            current->field_9A = 1;
            next = SQUAD_MENU;
            current->formation_slot = 4U;
            next->field_10BC = 0x309;
            next->field_10C6 = 1;
        }
        if (SQUAD_MENU->lists[0].page == 0) {
            SQUAD_MENU->field_10C4 = 0;
            SQUAD_MENU->field_10B9 = 2;
            func_000b876c(0, 0, 0);
            goto refresh_slots;
        }
        SQUAD_MENU->lists[0].active = 2;
        SQUAD_MENU->field_130 = 0x12;
        SQUAD_MENU->field_10A9 = 9;
        func_000b876c(0x11A, 0xB4, 1);
        SQUAD_MENU->field_10B9 = 0;
refresh_slots:
        SQUAD_MENU->field_A2 = 1;
        func_000c8858(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        func_000b89ec();
        SQUAD_MENU->phase++;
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
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            window = func_000b8e70(0);
            func_000b4700(&window_x, &window_y, &window_w, &window_h);
            func_000b9234(2);
            func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
            func_000b876c(0, 0, 0);
            SQUAD_MENU->field_9A = 0;
            SQUAD_MENU->field_10A9 = 0;
            SQUAD_MENU->field_10C6 = 0;
            SQUAD_MENU->phase = 5;
            func_000ae30c(0x11, 0, 0);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_new_slot;
        }
        selection_message = 0;
        if (!func_000c27bc(&selection_message)) {
            message = selection_message;
            goto check_message;
        }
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
        SQUAD_MENU->phase++;
        return;
move_new_slot:
        func_000c8afc(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        if (SQUAD_MENU->lists[0].page == 0) {
            return;
        }
update_cursor:
        if (func_000b246c() >= 0) {
            return;
        }
        func_000b1f24(0U, 1U);
        func_000c8438((u8)SQUAD_MENU->squad);
        return;

    case 8:
        keep_window = 0;
        func_000b7c7c(SQUAD_MENU->squad, SQUAD_MENU->formation_slot, SQUAD_MENU->member);
        if (func_000b3448(SQUAD_MENU->squad) == 0) {
            func_000b9234(0x12);
            SQUAD_MENU->phase = 1;
            func_000b4a70(0x50000);
            goto check_result;
        }
        state = SQUAD_MENU;
        if (state->field_182 == 0) {
            keep_window = 1;
            state->phase--;
            goto check_result;
        }
        func_000bc7e4(0x80, 2);
        ARMY_ORG_WORKSPACE->members[0].flags = (u8)((D_80190F81 == 0) << 7);
        state = SQUAD_MENU;
        state->phase = 5;
check_result:
        skip_close = keep_window & 0xFF;
        if (skip_close != 0) {
            return;
        }
        SQUAD_MENU->field_9A = 0;
        SQUAD_MENU->field_10A9 = 0;
        func_000b876c(0, 0, 0);
        SQUAD_MENU->field_10B9 = 0;
        SQUAD_MENU->field_10C6 = 0;
        window = func_000b8e70(0);
        func_000b4700(&window_x, &window_y, &window_w, &window_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
        transition = 0x11;
        transition_mode = 0;
        goto apply_transition;

    case 9:
        SQUAD_MENU->field_10A9 = 0;
        {
            SquadMenu *current;
            SquadMenu *next;
            current = SQUAD_MENU;
            current->field_10B9 = 1;
            next = SQUAD_MENU;
            current->field_10C4 = 0;
            next->field_10BC = 0x309;
            next->field_10C6 = 1;
            next->formation_slot = 4U;
        }
        func_000b876c(0, 0, 0);
        SQUAD_MENU->field_A2 = 1;
        func_000b89ec();
        SQUAD_MENU->phase++;
        func_000ae30c(0xA, 0, 0);
        return;

    case 10:
        if (D_800E8100 & 0x1000) {
            goto set_panel_mode;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            SQUAD_MENU->field_10B9 = 0;
            SQUAD_MENU->field_10C6 = 0;
            window = func_000b8e70(0);
            func_000b4700(&window_x, &window_y, &window_w, &window_h);
            func_000b9234(2);
            func_000b90e4(window, func_000a0560, window_x, window_y, window_w, window_h);
            SQUAD_MENU->phase = 5;
            func_000ae30c(0x11, 0, 0);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_swap_cursor;
        }
        slot_member = ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad].members[SQUAD_MENU->formation_slot];
        SQUAD_MENU->member = (s16) slot_member;
        swap_result = func_000c01dc(slot_member, 0x80U, 0U);
        if (swap_result != -1) {
            if (swap_result == 8) {
                goto reject_selection;
            }
            return;
        }
        army_org_play_sound_effect(6);
        {
            SquadMenu *current;
            SquadMenu *next;
            current = SQUAD_MENU;
            current->field_9A = 1;
            next = SQUAD_MENU;
            current->swap_slot = current->formation_slot;
            next->phase++;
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
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            goto end_swap;
        }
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
        func_000b7b5c(SQUAD_MENU->squad, SQUAD_MENU->swap_slot, SQUAD_MENU->formation_slot);
end_swap:
        SQUAD_MENU->field_9A = 0;
        SQUAD_MENU->phase--;
        return;
move_swap_cursor:
        func_000c8afc(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        return;

    case 12:
        SQUAD_MENU->field_A0 &= 0x7F;
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        SQUAD_MENU->phase = 99;
        /* fall through */
    case 99:
        {
            SquadMenu *menu = SQUAD_MENU;
            ArmyOrgSelectionCursor *cursor = &menu->lists[0];
            if (cursor->field_04 == 0) {
                cursor->field_04 = 2;
                cursor->page = 2;
                cursor->cursor = menu->saved_row;
                func_000b1f4c(0, 0, 2);
            } else if (cursor->field_04 == 1) {
                u16 row;
                if (((ArmyOrgWorkspace *)menu)->free_members >= 7) {
                    row = menu->saved_row + 6;
                } else {
                    row = menu->saved_row;
                }
                cursor->cursor = row;
                cursor->field_04 = 2;
                cursor->page = 2;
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
}

static inline s16 eligible_slot(u8 id)
{
    return (id >= ARMY_ORG_SOLDIER_MEMBER_START) & (id != ARMY_ORG_EMPTY_SLOT);
}

void func_000d31d0(void)
{
    SquadMenu *message_menu;
    u8 *window;
    s16 bounds[4];
    u8 selection_message;
    u8 swap_message;
    SquadMenu *phase_owner;
    SquadMenu *transition_menu;
    s32 phase;
    s16 selected_member;
    s16 message_phase;
    s32 previous_squad_index;
    s32 soldier_limit;
    s32 legion_index;
    s32 swap_result;
    s32 member_squad_result;
    s32 message_code;
    s32 panel_mode;
    s32 member_error;
    s32 has_legion;
    s32 squad_legion;
    u8 phase_changed;
    s32 squad_result;
    s32 member_result;
    s32 slot_error;
    u16 saved_row;
    u16 replacement_squad;
    u16 squad_index;
    u16 previous_squad;
    u16 selected_squad;
    u16 page;
    u16 transition;
    u16 action;
    u16 action_mode;
    u16 *list_page;
    u8 *panel;
    u8 slot_member;
    u8 shared_member;
    u8 swap_member;
    u8 candidate_member;
    u8 message;
    ArmyOrgSquad *squad;
    ArmyOrgLegion *legion;

    phase = (s16)SQUAD_MENU->phase;
    list_page = &SQUAD_MENU->lists[0].page;
    switch (phase) {
    case 0:
        guTranslate(g_army_org_workspace + 0x1B0, 52.5f, -12.5f, 0.0f);
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        message_code = 0x5000A;
        message_menu = SQUAD_MENU;
        message_phase = message_menu->phase + 1;
        goto set_phase_and_message;

    case 1:
        {
            SquadMenu *menu = SQUAD_MENU;
            SquadMenu *active;

            menu->lists[0].mode = 2U;
            active = SQUAD_MENU;
            menu->lists[0].active = 0xCU;
            active->field_130 = 0xC;
        }
        func_000BA2C0(0, 3);
        saved_row = SQUAD_MENU->saved_row;
        if ((s16)saved_row > 0 && (s16)saved_row % 2 == 1) {
            SQUAD_MENU->saved_row = saved_row - 1;
        }
        SQUAD_MENU->field_97 = 1;
        SQUAD_MENU->field_609 = 0;
        phase_owner = SQUAD_MENU;
        phase_owner->phase = 3;
        goto open_windows;

    case 2:
        {
            SquadMenu *menu = SQUAD_MENU;
            SquadMenu *active;

            menu->lists[0].mode = 2U;
            active = SQUAD_MENU;
            menu->lists[0].active = 0xCU;
            active->lists[1].active = 0;
            active->field_130 = 0xC;
        }
        func_000BA2C0(0, 3);
        SQUAD_MENU->field_609 = 0;
        phase_owner = SQUAD_MENU;
        phase_owner->phase++;
        /* fall through */
    case 3:
open_windows:
        if (func_000b8e70(0) == 0) {
            func_000b8a94();
        }
        if (func_000b8e70(0x12) == 0) {
            func_000b94b0(0x12U, 0xAU, func_0009a8bc, 0x18, 0xA9, 0xB4, 0xE0);
        }
        goto advance_with_transition;

    case 4:
        SQUAD_MENU->field_9A = 0;
        func_000c0a30(1U, 9, 0);
        goto advance_phase;

    case 5:
        if (D_800E8100 & 0x1000) {
            selected_squad = SQUAD_MENU->squad;
            if (selected_squad >= 0x80U) {
                goto reject_selection;
            }
            D_801939D5 = (u8) selected_squad;
            panel = g_army_org_workspace + 0x610;
            panel_mode = 2;
            goto open_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc828(0x80, 2);
            func_000b9234(0x12);
            SQUAD_MENU->phase = 99;
            func_000ae30c(10, 0, 0);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_squad_cursor;
        }
        squad_result = func_000bfeec((u8)SQUAD_MENU->squad, 9U, 0U);
        if (squad_result == 1) {
            goto show_squad_error;
        }
        if (squad_result >= 2) {
            goto check_squad_error;
        }
        if (squad_result == -1) {
            goto accept_squad;
        }
        return;
check_squad_error:
        if (squad_result == 4) {
            goto reject_selection;
        }
        return;
accept_squad:
        army_org_play_sound_effect(6);
        func_000bc828(0x80, 2);
        SQUAD_MENU->phase++;
        if (SQUAD_MENU->field_9E == 0) {
            return;
        }
        SQUAD_MENU->field_9E = 0U;
        func_000b4a70(0x50001);
        return;
show_squad_error:
        func_000b4a70(0x40053);
        return;
move_squad_cursor:
        func_000b1f24(0U, 0U);
        return;

    case 6:
        {
            SquadMenu *menu = SQUAD_MENU;
            u16 active_row = menu->lists[0].active;
            u16 saved_cursor, saved_page;
            SquadMenu *active;
            menu->lists[1].mode = menu->lists[0].mode;
            active = SQUAD_MENU;
            menu->lists[1].active = active_row;
            saved_cursor = active->lists[0].cursor;
            saved_page = active->lists[0].page;
            active->lists[0].active = 210;
            active->lists[0].mode = 0;
            active->lists[1].cursor = saved_cursor;
            active->lists[1].field_04 = saved_page;
            active->lists[1].page = saved_page;
        }
        func_000BA2C0(0, 2);
        SQUAD_MENU->field_609 = 3;
        func_000b876c(0x1E, 0x8C, 1);
        SQUAD_MENU->field_97 = 1;
        SQUAD_MENU->saved_row = 0U;
        SQUAD_MENU->field_130 = 0xD2;
        SQUAD_MENU->phase++;
        return;

    case 7:
        SQUAD_MENU->field_10AC = 0x309;
        SQUAD_MENU->field_10C4 = 1;
        SQUAD_MENU->field_130 = 0xD2;
        SQUAD_MENU->lists[0].active = 0xD2U;
        if ((s16)SQUAD_MENU->saved_row < 0) {
            SQUAD_MENU->saved_row = 0U;
        }
        func_000b1f4c(0, 0U, 2U);
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        memcpy(&ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad],
               &ARMY_ORG_WORKSPACE->squads[ARMY_ORG_PLAYER_SQUAD_LIMIT], sizeof(ArmyOrgSquad));
        func_000c0a30(0U, 0x100, 8);
        SQUAD_MENU->field_9A = 0;
        goto advance_phase;

    case 8:
        if (D_800E8100 & 0x1000) {
            selected_member = (s16)SQUAD_MENU->member;
            if (selected_member == ARMY_ORG_EMPTY_SLOT) {
                goto reject_selection;
            }
            panel = g_army_org_workspace + 0x610;
            if ((u16) *list_page < 2U) {
                goto reject_selection;
            }
            shared_member = selected_member;
            D_801939D4 = shared_member;
            panel_mode = 0;
            goto open_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            army_org_commit_squad((s32) SQUAD_MENU->squad);
            SQUAD_MENU->field_10A9 = 0;
            SQUAD_MENU->field_10C4 = 0;
            func_000b876c(0, 0, 0);
            func_000bc7e4(0x80, 0);
            goto return_to_list;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_member_cursor;
        }
        member_squad_result = func_000bfeec((u8)SQUAD_MENU->squad, *list_page == 1 ? 8 : 9, 0U);
        if (member_squad_result == 1) {
            goto show_member_error;
        }
        if (member_squad_result < 2) {
            if (member_squad_result == -1) {
                goto check_member;
            }
            return;
        }
        if (member_squad_result == 4) {
            goto show_slot_message;
        }
        return;
check_member:
        page = *list_page;
        if (page == 1) {
            army_org_play_sound_effect(6);
            SQUAD_MENU->field_9A = 0;
            SQUAD_MENU->phase = 0xF;
            return;
        }
        shared_member = (u8)SQUAD_MENU->member;
        if (page != 0) {
            member_result = func_000c01dc(shared_member, 0x100U, 8U);
        } else {
            member_result = -1;
        }
        if (member_result == 9) {
            goto show_member_message;
        }
        if (member_result < 0xA) {
            if (member_result == -1) {
                goto accept_member;
            }
            return;
        }
        if (member_result == 0xA) {
            goto reject_selection;
        }
        return;
accept_member:
        if (SQUAD_MENU->squad >= 0x80U) {
            goto show_slot_message;
        }
        army_org_play_sound_effect(6);
        if (SQUAD_MENU->field_182 == 2) {
            ARMY_ORG_WORKSPACE->members[shared_member].flags = 1;
        }
        goto advance_phase;
show_member_message:
        func_000b4a70(0x40073);
        return;
show_member_error:
        member_error = 0x56;
        if (SQUAD_MENU->field_182 == 2) {
            member_error = 0x53;
        }
        func_000b4a70(member_error | 0x40000);
        return;
move_member_cursor:
        func_000b1f24(0U, 0U);
        if (func_000b246c() >= 0) {
            return;
        }
        previous_squad = SQUAD_MENU->squad;
        func_000b1f4c(1, 0U, 1U);
        previous_squad_index = previous_squad & 0xFFFF;
        if (previous_squad_index == SQUAD_MENU->squad) {
            return;
        }
        army_org_commit_squad(previous_squad_index);
        func_000b851c(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        memcpy(&ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad],
               &ARMY_ORG_WORKSPACE->squads[ARMY_ORG_PLAYER_SQUAD_LIMIT], sizeof(ArmyOrgSquad));
        return;

    case 9:
        SQUAD_MENU->field_10A9 = 9;
        {
            SquadMenu *current = SQUAD_MENU;
            SquadMenu *next;
            current->field_9A = 1;
            next = SQUAD_MENU;
            current->field_10BC = 0x309;
            current->field_10C6 = 1;
            next->formation_slot = 4U;
            next->field_10BC = 0x309;
            next->field_10C6 = 1;
            if (next->field_182 == 0) {
                next->field_10A9 = 0;
                SQUAD_MENU->field_10C4 = 0;
                SQUAD_MENU->field_10B9 = 2;
                func_000c0a30(0U, 9, 0);
                func_000b876c(0, 0, 0);
            } else {
                next->field_130 = 0x12;
                next->field_10B9 = 0;
                func_000b876c(0x11A, 0xB4, 1);
            }
        }
        phase_owner = SQUAD_MENU;
        phase_owner->lists[0].active = 0x12U;
        phase_owner->field_A2 = 1;
        func_000c8858(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        goto refresh_windows;

    case 10:
        if (D_800E8100 & 0x1000) {
            goto open_slot_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            window = func_000b8e70(0);
            func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
            func_000b9234(2);
            func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
            func_000b78ac(SQUAD_MENU->squad);
            SQUAD_MENU->field_10A9 = 0;
            SQUAD_MENU->field_10AC = 0x309;
            SQUAD_MENU->field_10C4 = 1;
            SQUAD_MENU->field_10C6 = 0;
            SQUAD_MENU->field_9A = 0;
            func_000b876c(0x20, 0x8C, 1);
            SQUAD_MENU->phase = 7;
            func_000ae30c(17, 0, 0);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_slot_cursor;
        }
        selection_message = 0;
        squad_result = func_000bfeec((u8)SQUAD_MENU->squad, 9U, 0U);
        if (squad_result == 1) {
            goto show_slot_error;
        }
        if (squad_result >= 2) {
            goto check_squad_error;
        }
        if (squad_result != -1) {
            return;
        }
        if (!func_000c27bc(&selection_message)) {
            message = selection_message;
            goto test_message;
        }
        if (selection_message & 0x80) {
            switch (selection_message) {
            case 0x80:
                selection_message = 0x59;
                break;
            case 0x81:
                selection_message = 0x75;
                break;
            }
            message = selection_message;
            goto show_message;
        }
        if (SQUAD_MENU->squad < 0x80U) {
            SQUAD_MENU->phase++;
            return;
        }
show_slot_message:
        func_000b4a70(0x40063);
        return;
show_slot_error:
        slot_error = 0x56;
        if (SQUAD_MENU->field_182 != 0) {
            slot_error = 0x53;
        }
        func_000b4a70(slot_error | 0x40000);
        return;
move_slot_cursor:
        func_000c8afc(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        if (SQUAD_MENU->field_182 == 0) {
            return;
        }
        if (func_000b246c() >= 0) {
            return;
        }
        func_000b1f24(0U, 1U);
        return;

    case 11:
        squad_index = SQUAD_MENU->squad;
        squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
        slot_member = squad->members[SQUAD_MENU->formation_slot];
        phase_changed = 0;
        if ((slot_member != ARMY_ORG_EMPTY_SLOT) & (squad->members[squad->leader] == slot_member)) {
            if (SQUAD_MENU->field_182 != 0) {
                goto check_selected_member;
            }
            if (squad->flags & ARMY_ORG_FLAG_ASSIGNED) {
                u8 slot = army_org_find_squad_legion(squad_index & 0xFF);
                if (ARMY_ORG_WORKSPACE->legions[slot].squads[0] == SQUAD_MENU->squad) {
                    SQUAD_MENU->phase++;
                    func_000b4a70(0x4002B);
                    phase_changed = 1;
                }
            }
            if ((u8)phase_changed != 0) {
                return;
            }
            army_org_play_sound_effect(0);
            message_code = 0x4002C;
            message_menu = SQUAD_MENU;
            message_phase = message_menu->phase + 1;
            goto set_phase_and_message;
        }
        if (SQUAD_MENU->field_182 == 0) {
            goto check_slot_member;
        }
check_selected_member:
        if ((s16)SQUAD_MENU->member != 0) {
            goto check_slot_member;
        }
        army_org_play_sound_effect(0);
        SQUAD_MENU->phase = 13;
        return;
check_slot_member:
        candidate_member = squad->members[SQUAD_MENU->formation_slot];
        if (!eligible_slot(candidate_member)) {
            goto advance_to_replacement;
        }
        if (!(army_org_is_legion_commander_squad((u8)SQUAD_MENU->squad) & 0xFF)) {
            goto advance_to_replacement;
        }
        soldier_limit = (func_000bbb9c(army_org_find_squad_legion((s32) (u8)SQUAD_MENU->squad) & 0xFF) & 0xFF) - 1;
        if (soldier_limit != (army_org_count_squad_soldier_slots(SQUAD_MENU->squad) & 0xFF)) {
            goto advance_to_replacement;
        }
        message_menu = SQUAD_MENU;
        message_code = 0x40059;
        message_phase = 0xA;
set_phase_and_message:
        message_menu->phase = message_phase;
        func_000b4a70(message_code);
        return;
advance_to_replacement:
        army_org_play_sound_effect(0);
        SQUAD_MENU->phase = 13;
        return;

    case 12:
        if (SQUAD_MENU->field_9B == 0) {
            SQUAD_MENU->field_A0 |= 0x80;
            transition_menu = SQUAD_MENU;
            transition_menu->phase = 13;
            return;
        }
        SQUAD_MENU->phase = 0xA;
        action = 0xA;
        action_mode = 0;
        goto apply_transition;

    case 13:
        replacement_squad = SQUAD_MENU->squad;
        squad_legion = 0;
        {
            u8 *workspace = g_army_org_workspace;
            shared_member = (u8) ((SquadMenu *)workspace)->member;
            has_legion = 0;
            if (((ArmyOrgWorkspace *)workspace)->squads[replacement_squad].flags & ARMY_ORG_FLAG_ASSIGNED) {
                has_legion = 1;
                squad_legion = army_org_find_squad_legion(replacement_squad & 0xFF) & 0xFF;
            }
        }
        func_000b7c7c(SQUAD_MENU->squad, SQUAD_MENU->formation_slot, shared_member & 0xFF);
        memcpy(&ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad],
               &ARMY_ORG_WORKSPACE->squads[ARMY_ORG_PLAYER_SQUAD_LIMIT], sizeof(ArmyOrgSquad));
        if (has_legion & 0xFF) {
            legion_index = squad_legion & 0xFFFF;
            legion = &ARMY_ORG_WORKSPACE->legions[legion_index];
            legion->field_0A = func_000bd26c(legion_index);
            legion->field_0B = func_000bd318(legion_index);
        }
        if (func_000b3448(SQUAD_MENU->squad) != 0) {
            goto check_list_mode;
        }
        window = func_000b8e70(0);
        func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
        SQUAD_MENU->field_9A = 0;
        func_000b78ac(SQUAD_MENU->squad);
        /* The repeated store preserves KMC scheduling. */
        SQUAD_MENU->field_10A9 = 0;
        SQUAD_MENU->field_10A9 = 0;
        {
            SquadMenu *current = SQUAD_MENU;
            SquadMenu *next;
            current->field_9A = 0;
            next = SQUAD_MENU;
            current->field_10C4 = 0;
            current->field_10C6 = 0;
            next->field_97 = 1;
        }
        func_000b876c(0, 0, 0);
        func_000bc7e4(0x80, 0);
        army_org_compact_squad_order();
        army_org_compact_legion_order();
        func_000badd4();
        func_000bacec();
        SQUAD_MENU->field_A0 &= 0x7F;
return_to_list:
        SQUAD_MENU->phase = 2;
        return;
check_list_mode:
        if (SQUAD_MENU->field_182 != 0) {
            SQUAD_MENU->field_9A = 0;
            goto advance_phase;
        }
        SQUAD_MENU->phase = 0xA;
        return;
advance_phase:
        SQUAD_MENU->phase++;
        return;

    case 14:
        window = func_000b8e70(0);
        func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, (s32) bounds[0], (s32) bounds[1], (s32) bounds[2], (s32) bounds[3]);
        SQUAD_MENU->field_10A9 = 0;
        SQUAD_MENU->field_10C6 = 0;
        func_000b876c(0x1E, 0x8C, 1);
        SQUAD_MENU->field_A0 &= 0x7F;
        SQUAD_MENU->phase = 7;
        func_000ae30c(17, 0, 0);
        return;

    case 15:
        SQUAD_MENU->field_10A9 = 0;
        {
            SquadMenu *current = SQUAD_MENU;
            SquadMenu *next;
            current->field_10B9 = 1;
            next = SQUAD_MENU;
            current->field_10C4 = 0;
            next->field_10BC = 0x309;
            next->field_10C6 = 1;
            next->formation_slot = 4U;
        }
        func_000b876c(0, 0, 0);
        SQUAD_MENU->field_A2 = 1;
refresh_windows:
        func_000b89ec();
advance_with_transition:
        SQUAD_MENU->phase++;
        transition = 10;
        func_000ae30c(transition, 0, 0);
        return;

    case 16:
        if (D_800E8100 & 0x1000) {
            goto open_slot_panel;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            SQUAD_MENU->phase = 0xE;
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_swap_cursor;
        }
        swap_member = ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad].members[SQUAD_MENU->formation_slot];
        SQUAD_MENU->member = (s16) swap_member;
        swap_result = func_000c01dc(swap_member, 0x80U, 0U);
        if (swap_result != -1) {
            if (swap_result == 8) {
                goto reject_selection;
            }
            return;
        }
        army_org_play_sound_effect(6);
        {
            SquadMenu *current = SQUAD_MENU;
            SquadMenu *next;
            u16 slot;
            current->field_9A = 1;
            slot = current->formation_slot;
            next = SQUAD_MENU;
            current->swap_slot = slot;
            next->phase++;
        }
        return;

    case 17:
        if (!(D_800E8100 & 0x1000)) {
            goto check_swap_cancel;
        }
open_slot_panel:
        func_000c4a40(g_army_org_workspace + 0x610, 0xA);
        goto start_panel_transition;
open_panel:
        func_000c4a40(panel, panel_mode);
start_panel_transition:
        action = 0xD;
        action_mode = 1;
apply_transition:
        func_000ae30c(action, action_mode, 0U);
        return;
check_swap_cancel:
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            goto end_swap;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto move_swap_cursor;
        }
        if (func_000c27bc(&swap_message)) {
            goto swap_members;
        }
        message = swap_message;
test_message:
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
        func_000b7b5c((s32) SQUAD_MENU->squad, (s32) SQUAD_MENU->swap_slot, (s32) SQUAD_MENU->formation_slot);
        memcpy(&ARMY_ORG_WORKSPACE->squads[SQUAD_MENU->squad],
               &ARMY_ORG_WORKSPACE->squads[ARMY_ORG_PLAYER_SQUAD_LIMIT], sizeof(ArmyOrgSquad));
end_swap:
        SQUAD_MENU->field_9A = 0;
        SQUAD_MENU->phase--;
        return;
move_swap_cursor:
        func_000c8afc(ARMY_ORG_PLAYER_SQUAD_LIMIT);
        return;

    case 99:
        if (func_000b3448(SQUAD_MENU->squad) != 0) {
            army_org_commit_squad((s32) SQUAD_MENU->squad);
        }
        func_000b4bb8();
        return;
    }
}

void func_000d43d4(void)
{
    SQUAD_MENU->field_10B9 = 2;
    SQUAD_MENU->field_10BC = 0x309;
    SQUAD_MENU->field_10C6 = 1;
}
