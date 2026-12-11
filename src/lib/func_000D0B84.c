#include "game/army_org.h"
#include "game/army_org_sprite_preview.h"
#include "game/army_org_list_cursor.h"
#include "game/menu_cursor_stack.h"

extern u8 D_801939D4;
void func_000b4a70(s32 message);
void func_000BA2C0(s32 list_index, s32 selection);
u16 func_000c0a30(u8 member, u16 mask, u8 mode);
void func_000b8a94(void);
void func_000b1f4c(s32 effect, u8 mode, u8 selection);
void func_000bc7e4(s32 flags, s32 mode);
s32 func_000c01dc(u8 member, u16 mask, u8 mode);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000b8aec(void);
void func_000b1f00(void);
void func_000c4a40(void *buffer, s32 mode);
void func_000b8b60(void);
void func_000b1f24(u8 squad, u8 mode);
void func_000bb1ec(u8 member);
void func_000b4bb8(void);

#define MENU g_army_org_workspace
#define HALF(base, offset) (*(u16 *)((base) + (offset)))
#define PHASE(base) (*(s16 *)((base) + 0x122))
#define FIELD(type, base, offset) (*(type *)((base) + (offset)))
#define MEMBER(base) (*(s16 *)((base) + 0x18A))

void func_000D0B84(void)
{
    s16 selected_member;
    s16 phase;
    s16 preview_member;
    s32 selection_result;
    s32 preview_result;
    s32 mode;
    u16 selection_message;
    s32 preview_message;
    u8 *buffer;

    phase = PHASE(MENU);
    switch (phase) {
    case 0:
        PHASE(MENU) = phase + 1;
        func_000b4a70(0x50017);
        return;
    case 1: {
        u8 *menu = MENU;
        u8 *display;
        menu[0x14D] = 1;
        display = MENU;
        *(u16 *)(menu + 0x136) = 14;
        *(u16 *)(display + 0x130) = 14;
        func_000BA2C0(0, 2);
        PHASE(MENU)++;
    }
        /* fall through */
    case 2:
        func_000c0a30(0, 0x1E3, 7);
        FIELD(s32, MENU, 0x10AC) = 0x309;
        FIELD(s16, MENU, 0x10C4) = 1;
        func_000b8a94();
        PHASE(MENU) = 4;
        func_000ae30c(10, 0, 0);
        return;
    case 3:
        FIELD(s32, MENU, 0x10AC) = 0x309;
        FIELD(s16, MENU, 0x10C4) = 1;
        func_000b1f4c(0, 0, 2);
        PHASE(MENU)++;
    /* fall through */
    case 4:
        if (D_800E8100 & 0x1000) {
            selected_member = MEMBER(MENU);
            if (selected_member == ARMY_ORG_EMPTY_SLOT) {
                goto empty_member;
            }
            D_801939D4 = (u8)selected_member;
            buffer = MENU + 0x610;
            mode = MENU[0x98];
            mode ^= 1;
            mode = !mode;
            goto open_member_window;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            FIELD(s16, MENU, 0x10C4) = 0;
            func_000bc7e4(0x80, 2);
            PHASE(MENU) = 99;
            return;
        }
        selection_message = 0;
        if (D_800E8100 & 0x8000) {
            selection_result = func_000c01dc((u8)MEMBER(MENU), 0x1E3, 7);
            switch (selection_result) {
            case -1:
                army_org_play_sound_effect(6);
                MENU[0x9F] = 1;
                MENU[0x99] = 1;
                MENU[0x14D] = 1;
                MENU[0x10A9] = 9;
                func_000b876c(0x11A, 0xA6, 1);
                func_000c6fe8((u16)MEMBER(MENU));
                HALF(MENU, 0xA4) |= 0x40;
                func_000b8aec();
                PHASE(MENU)++;
                func_000ae30c(10, 0, 0);
                break;
            case 1:
                selection_message = 0x32;
                break;
            case 2:
                selection_message = 0x33;
                break;
            case 6:
            case 7:
                selection_message = 0x34;
                break;
            case 8:
                army_org_play_sound_effect(7);
                break;
            case 9:
                selection_message = 0x51;
                break;
            }
            if (selection_message == 0) {
                return;
            }
            func_000b4a70(selection_message | 0x40000);
            return;
        }
        func_000b1f00();
        return;
    case 5:
        if (D_800E8100 & 0x1000) {
            preview_member = MEMBER(MENU);
            if (preview_member == ARMY_ORG_EMPTY_SLOT) {
empty_member:
                army_org_play_sound_effect(7);
                return;
            }
            D_801939D4 = (u8)preview_member;
            buffer = MENU + 0x610;
            mode = 5;
open_member_window:
            func_000c4a40(buffer, mode);
            func_000ae30c(13, 1, 0);
            return;
        }
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            MENU[0x9F] = 0;
            MENU[0x99] = 0;
            MENU[0x10A9] = 0;
            func_000b876c(0, 0, 0);
            func_000b8b60();
            {
                u16 previous_phase = HALF(MENU, 0x122) - 1;
                HALF(MENU, 0xA4) &= ~0x40;
                HALF(MENU, 0x122) = previous_phase;
            }
            func_000ae30c(10, 0, 0);
            return;
        }
        preview_message = 0;
        if (D_800E8100 & 0x8000) {
            preview_result = func_000c01dc((u8)MEMBER(MENU), 0x1E3, 7);
            switch (preview_result) {
            case -1:
                FIELD(s16, MENU, 0x10C4) = 0;
                PHASE(MENU)++;
                func_000b4a70(0x40019);
                break;
            case 1:
                preview_message = 0x32;
                break;
            case 2:
                preview_message = 0x33;
                break;
            case 6:
            case 7:
                preview_message = 0x34;
                break;
            case 8:
                army_org_play_sound_effect(7);
                break;
            case 9:
                preview_message = 0x51;
                break;
            }
            if (preview_message == 0) {
                return;
            }
            func_000b4a70(preview_message | 0x40000);
            return;
        }
        func_000b1f24(0, 1);
        return;
    case 6:
        if (!MENU[0x9B]) {
            func_000bb1ec((u8)MEMBER(MENU));
            ARMY_ORG_WORKSPACE->members[MEMBER(MENU)].flags |= 0x80;
        }
        MENU[0x10A9] = 0;
        func_000b876c(0, 0, 0);
        MENU[0x9F] = 0;
        MENU[0x99] = 0;
        func_000b8b60();
        PHASE(MENU) = 3;
        HALF(MENU, 0xA4) &= ~0x40;
        func_000ae30c(10, 0, 0);
        return;
    case 99:
        HALF(MENU, 0xA4) &= ~0x40;
        func_000b4bb8();
    }
}
