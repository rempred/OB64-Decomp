#include "game/army_org_selection_list.h"
#include "game/army_org_sprite_preview.h"
#include "game/army_org_inventory_menu.h"
#include "game/menu_cursor_stack.h"

void func_000BA2C0(s32 list_index, s32 selection);
void func_000b3438(void);
void func_000b4a70(s32 message);
u16 func_000c454c(void);
void func_000b8a94(void);
void func_000c4a40(void *buffer, s32 mode);
u8 *func_000b8e70(s32 id);
s32 func_000c5518(u8 *window);
int event_flag_test(s16 value);
void army_org_load_class_sprite(s32 resource, s32 grayscale);
void func_000bc7e4(s32 clear, s32 set);
void func_000b8aec(void);
void func_000b1f00(void);
s32 func_000ba8a8(s32 member);
void func_000b4ab0(s32 message, s32 mode);
void func_000b8b60(void);
void func_000b9234(s32 id);
s32 army_org_find_squad_legion(s32 squad);
void func_000b7164(u16 legion);
void func_000b726c(u16 legion, u16 slot);
s32 func_000bd26c(s32 legion);
s32 func_000bd318(s32 legion);
void func_000badd4(void);
u16 func_000bacec(void);
void func_000b6fe8(u16 squad);
void func_000b3210(s32 squad);
void army_org_refresh_squad(u16 squad);
void character_delete_record(u8 roster, u8 member);
void army_org_update_squad_item_capacity(s32 squad);
s32 army_org_get_squad_movement_type(s32 squad);
void func_000bae38(void);
u16 func_000baad4(void);
struct ListMenu;
void func_000ba790(struct ListMenu *menu);

extern u8 D_801939D4;

typedef struct {
    u8 bytes_0[155];
    u8 field_9b;
    u8 bytes_9c[4];
    u8 field_a0;
    u8 bytes_a1[129];
    s16 phase;
    u8 bytes_124[22];
    u16 field_13a;
    u8 bytes_13c[72];
    u16 field_184;
    u8 bytes_186[4];
    s16 field_18a;
    u8 bytes_18c[2];
    u16 field_18e;
    u8 bytes_190[8];
    u16 field_198;
    u16 field_19a;
} MenuFields;

static inline void show_message(s32 first, s32 second)
{
    func_000b4a70(first | second);
}

static inline s32 in_class_range(s32 primary)
{
    return (u32)(primary - 0x51) < 3;
}

static inline void update_movement(u16 squad)
{
    u8 previous, current;
    ArmyOrgSquad *row;
    u16 legion;

    army_org_update_squad_item_capacity(squad);
    previous = army_org_get_squad_movement_type(squad);
    row = &ARMY_ORG_WORKSPACE->squads[squad];
    current = army_org_get_squad_movement_type(squad);
    row->field_1D = current;
    if (previous != current && (row->flags & 8)) {
        legion = (u8)army_org_find_squad_legion((u8)squad);
        ARMY_ORG_WORKSPACE->legions[legion].field_0A = func_000bd26c(legion);
    }
}

#define WORK g_army_org_workspace
#define H(base, off) (*(u16 *)((base) + (off)))

