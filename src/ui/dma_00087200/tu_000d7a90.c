#include "common/bcopy.h"
#include "game/army_org.h"
#include "game/army_org_list_checks.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_window_calls.h"
#include "game/character_record.h"
#include "game/menu_cursor_stack.h"

struct ListMenu;

typedef struct {
    u8 reserved_00[0x50];
    s32 position;
    s32 count;
    s32 field_58;
} ArmyOrgMenuPage;

typedef struct {
    u8 pad_000[0x122];
    s16 phase;
    u8 pad_124[0xC];
    u16 field_130;
    u8 pad_132[0x2];
    u16 field_134;
    u16 field_136;
    u16 field_138;
    u16 field_13A;
    u16 field_13C;
    u16 field_13E;
    u16 field_140;
    u16 field_142;
    s32 field_144;
    u8 pad_148[0x8];
    u16 field_150;
    u8 pad_152[0x2];
    u16 field_154;
    u16 field_156;
    u16 field_158;
    u16 field_15A;
    u8 pad_15C[0x26];
    u16 field_182;
    u16 field_184;
    u8 pad_186[0x6];
    u16 squad_index;
    u16 legion_index;
    u8 pad_190[0x8];
    u16 slot;
    u16 field_19A;
    u8 pad_19C[0x2];
    u16 saved_slot;
    u8 pad_1A0[0x2];
    u16 field_1A2;
    u8 pad_1A4[0x1914];
    ArmyOrgMenuPage pages[3];
    u16 field_1BCC;
    u8 pad_1BCE[0x2];
    s32 page_index;
} LegionMenuView;

extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_801939D6;

void func_000b4a70(s32 message);
u16 func_000bcc28(void);
void func_000b8a94(void);
u16 func_000c4058(void);
void func_000bc828(s32 clear, s32 set);
int func_000bba9c(void *record);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000b1f00(void);
void func_000c4a40(void *object, s32 request);
s32 func_000be820(u8 squad);
u8 func_000bea90(u8 legion);
u16 func_000c415c(void);
void func_000c8c60(u16 legion);
s32 func_000b246c(void);
void func_000b1f24(u8 first, u8 second);
void func_000b6eac(u8 *legion);
u16 func_000bacec(void);
void func_000badd4(void);
void func_000b745c(void);
void func_000b4bb8(void);
void func_000BA2C0(s32 type, s32 mode);
u16 func_000c4380(void);
void func_000b8bf0(void);
void func_000b7164(u16 legion);
void func_000b726c(u16 legion, u16 slot);
u8 *func_000b8e70(s32 id);
void func_000ba790(struct ListMenu *menu);
s32 func_000bd26c(s32 legion);
s32 func_000bd318(s32 legion);
void army_org_compact_squad_order(void);
void army_org_compact_legion_order(void);
void func_000ad6e0(s32 index, s32 rows, u8 both);
void func_000ada30(s32 index, s32 mode);
void func_000A0DAC(s32 unused, s32 window_address, u8 layer);
void func_000a118c(s32 unused, s32 window_address, u8 page);
void func_000a0560(s32 unused, s32 window_address, u8 page);
s32 func_000ba8a8(s32 member);
void func_000b90e4(u8 *window, ArmyOrgWindowCallback pending, s32 left, s32 top, s32 right, s32 bottom);
void func_000b4700(s16 *x, s16 *y, s16 *w, s16 *h);
void func_000b9234(s32 id);
void func_000c43d8(u8 squad);
void bzero(void *p, s32 n);

static void army_org_commit_legion(u16 legion);
static u8 func_000da66c(void);
static u8 func_000da69c(void);
static void func_000da730(void);
static void func_000da77c(void);
static void army_org_assign_squad_to_legion_slot(u16 g, u16 sq, u16 slot);
static void func_000da964(u16 legion);
static void func_000daa84(u8 sq, u8 k);

#define WORK g_army_org_workspace
#define MENU(base) ((LegionMenuView *)(base))
#define PHASE(base) (MENU(base)->phase)
#define SQUAD_ID(base) (MENU(base)->squad_index)
#define SLOT(base) (MENU(base)->slot)
#define LEGION_ID(base) MENU(base)->legion_index
#define SQUAD(base) (((ArmyOrgWorkspace *)(base))->squads[SQUAD_ID(base)])
#define LEGION(base) (((ArmyOrgWorkspace *)(base))->legions[LEGION_ID(base)])
#define PREVIEW_LEGION(base) (((ArmyOrgWorkspace *)(base))->legions[ARMY_ORG_ACTIVE_LEGION_LIMIT])
#define WORD(base, off) (*(s32 *)((base) + (off)))
#define PAGE_INDEX(base) (MENU(base)->page_index)
#define PAGE(base) (MENU(base)->pages[PAGE_INDEX(base)])
#define SH(base, offset) (*(s16 *)((base) + (offset)))
#define SQUAD_SLOT(base, index) (((base) + (index))[ARMY_ORG_OFFSETOF(ArmyOrgLegion, squads)])
#define SAVED_SLOT(base) MENU(base)->saved_slot

static inline void inspect_squad(u8 *menu)
{
    if (SQUAD_ID(menu) >= 0x80) {
        army_org_play_sound_effect(7);
    } else {
        D_801939D5 = SQUAD_ID(menu);
        func_000c4a40(menu + 0x610, 2);
        func_000ae30c(13, 1, 0);
    }
}

