#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_org_menu_list.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_window_calls.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/menu_cursor_stack.h"

struct ListMenu;

typedef float f32;

typedef struct {
    u16 id[17];
} WinIdList;

typedef struct {
    f32 x;
    f32 y;
} PairF;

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

typedef struct {
    ArmyOrgListCursor cursor;
    s16 saved_row;
} SavedListCursor;

/* Partial views of the workspace used by the list and message handlers. */
typedef struct {
    u8 pad_00[0xA4];
    s16 field_A4;
    u8 pad_A6[0x120 - 0xA6];
    s16 field_120;
    u16 phase;
    u8 pad_124[4];
    s32 field_128;
    u8 pad_12C[2];
    u16 timer;
    u16 menu_flags;
    u8 pad_132[0x182 - 0x132];
    u16 field_182, position, field_186;
    u8 pad_188[8];
    s16 field_190;
    u8 pad_192[10];
    s16 field_19C;
    u8 pad_19E[10];
    s16 field_1A8;
    u8 pad_1AA[0x5F0 - 0x1AA];
    PairF offset;
    u8 pad_5F8[0x10A4 - 0x5F8];
    s32 field_10A4;
    u8 pad_10A8[4];
    s32 field_10AC;
    u8 pad_10B0[0x14];
    u16 preview_open, field_10C6;
    s32 message, message_window, help_window;
    u8 pad_10D4[0x1BCC - 0x10D4];
    s16 field_1BCC;
    u8 pad_1BCE[6];
    s32 handler_index;
    u8 pad_1BD8[2];
    SavedListCursor list;
    u8 pad_1BE4[0x1E24 - 0x1BE4];
    SortMenu *sort;
    u8 pad_1E28[0x24FC - 0x1E28];
    s32 picked, picked_row;
} ListMenuFields;

#define LIST_MENU ((ListMenuFields *)g_army_org_workspace)


extern u8 D_800E9C10;
extern u8 D_801939D8;
extern WinIdList D_801EFB20;
extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_801939D6;
extern const u8 table_000dc3f8[];
extern u8 g_character_roster_order[];
extern u8 D_80190F81;
extern s32 D_801939DC[];
extern void (*D_801EF1E0[])(void);

void func_000912f4(s32 index, s32 window_address, u8 layer);
void func_000ad1f8(s32 window, s32 value);
u8 *D_801CC410(s32 id);
void *func_000016C4(void *p);
s32 D_801CC3B8(s32 id);
void D_801C0798(s32 a, s32 b);
void D_801CC4A0(u8 *w);
void func_000ae384(void);
void func_000b876c(s16 x, s16 y, s8 enabled);
void func_000ba790(struct ListMenu *list);
void func_000bc7e4(s32 clear, s32 set);
void func_000bc828(s32 clear, s32 set);
void func_000bc86c(s32 clear, s32 set);
void *resource_alloc(u32 size);
void *resource_free(void *pointer);
void *resource_load_decompressed(u32 key);
void func_000978b0(s32 first, s32 window, u8 alternate);
void func_000b1f00(void);
void func_000b1f24(u8 first, u8 second);
void func_000b3b00(void);
void func_000b8a94(void);
s32 func_000b8e18(s32 id);
u8 *func_000b8e70(s32 id);
void func_000b9234(s32 id);
void func_000BA2C0(s32 slot, s32 selection);
void func_000ba984(u8 mode);
u16 func_000baad4(void);
u16 func_000bab6c(void);
u16 func_000bacec(void);
u16 func_000bad68(void);
void func_000badd4(void);
void func_000c4a40(void *buffer, s32 mode);
u16 func_000c53a8(ArmyOrgSelectionCursor *menu);
void func_000c5de4(u8 mode);
u16 func_000c3f50(u16 squad);
s32 func_000bea34(u8 member);
s32 army_org_find_squad_legion(s32 squad);
u8 class_get_leadership(s32 primary, s32 secondary);
void func_000b7910(u16 squad, u16 slot);
void func_000b8bf0(void);
void func_000c8afc(s32 squad);
void func_000b7164(u16 legion);
void bzero(void *p, s32 n);
u16 func_000bc258(void);
u8 D_801D8B58(void);
u8 D_801D8AE0(void);
void D_801D8A60(s32 a);

