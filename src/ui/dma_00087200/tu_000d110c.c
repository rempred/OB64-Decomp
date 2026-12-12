#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_org_list_checks.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_sprite_preview.h"
#include "game/army_org_window.h"
#include "game/army_org_window_calls.h"
#include "game/character_record.h"
#include "game/menu_cursor_stack.h"

typedef struct {
    u16 cur;
    u16 top;
    u16 page;
    u16 total;
} ListD03;

extern u8 D_801939D1;
extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_801939D6;
extern u8 D_801EF870[];

void *resource_load_decompressed(u32 offset);
void *resource_free(void *ptr);
void func_000b1f00(void);
void func_000b3438(void);
void func_000b4a70(s32 message);
void func_000b8a94(void);
void func_000b9234(s32 id);
void func_000BA2C0(s32 type, s32 mode);
void func_000bc7e4(s32 flags, s32 mode);
void func_000c4a40(void *buffer, s32 flag);
void army_org_load_class_sprite(s32 class_id, s32 gray);
u16 army_org_get_default_equipment_slot(s32 table, u8 member, u8 slot);
u16 func_000bc718(u16);
void func_000c9708(s32 count, u8 *positions);
u8 *func_000b8e70(s32 id);
void func_000b1f24(u8 first, u8 second);
void func_000b893c(void);
void func_0009c90c(s32 first, s32 window, u8 alternate);
void func_0009f1bc(s32 first, s32 window, u8 alternate);
void func_000b876c(s16 x, s16 y, s8 enabled);
s32 func_000c977c(u8 *positions, u16 *slot, u8 mode);
void func_000b8980(void);
void func_000b8d70(void);
u8 equipment_get_rank(s32 equipment);
u8 func_000431a8(s32 primary, s32 secondary);
void func_000bb2f4(u8 *record, u16 slot, s32 item);

#define H(base, off) (*(u16 *)((base) + (off)))
#define PHASE(base) (*(s16 *)((base) + 0x122))
#define STEP(base) (*(s16 *)((base) + 0x124))
#define SCALE(base) (*(float *)((base) + 0x24F8))
#define IMAGE(base) (*(void **)((base) + 0x64))
#define WORK g_army_org_workspace
#define MEMBER(base) (*(s16 *)((base) + 0x18A))
#define SLOT(base) H(base, 0x1E20)
#define ENTRY(cursor) g_equipment_inventory[ROW_INDEX(WORK, (cursor)->position)]

void func_000d110c(void)
{
    u8 *state = g_army_org_workspace;
    s16 member = H(state, 0x18A);
    u8 index = member;
    s16 phase = PHASE(state);
    CharacterRecord *record;
    void *image;
    u8 *display;

    switch (phase) {
    case 0:
        PHASE(state)++;
        func_000b4a70(0x5001A);
        break;
    case 1:
        state[0x14D] = 1;
        display = g_army_org_workspace;
        H(state, 0x136) = 14;
        H(display, 0x130) = 14;
        func_000BA2C0(0, 2);
        func_000b3438();
        PHASE(g_army_org_workspace)++;
        /* fall through */
    case 2:
        func_000c0a30(0, 0x1E0, 2);
        func_000b8a94();
        PHASE(g_army_org_workspace)++;
        func_000ae30c(10, 0, 0);
        break;
    case 3:
        *(s32 *)(state + 0x10AC) = 777;
        H(state, 0x10C4) = 1;
        func_000b1f4c(0, 0, 2);
        PHASE(g_army_org_workspace)++;
        break;
    case 4:
        record = &g_player_character_records[index].record;
        if (D_800E8100 & 0x1000) {
            if (member != ARMY_ORG_EMPTY_SLOT) {
                D_801939D4 = member;
                func_000c4a40(state + 0x610, 0);
                func_000ae30c(13, 1, 0);
            } else {
                army_org_play_sound_effect(7);
            }
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc7e4(0x80, 2);
            PHASE(g_army_org_workspace) = 99;
        } else if (D_800E8100 & 0x8000) {
            switch (func_000c01dc(index, 0x1E0, 2)) {
            case -1:
                g_army_org_workspace[0xA0] |= 0x80;
                army_org_play_sound_effect(6);
                PHASE(g_army_org_workspace)++;
                break;
            case 6: case 7:
                func_000b4a70(0x40042);
                break;
            case 9:
                army_org_play_sound_effect(7);
                army_org_load_class_sprite(record->primary_class_id, 0);
                func_000b4a70((record->primary_class_id - 0x51) | 0x1D0000);
                break;
            default:
                army_org_play_sound_effect(7);
            }
        } else {
            func_000b1f00();
        }
        break;
    case 5:
        state[0x609] = 0;
        func_000b9234(0);
        {
            u8 *loaded, *display_state, *animation;
            u16 flags;
            image = resource_load_decompressed(0x01DCBFC2);
            loaded = g_army_org_workspace;
            loaded[0x10A9] = 0;
            display_state = g_army_org_workspace;
            IMAGE(loaded) = image;
            flags = H(display_state, 0x130);
            display_state[0x5E5] = 0;
            animation = g_army_org_workspace;
            H(display_state, 0x10C4) = 0;
            H(display_state, 0x130) = flags | 0x400;
            SCALE(animation) = 0.1f;
            STEP(animation) = 0;
            PHASE(animation)++;
        }
        break;
    case 6:
        switch (STEP(state)) {
        case 0:
            SCALE(state) *= 1.19f;
            if (SCALE(state) > 5.0f) {
                resource_free(IMAGE(state));
                {
                    u8 *closing, *cleared;
                    closing = g_army_org_workspace;
                    closing[0x88] = 0;
                    cleared = g_army_org_workspace;
                    H(closing, 0x130) = 0;
                    STEP(cleared)++;
                }
            }
            break;
        case 1:
            if (((ArmyOrgWorkspace *)state)->members[member].flags & 0x20) {
                H(state, 0x18C) = ((ArmyOrgWorkspace *)state)->legions[H(state, 0x18E)].squads[H(state, 0x198)];
            }
            D_801939D4 = H(g_army_org_workspace, 0x18A);
            D_801939D5 = H(g_army_org_workspace, 0x18C);
            D_801939D6 = H(g_army_org_workspace, 0x18E);
            D_801939D1 = 3;
            H(g_army_org_workspace, 0x120) = 14;
            break;
        }
        break;
    case 99:
        func_000b4bb8();
        break;
    }
}