void func_000d7a90(void)
{
    u8 *menu, *confirm;
    u8 allowed;
    u16 buttons, index;
    ArmyOrgSquad *squad;
    ArmyOrgLegion *legion;

    switch (PHASE(WORK)) {
    case 0:
        func_000da730();
        if (ARMY_ORG_WORKSPACE->legion_count >= 6) {
            PHASE(WORK) = 99;
            func_000b4a70(0x40006);
        } else if (!func_000bcc28()) {
            PHASE(WORK) = 99;
            func_000b4a70(0x40010);
        } else {
            PHASE(WORK)++;
            func_000b4a70(0x50005);
        }
        break;
    case 1:
        func_000da730();
        {
            u8 *cursor, *input, *phase_menu;
            u8 *menu, *current;

            menu = WORK;
            menu[0x609] = 3;
            cursor = WORK;
            MENU(menu)->field_136 = 36;
            MENU(menu)->field_150 = 0;
            MENU(menu)->field_142 = 0;
            MENU(menu)->field_13A = 0;
            MENU(menu)->field_13C = 0;
            MENU(menu)->field_138 = 3;
            MENU(menu)->field_134 = 3;
            MENU(menu)->field_13E = 3;
            cursor[0x14D] = 0;
            current = WORK;
            current[0x9A] = 0;
            input = WORK;
            MENU(current)->field_130 = 36;
            SQUAD_ID(current) = 0;
            MENU(current)->field_184 = 0;
            MENU(current)->field_182 = 3;
            input[0x97] = 1;
            phase_menu = WORK;
            MENU(input)->field_19A = 0xFE;
            PHASE(phase_menu)++;
        }
        /* fall through */
    case 2:
        WORK[0x14D] = 2;
        func_000b8a94();
        PHASE(WORK)++;
        /* fall through */
    case 3:
        func_000c4058();
        func_000b1f4c(0, 0, 2);
        WORK[0x9A] = 0;
        PHASE(WORK)++;
        /* fall through */
    case 4:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            confirm = WORK;
            inspect_squad(confirm);
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc828(0x80, 2);
            MENU(WORK)->field_130 = 4;
            func_000da730();
            PHASE(WORK) = 99;
        } else if (buttons & 0x8000) {
            ArmyOrgSquad *squad;
            u8 leader;

            squad = &ARMY_ORG_WORKSPACE->squads[SQUAD_ID(WORK)];
            leader = squad->members[squad->leader];
            if (squad->flags & 0x80) {
                if (squad->flags & ARMY_ORG_FLAG_LOCKED) {
                    func_000b4a70(0x4005F);
                } else if ((u8)func_000bba9c(&g_player_character_records[leader])) {
                    func_000b4a70(0x4004B);
                } else {
                    func_000b4a70(0x4007A);
                }
            } else {
                army_org_play_sound_effect(6);
                army_org_assign_squad_to_legion_slot(10, SQUAD_ID(WORK), 0);
                func_000bc828(0x80, 2);
                func_000c0a30(1, 17, 1);
                SLOT(WORK) = 1;
                PHASE(WORK)++;
                func_000b4a70(0x50006);
            }
        } else {
            func_000b1f00();
        }
        break;
    case 5:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            confirm = WORK;
            inspect_squad(confirm);
        } else if (buttons & 0x8000) {
            switch (func_000bfeec(SQUAD_ID(WORK), 25, 1)) {
            case -1:
                army_org_play_sound_effect(6);
                WORK[0x14D] = 0;
                func_000b876c(282, 180, 1);
                WORK[0x9A] = 1;
                PHASE(WORK)++;
                break;
            case 1:
                func_000b4a70(0x4005F);
                break;
            case 5:
            case 8:
                army_org_play_sound_effect(7);
                break;
            case 6:
                func_000b4a70(0x4007A);
                break;
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            PHASE(WORK) = 98;
        } else {
            func_000b1f00();
        }
        break;
    case 6:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            confirm = WORK;
            inspect_squad(confirm);
        } else if (buttons & 0x8000) {
            allowed = 0;
            switch (func_000bfeec(SQUAD_ID(WORK), 25, 1)) {
            case -1:
                menu = WORK;
                legion = &((ArmyOrgWorkspace *)menu)->legions[10];
                if (!SLOT(menu)) {
                    if (!(u8)func_000be820(SQUAD_ID(menu))) {
                        func_000b4a70(0x4003A);
                        break;
                    }
                    if (func_000bea90(legion->squads[0])) {
                        func_000b4a70(0x40049);
                        break;
                    }
                    if (army_org_count_squad_soldier_slots(SQUAD_ID(WORK)) + 1 < legion->count) {
                        PHASE(WORK)++;
                        func_000b4a70(0x6001B);
                        break;
                    }
                    allowed++;
                } else {
                    if (func_000bea90(SQUAD_ID(menu))) {
                        func_000b4a70(0x40049);
                        break;
                    }
                    if (legion->squads[SLOT(WORK)] == ARMY_ORG_EMPTY_SLOT && legion->capacity <= legion->count) {
                        func_000b4a70(0x40007);
                        break;
                    }
                    if (SLOT(WORK) >= 3 && ((u8 *)legion)[SLOT(WORK)] == ARMY_ORG_EMPTY_SLOT) {
                        func_000b4a70(0x40008);
                        break;
                    }
                    allowed++;
                }
                break;
            case 8:
                army_org_play_sound_effect(7);
                break;
            case 1:
                func_000b4a70(0x4005F);
                break;
            case 5:
                func_000b4a70(0x40065);
                break;
            case 6:
                func_000b4a70(0x4007A);
                break;
            }
            if (allowed) {
                army_org_play_sound_effect(0);
                army_org_assign_squad_to_legion_slot(10, SQUAD_ID(WORK), SLOT(WORK));
                WORK[0x9A] = 0;
                WORK[0x14D] = 2;
                func_000b876c(0, 0, 0);
                if (!func_000c415c()) {
                    PHASE(WORK) = 98;
                } else {
                    PHASE(WORK)--;
                }
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b876c(0, 0, 0);
            WORK[0x9A] = 0;
            WORK[0x14D] = 2;
            PHASE(WORK)--;
        } else {
            func_000c8c60(10);
            if (func_000b246c() < 0) {
                func_000b1f24(0, 1);
            }
        }
        break;
    case 7:
        confirm = WORK;
        legion = &((ArmyOrgWorkspace *)confirm)->legions[10];
        if (!confirm[0x9B]) {
            army_org_assign_squad_to_legion_slot(10, SQUAD_ID(confirm), SLOT(confirm));
            func_000b6eac((u8 *)legion);
            WORK[0x14D] = 2;
            PHASE(WORK) = 5;
            WORK[0x9A] = 0;
        } else {
            PHASE(confirm)--;
        }
        break;
    case 98:
        index = func_000da66c();
        army_org_commit_legion(index);
        func_000bacec();
        func_000badd4();
        MENU(WORK)->field_130 = 4;
        func_000da730();
        func_000bc828(0x80, 0);
        PHASE(WORK)++;
        {
            u8 selected_squad = ((ArmyOrgWorkspace *)(index * sizeof(ArmyOrgLegion) + (u32)WORK))->legions[0].squads[0];
            squad = &ARMY_ORG_WORKSPACE->squads[selected_squad];
        }
        D_801939D4 = squad->members[squad->leader];
        func_000b4a70(0x5001C);
        break;
    case 99:
        func_000b745c();
        func_000da77c();
        func_000b4bb8();
        break;
    }
}

static inline void copy_legion(u8 *menu)
{
    memcpy(&LEGION(menu), &PREVIEW_LEGION(menu), sizeof(ArmyOrgLegion));
}

static inline void resume_squad_list(void)
{
    func_000b876c(32, 180, 1);
    WORK[0x9A] = 0;
    WORK[0x14D] = 2;
    PHASE(WORK)--;
}

