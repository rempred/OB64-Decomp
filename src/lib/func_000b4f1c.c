#include "game/army_org_inventory_menu.h"
#include "game/army_org_window_calls.h"
#include "game/army_org_menu_list.h"
#include "game/army_org_selection_list.h"
#include "game/army_records.h"
#include "game/menu_cursor_stack.h"

typedef struct {
    s16 position;
    u8 top, last;
} SavedCursor;

typedef struct {
    void *resources[4];
    SavedCursor cursors[8];
} SortMenu;

typedef struct {
    u8 values[10];
} SortHelpOffsets;

extern u8 D_801939D4, D_801939D5, D_801939D6;
extern const u8 table_000dc3f8[];

/* The three group lookups and help offsets share the original data owner. */
#define GROUP_ACTIVE ((const u16 *)(table_000dc3f8 + 0x178))
#define GROUP_PAGE (table_000dc3f8 + 0x180)
#define GROUP_MODE (table_000dc3f8 + 0x184)
#define SORT_HELP (*(const SortHelpOffsets *)(table_000dc3f8 + 0x1AC))

extern u8 g_character_roster_order[];
void *resource_alloc(u32 size);
void *resource_free(void *pointer);
void *resource_load_decompressed(u32 key);
void func_000978b0(s32 first, s32 window, u8 alternate);
void func_000ad1f8(s32 window, s32 key);
void func_000b1f00(void);
void func_000b1f24(u8 first, u8 second);
void func_000b3b00(void);
void func_000b48f0(s32 value, s32 placement, s32 check);
void func_000b6a90(s32 direction);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000b8a94(void);
s32 func_000b8e18(s32 id);
u8 *func_000b8e70(s32 id);
void func_000b9234(s32 id);
void func_000BA2C0(s32 type, s32 mode);
void func_000ba984(u8 mode);
u16 func_000baad4(void);
u16 func_000bab6c(void);
u16 func_000bacec(void);
u16 func_000bad68(void);
void func_000badd4(void);
void func_000c4a40(void *buffer, s32 mode);
u16 func_000c53a8(ArmyOrgSelectionCursor *menu);
void func_000c5de4(u8 mode);

#define WORK g_army_org_workspace
#define SORT_MENU(base) (*(SortMenu **)((base) + 0x1E24))
#define CURSOR(base) ((ArmyOrgListCursor *)((base) + 0x1BDA))
#define SAVED_ROW(cursor) (*(s16 *)((u8 *)(cursor) + 8))
#define GROUP WORK[0x9D]
#define ORDER D_80193A51[GROUP]
#define U16_AT(base, off) (*(u16 *)((base) + (off)))
#define WORD(off) (*(s32 *)(WORK + (off)))
#define PICKED WORD(0x24FC)
#define PICKED_ROW WORD(0x2500)
#define POSITION U16_AT(WORK, 0x184)
#define VIEW ((ArmyOrgSelection *)WORK)

static inline void clear_row_mark(void)
{
    switch (GROUP) {
    case 2:
        ARMY_ORG_WORKSPACE->members[PICKED].flags &= 0x7F;
        break;
    case 1:
        ARMY_ORG_WORKSPACE->squads[PICKED].flags &= 0x7F;
        break;
    case 0:
        ARMY_ORG_WORKSPACE->legions[PICKED].flags &= 0x7F;
        break;
    }
}

static inline void show_sort_help(s32 message)
{
    u8 *window = func_000b8e70(5);
    if (!window) {
        WORD(0x10D0) = func_000b93d4(5, 10, func_00090E54, 156, 214, 164, 222, 24, 182, 296, 222);
    } else {
        resource_free(((ArmyOrgWindow *)window)->data);
    }
    func_000ad1f8((s16)func_000b8e18(5), message);
}

static inline void set_visible_rows(ArmyOrgListCursor *cursor)
{
    s32 count;

    cursor->last_index = ORDER.last;
    count = cursor->last_index + 1;
    if (count >= 4)
        count = 3;
    cursor->visible_count = count;
}

static inline void reset_rows(ArmyOrgSelectionCursor *list)
{
    list->cursor = list->previous_cursor = 0;
    list->field_0E = 0;
    POSITION = 0;
    list->member_cursor = list->squad_cursor = list->legion_cursor = 0;
    VIEW->member = VIEW->squad = VIEW->legion = 0;
}