static void func_000b6a90(s32 dir);

void func_000b48f0(s32 value, s32 placement, s32 check)
{
    s32 kind = value & 0xFFFF0000;
    s32 height;
    ArmyOrgWindowCallback callback;
    s32 top;
    s32 bottom;
    s16 target_top;
    s16 target_bottom;
    s32 window;

    if (((kind == 0x1C0000) | (kind == 0x1D0000)) || kind == 0x1E0000) {
        callback = func_000912f4;
        height = 56;
    } else {
        callback = func_00090E54;
        height = 40;
    }
    if ((u8)check && ((D_800E9C10 == 0) & (kind == 0x50000))) {
        return;
    }
    LIST_MENU->message = value;
    if ((u8)placement == 1) {
        top = 203;
        bottom = 207;
        target_top = 207 - height;
        target_bottom = 207;
    } else if ((u8)placement == 2) {
        top = 118;
        bottom = 122;
        target_top = 120 - height / 2;
        target_bottom = 120 + height / 2;
    } else {
        top = 24;
        bottom = 28;
        target_top = 24;
        target_bottom = 24 + height;
    }
    window = func_000b93d4(0x100, 18, callback, 156, top, 164, bottom,
                           24, target_top, 296, target_bottom);
    LIST_MENU->message_window = window;
    func_000ad1f8(window, LIST_MENU->message);
    func_000ae30c(11, 0, 0);
}

void func_000b4a50(s32 message, u8 placement) {
    func_000b48f0(message, placement, 1);
}

static inline void show_org_message(s32 key)
{
    u8 *state = g_army_org_workspace;
    s32 flag;

    if (!state[0x98] || state[0x99] == 1) {
        flag = 1;
    } else {
        flag = 0;
    }
    func_000b48f0(key, flag, 1);
}

void func_000b4a70(s32 message)
{
    show_org_message(message);
}

void func_000b4ab0(s32 message, s32 value)
{
    show_org_message(message);
    ((ArmyOrgWindow *)D_801CC410(0x100))->field_E7 = value;
}

void func_000b4b08(s32 message) {
    u8 *window = D_801CC410(5);
    u8 *previous = window;
    if (window == 0) {
        LIST_MENU->help_window = func_000b93d4(5, 10, D_801A43F4, 0x9C, 0xD6, 0xA4, 0xDE, 0x18, 0xB6, 0x128, 0xDE);
    } else {
        func_000016C4(((ArmyOrgWindow *)previous)->data);
    }
    D_801C0798((s16)D_801CC3B8(5), message);
}