void func_000d830c(void)
{
    u8 *menu;
    u16 buttons, saved_legion;
    ArmyOrgSquad *squad;
    ArmyOrgLegion *legion;
    u8 allowed;

    switch (PHASE(WORK)) {
    case 0:
        func_000da730();
        if (!ARMY_ORG_WORKSPACE->legion_count) {
            PHASE(WORK) = 99;
            func_000b4a70(0x4000A);
        } else if (!ARMY_ORG_WORKSPACE->independent_squads) {
            PHASE(WORK) = 99;
            func_000b4a70(0x4004C);
        } else {
            PHASE(WORK)++;
            func_000b4a70(0x50012);
        }
        break;
    case 1: {
        u8 *view, *flags;

        MENU(WORK)->field_136 = 8;
        MENU(WORK)->field_156 = 0;
        func_000BA2C0(0, 4);
        WORK[0x14D] = 0;
        view = WORK;
        view[0x609] = 3;
        flags = WORK;
        MENU(view)->field_130 = 8;
        flags[0x9C] = 1;
        PHASE(WORK)++;
        break;
    }
    case 2:
        WORK[0x14D] = 0;
        func_000b8a94();
        PHASE(WORK)++;
        /* fall through */
    case 3:
        func_000c4380();
        WORK[0x9A] = 0;
        PHASE(WORK)++;
        break;
    case 4:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            u8 *view = WORK;
            D_801939D6 = LEGION_ID(view);
            func_000c4a40(view + 0x610, 4);
            func_000ae30c(13, 1, 0);
        } else if (buttons & 0x8000) {
            if (!(LEGION(WORK).flags & 0x80)) {
                army_org_play_sound_effect(6);
                PHASE(WORK)++;
                func_000b4a70(0x50006);
            } else {
                func_000b4a70(0x4005B);
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b4bb8();
        } else {
            func_000b1f00();
        }
        break;
    case 5: {
        u8 *footer;
        u8 *saved, *list, *display, *input;
        u16 previous_top;
        u8 prior_mode;

        saved = WORK;
        saved[0x16D] = saved[0x14D];
        list = WORK;
        MENU(saved)->field_156 = MENU(saved)->field_136;
        MENU(list)->field_15A = MENU(saved)->field_13A;
        MENU(list)->field_154 = MENU(list)->field_158 = MENU(saved)->field_134;
        memcpy(&LEGION(list), &PREVIEW_LEGION(list), sizeof(ArmyOrgLegion));
        MENU(WORK)->field_136 = 36;
        func_000BA2C0(0, 3);
        display = WORK;
        previous_top = MENU(saved)->field_13A;
        display[0x609] = 3;
        input = WORK;
        MENU(display)->field_184 = previous_top;
        MENU(display)->field_130 = 36;
        MENU(saved)->field_13E = MENU(input)->field_154;
        prior_mode = input[0x16D];
        saved[0x14D] = 2;
        footer = WORK;
        MENU(saved)->field_140 = prior_mode;
        MENU(saved)->field_13C = MENU(footer)->field_15A;
        MENU(footer)->field_19A = 0xFE;
        SLOT(footer) = 0;
        footer[0x97] = 1;
        func_000b876c(32, 180, 1);
        func_000b8bf0();
        PHASE(WORK)++;
    }
        /* fall through */
    case 6:
        func_000c415c();
        PHASE(WORK)++;
        func_000ae30c(10, 0, 0);
        break;
    case 7:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            inspect_squad(WORK);
        } else if (buttons & 0x8000) {
            if (LEGION(WORK).flags & 0x10) {
                func_000b4a70(0x4005B);
            } else if (SQUAD(WORK).flags & 2) {
                army_org_play_sound_effect(7);
            } else if (func_000bea90(SQUAD_ID(WORK))) {
                func_000b4a70(0x40049);
            } else {
                u8 *view = WORK;
                u16 squad_id = SQUAD_ID(view);
                s32 offset = squad_id * sizeof(ArmyOrgSquad);
                ArmyOrgSquad *selected;

                if (((ArmyOrgWorkspace *)(view + offset))->squads[0].flags & 0x10) {
                    func_000b4a70(0x4005F);
                } else {
                    selected = &((ArmyOrgWorkspace *)view)->squads[squad_id];
                    if (!(u8)func_000bba9c(&g_player_character_records[selected->members[selected->leader]])) {
                        func_000b4a70(0x4007A);
                    } else {
                        army_org_play_sound_effect(6);
                        func_000b876c(282, 180, 1);
                        WORK[0x14D] = 0;
                        WORK[0x9A] = 1;
                        PHASE(WORK)++;
                    }
                }
            }
        } else if (buttons & 0x4000) {
            u8 *view, *cursor;
            u8 previous_mode;
            u16 previous_position;
            u16 previous_top;
            u16 restored_top;

            memcpy(&PREVIEW_LEGION(WORK), &LEGION(WORK), sizeof(ArmyOrgLegion));
            func_000da964(LEGION_ID(WORK));
            func_000bc828(0x80, 0);
            func_000da730();
            army_org_play_sound_effect(1);
            view = WORK;
            previous_mode = view[0x14D];
            previous_position = MENU(view)->field_134;
            previous_top = MENU(view)->field_13A;
            view[0x609] = 3;
            view[0x14D] = 0;
            cursor = WORK;
            MENU(view)->field_136 = 8;
            MENU(view)->field_130 = 8;
            MENU(view)->field_13E = previous_position;
            MENU(view)->field_140 = previous_mode;
            MENU(view)->field_13C = previous_top;
            MENU(cursor)->field_138 = 4;
            MENU(cursor)->field_134 = 4;
            MENU(cursor)->field_182 = 4;
            MENU(cursor)->field_1A2 = MENU(cursor)->field_19A;
            MENU(cursor)->field_13A = MENU(cursor)->field_15A;
            restored_top = MENU(view)->field_13A;
            MENU(cursor)->field_156 = 0;
            cursor[0x97] = 0;
            MENU(cursor)->field_184 = restored_top;
            func_000b876c(0, 0, 0);
            func_000b8bf0();
            if (!ARMY_ORG_WORKSPACE->independent_squads) {
                PHASE(WORK) = 99;
            } else {
                PHASE(WORK) = 3;
            }
        } else {
            func_000b1f24(0, 0);
            if (func_000b246c() < 0) {
                saved_legion = LEGION_ID(WORK);
                func_000b1f4c(1, 0, 1);
                if (saved_legion != LEGION_ID(WORK)) {
                    copy_legion(WORK);
                    func_000da964(saved_legion);
                    func_000bc828(0x80, 0);
                    func_000c4380();
                    func_000c415c();
                }
            }
        }
        break;
    case 8:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            inspect_squad(WORK);
        } else if (buttons & 0x8000) {
            menu = WORK;
            legion = &PREVIEW_LEGION(menu);
            squad = &SQUAD(menu);
            allowed = 0;
            if (SQUAD(menu).flags & 2) {
                func_000b4a70(0x40065);
            } else if (func_000bea90(SQUAD_ID(menu))) {
                func_000b4a70(0x40049);
            } else if (SQUAD(WORK).flags & 0x10) {
                func_000b4a70(0x4005F);
            } else if (!(u8)func_000bba9c(&g_player_character_records[squad->members[squad->leader]])) {
                func_000b4a70(0x4007A);
            } else if (SLOT(WORK) && legion->squads[SLOT(WORK)] == ARMY_ORG_EMPTY_SLOT && legion->capacity <= legion->count) {
                func_000b4a70(0x40007);
            } else if (SLOT(WORK) >= 3 && ((u8 *)legion)[SLOT(WORK)] == ARMY_ORG_EMPTY_SLOT) {
                func_000b4a70(0x40008);
            } else if (!SLOT(WORK)) {
                if (!(u8)func_000be820(SQUAD_ID(WORK))) {
                    func_000b4a70(0x4004B);
                } else if (func_000bea90(legion->squads[0])) {
                    func_000b4a70(0x40049);
                } else if (army_org_count_squad_soldier_slots(SQUAD_ID(WORK)) + 1 < legion->count) {
                    PHASE(WORK) = 9;
                    func_000b4a70(0x6001B);
                } else {
                    allowed++;
                }
            } else {
                allowed++;
            }
            if (allowed) {
                army_org_play_sound_effect(0);
                army_org_assign_squad_to_legion_slot(LEGION_ID(WORK), SQUAD_ID(WORK), SLOT(WORK));
                copy_legion(WORK);
                resume_squad_list();
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            resume_squad_list();
        } else {
            func_000c8c60(10);
            if (func_000b246c() < 0) {
                func_000b1f24(0, 1);
            }
        }
        break;
    case 9:
        if (!WORK[0x9B]) {
            legion = &LEGION(WORK);
            army_org_assign_squad_to_legion_slot(LEGION_ID(WORK), SQUAD_ID(WORK), SLOT(WORK));
            func_000b6eac((u8 *)legion);
            copy_legion(WORK);
            PHASE(WORK) = 6;
            WORK[0x9A] = 0;
        } else {
            PHASE(WORK) = 8;
        }
        break;
    case 99:
        if (PREVIEW_LEGION(WORK).squads[0] != ARMY_ORG_EMPTY_SLOT) {
            func_000da964(LEGION_ID(WORK));
            func_000bc828(0x80, 0);
            func_000da730();
        }
        func_000b4bb8();
        break;
    }
}