void func_000b4f1c(void)
{
    u8 *menu = WORK;
    ArmyOrgSelectionCursor *list = (ArmyOrgSelectionCursor *)(menu + 0x134);
    ArmyOrgListCursor *cursor;
    s16 previous = -1;
    s8 changed;
    u8 old_group;
    s32 action, direction;
    SortMenu *sort;
    s32 i;
    SavedCursor *entry;

    switch (*(s16 *)(menu + 0x122)) {
    case 0:
        sort = resource_alloc(sizeof(SortMenu));
        SORT_MENU(WORK) = sort;
        sort->resources[2] = resource_load_decompressed(0x1DC81D8);
        sort->resources[3] = resource_load_decompressed(0x1DC85F6);
        if (U16_AT(WORK, 0x182) == 4)
            GROUP = 0;
        else if (U16_AT(WORK, 0x182) == 3)
            GROUP = 1;
        else
            GROUP = 2;
        WORK[0x97] = 4 - GROUP;
        list->mode = GROUP_MODE[GROUP];
        list->active = GROUP_ACTIVE[GROUP];
        for (i = 0; i < 3; i++) {
            entry = &sort->cursors[i];
            entry->position = -2;
            entry->top = 0;
            entry->last = ORDER.last;
        }
        WORK[0x1E00] = ARMY_ORG_WORKSPACE->legion_count != 0;
        WORK[0x1E01] = ARMY_ORG_WORKSPACE->squad_count != 0;
        WORK[0x1E02] = 1;
        WORK[0x1DFF] = 0;
        for (i = 0; i < 3; i++) {
            if ((WORK + i)[0x1E00])
                WORK[0x1DFF]++;
        }
        func_000badd4();
        ARMY_ORG_WORKSPACE->independent_squads = func_000bad68();
        ARMY_ORG_WORKSPACE->free_members = func_000bab6c();
        U16_AT(WORK, 0x130) = GROUP_ACTIVE[GROUP];
        list->page = list->previous_page = list->field_04 = GROUP_PAGE[GROUP];
        reset_rows(list);
        U16_AT(WORK, 0x186) = 100;
        func_000b3b00();
        WORK[0x609] = 3;
        MENU_PHASE++;
        /* fall through */
    case 1:
        cursor = CURSOR(WORK);
        cursor->position = -2;
        cursor->first_visible = 0;
        set_visible_rows(cursor);
        func_000b93d4(0x800, 10, func_000978b0, 288, 168, 296, 176, 188, 22, 296, 176);
        WORK[0x9A] = 0;
        WORK[0x97] = 4 - GROUP;
        func_000b876c(30, 30, 1);
        MENU_PHASE++;
        changed = 2;
        goto update_help;
    case 2:
        cursor = CURSOR(menu);
        previous = cursor->position;
        old_group = GROUP;
        changed = 0;
        if (D_800E8700 & 0x200) {
            if (previous >= 0 && WORK[0x9A]) {
                if (ORDER.flags[previous]) {
                    army_org_play_sound_effect(6);
                    ORDER.flags[cursor->position] = 0;
                    changed = 1;
                }
            } else {
                direction = -1;
                goto move_group;
            }
        } else if (D_800E8700 & 0x100) {
            if (previous >= 0 && WORK[0x9A]) {
                if (!ORDER.flags[previous]) {
                    army_org_play_sound_effect(6);
                    ORDER.flags[cursor->position] = 1;
                    changed = 1;
                }
            } else {
                direction = 1;
            move_group:
                changed++;
                func_000b6a90(direction);
            }
        } else if (!(D_800E8700 & 0x800)) {
            goto handle_input;
        } else if (previous <= 0) {
            if (previous == 0) {
                if (WORK[0x9A] == 3) {
                    SAVED_ROW(cursor) = previous;
                    WORK[0x9A] = 5;
                } else if (WORK[0x9A] == 4) {
                    WORK[0x9A] = 0;
                }
            }
            if (cursor->position >= -1 && WORK[0x9A] < 3) {
                army_org_play_sound_effect(2);
                cursor->position--;
                changed = 1 - cursor->position;
            }
        } else {
        handle_input:
            action = func_000c8d28(&cursor->position);
            switch (action) {
            case 1:
                WORK[0x60B] = 9;
                army_org_play_sound_effect(0);
                if (cursor->position == -2) {
                    army_org_play_sound_effect(0);
                    func_000c5de4(2 - GROUP);
                    switch (GROUP) {
                    case 0: func_000badd4(); break;
                    case 1: func_000bad68(); break;
                    case 2: func_000bab6c(); break;
                    }
                } else if (cursor->position == -1) {
                    func_000b9234(0x800);
                    func_000b9234(5);
                    func_000b876c(0, 0, 0);
                    MENU_PHASE++;
                    changed = -1;
                    func_000ae30c(10, 0, 0);
                } else {
                    switch (WORK[0x9A]) {
                    case 0:
                        army_org_play_sound_effect(6);
                        WORK[0x9A] = 3;
                        break;
                    case 3:
                        WORK[0x9A] = 0;
                        /* fall through */
                    case 4:
                        army_org_play_sound_effect(6);
                        ORDER.flags[cursor->position] ^= 1;
                        changed++;
                        break;
                    case 5: {
                        MenuList *order;
                        u8 swap;
                        s32 offset;
                        u8 *table = (u8 *)D_80193A51;
                        s32 row, other;

                        army_org_play_sound_effect(0);
                        /* Split the group stride from the base so KMC loads both rows first. */
                        offset = GROUP * sizeof(MenuList);
                        row = cursor->position;
                        other = SAVED_ROW(cursor);
                        order = (MenuList *)(offset + table);
                        swap = order->values[row];
                        order->values[row] = order->values[other];
                        order->values[SAVED_ROW(cursor)] = swap;
                        swap = order->flags[cursor->position];
                        order->flags[cursor->position] = order->flags[SAVED_ROW(cursor)];
                        order->flags[SAVED_ROW(cursor)] = swap;
                        changed = 1;
                        WORK[0x9A] = 0;
                        break;
                    }
                    }
                }
                break;
            case 2:
                army_org_play_sound_effect(1);
                if (!WORK[0x9A])
                    MENU_PHASE = 99;
                WORK[0x9A] = 0;
                break;
            default:
                if (previous != cursor->position) {
                    if (WORK[0x9A] == 3) {
                        SAVED_ROW(cursor) = previous;
                        WORK[0x9A] = 5;
                    } else if (WORK[0x9A] == 4) {
                        WORK[0x9A] = 0;
                    }
                } else {
                    func_000b1f24(0, 1);
                }
                break;
            }
        }
        if (old_group != GROUP) {
            SavedCursor *old;
            SortMenu *groups;
            u8 *workspace;
            s16 blank;

            list->active = GROUP_ACTIVE[GROUP];
            list->mode = GROUP_MODE[GROUP];
            U16_AT(WORK, 0x130) = GROUP_ACTIVE[GROUP];
            list->page = list->field_04 = GROUP_PAGE[GROUP];
            reset_rows(list);
            WORK[0x97] = 4 - GROUP;
            U16_AT(WORK, 0x186) = 100;
            func_000b3b00();
            WORK[0x609] = 3;
            workspace = WORK;
            blank = -2;
            groups = SORT_MENU(workspace);
            old = &groups->cursors[old_group];
            entry = &groups->cursors[workspace[0x9D]];
            old->position = blank;
            old->top = cursor->first_visible;
            cursor->position = entry->position;
            cursor->first_visible = entry->top;
            set_visible_rows(cursor);
            WORK[0x1DFE] = ORDER.values[0];
        }
    update_help:
        if (changed == 1 || (cursor->position != previous && cursor->position >= 0)) {
            SortHelpOffsets help = SORT_HELP;
            s32 group = GROUP;
            MenuList *order = &D_80193A51[group];
            /* The group-change path can reach this lookup with a signed cursor. */
            const u8 *row = (const u8 *)((u32)order + cursor->position);
            u8 offset = help.values[row[0]];
            s8 key = (-(offset >> 7) & (group * 2)) + (offset & 127) +
                     row[ARMY_ORG_OFFSETOF(MenuList, flags)];
            show_sort_help(0x190000 | key);
        } else if (cursor->position < 0) {
            show_sort_help(cursor->position == -1 ? 0x190052 : 0x190051);
        }
        break;
    case 3:
        if (!func_000b8e70(0x800)) {
            switch (GROUP) {
            case 2:
                func_000BA2C0(0, 2);
                ARMY_ORG_WORKSPACE->members[0].flags = 0x80;
                WORK[0x14D] = 0;
                WORD(0x10AC) = 0x309;
                WORD(0x10A4) = 0;
                U16_AT(WORK, 0x10C4) = 1;
                break;
            case 1:
                func_000BA2C0(0, 3);
                WORK[0x14D] = 2;
                break;
            case 0:
                func_000BA2C0(0, 4);
                WORK[0x14D] = 0;
                break;
            }
            func_000b8a94();
            WORK[0x97] = 0;
            PICKED = -1;
            MENU_PHASE++;
        }
        break;
    case 4:
        if (D_800E8100 & 0x1000) {
            s32 mode = func_000c53a8(list);
            if (mode == 0xFFFF)
                goto error_sound;
            D_801939D4 = U16_AT(WORK, 0x18A);
            D_801939D5 = U16_AT(WORK, 0x18C);
            D_801939D6 = U16_AT(WORK, 0x18E);
            func_000c4a40(WORK + 0x610, mode);
            func_000ae30c(13, 1, 0);
        } else if (D_800E8100 & 0x8000) {
            if (!POSITION && GROUP == 2) {
                army_org_play_sound_effect(7);
                break;
            }
            if (PICKED >= 0 && POSITION == PICKED_ROW && GROUP == 2) {
            error_sound:
                army_org_play_sound_effect(7);
                break;
            }
            if (PICKED < 0) {
                army_org_play_sound_effect(6);
                PICKED_ROW = POSITION;
                switch (GROUP) {
                case 2:
                    PICKED = (s16)VIEW->member;
                    ARMY_ORG_WORKSPACE->members[(s16)VIEW->member].flags |= 0x80;
                    break;
                case 1:
                    PICKED = VIEW->squad;
                    ARMY_ORG_WORKSPACE->squads[VIEW->squad].flags |= 0x80;
                    break;
                case 0:
                    PICKED = VIEW->legion;
                    ARMY_ORG_WORKSPACE->legions[VIEW->legion].flags |= 0x80;
                    break;
                }
            } else {
                u8 first, second, swap;
                army_org_play_sound_effect(0);
                first = POSITION;
                second = PICKED_ROW;
                switch (GROUP) {
                case 2:
                    ARMY_ORG_WORKSPACE->members[PICKED].flags &= 0x7F;
                    swap = g_character_roster_order[first];
                    g_character_roster_order[first] = g_character_roster_order[second];
                    g_character_roster_order[second] = swap;
                    func_000bab6c();
                    VIEW->member = VIEW->member_indices[first];
                    break;
                case 1:
                    ARMY_ORG_WORKSPACE->squads[PICKED].flags &= 0x7F;
                    swap = g_army_squad_order[first];
                    g_army_squad_order[first] = g_army_squad_order[second];
                    g_army_squad_order[second] = swap;
                    func_000bad68();
                    VIEW->squad = VIEW->squad_indices[POSITION];
                    break;
                case 0:
                    ARMY_ORG_WORKSPACE->legions[PICKED].flags &= 0x7F;
                    swap = g_army_legion_order[first];
                    g_army_legion_order[first] = g_army_legion_order[second];
                    g_army_legion_order[second] = swap;
                    func_000badd4();
                    VIEW->legion = VIEW->legion_indices[POSITION];
                    break;
                }
                PICKED = -1;
            }
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            if (PICKED < 0) {
                func_000b9234(0);
                WORK[0x10A9] = 0;
                U16_AT(WORK, 0x10C4) = 0;
                MENU_PHASE++;
                {
                    s32 placement;

                    if (WORK[0x98] == 0 || WORK[0x99] == 1)
                        placement = 1;
                    else
                        placement = 0;
                    func_000b48f0(0x60012, placement, 1);
                }
            } else {
                clear_row_mark();
                PICKED = -1;
            }
        } else {
            func_000b1f00();
        }
        break;
    case 5:
        if (!menu[0x9B])
            func_000ba984(2 - menu[0x9D]);
        if (PICKED >= 0)
            clear_row_mark();
        MENU_PHASE = 1;
        break;
    case 99:
        menu[0x9A] = 0;
        if (func_000b8e70(0x800)) {
            func_000b9234(0x800);
            func_000b9234(5);
            func_000ae30c(10, 0, 0);
        } else {
            func_000badd4();
            ARMY_ORG_WORKSPACE->independent_squads = func_000bacec();
            ARMY_ORG_WORKSPACE->free_members = func_000baad4();
            sort = SORT_MENU(WORK);
            resource_free(sort->resources[3]);
            resource_free(sort->resources[2]);
            resource_free(SORT_MENU(WORK));
            list->page = list->field_04 = GROUP_PAGE[GROUP];
            reset_rows(list);
            func_000b4bb8();
        }
        break;
    }
}