static void func_000d1564(u8 item) {
    u16 sel;
    ListD03 *l;
    s32 i;
    if ((item == 0) | (item >= 100)) {
        sel = 0;
        (*(s32 *)((u8 *)(g_army_org_workspace) + (0x24FC))) = 0;
        ARMY_ORG_WORKSPACE->field_1DED = 1;
    } else {
        sel = army_org_get_character_equipment(0, item, g_army_org_workspace[0x1E21]);
        if (sel == 0) {
            (*(s32 *)((u8 *)(g_army_org_workspace) + (0x24FC))) = 0;
            ARMY_ORG_WORKSPACE->field_1DED = 1;
        } else {
            (*(s32 *)((u8 *)(g_army_org_workspace) + (0x24FC))) = army_org_get_default_equipment_slot(0, item, g_army_org_workspace[0x1E21]);
            ARMY_ORG_WORKSPACE->field_1DED = func_000bc718(sel);
        }
    }
    l = (ListD03 *)(g_army_org_workspace + 0x1BDA);
    l->page = 4;
    l->total = ARMY_ORG_WORKSPACE->field_1DED - 1;
    for (i = 0; i < l->total; i++) {
        if (sel == g_equipment_inventory[*(u16 *)&ARMY_ORG_WORKSPACE->list_entries[i]].equipment_id) {
            break;
        }
    }
    l->cur = i;
    if (i < l->page) {
        l->top = 0;
    } else if (l->total - l->page < i) {
        l->top = l->total - l->page + 1;
    } else {
        l->top = i;
    }
}

static inline s32 member_message(u8 member)
{
    switch (func_000c01dc(member, 0x1E3, 1)) {
    case -1:
        return 0;
    case 1:
        return 0x32;
    case 2:
        return 0x33;
    case 6:
    case 7:
        return 0x34;
    case 8:
        return -1;
    default:
        return 0x27;
    }
}