static inline void open_legion_list(u8 *menu)
{
    u8 *active;

    menu[0x14D] = 0;
    active = WORK;
    MENU(menu)->field_136 = 8;
    MENU(active)->field_130 = 8;
    func_000BA2C0(0, 4);
    WORK[0x609] = 3;
}

void func_000d8de4(void)
{
    u8 *menu = WORK;
    ArmyOrgLegion *legion;
    u16 buttons;
    u16 squad;

    switch (PHASE(menu)) {
    case 0:
        if (((ArmyOrgWorkspace *)menu)->legion_count == 0) {
            PHASE(menu) = 99;
            func_000b4a70(0x4000A);
        } else {
            PHASE(menu)++;
            func_000b4a70(0x50013);
        }
        break;
    case 1:
        open_legion_list(menu);
        PHASE(WORK) = 3;
        goto show_legions;
    case 2:
        open_legion_list(menu);
        func_000c4380();
        func_000b8bf0();
        PHASE(WORK) = 4;
        func_000ae30c(10, 0, 0);
        break;
    case 3:
show_legions:
        func_000c4380();
        if (!func_000b8e70(0)) {
            func_000b8a94();
        }
        PHASE(WORK)++;
        func_000ae30c(10, 0, 0);
        break;
    case 4:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            D_801939D6 = LEGION_ID(menu);
            func_000c4a40(menu + 0x610, 4);
            func_000ae30c(13, 1, 0);
        } else if (buttons & 0x8000) {
            if (LEGION(menu).flags & 0x10) {
                func_000b4a70(0x4005C);
            } else {
                army_org_play_sound_effect(6);
                PHASE(WORK)++;
                if (WORK[0x9E]) {
                    WORK[0x9E] = 0;
                    func_000b4a70(0x50007);
                }
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b4bb8();
        } else {
            func_000b1f00();
        }
        break;
    case 5:
        {
            u8 *active;
            u16 old_mode, position;
            old_mode = menu[0x14D];
            menu[0x14D] = 2;
            position = MENU(menu)->field_13A;
            active = WORK;
            MENU(menu)->field_140 = old_mode;
            MENU(menu)->field_13C = position;
            MENU(active)->slot = 0;
        }
        func_000b8bf0();
        func_000b876c(32, 180, 1);
        PHASE(WORK)++;
        func_000ae30c(10, 0, 0);
        break;
    case 6:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            squad = LEGION(menu).squads[SLOT(menu)];
            if (squad >= 0x80) {
                army_org_play_sound_effect(7);
            } else {
                SQUAD_ID(menu) = squad;
                D_801939D5 = squad;
                func_000c4a40(menu + 0x610, 2);
                func_000ae30c(13, 1, 0);
            }
        } else if (buttons & 0x8000) {
            if (LEGION(menu).flags & 0x10) {
                func_000b4a70(0x4005C);
            } else {
                if (!SLOT(menu)) {
                    if (func_000bea90(LEGION(menu).squads[0])) {
                        func_000b4a70(0x4004A);
                        break;
                    }
                    if (!SLOT(WORK)) {
                        PHASE(WORK)++;
                        func_000b4a70(0x6001C);
                        break;
                    }
                }
                legion = &LEGION(WORK);
                if (legion->squads[SLOT(WORK)] == ARMY_ORG_EMPTY_SLOT) {
                    army_org_play_sound_effect(7);
                } else {
                    army_org_play_sound_effect(0);
                }
                func_000b726c(LEGION_ID(WORK), SLOT(WORK));
                legion->field_0A = func_000bd26c(LEGION_ID(WORK));
                legion->field_0B = func_000bd318(LEGION_ID(WORK));
                func_000bacec();
                WORK[0x609] = 3;
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b876c(0, 0, 0);
            {
                u8 *changed = WORK;
                u8 old_mode;
                old_mode = changed[0x14D];
                MENU(changed)->field_156 = 0;
                changed[0x14D] = 0;
                MENU(changed)->field_140 = old_mode;
            }
            func_000b8bf0();
            PHASE(WORK) = 3;
            func_000ae30c(10, 0, 0);
        } else {
            func_000c8c60(LEGION_ID(menu));
            if (func_000b246c() < 0) {
                WORK[0x14D] = 0;
                func_000b1f4c(0, 0, 1);
                WORK[0x14D] = 2;
            }
        }
        break;
    case 7:
        if (!menu[0x9B]) {
            func_000b7164(LEGION_ID(menu));
            func_000bacec();
            WORK[0x609] = 3;
            func_000b876c(0, 0, 0);
            if (ARMY_ORG_WORKSPACE->legion_count) {
                if (!LEGION(WORK).count) {
                    func_000ba790((struct ListMenu *)(WORK + 0x134));
                    MENU(WORK)->field_184 = MENU(WORK)->field_13A;
                }
                army_org_compact_squad_order();
                army_org_compact_legion_order();
                func_000badd4();
                func_000bacec();
                func_000ba790((struct ListMenu *)(WORK + 0x134));
                PHASE(WORK) = 2;
            } else {
                PHASE(WORK) = 99;
            }
        } else {
            PHASE(menu)--;
        }
        break;
    case 99:
        func_000b4bb8();
        break;
    }
}