void func_000b4bb8(void) {
    WinIdList ids;
    s32 i;
    u8 *window;
    u16 *id;
    D_801939D8 = 0;
    g_army_org_workspace[0x9E] = 1;
    LIST_MENU->field_A4 = 0;
    g_army_org_workspace[0xA2] = 0;
    func_000b876c(0, 0, 0);
    g_army_org_workspace[0x1E22] = 0;
    g_army_org_workspace[0x97] = 0;
    g_army_org_workspace[0x9C] = 0;
    g_army_org_workspace[0x99] = 0;
    LIST_MENU->field_190 = 0x1E;
    LIST_MENU->field_19C = 0xFD;
    LIST_MENU->field_1A8 = 0;
    LIST_MENU->offset.x = LIST_MENU->offset.y = 0.0f;
    ((ArmyOrgSelection *)g_army_org_workspace)->lists[0].active = 0xE;
    ((ArmyOrgSelection *)g_army_org_workspace)->lists[1].active = 0;
    LIST_MENU->offset.x = LIST_MENU->offset.y = 0.0f;
    ids = D_801EFB20;
    for (i = 0; i < 10; i++) {
        window = (u8 *)&ARMY_ORG_WINDOWS->windows[i];
        id = ids.id;
        if (window != 0) {
            for (; *id != 0xFFFF; id++) {
                if (*id == ((ArmyOrgWindow *)window)->id) {
                    D_801CC4A0(window);
                    break;
                }
            }
        }
    }
    if (g_army_org_workspace[0xA1] != 1) {
        window = D_801CC410(0x400);
        if (window != 0) {
            D_801CC4A0(window);
        }
        window = D_801CC410(3);
        if (window != 0) {
            D_801CC4A0(window);
        }
        window = D_801CC410(5);
        if (window != 0) {
            D_801CC4A0(window);
        }
    }
    for (i = 0; i < 5; i++) {
        (g_army_org_workspace + i)[0x92] = i;
    }
    func_000ba790((struct ListMenu *)(g_army_org_workspace + 0x134));
    func_000bc7e4(0x83, 0);
    func_000bc828(0x80, 0);
    func_000bc86c(0x80, 0);
    g_army_org_workspace[0x9A] = 0;
    ARMY_ORG_WORKSPACE->members[0].flags = 0;
    g_army_org_workspace[0x14D] = 0;
    g_army_org_workspace[0x609] = 0;
    LIST_MENU->menu_flags = 1;
    if (!(g_army_org_workspace[0xA0] & 2)) {
        LIST_MENU->field_1BCC = 1;
    }
    g_army_org_workspace[0x10A9] = 0;
    LIST_MENU->preview_open = 0;
    g_army_org_workspace[0x10B9] = 0;
    LIST_MENU->field_10C6 = 0;
    g_army_org_workspace[0x10A8] = g_army_org_workspace[0x10B8] = 0;
    LIST_MENU->offset.x = LIST_MENU->offset.y = 0.0f;
    g_army_org_workspace[0x60B] = 0;
    LIST_MENU->field_128 = 0;
    func_000ae384();
    func_000ae30c(0xA, 0, 0);
}

