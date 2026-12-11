#include "game/army_org_window.h"
#include "game/army_org_list_cursor.h"
#include "game/menu_cursor_stack.h"
#include "game/character_record.h"

#define WORK g_army_org_workspace
#define H(base, offset) (*(u16 *)((base) + (offset)))
#define PHASE(base) (*(s16 *)((base) + 0x122))
#define SQUAD(base) (((ArmyOrgWorkspace *)(base))->squads[H(base, 0x18C)])
#define MEMBER(base) (SQUAD(base).members[H(base, 0x19A)])

extern u8 D_801939D5;
void func_000b4a70(s32 message);
void func_000BA2C0(s32 type, s32 mode);
void func_000b8a94(void);
s32 func_000b94b0(u16 kind, u8 mode, ArmyOrgWindowCallback draw, s16 x, s16 y, s16 w, s16 h);
void func_0009a8bc(s32 first, s32 window, u8 alternate);
void func_000b9234(s32 id);
s32 func_000bfeec(u8 squad, u16 checks, u8 mode);
void func_000b1f24(u8 first, u8 second);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000c8afc(s32 squad);
s32 func_000b246c(void);
void func_000c8438(u8 squad);
void func_000c4a40(void *buffer, s32 mode);
void func_000b4bb8(void);

extern u8 D_801939D4;
u16 func_000c0a30(u8 mode, u16 position, u8 duration);
void func_000b1f00(void);
void func_000bc7e4(s32 clear, s32 set);
s32 func_000c01dc(u8 member, u16 checks, u8 mode);
s32 army_org_find_squad_legion(s32 squad);
u8 class_get_leadership(s32 primary, s32 secondary);
void func_000b7910(u16 squad, u16 slot);
void func_000b7164(u16 legion);
u16 func_000bacec(void);
struct ListMenu;
void func_000ba790(struct ListMenu *menu);