static inline s32 *page_position(u8 *base)
{
    s32 page_offset = PAGE_INDEX(base) * (s32)sizeof(ArmyOrgMenuPage);
    u8 *address = base + page_offset;
    return (s32 *)(address + 0x1B08);
}

void func_000d9408(void)
{
    u8 *menu = g_army_org_workspace;
    ArmyOrgMenuPage *page;
    s32 direction;
    s32 done;
    u16 previous_legion;
    u16 buttons;

    switch (PHASE(menu)) {
    case 0:
        if (!((ArmyOrgWorkspace *)menu)->legion_count) {
            PHASE(menu) = 99;
            func_000b4a70(0x4000A);
        } else {
            PHASE(menu)++;
            func_000b4a70(0x50014);
        }
        break;
    case 1:
        MENU(menu)->field_136 = 8;
        MENU(menu)->field_156 = 0;
        func_000BA2C0(0, 4);
        g_army_org_workspace[0x14D] = 0;
        g_army_org_workspace[0x609] = 3;
        MENU(g_army_org_workspace)->field_130 = 8;
        PHASE(g_army_org_workspace)++;
        /* fall through */
    case 2:
        func_000c4380();
        func_000b8a94();
        PHASE(g_army_org_workspace)++;
        break;
    case 3:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            D_801939D6 = LEGION_ID(menu);
            func_000c4a40(menu + 0x610, 4);
            func_000ae30c(13, 1, 0);
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            PHASE(g_army_org_workspace) = 99;
        } else if (buttons & 0x8000) {
            if (LEGION(menu).flags & 0x10) {
                func_000b4a70(0x4005D);
            } else {
                army_org_play_sound_effect(6);
                MENU(g_army_org_workspace)->field_144 = 180;
                PAGE_INDEX(g_army_org_workspace)++;
                func_000ad6e0(PAGE_INDEX(g_army_org_workspace), 6, 0);
                *page_position(g_army_org_workspace) = LEGION(g_army_org_workspace).field_07 - 1;
                MENU(g_army_org_workspace)->field_1BCC = 1;
                func_000b876c(32, 32, 1);
                PHASE(g_army_org_workspace)++;
                if (g_army_org_workspace[0x9E]) {
                    g_army_org_workspace[0x9E] = 0;
                    func_000b4a70(0x50008);
                }
            }
        } else {
            func_000b1f00();
        }
        break;
    case 4:
        done = 0;
        page = &PAGE(menu);
        direction = func_000b246c();
        if (direction == 3) {
            if (++page->position >= page->count) {
                page->position = 0;
            }
            army_org_play_sound_effect(2);
        } else if (direction == 2) {
            if (--page->position < 0) {
                page->position = page->count - 1;
            }
            army_org_play_sound_effect(2);
        } else if (D_800E8100 & 0x1000) {
            army_org_play_sound_effect(16);
            func_000b4a70(page->position | 0x120000);
        } else if (D_800E8100 & 0x8000) {
            if (LEGION(g_army_org_workspace).flags & 0x10) {
                func_000b4a70(0x4005D);
            } else {
                army_org_play_sound_effect(0);
                LEGION(g_army_org_workspace).field_07 = page->position + 1;
                done = 1;
            }
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            done = 1;
        } else if (func_000b246c() < 0) {
            previous_legion = MENU(g_army_org_workspace)->legion_index;
            func_000b1f24(0, 1);
            if (previous_legion != MENU(g_army_org_workspace)->legion_index) {
                *page_position(g_army_org_workspace) = LEGION(g_army_org_workspace).field_07 - 1;
            }
        }
        if (done) {
            func_000b876c(0, 0, 0);
            MENU(g_army_org_workspace)->field_1BCC = 0;
            PAGE_INDEX(g_army_org_workspace)--;
            PHASE(g_army_org_workspace)--;
        }
        break;
    case 99:
        PAGE_INDEX(menu) = 1;
        MENU(menu)->field_1BCC = 0;
        *page_position(menu) = 3;
        func_000ada30(PAGE_INDEX(menu), 3);
        func_000b4bb8();
        break;
    }
}

static inline u8 update_preview(u8 *legion, u8 *menu)
{
    u8 *preview, *slot;
    u8 squad, leader, invalid;
    preview = (u8 *)&PREVIEW_LEGION(menu);
    memcpy(legion, preview, sizeof(ArmyOrgLegion));
    slot = &preview[SLOT(WORK)];
    squad = SQUAD_SLOT(slot, 0);
    SQUAD_SLOT(slot, 0) = SQUAD_SLOT(preview, SAVED_SLOT(WORK));
    SQUAD_SLOT(preview, SAVED_SLOT(WORK)) = squad;
    leader = PREVIEW_LEGION(menu).squads[0];
    invalid = 0;
    if (leader != ARMY_ORG_EMPTY_SLOT && (u8)func_000be820(leader))
        goto check_columns;
    invalid = 1;
    goto store_missing;
check_columns:
    if (PREVIEW_LEGION(menu).squads[1] == ARMY_ORG_EMPTY_SLOT &&
        PREVIEW_LEGION(menu).squads[3] != ARMY_ORG_EMPTY_SLOT)
        goto add_missing;
    {
        u8 slot = PREVIEW_LEGION(menu).squads[2];
        if (slot == ARMY_ORG_EMPTY_SLOT && PREVIEW_LEGION(menu).squads[4] != slot)
            goto add_missing;
    }
    goto store_missing;
add_missing:
    invalid += 1;
store_missing:
    return invalid;
}