/* The three group lookups and help offsets share the original data owner. */
#define GROUP_ACTIVE ((const u16 *)(table_000dc3f8 + 0x178))
#define GROUP_PAGE (table_000dc3f8 + 0x180)
#define GROUP_MODE (table_000dc3f8 + 0x184)
#define SORT_HELP (*(const SortHelpOffsets *)(table_000dc3f8 + 0x1AC))
#define WORK g_army_org_workspace
#define SORT_MENU(base) (((ListMenuFields *)(base))->sort)
#define CURSOR(base) (&((ListMenuFields *)(base))->list.cursor)
#define SAVED_ROW(cursor) (((SavedListCursor *)(cursor))->saved_row)
#define GROUP WORK[0x9D]
#define ORDER D_80193A51[GROUP]
/* These three scalar reads retain the store order of the selection bytes. */
#define SELECTED_VALUE(off) (*(u16 *)(WORK + (off)))
#define PICKED LIST_MENU->picked
#define PICKED_ROW LIST_MENU->picked_row
#define POSITION LIST_MENU->position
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
        LIST_MENU->help_window = func_000b93d4(5, 10, func_00090E54, 156, 214, 164, 222, 24, 182, 296, 222);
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
        if (LIST_MENU->field_182 == 4)
            GROUP = 0;
        else if (LIST_MENU->field_182 == 3)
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
        LIST_MENU->menu_flags = GROUP_ACTIVE[GROUP];
        list->page = list->previous_page = list->field_04 = GROUP_PAGE[GROUP];
        reset_rows(list);
        LIST_MENU->field_186 = 100;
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
            LIST_MENU->menu_flags = GROUP_ACTIVE[GROUP];
            list->page = list->field_04 = GROUP_PAGE[GROUP];
            reset_rows(list);
            WORK[0x97] = 4 - GROUP;
            LIST_MENU->field_186 = 100;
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
                LIST_MENU->field_10AC = 0x309;
                LIST_MENU->field_10A4 = 0;
                LIST_MENU->preview_open = 1;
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
            if (mode == 0xFFFF) {
                army_org_play_sound_effect(7);
                break;
            }
            D_801939D4 = SELECTED_VALUE(0x18A);
            D_801939D5 = SELECTED_VALUE(0x18C);
            D_801939D6 = SELECTED_VALUE(0x18E);
            func_000c4a40(WORK + 0x610, mode);
            func_000ae30c(13, 1, 0);
        } else if (D_800E8100 & 0x8000) {
            if (!POSITION && GROUP == 2) {
                army_org_play_sound_effect(7);
                break;
            }
            if (PICKED >= 0 && POSITION == PICKED_ROW && GROUP == 2) {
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
                LIST_MENU->preview_open = 0;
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

void func_000b6200(void) {
    ListMenuFields *menu = LIST_MENU;
    s16 phase = (s16)menu->phase;
    switch (phase) {
        case 0:
            menu->timer = 10;
            menu->phase++;
            break;
        case 1:
            if (menu->timer == 0) {
                menu->phase = phase + 1;
            }
            break;
        case 2:
        case 99:
            menu->field_120 = 999;
            break;
    }
}

#define LIST_SELECTION ((ArmyOrgListWorkspace *)g_army_org_workspace)

void func_000b6288(void)
{
    ArmyOrgSquad *squad;
    u8 member;
    u8 leader;
    s32 squad_index;
    u8 *workspace = g_army_org_workspace;

    switch (*(s16 *)(workspace + 0x122)) {
    case 0:
        ((ArmyOrgListWorkspace *)workspace)->selection.lists[0].mode = 2;
        ((ArmyOrgListWorkspace *)workspace)->selection.lists[0].active = 12;
        LIST_MENU->menu_flags = 12;
        func_000BA2C0(0, 3);
        g_army_org_workspace[0x609] = 0;
        MENU_PHASE++;
        show_org_message(0x5000D);
        break;
    case 1:
        func_000b8a94();
        MENU_PHASE++;
        /* fall through */
    case 2:
        if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            MENU_PHASE = 99;
        } else if (D_800E8100 & 0x8000) {
            if (LIST_SELECTION->selection.squad < 0x80) {
                army_org_play_sound_effect(6);
                {
                    u8 *selection = g_army_org_workspace;
                    u8 *cursor;
                    ArmyOrgListWorkspace *list;

                    selection[0x9A] = 1;
                    cursor = g_army_org_workspace;
                    *(u16 *)(selection + 0x182) = 6;
                    cursor[0x10B9] = 5;
                    list = (ArmyOrgListWorkspace *)g_army_org_workspace;
                    *(s32 *)(cursor + 0x10BC) = 0x309;
                    *(s32 *)(cursor + 0x10B4) = 0;
                    *(u16 *)(cursor + 0x10C6) = 1;
                    list->selection.formation_slot = 0;
                    func_000c3f50(list->selection.squad);
                }
                LIST_SELECTION->selection.lists[0].mode = 1;
                MENU_PHASE++;
                if (g_army_org_workspace[0x9E]) {
                    g_army_org_workspace[0x9E] = 0;
                    show_org_message(0x50000);
                }
            }
        } else {
            func_000b1f00();
        }
        break;
    case 3:
        if (D_800E8100 & 0x8000) {
            squad_index = LIST_SELECTION->selection.squad;
            squad = &ARMY_ORG_WORKSPACE->squads[squad_index];
            leader = squad->members[ARMY_ORG_WORKSPACE->squads[squad_index].leader];
            member = squad->members[LIST_SELECTION->selection.formation_slot];
            if (member != ARMY_ORG_EMPTY_SLOT) {
                if ((u8)func_000bea34(leader)) {
                    show_org_message(0x4001D);
                    break;
                }
            } else {
                army_org_play_sound_effect(7);
                break;
            }
            if (ARMY_ORG_WORKSPACE->members[member].flags & 0x80) {
                show_org_message(0x4000F);
            } else {
                if ((squad->flags & ARMY_ORG_FLAG_ASSIGNED) &&
                    ARMY_ORG_WORKSPACE->legions[(u8)army_org_find_squad_legion((u8)LIST_SELECTION->selection.squad)].squads[0] ==
                        LIST_SELECTION->selection.squad) {

                    if (class_get_leadership(g_player_character_records[member].record.primary_class_id,
                                             g_player_character_records[member].record.secondary_class_id) != 2) {
                        MENU_PHASE++;
                        show_org_message(0x6002A);
                        break;
                    }
                }
                army_org_play_sound_effect(0);
                func_000b7910(LIST_SELECTION->selection.squad, LIST_SELECTION->selection.formation_slot);
            }
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc7e4(0x80, 2);
            {
                u8 *selection = g_army_org_workspace;
                ArmyOrgListWorkspace *list;

                selection[0x9A] = 0;
                list = (ArmyOrgListWorkspace *)g_army_org_workspace;
                *(u16 *)(selection + 0x182) = 3;
                list->selection.lists[0].mode = 2;
            }
            func_000b8bf0();
            LIST_MENU->field_10C6 = 0;
            MENU_PHASE--;
        } else {
            func_000c8afc(LIST_SELECTION->selection.squad);
        }
        break;
    case 4:
        if (g_army_org_workspace[0x9B] == 0) {
            func_000b7910(LIST_SELECTION->selection.squad, LIST_SELECTION->selection.formation_slot);
            func_000b7164(LIST_SELECTION->selection.legion);
            func_000bacec();
            func_000bc7e4(0x80, 2);
            {
                u8 *selection = g_army_org_workspace;
                ArmyOrgListWorkspace *list;

                selection[0x9A] = 0;
                list = (ArmyOrgListWorkspace *)g_army_org_workspace;
                *(u16 *)(selection + 0x182) = 3;
                list->selection.lists[0].mode = 2;
            }
            func_000b8bf0();
            LIST_MENU->field_10C6 = 0;
            func_000ba790((struct ListMenu *)&LIST_SELECTION->selection.lists[0]);
            g_army_org_workspace[0x609] = 3;
            MENU_PHASE -= 2;
        } else {
            MENU_PHASE--;
        }
        break;
    case 99:
        func_000b4bb8();
        break;
    }
}

void func_000b67ac(void) {
    switch (MENU_PHASE) {
        case 0:
            bzero(ARMY_ORG_WORKSPACE->list_entries, sizeof(ARMY_ORG_WORKSPACE->list_entries));
            ARMY_ORG_WORKSPACE->field_1DED = func_000bc258();
            if (D_80190F81 == 0) {
                MENU_PHASE = 99;
                show_org_message(0x40009);
            } else if (ARMY_ORG_WORKSPACE->field_1DED == 0) {
                MENU_PHASE = 99;
                show_org_message(0x4000E);
            } else {
                MENU_PHASE++;
            }
            break;
        case 1:
            if (ARMY_ORG_WORKSPACE->field_1DED > D_80190F81) {
                D_801939DC[0] = army_org_replenish_soldiers_from_reserve(g_army_org_workspace);
                MENU_PHASE++;
                show_org_message(0x4001A);
            } else {
                D_801939DC[0] = army_org_replenish_soldiers_from_reserve(g_army_org_workspace);
                MENU_PHASE++;
                show_org_message(0x40031);
            }
            break;
        case 2:
            if (D_801CC410(0x100) == 0) {
                MENU_PHASE = 99;
            }
            break;
        case 99:
            func_000b4bb8();
            break;
    }
}

void func_000b69a4(void) {
    if (D_801D8B58()) {
        g_army_org_workspace[0xA0] |= 0x82;
        func_000ae30c(MENU_PHASE ? 9 : 8, 0, 0);
    } else if (MENU_PHASE != 0 && D_801D8AE0()) {
        g_army_org_workspace[0xA0] |= 0x81;
        LIST_MENU->field_120 = 7;
        func_000ae30c(6, 0x63, 0);
    } else {
        D_801EF1E0[LIST_MENU->handler_index]();
    }
}

static void func_000b6a90(s32 dir) {
    if (g_army_org_workspace[0x1DFF] >= 2) {
        if (dir == -1) {
            D_801D8A60(2);
            do {
                g_army_org_workspace[0x9D] = (g_army_org_workspace[0x9D] == 0) ? 2 : g_army_org_workspace[0x9D] - 1;
            } while (CATEGORY(g_army_org_workspace) == 0);
        } else if (dir == 1) {
            D_801D8A60(2);
            do {
                g_army_org_workspace[0x9D] = (g_army_org_workspace[0x9D] + 1) % 3;
            } while (CATEGORY(g_army_org_workspace) == 0);
        }
    }
}