void func_000d4e08(void)
{
    u16 buttons;
    u16 selection;

    switch (PHASE(WORK)) {
    case 0:
        PHASE(WORK)++;
        func_000b4a70(0x5000D);
        break;
    case 1: {
        u8 *menu = WORK;
        u8 *active;
        s16 position;

        menu[0x14D] = 2;
        active = WORK;
        H(menu, 0x136) = 12;
        H(active, 0x130) = 12;
        func_000BA2C0(0, 3);
        {
            u8 *cursor;
            cursor = WORK;
            position = H(cursor, 0x186);
            if (position > 0 && (s16)(position % 2) == 1) {
                H(cursor, 0x186) = position - 1;
            }
        }
        WORK[0x97] = 1;
        PHASE(WORK)++;
    }
        /* fall through */
    case 2:
        func_000b8a94();
        func_000b94b0(0x12, 10, func_0009a8bc, 24, 169, 180, 224);
        PHASE(WORK)++;
        /* fall through */
    case 3:
        func_000c0a30(1, 19, 0);
        PHASE(WORK)++;
        func_000ae30c(10, 0, 0);
        break;
    case 4: {
        u8 *menu;
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            menu = WORK;
            if (H(menu, 0x18C) < 0x80) {
                D_801939D5 = H(menu, 0x18C);
                func_000c4a40(menu + 0x610, 2);
                func_000ae30c(13, 1, 0);
            } else {
                army_org_play_sound_effect(7);
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b9234(0x12);
            PHASE(WORK) = 99;
            func_000ae30c(10, 0, 0);
        } else if (buttons & 0x8000) {
            switch (func_000bfeec((u8)H(WORK, 0x18C), 0x1B, 0)) {
            case -1:
                army_org_play_sound_effect(6);
                PHASE(WORK)++;
                if (WORK[0x9E]) {
                    WORK[0x9E] = 0;
                    func_000b4a70(0x50000);
                }
                break;
            case 2:
                func_000b4a70(0x4001D);
                break;
            case 1:
                func_000b4a70(0x40074);
                break;
            case 4:
                army_org_play_sound_effect(7);
                break;
            }
        } else {
            func_000b1f00();
        }
        break;
    }
    case 5: {
        u8 *menu = WORK, *effect, *current;

        menu[0x9A] = 1;
        effect = WORK;
        H(menu, 0x182) = 6;
        H(menu, 0xA4) = 4;
        effect[0x10B9] = 5;
        current = WORK;
        *(s32 *)(effect + 0x10BC) = 777;
        H(effect, 0x10C6) = 1;
        H(current, 0x19A) = 4;
        func_000c0a30(0, 320, 5);
        func_000b876c(282, 180, 1);
        PHASE(WORK)++;
        break;
    }
    case 6: {
        u8 *menu;
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            menu = WORK;
            if (H(menu, 0x18C) < 0x80) {
                s16 selected = MEMBER(menu);
                H(menu, 0x18A) = selected;
                if (selected != ARMY_ORG_EMPTY_SLOT) {
                    D_801939D4 = selected;
                    func_000c4a40(menu + 0x610, 0);
                    func_000ae30c(13, 1, 0);
                    break;
                }
            }
            army_org_play_sound_effect(7);
        } else if (buttons & 0x4000) {
            u8 *cursor, *current;
            army_org_play_sound_effect(1);
            func_000bc7e4(0x80, 2);
            current = WORK;
            current[0x9A] = 0;
            cursor = WORK;
            H(current, 0x182) = 3;
            H(current, 0xA4) = 0;
            cursor[0x14D] = 2;
            H(WORK, 0x10C6) = 0;
            func_000b876c(0, 0, 0);
            PHASE(WORK) = 4;
            func_000ae30c(10, 0, 0);
        } else if (buttons & 0x8000) {
            selection = (u8)H(WORK, 0x18C);
            switch (func_000bfeec(selection, 0x1B, 2)) {
            case -1:
                switch (func_000c01dc(ARMY_ORG_WORKSPACE->squads[(u8)selection].members[H(WORK, 0x19A)], 0x1C0, 5)) {
                case -1:
                    PHASE(WORK)++;
                    break;
                case 7:
                case 9:
                    func_000b4a70(0x4000F);
                    break;
                case 11:
                    func_000b4a70(0x40078);
                    break;
                case 8:
                    army_org_play_sound_effect(7);
                    break;
                case 10:
                    func_000b4a70(0x40074);
                    break;
                }
                break;
            case 2:
                func_000b4a70(0x4001D);
                break;
            case 1:
                func_000b4a70(0x40074);
                break;
            case 4:
                army_org_play_sound_effect(7);
                break;
            case 5:
                func_000b4a70(0x40077);
                break;
            }
        } else {
            func_000c8afc(H(WORK, 0x18C));
            if (func_000b246c() < 0) {
                func_000b1f24(0, 1);
                func_000c8438(H(WORK, 0x18C));
                if (H(WORK, 0x18C) >= 0x80) {
                    H(WORK, 0x18A) = ARMY_ORG_EMPTY_SLOT;
                } else {
                    H(WORK, 0x18A) = MEMBER(WORK);
                }
            }
        }
        break;
    }
    case 7: {
        u8 squad;
        u8 *menu = WORK;
        ArmyOrgWorkspace *army = (ArmyOrgWorkspace *)menu;
        ArmyOrgSquad *row;
        u16 slot;
        u8 attributes;

        squad = (u8)H(menu, 0x18C);
        slot = H(menu, 0x19A);
        selection = army->squads[squad].members[slot];
        row = &army->squads[squad];
        attributes = row->flags;
        if ((attributes & 8) &&
            army->legions[(u8)army_org_find_squad_legion(squad)].squads[0] == squad &&
            class_get_leadership(g_player_character_records[selection].record.primary_class_id,
                                 g_player_character_records[selection].record.secondary_class_id) != 2) {
            PHASE(WORK)++;
            func_000b4a70(0x4002A);
        } else {
            army_org_play_sound_effect(0);
            func_000b7910(H(WORK, 0x18C), H(WORK, 0x19A));
            PHASE(WORK)--;
        }
        break;
    }
    case 8: {
        u8 *menu = WORK;
        if (!menu[0x9B]) {
            func_000b7910(H(menu, 0x18C), H(menu, 0x19A));
            func_000b7164(H(WORK, 0x18E));
            func_000bacec();
            func_000bc7e4(0x80, 2);
            {
                u8 *display = WORK;
                u8 *mode;
                display[0x9A] = 0;
                mode = WORK;
                selection = 3;
                H(display, 0x182) = selection;
                mode[0x14D] = 2;
            }
            H(WORK, 0x10C6) = 0;
            func_000ba790((struct ListMenu *)(WORK + 0x134));
            func_000b876c(0, 0, 0);
            PHASE(WORK) = selection;
        } else {
            PHASE(menu) = 6;
        }
        break;
    }
    case 99:
        func_000b4bb8();
        break;
    }
}