void func_000d98fc(void)
{
    u16 current_legion;
    s16 cancel_x, cancel_y, cancel_w, cancel_h;
    s16 finish_x, finish_y, finish_w, finish_h;
    s16 confirm_x, confirm_y, confirm_w, confirm_h;
    s16 inspected_squad;
    s16 phase;
    s32 old_squad;
    u8 invalid;
    s32 changed;
    u16 cursor;
    u16 position;
    u16 target_slot;
    u16 next_menu;
    u16 next_page;
    u8 *preview_menu;
    u8 *window;
    u8 *status_menu;
    u8 *preview;
    u8 *preview_slot;
    u8 swap_squad;
    u8 leader;
    u8 displaced;
    u8 destination_squad;
    u8 source_squad;
    u8 legion_flags;
    u8 inspect_id;
    u8 selected_squad;
    u8 previous_mode;
    u8 middle_squad;
    u8 *highlight_row;
    u8 *legion_rows;
    u8 *legion;
    u8 *highlight;
    u8 *cancel_row;
    u8 *commit_row;
    u8 *legion_slot;

    phase = PHASE(WORK);
    switch (phase) {
    case 0:
        if (ARMY_ORG_WORKSPACE->legion_count == 0) {
            PHASE(WORK) = 99;
            func_000b4a70(0x4000A);
            return;
        }
        PHASE(WORK) = phase + 1;
        func_000b4a70(0x50015);
        return;
    case 1:
        SH(WORK, 0x136) = 8;
        func_000BA2C0(0, 4);
        {
            u8 *menu, *flags, *active;
            WORK[0x14D] = 0;
            menu = WORK;
            menu[0x609] = 3;
            flags = WORK;
            SH(menu, 0x130) = 8;
            flags[0x9C] = 1;
            active = WORK;
            SH(active, 0x19A) = 0;
            PHASE(active)++;
        }

    /* Fall through to refresh the list. */
    case 2:
        func_000c4380();
        func_000b8a94();
        WORK[0x9A] = 0;
        PHASE(WORK)++;
        return;
    case 3:
        if (D_800E8100 & 0x1000) {
            D_801939D6 = (u8)LEGION_ID(WORK);
            func_000c4a40(WORK + 0x610, 4);
            func_000ae30c(13, 1, 0);
            return;
        }
        if (D_800E8100 & 0x8000) {
            {
                u8 *menu = WORK;
                s32 index = LEGION_ID(menu);
                legion_flags = ((ArmyOrgWorkspace *)menu)->legions[index].flags;
            }
            if (legion_flags & ARMY_ORG_FLAG_LOCKED) {
                func_000b4a70(0x4005E);
                return;
            }
            if (legion_flags & 0x80) {
                army_org_play_sound_effect(7);
                return;
            }
            army_org_play_sound_effect(6);
            PHASE(WORK)++;
            if (WORK[0x9E] == 0) {
                return;
            }
            WORK[0x9E] = 0;
            func_000b4a70(0x50009);
            return;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            PHASE(WORK) = 99;
            return;
        }
        func_000b1f00();
        return;
    case 4: {
        u8 *menu;
        source_squad = func_000ba8a8(1);
        menu = WORK;
        highlight_row = menu + source_squad * sizeof(ArmyOrgSquad);
    }
        highlight_row[0x117D] |= 0x80;
        {
            u8 *menu = WORK;
            u16 old_mode = menu[0x14D];
            u16 position = MENU(menu)->field_13A;
            menu[0x14D] = 2;
            MENU(menu)->field_140 = old_mode;
            MENU(menu)->field_13C = position;
        }
        func_000b8bf0();
        func_000b876c(0x20, 0xB4, 1);
        PHASE(WORK)++;
    /* Fall through to handle the current input. */
    case 5:
        if (D_800E8100 & 0x1000) {
            {
                u8 *menu = WORK;
                int index = LEGION_ID(menu);
                u8 *legion = menu + index * sizeof(ArmyOrgLegion);
                int selected = SLOT(menu);
                inspect_id = (legion + selected)[0x10D6];
            }
            if (inspect_id >= 0x80) {
                army_org_play_sound_effect(7);
                return;
            }
            inspected_squad = inspect_id;
            SH(WORK, 0x18C) = inspected_squad;
            D_801939D5 = (u8)inspected_squad;
            func_000c4a40(WORK + 0x610, 2);
            next_menu = 13;
            next_page = 1;
            func_000ae30c(next_menu, next_page, 0U);
            return;
        }
        if (!(D_800E8100 & 0x8000)) {
            goto check_squad_cancel;
        }
        cursor = SLOT(WORK);
        legion_rows = WORK + (LEGION_ID(WORK) * sizeof(ArmyOrgLegion));
        if ((legion_rows + cursor)[0x10D6] == ARMY_ORG_EMPTY_SLOT) {
            army_org_play_sound_effect(7);
            return;
        }
        if (legion_rows[0x10D5] & ARMY_ORG_FLAG_LOCKED) {
            func_000b4a70(0x4005E);
            return;
        }
        if (cursor == 0 && func_000bea90(legion_rows[0x10D6])) {
            func_000b4a70(0x40049);
            return;
        }
        army_org_play_sound_effect(6);
        {
            u8 *menu = WORK;
            current_legion = LEGION_ID(menu);
            legion = (u8 *)&((ArmyOrgWorkspace *)menu)->legions[current_legion];
            position = SLOT(menu);
            SAVED_SLOT(menu) = position;
            selected_squad = SQUAD_SLOT(legion, position);
        }
        if (selected_squad != ARMY_ORG_EMPTY_SLOT) {
            highlight = WORK + (selected_squad * sizeof(ArmyOrgSquad));
            highlight[0x117D] |= 0x80;
        }
        window = func_000b8e70(0);
        func_000b90e4(window, func_000A0DAC, 0x18, SH(window, 0x12), 0x9A, (s16)(WORD(window, 0x10) + 0x30));
        func_000b93d4(2U, 0xAU, func_000a118c, 0x120, 0x14, 0x128, 0x1C, 0xA6, 0x14, 0x128, 0x44);
        func_000b876c(0, 0, 0);
        WORK[0xA2] = 1;
        WORK[0x9A] = 1;
        PHASE(WORK)++;
        return;
    check_squad_cancel:
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            {
                s32 picked = func_000ba8a8(1);
                u8 *menu = WORK;
                u8 *squad = menu + (u8)picked * sizeof(ArmyOrgSquad);
                squad[0x117D] &= 0x7F;
            }
            {
                u8 *menu = WORK;
                previous_mode = menu[0x14D];
                WORK[0x14D] = 0;
                SH(menu, 0x140) = previous_mode;
            }
            func_000b8bf0();
            func_000b876c(0, 0, 0);
            PHASE(WORK) -= 2;
            func_000ae30c(10, 0, 0);
            return;
        }
        func_000c8c60(LEGION_ID(WORK));
        if (func_000b246c() >= 0) {
            return;
        }
        WORK[0x14D] = 0;
        func_000b1f4c(0, 0U, 1U);
        WORK[0x14D] = 2U;
        return;
    case 6:
        changed = 0;
        current_legion = LEGION_ID(WORK);
        legion = (u8 *)&ARMY_ORG_WORKSPACE->legions[current_legion];
        if (!(D_800E8100 & 0x8000)) {
            goto check_swap_cancel;
        }
        target_slot = SLOT(WORK);
        if (SAVED_SLOT(WORK) == target_slot) {
            army_org_play_sound_effect(7);
            goto refresh_preview;
        }
        if (target_slot == 0 && func_000bea90(ARMY_ORG_WORKSPACE->legions[current_legion].squads[0])) {
            func_000b4a70(0x40049);
            goto refresh_preview;
        }
        preview_menu = WORK;
        preview = (u8 *)&PREVIEW_LEGION(preview_menu);
        source_squad = SQUAD_SLOT(legion, SAVED_SLOT(preview_menu));
        memcpy(legion, preview, sizeof(ArmyOrgLegion));
        preview_slot = &preview[SLOT(WORK)];
        swap_squad = SQUAD_SLOT(preview_slot, 0);
        SQUAD_SLOT(preview_slot, 0) = SQUAD_SLOT(preview, SAVED_SLOT(WORK));
        SQUAD_SLOT(preview, SAVED_SLOT(WORK)) = swap_squad;
        leader = PREVIEW_LEGION(preview_menu).squads[0];
        if (leader == ARMY_ORG_EMPTY_SLOT) {
            func_000b4a70(0x40043);
            goto refresh_preview;
        }
        if (!((u8)func_000be820(leader))) {
            func_000b4a70(0x4003A);
            goto refresh_preview;
        }
        if (PREVIEW_LEGION(preview_menu).squads[1] == ARMY_ORG_EMPTY_SLOT &&
            PREVIEW_LEGION(preview_menu).squads[3] != ARMY_ORG_EMPTY_SLOT) {
            goto invalid_formation;
        }
        middle_squad = PREVIEW_LEGION(preview_menu).squads[2];
        if (middle_squad == ARMY_ORG_EMPTY_SLOT &&
            PREVIEW_LEGION(preview_menu).squads[4] != middle_squad) {
        invalid_formation:
            func_000b4a70(0x40008);
            goto refresh_preview;
        }
        if ((army_org_count_squad_soldier_slots(preview[2]) + 1) < (s32)((ArmyOrgLegion *)legion)->count) {
            PHASE(WORK)++;
            func_000b4a70(0x4001B);
            goto refresh_preview;
        }
        {
            u8 *menu;
            u8 *squad;
            s32 member = source_squad;
            if (member != ARMY_ORG_EMPTY_SLOT) {
                menu = WORK;
                squad = menu + member * sizeof(ArmyOrgSquad);
                squad[0x117D] &= 0x7F;
            }
        }
        if (SLOT(WORK) == SAVED_SLOT(WORK)) {
            goto refresh_preview;
        }
        army_org_play_sound_effect(0);
        legion_slot = legion + SLOT(WORK);
        displaced = SQUAD_SLOT(legion_slot, 0);
        SQUAD_SLOT(legion_slot, 0) = SQUAD_SLOT(legion, SAVED_SLOT(WORK));
        SQUAD_SLOT(legion, SAVED_SLOT(WORK)) = displaced;
        changed++;
        ((ArmyOrgLegion *)legion)->capacity =
            (s8)(army_org_count_squad_soldier_slots(((ArmyOrgLegion *)legion)->squads[0]) + 1);
        func_000b876c(0x20, 0xB4, 1);
        WORK[0x9A] = 0;
        PHASE(WORK)--;
        goto refresh_preview;
    check_swap_cancel:
        if (!(D_800E8100 & 0x4000)) {
            goto move_swap_cursor;
        }
        army_org_play_sound_effect(1);
        WORK[0x9A] = 0;
        source_squad = SQUAD_SLOT(legion, SAVED_SLOT(WORK));
        if (source_squad != ARMY_ORG_EMPTY_SLOT) {
            cancel_row = WORK + (source_squad * sizeof(ArmyOrgSquad));
            cancel_row[0x117D] &= 0x7F;
        }
        window = func_000b8e70(0);
        func_000b4700(&cancel_x, &cancel_y, &cancel_w, &cancel_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, cancel_x, cancel_y, cancel_w, cancel_h);
        func_000b876c(0x20, 0xB4, 1);
        WORK[0x9A] = 0;
        PHASE(WORK)--;
        func_000ae30c(10, 0, 0);
        goto refresh_preview;
    move_swap_cursor:
        func_000c8c60(current_legion);
    refresh_preview:
        status_menu = WORK;
        if (PHASE(status_menu) == 6) {
            invalid = update_preview(legion, status_menu);
            WORK[0xA2] = invalid != 0;
        }
        if (changed == 0) {
            return;
        }
        window = func_000b8e70(0);
        func_000b4700(&finish_x, &finish_y, &finish_w, &finish_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, finish_x, finish_y, finish_w, finish_h);
        next_menu = 0xA;
        next_page = 0;
        func_000ae30c(next_menu, next_page, 0U);
        return;
    case 7:
        if (WORK[0x9B] != 0) {
            goto previous_phase;
        }
        legion = WORK + ((LEGION_ID(WORK) * sizeof(ArmyOrgLegion)) +
                         ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, legions));
        source_squad = SQUAD_SLOT(legion, SAVED_SLOT(WORK));
        destination_squad = SQUAD_SLOT(legion, SLOT(WORK));
        old_squad = source_squad;
        if (old_squad != ARMY_ORG_EMPTY_SLOT) {
            commit_row = WORK + (old_squad * sizeof(ArmyOrgSquad));
            commit_row[0x117D] &= 0x7F;
        }
        SQUAD_SLOT(legion, SLOT(WORK)) = source_squad;
        SQUAD_SLOT(legion, SAVED_SLOT(WORK)) = destination_squad;
        ((ArmyOrgLegion *)legion)->capacity = (s8)(army_org_count_squad_soldier_slots(destination_squad) + 1);
        func_000b6eac(legion);
        ((ArmyOrgLegion *)legion)->field_0B = func_000bd318(LEGION_ID(WORK));
        ((ArmyOrgLegion *)legion)->field_0A = func_000bd26c(LEGION_ID(WORK));
        window = func_000b8e70(0);
        func_000b4700(&confirm_x, &confirm_y, &confirm_w, &confirm_h);
        func_000b9234(2);
        func_000b90e4(window, func_000a0560, confirm_x, confirm_y, confirm_w, confirm_h);
        WORK[0x609] = 3;
        PHASE(WORK) -= 2;
        func_000ae30c(10, 0, 0);
        return;
    previous_phase:
        PHASE(WORK) = phase - 1;
        return;
    case 99:
        func_000b4bb8();
        return;
    }
}

