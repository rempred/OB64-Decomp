#include "game/army_org_window_calls.h"
#include "game/army_org_list_cursor.h"
#include "game/menu_cursor_stack.h"
#include "common/bcopy.h"

#define WORK g_army_org_workspace
#define H(base, offset) (*(u16 *)((base) + (offset)))
#define PHASE(base) (*(s16 *)((base) + 0x122))
#define SQUAD_ADDR(base, idx) ((base) + (((idx) * 0x36) + 0x117C))

extern u8 D_801939D5;

void func_00099f84(s32, s32, u8);
void D_801B4AF4(s32, s32, u8);
void D_801B577C(s32, s32, u8);
void D_801B3B00(s32, s32, u8);
void func_000b4a70(s32);
void func_000BA2C0(s32, s32);
void guTranslate(void *, float, float, float);
void func_000b8a94(void);
u16 func_000c0a30(u8, u16, u8);
void func_000bc828(s32, s32);
s32 func_000bfeec(u8, u16, u8);
void func_000b851c(u16);
void func_000c4a40(void *, s32);
void func_000b1f24(u8, u8);
u8 *func_000b8e70(s32);
void func_000b90e4(u8 *, ArmyOrgWindowCallback, s32, s32, s32, s32);
void func_000b4700(s16 *, s16 *, s16 *, s16 *);
void func_000b47fc(s16, s16, s16, s16, s16 *, s16 *, s16 *, s16 *);
void func_000b9014(u8 *, s32, s32, s32, s32);
void func_000b9234(s32);
u8 func_000c1578(u16, u16);
s32 func_000c01dc(u8, u16, u8);
s32 func_000c2770(u8 *);
void func_000b7978(u16, u16, u16, u16);
int army_org_get_squad_movement_type(int);
void func_000b48f0(s32, s32, s32);
void army_org_refresh_squad(u16);
void func_000bc7e4(s32, s32);
void func_000b4bb8(void);
void func_000c850c(s32);

static inline void clear_member_slots(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        (WORK + i)[0x1A2A] = ARMY_ORG_EMPTY_SLOT;
    }
}

void func_000d60bc(void)
{
    u8 *window;
    s16 bounds[4];
    u8 message;
    u16 buttons;

    switch (PHASE(WORK)) {
    case 0:
        if (ARMY_ORG_WORKSPACE->squad_count < 2) {
            PHASE(WORK) = 99;
            func_000b4a70(0x40067);
        } else {
            PHASE(WORK)++;
            func_000b4a70(0x50020);
        }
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
        position = H(WORK, 0x186);
        if (position > 0 && (s16)(position % 2) == 1) {
            H(WORK, 0x186) = position - 1;
        }
        H(WORK, 0xA4) = 0x1001;
        guTranslate(WORK + 0x1B0, 52.5f, -12.5f, 0.0f);
        H(WORK, 0x192) = ARMY_ORG_EMPTY_SLOT;
        PHASE(WORK)++;
    }
        /* fall through */
    case 2:
        func_000b8a94();
        PHASE(WORK)++;
        /* fall through */
    case 3:
        func_000c0a30(1, 9, 0);
        PHASE(WORK)++;
        /* fall through */
    case 4:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            goto inspect_squad;
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            if (H(WORK, 0x192) != ARMY_ORG_EMPTY_SLOT) {
                ((ArmyOrgWorkspace *)WORK)->squads[H(WORK, 0x192)].flags &= ~0x80;
            }
            func_000bc828(0x80, 0);
            PHASE(WORK) = 99;
        } else if (buttons & 0x8000) {
            switch (func_000bfeec((u8)H(WORK, 0x18C), 9, 0)) {
            case -1:
                army_org_play_sound_effect(6);
                PHASE(WORK)++;
                break;
            case 1:
                func_000b4a70(0x40068);
                break;
            case 4:
                army_org_play_sound_effect(7);
                break;
            }
        } else {
            func_000b1f24(0, 0);
        }
        break;
    case 5:
        H(WORK, 0x192) = H(WORK, 0x18C);
        func_000b851c(30);
        memcpy(SQUAD_ADDR(WORK, H(WORK, 0x192)), WORK + 0x17D0, 0x36);
        WORK[0x97] = 1;
        ((ArmyOrgWorkspace *)WORK)->squads[H(WORK, 0x18C)].flags |= 0x80;
        H(WORK, 0x130) |= 0x10;
        PHASE(WORK)++;
        break;
    case 6:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            u16 squad;