void func_000D0380(void)
{
    u16 squad, legion, slot;
    s16 member;
    u8 changed;
    s32 squad_index;
    u8 *squad_workspace;
    ArmyOrgSquad *row;
    ArmyOrgLegion *group;
    u16 *buttons;
    s16 selected_member;
    s16 view_member;
    s16 phase;
    u8 *menu;
    s16 next_phase;
    u32 index;
    u8 *member_flags;
    u8 display_class;
    u8 character;
    u16 primary_class;
    CharacterRecord *record;

    menu = g_army_org_workspace;
    phase = ((MenuFields *)menu)->phase;
    switch (phase) {
    case 0:
        menu[0x14D] = 1;
        {
            u8 *display = WORK;
            *(s16 *)(menu + 0x136) = 0xE;
            *(s16 *)(display + 0x130) = 0xE;
        }
        func_000BA2C0(0, 2);
        func_000b3438();
        WORK[0x609] = 0;
        ((MenuFields *)WORK)->phase = (s16) ((u16) ((MenuFields *)WORK)->phase + 1);
        func_000b4a70(0x50019);
        return;
    case 1:
        *(s32 *)(WORK + 0x10AC) = 0x309;
        *(s16 *)(WORK + 0x10C4) = 1;
        WORK[0x10A9] = 7;
        func_000c454c();
        func_000b1f4c(0, 0U, 2U);
        func_000b8a94();
        ((MenuFields *)WORK)->phase = (s16) ((u16) ((MenuFields *)WORK)->phase + 1);
        return;
    case 2:
        buttons = &D_800E8100;
        if (!(*buttons & 0x1000)) {
            goto check_selection;
        }
        view_member = ((MenuFields *)WORK)->field_18a;
        if (view_member == 0xFF) {
            goto reject_input;
        }
        D_801939D4 = (u8) view_member;
        func_000c4a40(g_army_org_workspace + 0x610, 0);
        func_000ae30c(0xDU, 1U, 0U);
        return;
    check_selection:
        if (!(func_000c5518(func_000b8e70(0)) & 0xFF)) {
            goto check_cancel;
        }
        WORK[0x609] = 0;
        character = WORK[0x18B];
        index = character & 0xFF;
        member_flags = g_army_org_workspace + ((index * 2) + 0x1872);
        if (index != 0xFF) {
            goto check_member;
        }
    reject_input:
        army_org_play_sound_effect(7);
        return;
    check_member:
        if (!(*member_flags & 0x80)) {
            goto accept_member;
        }
        primary_class = g_player_character_records[index].record.primary_class_id;
        if (in_class_range(primary_class)) {
            goto show_class;
        }
        if ((u8)primary_class != 0x54) {
            goto check_special_class;
        }
        if (event_flag_test(1) == 0) {
            goto show_class;
        }
    check_special_class:
        if (g_player_character_records[index].record.primary_class_id != 0xA3) {
            goto select_reason;
        }
    show_class:
        army_org_play_sound_effect(7);
        army_org_load_class_sprite((s32) g_player_character_records[character].record.primary_class_id, 0);
        show_message((g_player_character_records[character].record.primary_class_id - 0x51), 0x1C0000);
        return;
    select_reason:
        {
            s32 reason;
            if (*member_flags & 0x10) {
                reason = 0x3D;
            } else {
                reason = ((index >= 0x64U) | (index == 0)) ? 0x3F : 0x3E;
            }
            show_message(0x40000, reason);
            return;
        }
    accept_member:
        func_000bc7e4(0x80, 2);
        army_org_play_sound_effect(6);
        {
            u8 *state = WORK;
            D_801939D4 = H(state, 0x18A);
            func_000c6fe8(H(state, 0x18A));
        }
        func_000b8aec();
        goto advance_menu;
    check_cancel:
        if (!(*buttons & 0x4000)) {
            goto update_input;
        }
        army_org_play_sound_effect(1);
        ((MenuFields *)WORK)->phase = 0x63;
        return;
    update_input:
        func_000b1f00();
        return;
    case 3:
        ((MenuFields *)WORK)->phase = (s16) (phase + 1);
        if (army_org_is_squad_leader(WORK[0x18B]) & 0xFF) {
            goto leader_prompt;
        }
        goto member_prompt;
    leader_prompt:
        {
            u8 commander = army_org_is_legion_commander_squad((u8)func_000ba8a8(g_army_org_workspace[0x18B]));
            u8 code = commander ? 0 : 0x6F;
            func_000b4ab0(code | 0x4006E, 1);
            return;
        }
    member_prompt:
        func_000b4ab0(0x40030, 1);
        return;
    case 4:
        if (((MenuFields *)WORK)->field_9b != 0) {
            goto cancel_release;
        }
        ((MenuFields *)WORK)->phase = (s16) (phase + 1);
        ((MenuFields *)WORK)->field_a0 = (u8) (((MenuFields *)WORK)->field_a0 | 0x80);
        return;
    cancel_release:
        func_000b8b60();
        func_000c454c();
        ((MenuFields *)WORK)->phase = 2;
        func_000ae30c(10, 0, 0);
        return;
    case 5:
        ((MenuFields *)WORK)->phase = (s16) (phase + 1);
        record = &g_player_character_records[((MenuFields *)WORK)->field_18a].record;
        display_class = record->primary_class_id;
        if (display_class < 0x54U) {
            goto done;
        }
        army_org_load_class_sprite((s32) display_class, 0);
        show_message((record->primary_class_id - 0x50), 0x1C0000);
        return;
    case 6:
        func_000b9234(0);
    advance_menu:
        next_phase = (u16) ((MenuFields *)WORK)->phase + 1;
        ((MenuFields *)WORK)->phase = next_phase;
        func_000ae30c(0xAU, 0U, 0U);
        return;
    case 7:
        if (func_000b8e70(0) != 0) {
            goto done;
        }
        selected_member = ((MenuFields *)WORK)->field_18a;
        if (selected_member >= 0x64) {
            goto done;
        }
        member = selected_member;
        legion = ARMY_ORG_EMPTY_SLOT;
        squad = ARMY_ORG_EMPTY_SLOT;
        if (ARMY_ORG_WORKSPACE->members[(u8)member].flags & 8) {
            squad = (u8)func_000ba8a8((u8)member);
            {
                s32 initial_offset = (u16)squad * (s32)sizeof(ArmyOrgSquad);
                row = (ArmyOrgSquad *)(WORK + (initial_offset + 0x117C));
                if ((WORK + initial_offset)[0x117F] == H(WORK, 0x19A) && (row->flags & 8)) {
                    u8 detached_legion = (u8)army_org_find_squad_legion((u8)squad);
                    slot = H(WORK, 0x198);
                    if (!slot) {
                        func_000b7164(detached_legion);
                    } else {
                        ArmyOrgLegion *assignment = &ARMY_ORG_WORKSPACE->legions[detached_legion];
                        func_000b726c(detached_legion, slot);
                        assignment->field_0A = func_000bd26c(H(WORK, 0x18E));
                        assignment->field_0B = func_000bd318(H(WORK, 0x18E));
                    }
                    func_000badd4();
                    func_000bacec();
                }
            }
            {
                s32 stride;
                squad_workspace = WORK;
                squad_index = (u16)squad;
                stride = (squad_index * (s32)(sizeof(ArmyOrgSquad) / sizeof(u16))) << 1;
                changed = 0;
                if ((squad_workspace + stride)[0x117D] & 8) {
                    changed = 1;
                    legion = (u8)army_org_find_squad_legion((u8)squad);
                }
                ((WORK + stride) + H(WORK, 0x19A))[0x1180] = ARMY_ORG_EMPTY_SLOT;
                if ((WORK + stride)[0x117F] == H(WORK, 0x19A)) {
                    func_000b6fe8(squad);
                } else {
                    func_000b3210(squad);
                    army_org_refresh_squad(squad);
                }
            }
            if (changed) {
                if (legion == ARMY_ORG_EMPTY_SLOT) {
                    goto removed_member;
                }
                group = &ARMY_ORG_WORKSPACE->legions[legion];
                group->field_0A = func_000bd26c(legion);
                group->field_0B = func_000bd318(legion);
            }
        } else {
            ARMY_ORG_WORKSPACE->free_members--;
        }
    removed_member:
        ARMY_ORG_WORKSPACE->member_count--;
        character_delete_record(0, member);
        if (squad != ARMY_ORG_EMPTY_SLOT) {
            update_movement(squad);
        }
        ARMY_ORG_WORKSPACE->members[(u8)member].flags = 0;
        func_000bae38();
        func_000baad4();
        func_000ba790((struct ListMenu *)(g_army_org_workspace + 0x134));
        func_000b22e0();
        {
            MenuFields *state = (MenuFields *)WORK;
            MenuFields *control;
            state->field_a0 &= 0x7F;
            control = (MenuFields *)WORK;
            state->field_184 = state->field_13a;
            control->phase = 1;
        }
        return;
    case 99:
        func_000b4bb8();
    done:
        return;
    }
}