static void army_org_commit_legion(u16 legion)
{
    int slot;
    ArmyOrgLegion *row;
    bcopy(&ARMY_ORG_WORKSPACE->legions[10], &ARMY_ORG_WORKSPACE->legions[legion], sizeof(ArmyOrgLegion));
    for (slot = 0; slot < 5; slot++) {
        u8 squad = ARMY_ORG_WORKSPACE->legions[legion].squads[slot];
        if (squad != 0xFF) {
            ARMY_ORG_WORKSPACE->squads[squad].legion = legion;
            if (!(ARMY_ORG_WORKSPACE->squads[squad].flags & 8)) {
                ARMY_ORG_WORKSPACE->independent_squads--;
            }
            ARMY_ORG_WORKSPACE->squads[squad].flags |= 8;
            func_000c43d8(squad);
        }
    }
    ARMY_ORG_WORKSPACE->legion_count++;
    row = &ARMY_ORG_WORKSPACE->legions[legion];
    row->number = func_000da69c();
    row->flags = 0;
    row->field_07 = 1;
    row->field_0A = func_000bd26c(legion);
    row->field_0B = func_000bd318(legion);
    army_org_compact_legion_order();
}

static u8 func_000da66c(void) {
    s32 i;
    for (i = 0; i < 10; i++) {
        if (ARMY_ORG_WORKSPACE->legions[i].count == 0) {
            break;
        }
    }
    return i;
}