inspect_squad:
            squad = H(WORK, 0x18C);
            if (squad < 0x80) {
                D_801939D5 = squad;
                func_000c4a40(WORK + 0x610, 2);
                func_000ae30c(13, 1, 0);
            } else {
                army_org_play_sound_effect(7);
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc828(0x80, 2);
            WORK[0x97] = 0;
            H(WORK, 0x130) &= ~0x10;
            if (H(WORK, 0x192) != ARMY_ORG_EMPTY_SLOT) {
                ((ArmyOrgWorkspace *)WORK)->squads[H(WORK, 0x192)].flags &= ~0x80;
            }
            PHASE(WORK) = 4;
        } else if (buttons & 0x8000) {
            switch (func_000bfeec((u8)H(WORK, 0x18C), 9, 0)) {
            case -1:
                if (H(WORK, 0x18C) == H(WORK, 0x192)) {
                    army_org_play_sound_effect(7);
                } else {
                    army_org_play_sound_effect(6);
                    PHASE(WORK)++;
                }
                break;
            case 1:
                func_000b4a70(0x40068);
                break;
            case 4:
                army_org_play_sound_effect(7);
                break;
            }
        } else {
            func_000b1f24(0, 0);
        }
        break;
    case 7:
        guTranslate(WORK + 0x1B0, 20.0f, -32.0f, 0.0f);
        guTranslate(WORK + 0x1F0, -52.0f, -12.0f, 0.0f);
        clear_member_slots();
        func_000b851c(31);
        H(WORK, 0x194) = H(WORK, 0x18C);
        memcpy(SQUAD_ADDR(WORK, H(WORK, 0x194)), WORK + 0x1806, 0x36);
        {
            u8 *sel = WORK;
            u8 *flags;

            sel[0x9A] = 0;
            flags = WORK;
            H(sel, 0x18C) = 30;
            H(sel, 0x190) = 30;
            H(flags, 0x130) |= 0x800;
        }
        window = func_000b8e70(0);
        func_000b90e4(window, func_00099f84, 0x8C, 0x18, 0x128, 0x4F);
        *(s16 *)(window + 0xEE) = 19;
        func_000b93d4(0x12, 10, func_00099f84, 0x18, 0xD8, 0x20, 0xE0, 0x18, 0xA9, 0xB4, 0xE0);
        {
            u8 *flags = WORK;
            u8 *phase;

            flags[0xA2] = 1;
            phase = WORK;
            H(flags, 0xA4) &= ~8;
            PHASE(phase)++;
        }
        func_000ae30c(10, 0, 0);
        break;
    case 8:
        if (D_800E8100 & 0xC000) {
            army_org_play_sound_effect(1);
            {
                u8 *effect = WORK;
                u8 *cursor;

                effect[0x10B9] = 1;
                cursor = WORK;
                H(effect, 0x182) = 1;
                *(s32 *)(effect + 0x10BC) = 777;
                H(effect, 0x10C6) = 1;
                H(cursor, 0x19A) = 4;
            }
            window = func_000b8e70(0x12);
            func_000b90e4(window, D_801B4AF4, 0x18, 0x14, 0x9A, 0x44);
            *(s16 *)(window + 0xEE) = 0;
            window = func_000b8e70(0x13);
            func_000b90e4(window, D_801B577C, 0xA6, 0x14, 0x128, 0x44);
            {
                u8 *phase = WORK;

                *(s16 *)(window + 0xEE) = 2;
                PHASE(phase)++;
            }
        }
        break;
    case 9:
        PHASE(WORK)++;
        if (WORK[0x9E]) {
            WORK[0x9E] = 0;
            func_000b4a70(0x50021);
        }
        break;
    case 10:
        buttons = D_800E8100;
        if (buttons & 0x4000) {
            s32 count = 0;
            s32 i;

            for (i = 0; i < 4; i++) {
                if ((WORK + i)[0x1A2A] != ARMY_ORG_EMPTY_SLOT) {
                    count++;
                }
            }
            if (count != 0) {
                PHASE(WORK) = 11;
                func_000b4a70(0x4006A);
            } else if (!(H(WORK, 0xA4) & 8)) {
                army_org_play_sound_effect(1);
                WORK[0x10B9] = 0;
                H(WORK, 0x10C6) = 0;
                guTranslate(WORK + 0x1B0, 52.5f, -12.5f, 0.0f);
                H(WORK, 0x130) &= ~0x800;
                window = func_000b8e70(0);
                func_000b4700(&bounds[0], &bounds[1], &bounds[2], &bounds[3]);
                func_000b90e4(window, D_801B3B00, bounds[0], bounds[1], bounds[2], bounds[3]);
                window = func_000b8e70(2);
                func_000b47fc(*(s16 *)(window + 0xE), *(s16 *)(window + 0x12), *(s16 *)(window + 0x16), *(s16 *)(window + 0x1A), &bounds[0], &bounds[1], &bounds[2], &bounds[3]);
                func_000b9014(window, bounds[0], bounds[1], bounds[2], bounds[3]);
                func_000b9234(2);
                PHASE(WORK) = 6;
                func_000ae30c(10, 0, 1);
            } else {
                army_org_play_sound_effect(0);
                PHASE(WORK) = 13;
            }
        } else if (buttons & 0x8000) {
            H(WORK, 0x196) = H(WORK, 0x18A) = func_000c1578(H(WORK, 0x18C), H(WORK, 0x19A));
            switch (func_000c01dc((u8)H(WORK, 0x18A), 0x80, 0)) {
            case -1:
                army_org_play_sound_effect(6);
                {
                    u8 *sel = WORK;
                    u8 *phase;

                    sel[0x9A] = 1;
                    phase = WORK;
                    H(sel, 0x190) = H(sel, 0x18C);
                    H(sel, 0x19C) = H(sel, 0x19A);
                    PHASE(phase) = 12;
                }
                break;
            case 8:
                army_org_play_sound_effect(7);
                break;
            }
        } else {
            func_000c850c(H(WORK, 0x18C));
        }
        break;
    case 11:
        if (WORK[0x9B]) {
            memcpy(SQUAD_ADDR(WORK, H(WORK, 0x192)), WORK + 0x17D0, 0x36);
            memcpy(SQUAD_ADDR(WORK, H(WORK, 0x194)), WORK + 0x1806, 0x36);
            clear_member_slots();
            H(WORK, 0xA4) &= ~8;
        }
        PHASE(WORK) = 10;
        break;
    case 12:
        buttons = D_800E8100;
        if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            WORK[0x9A] = 0;
            PHASE(WORK) = 10;
        } else if (buttons & 0x8000) {
            message = 0;
            if (!(u8)func_000c2770(&message)) {
                if (!message) {
                    army_org_play_sound_effect(7);
                } else {
                    func_000b4a70(message | 0x40000);
                }
            } else {
                army_org_play_sound_effect(0);
                func_000b7978(H(WORK, 0x190), H(WORK, 0x19C), H(WORK, 0x18C), H(WORK, 0x19A));
                {
                    u8 *flags = WORK;
                    u8 *phase;

                    flags[0x9A] = 0;
                    phase = WORK;
                    H(flags, 0xA4) |= 8;
                    PHASE(phase) = 10;
                }
            }
        } else {
            func_000c850c(H(WORK, 0x18C));
        }
        break;
    case 13:
        WORK[0x17ED] = army_org_get_squad_movement_type(30);
        WORK[0x1823] = army_org_get_squad_movement_type(31);
        window = func_000b8e70(2);
        func_000b90e4(window, func_00099f84, 0x8C, 0x18, 0x128, 0x4F);
        *(s16 *)(window + 0xEE) = 19;
        window = func_000b8e70(0);
        func_000b90e4(window, func_00099f84, 0x18, 0xA9, 0xB4, 0xE0);
        {
            u8 *menu = WORK;

            *(s16 *)(window + 0xEE) = 18;
            menu[0x10B9] = 0;
        }
        H(WORK, 0x10C6) = 0;
        PHASE(WORK)++;
        func_000ae30c(10, 0, 0);
        break;
    case 14:
        if (D_800E8100 & 0xC000) {
            army_org_play_sound_effect(6);
            window = func_000b8e70(0x12);
            func_000b47fc(*(s16 *)(window + 0xE), *(s16 *)(window + 0x12), *(s16 *)(window + 0x16), *(s16 *)(window + 0x1A), &bounds[0], &bounds[1], &bounds[2], &bounds[3]);
            func_000b9014(window, bounds[0], bounds[1], bounds[2], bounds[3]);
            func_000b9234(0x12);
            window = func_000b8e70(0x13);
            func_000b47fc(*(s16 *)(window + 0xE), *(s16 *)(window + 0x12), *(s16 *)(window + 0x16), *(s16 *)(window + 0x1A), &bounds[0], &bounds[1], &bounds[2], &bounds[3]);
            func_000b9014(window, bounds[0], bounds[1], bounds[2], bounds[3]);
            func_000b9234(0x13);
            PHASE(WORK)++;
            func_000b48f0(0x50022, 1, 0);
        }
        break;
    case 15:
        switch (WORK[0x9B]) {
        case 0:
            WORK[0xA0] |= 0x80;
            WORK[0x10B9] = 0;
            H(WORK, 0x10C6) = 0;
            PHASE(WORK)++;
            func_000ae30c(10, 0, 0);
            break;
        case 1:
            func_000b93d4(0, 10, D_801B4AF4, 0x18, 0x14, 0x20, 0x1C, 0x18, 0x14, 0x9A, 0x44);
            func_000b93d4(2, 10, D_801B577C, 0x120, 0x14, 0x128, 0x1C, 0xA6, 0x14, 0x128, 0x44);
            {
                u8 *effect = WORK;
                u8 *phase;

                effect[0x10B9] = 1;
                phase = WORK;
                *(s32 *)(effect + 0x10BC) = 777;
                H(effect, 0x10C6) = 1;
                PHASE(phase) = 10;
            }
            func_000ae30c(10, 0, 0);
            break;
        case 2:
            memcpy(SQUAD_ADDR(WORK, H(WORK, 0x192)), WORK + 0x17D0, 0x36);
            memcpy(SQUAD_ADDR(WORK, H(WORK, 0x194)), WORK + 0x1806, 0x36);
            clear_member_slots();
            H(WORK, 0xA4) &= ~8;
            func_000b93d4(0, 10, D_801B4AF4, 0x18, 0x14, 0x20, 0x1C, 0x18, 0x14, 0x9A, 0x44);
            func_000b93d4(2, 10, D_801B577C, 0x120, 0x14, 0x128, 0x1C, 0xA6, 0x14, 0x128, 0x44);
            {
                u8 *effect = WORK;
                u8 *phase;

                effect[0x10B9] = 1;
                phase = WORK;
                *(s32 *)(effect + 0x10BC) = 777;
                H(effect, 0x10C6) = 1;
                PHASE(phase) = 10;
            }
            func_000ae30c(10, 0, 0);
            break;
        }
        break;
    case 16:
        memcpy(WORK + 0x17D0, SQUAD_ADDR(WORK, H(WORK, 0x192)), 0x36);
        memcpy(WORK + 0x1806, SQUAD_ADDR(WORK, H(WORK, 0x194)), 0x36);
        army_org_refresh_squad(H(WORK, 0x192));
        army_org_refresh_squad(H(WORK, 0x194));
        func_000bc7e4(0x80, 2);
        WORK[0xA0] &= ~0x80;
        PHASE(WORK) = 99;
        break;
    case 99:
        H(WORK, 0xA4) &= ~0x1000;
        func_000b4bb8();
        break;
    }
}