void func_000d16d0(void)
{
    u16 buttons, old_slot, action, item, saved_slot, equipped_id;
    u8 member, primary, changed;
    s32 secondary;
    s32 message;
    CharacterRecord *character;
    ArmyOrgListCursor *cursor;
    InventoryEntry *entry;
    s32 current_item;
    u16 default_item;

    switch (MENU_PHASE) {
    case 0:
        MENU_PHASE++;
        func_000b4a70(0x50016);
        break;
    case 1: {
        u8 *menu, *active;
        func_000c9708(4, D_801EF870);
        menu = WORK;
        menu[0x14D] = 1;
        active = WORK;
        SLOT(menu) = 0;
        H(menu, 0x136) = 14;
        H(active, 0x130) = 14;
        func_000BA2C0(0, 2);
        WORK[0x9C] = 1;
        MENU_PHASE++;
    }
        /* fall through */
    case 2:
        func_000c0a30(0, 0x1E3, 1);
        func_000b8a94();
        MENU_PHASE++;
        func_000ae30c(10, 0, 0);
        break;
    case 3: {
        u8 *menu = WORK;
        *(s32 *)(menu + 0x10AC) = 777;
        H(menu, 0x10C4) = 1;
        func_000b1f4c(0, 0, 2);
        MENU_PHASE++;
    }
        /* fall through */
    case 4:
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            u8 *menu = WORK;
            if (MEMBER(menu) != ARMY_ORG_EMPTY_SLOT) {
                D_801939D4 = MEMBER(menu);
                func_000c4a40(menu + 0x610, menu[0x98] == 1);
                func_000ae30c(13, 1, 0);
            } else {
                army_org_play_sound_effect(7);
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc7e4(0x80, 2);
            MENU_PHASE = 99;
        } else if (buttons & 0x8000) {
            message = member_message(MEMBER(WORK));
            if (message == -1) {
                army_org_play_sound_effect(7);
            } else if (!message) {
                army_org_play_sound_effect(6);
                if (func_000b8e70(17)) {
                    func_000b9234(17);
                }
                SLOT(WORK) = 1;
                MENU_PHASE++;
            } else {
                func_000b4a70(message | 0x40000);
            }
        } else {
            func_000b1f24(0, 0);
        }
        break;
    case 5:
        func_000c6fe8(MEMBER(WORK));
        func_000b893c();
        func_000b93d4(0x400, 10, func_0009c90c, 24, 216, 32, 224, 24, 146, 178, 224);
        MENU_PHASE++;
        /* fall through */
    case 6:
refresh_member:
        func_000d1564((u8)MEMBER(WORK));
        WORK[0x99] = 1;
        {
            u8 *selection = WORK, *display;
            selection[0x9A] = 0;
            display = WORK;
            *(float *)(selection + 0x5F0) = 80.0f;
            display[0x10A9] = 9;
        }
        func_000b876c(282, 156, 1);
        MENU_PHASE++;
        func_000ae30c(10, 0, 0);
        break;
    case 7:
        old_slot = SLOT(WORK);
        action = func_000c977c(WORK + 0x1E08, &SLOT(WORK), 0);
        if (MEMBER(WORK) == ARMY_ORG_EMPTY_SLOT) {
            SLOT(WORK) = old_slot;
        }
        if (old_slot != SLOT(WORK)) {
            army_org_play_sound_effect(2);
            MENU_PHASE--;
            goto refresh_member;
        }
        member = (u8)MEMBER(WORK);
        switch (action) {
        case 3:
            if (member != ARMY_ORG_EMPTY_SLOT) {
                army_org_play_sound_effect(16);
                item = army_org_get_character_equipment(0, member < PLAYER_CHARACTER_TABLE_COUNT ? member : 0, (u8)SLOT(WORK));
                func_000b4a70(item | 0x100000);
            } else {
                army_org_play_sound_effect(7);
            }
            break;
        case 2:
            func_000b8980();
            func_000b9234(0x400);
            {
                u8 *selection = WORK, *display;
                selection[0x99] = 0;
                display = WORK;
                *(float *)(selection + 0x5F0) = 0;
                display[0x10A9] = 0;
            }
            func_000b876c(0, 0, 0);
            func_000b8d70();
            MENU_PHASE = 3;
            func_000ae30c(17, 0, 0);
            break;
        case 1:
            message = member_message(member);
            if (message == -1) {
                army_org_play_sound_effect(7);
            } else if (message != 0) {
                func_000b4a70(message | 0x40000);
            } else {
                character = &g_player_character_records[member].record;
                primary = character->primary_class_id;
                secondary = character->secondary_class_id;
                if (army_org_get_character_equipment(0, member, (u8)SLOT(WORK))
                    && !((func_000431a8(primary, secondary) >> (SLOT(WORK) - 1)) & 1)) {
                    army_org_play_sound_effect(6);
                    H(WORK, 0x10C4) = 0;
                    WORK[0x9A] = 1;
                    func_000b876c(282, 132, 1);
                    WORK[0x1E22] = 1;
                    H(WORK, 0xA4) |= 0x10;
                    func_000b93d4(3, 10, func_0009f1bc, 288, 215, 296, 223, 188, 148, 296, 223);
                    MENU_PHASE++;
                    func_000ae30c(10, 0, 0);
                } else {
                    func_000b4a70(0x4000C);
                }
            }
            break;
        default: {
            u8 last_member;

            last_member = (u8)MEMBER(WORK);
            func_000b1f24(0, 1);
            if (last_member != MEMBER(WORK)) {
                MENU_PHASE = 6;
                SLOT(WORK) = 1;
                goto refresh_member;
            }
        }
            break;
        }
        break;
    case 8:
        cursor = (ArmyOrgListCursor *)(WORK + 0x1BDA);
        switch (func_000c8d28(&cursor->position)) {
        case 3:
            army_org_play_sound_effect(16);
            {
                s32 help_item;

                member = (u8)MEMBER(WORK);
                if (member == ARMY_ORG_EMPTY_SLOT || !army_org_get_character_equipment(0, member, (u8)SLOT(WORK))) {
                    help_item = 0;
                } else {
                    help_item = ENTRY(cursor).equipment_id;
                }
                func_000b4a70(help_item | 0x100000);
            }
            break;
        case 2:
            func_000b9234(3);
            func_000b876c(282, 156, 1);
            WORK[0x1E22] = 0;
            {
                u8 *active = WORK, *phase;
                active[0x9A] = 0;
                phase = WORK;
                H(active, 0xA4) &= ~0x10;
                H(phase, 0x10C4) = 1;
                (*(s16 *)(phase + 0x122))--;
            }
            func_000ae30c(10, 0, 0);
            break;
        case 1:
            WORK[0x60B] = 9;
            member = (u8)MEMBER(WORK);
            if (member == ARMY_ORG_EMPTY_SLOT) {
                army_org_play_sound_effect(7);
                break;
            }
            character = &g_player_character_records[member].record;
            primary = character->primary_class_id;
            secondary = character->secondary_class_id;
            equipped_id = army_org_get_character_equipment(0, member, (u8)SLOT(WORK));
            default_item = army_org_get_default_equipment_slot(0, member, (u8)SLOT(WORK));
            item = ENTRY(cursor).equipment_id;
            current_item = equipped_id;
            if (!current_item) {
                func_000b4a70(0x4000C);
                break;
            }
            if (!equipment_get_rank(item)) {
                func_000b4a70(0x40062);
                break;
            }
            if ((func_000431a8(primary, secondary) >> (SLOT(WORK) - 1)) & 1) {
                func_000b4a70(0x4000C);
                break;
            }
            {
                s32 already_equipped;

                /* KMC barrier: preserves the equipped ID register across the slot checks. */
                do { already_equipped = current_item == item; } while (0);
                if (already_equipped) {
                    army_org_play_sound_effect(7);
                    break;
                }
            }
            entry = &ENTRY(cursor);
            changed = 0;
            if (default_item == entry->equipment_id || entry->equipped_count < entry->total_count) {
                u16 index;

                H(WORK, 0xA4) &= ~0x10;
                index = inventory_find_equipment_index(current_item);
                if (default_item != current_item) {
                    g_equipment_inventory[index].equipped_count--;
                }
                func_000bb2f4((u8 *)character, SLOT(WORK), entry->equipment_id != default_item ? entry->equipment_id : 0);
                if (entry->equipment_id != default_item) {
                    entry->equipped_count++;
                }
                army_org_play_sound_effect(0);
                changed = 1;
            } else {
                army_org_play_sound_effect(7);
            }
            if (changed) {
                func_000c6fe8((u8)MEMBER(WORK));
                func_000b9234(3);
                *(s32 *)(WORK + 0x10AC) = 777;
                H(WORK, 0x10C4) = 1;
                WORK[0x10A9] = 9;
                func_000b876c(282, 156, 1);
                WORK[0x1E22] = 0;
                WORK[0x9A] = 0;
                MENU_PHASE--;
                func_000ae30c(10, 0, 0);
            }
            break;
        default:
            saved_slot = SLOT(WORK);
            func_000c977c(WORK + 0x1E08, &SLOT(WORK), 1);
            if (saved_slot != SLOT(WORK)) {
                func_000d1564((u8)MEMBER(WORK));
                army_org_play_sound_effect(2);
            }
            break;
        }
        break;
    case 99:
        func_000b4bb8();
        break;
    }
}