static u8 func_000da69c(void) {
    u8 used[6];
    s32 i;
    bzero(used, 6);
    for (i = 0; i < 10; i++) {
        ArmyOrgLegion *sq = &ARMY_ORG_WORKSPACE->legions[i];
        if (sq->count != 0 && sq->number != 0) {
            used[sq->number - 1] = 1;
        }
    }
    for (i = 0; i < 6; i++) {
        if (used[i] == 0) {
            break;
        }
    }
    return i + 1;
}

static void func_000da730(void) {
    ArmyOrgWorkspace *s = ARMY_ORG_WORKSPACE;
    s32 none;
    s32 i;
    s->legions[10].capacity = 0;
    s->legions[10].count = 0;
    s->legions[10].field_07 = 0;
    none = 0xFF;
    s->legions[10].source = 0xFF;
    s->legions[10].field_0B = 0;
    s->legions[10].field_0C = 0;
    s->legions[10].number = 0;
    {
        ArmyOrgLegion *p = (ArmyOrgLegion *)((u8 *)&s->legions[10] + 4);
        for (i = 4; i >= 0; i--) {
            p->squads[0] = none;
            p = (ArmyOrgLegion *)((u8 *)p - 1);
        }
    }
}

static void func_000da77c(void) {
    s32 i;
    for (i = 0; i < 0x1E; i++) {
        ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[i];
        if (g->leader != 0xFF && g->legion == 10) {
            g->legion = 0xFF;
            g->flags &= 0xF7;
        }
    }
}

static void army_org_assign_squad_to_legion_slot(u16 g, u16 sq, u16 slot) {
    ArmyOrgLegion *gr = &ARMY_ORG_WORKSPACE->legions[g];
    if (gr->squads[slot] != 0xFF) {
        ARMY_ORG_WORKSPACE->squads[gr->squads[slot]].legion = 0xFF;
        func_000daa84(g, slot);
        if (ARMY_ORG_WORKSPACE->squads[gr->squads[slot]].flags & 8) {
            ARMY_ORG_WORKSPACE->independent_squads++;
        }
        ARMY_ORG_WORKSPACE->squads[gr->squads[slot]].flags = 0;
        gr->count--;
        func_000bacec();
    }
    if (slot == 0) {
        gr->capacity = army_org_count_squad_soldier_slots(sq) + 1;
    }
    ARMY_ORG_WORKSPACE->squads[sq].legion = g;
    gr->count++;
    gr->squads[slot] = sq;
    ARMY_ORG_WORKSPACE->squads[sq].flags |= 0x82;
}

static void func_000da964(u16 legion)
{
    int slot;
    ArmyOrgLegion *row = &ARMY_ORG_WORKSPACE->legions[legion];
    for (slot = 0; slot < 5; slot++) {
        u8 squad = row->squads[slot];
        if (squad != 0xFF) {
            ARMY_ORG_WORKSPACE->squads[squad].legion = legion;
            if (!(ARMY_ORG_WORKSPACE->squads[squad].flags & 8)) {
                ARMY_ORG_WORKSPACE->independent_squads--;
            }
            ARMY_ORG_WORKSPACE->squads[squad].flags |= 8;
            func_000c43d8(squad);
        }
    }
    row->field_0A = func_000bd26c(legion);
    row->field_0B = func_000bd318(legion);
    army_org_compact_squad_order();
    army_org_compact_legion_order();
    func_000badd4();
    func_000bacec();
}

static void func_000daa84(u8 sq, u8 k) {
    ArmyOrgLegion *e = &ARMY_ORG_WORKSPACE->legions[sq];
    ArmyOrgSquad *g = &ARMY_ORG_WORKSPACE->squads[e->squads[k]];
    s32 i;
    for (i = 0; i < 9; i++) {
        u8 m = g->members[i];
        if (m != 0xFF) {
            u8 *p = g_army_org_workspace + (m * sizeof(ArmyOrgMember) + ARMY_ORG_OFFSETOF(ArmyOrgWorkspace, members));
            *p &= 0xDF;
        }
    }
}
