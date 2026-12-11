#include "game/army_org_inventory_menu.h"
#include "game/army_org_window_calls.h"
#include "game/army_org_menu_list.h"
#include "game/menu_cursor_stack.h"

typedef struct {
    s16 position;
    u8 top;
    u8 last;
} SavedCursor;

typedef struct {
    void *resources[4];
    SavedCursor cursors[8];
} SortMenu;

typedef struct {
    u8 offsets[6];
} SortHelpOffsets;

extern const SortHelpOffsets D_801F0118;
void *resource_alloc(u32 size);
void *resource_free(void *pointer);
void *resource_load_decompressed(u32 key);
void D_801A7940(s32 first, s32 window, u8 alternate);
void func_00096eb4(s32 first, s32 window, u8 alternate);
void func_000b9234(s32 id);
u8 *func_000b8e70(s32 id);
void func_000c6678(void);

#define WORK g_army_org_workspace
#define SAVED_ROW(cursor) (*(s16 *)((u8 *)(cursor) + sizeof(ArmyOrgListCursor)))
#define CURSOR(base) ((ArmyOrgListCursor *)((base) + 0x1BE4))
#define SORT_MENU(base) (*(SortMenu **)((base) + 0x1E24))

static inline s32 sort_help_message(u8 row) { return 0x190000 | (u8)row; }
static inline u8 sort_row_last(u8 category) { return D_801939E9[category].last; }
static inline void change_category(s32 direction)
{
    func_000cc2ac(direction);
    if (WORK[0x9A] == 1) {
        WORK[0x9A] = 0;
    }
}

void func_000caff8(void)
{
    u8 *menu = WORK;
    u8 category = CATEGORY(menu) - 1;
    u16 previous = 0;
    s32 last_key = menu[0x1DFE];
    s32 refresh;
    u8 changed, old_category;
    ArmyOrgListCursor *cursor;
    SavedCursor *entry;
    s32 i;
    s32 action;
    s32 message;

    refresh = 0;
    action = *(s16 *)(menu + 0x122);
    switch (action) {
    case 0: {
        SortMenu *allocation;
        SORT_MENU(menu) = 0;
        menu = resource_alloc(sizeof(SortMenu));
        allocation = (SortMenu *)menu;
        SORT_MENU(WORK) = allocation;
        allocation->resources[0] = resource_load_decompressed(0x1DC7AAC);
        allocation->resources[1] = resource_load_decompressed(0x1DC80AE);
        allocation->resources[2] = resource_load_decompressed(0x1DC81D8);
        allocation->resources[3] = resource_load_decompressed(0x1DC85F6);
        for (i = 0; i < 8; i++) {
            entry = &allocation->cursors[i];
            entry->position = -1;
            entry->top = 0;
            entry->last = sort_row_last(category);
        }
        cursor = CURSOR(WORK);
        cursor->position = -1;
        cursor->first_visible = 0;
        {
            s32 count;
            cursor->last_index = D_801939E9[category].last;
            count = cursor->last_index + 1;
            if (count >= 6)
                count = 5;
            cursor->visible_count = count;
        }
        WORK[0x1DFE] = D_801939E9[category].values[0];
        func_000b9234(3);
        func_000b93d4(0x800, 10, func_00096eb4, 188, 168, 196, 176, 188, 22, 296, 176);
        MENU_PHASE++;
        refresh++;
        changed = 2;
        goto update_help;
    }
    case 1:
        cursor = CURSOR(menu);
        previous = cursor->position;
        changed = 0;
        old_category = category;
        if (D_800E8700 & 0x200) {
            if ((s16)previous >= 0 && menu[0x9A]) {
                if (D_801939E9[category].flags[(s16)previous]) {
                    army_org_play_sound_effect(6);
                    D_801939E9[category].flags[cursor->position] = 0;
                    changed = 1;
                }
            } else {
                change_category(-1);
                changed = 1;
            }
        } else if (D_800E8700 & 0x100) {
            if ((s16)previous >= 0 && menu[0x9A]) {
                if (!D_801939E9[category].flags[(s16)previous]) {
                    army_org_play_sound_effect(6);
                    D_801939E9[category].flags[cursor->position] = 1;
                }
                changed = 1;
            } else {
                change_category(1);
                changed = 1;
            }
        } else {
            if (!(D_800E8700 & 0x800))
                goto list_input;
            if ((s16)previous <= 0) {
                if (cursor->position == 0) {
                    army_org_play_sound_effect(2);
                    changed = 2;
                    {
                        u8 *view = WORK;
                        s32 mode = view[0x9A];
                        if (mode == 3) {
                            *(s16 *)(menu + 0x1BEC) = previous;
                            WORK[0x9A] = 5;
                        } else if (mode == 4) {
                            WORK[0x9A] = 0;
                        }
                    }
                }
                if (WORK[0x9A] < 3) {
                    cursor->position = -1;
                }
            } else {
            list_input:
                action = func_000c8d28(&cursor->position);
                switch (action) {
                case 1:
                    army_org_play_sound_effect(0);
                    WORK[0x60B] = 9;
                    if (cursor->position < 0) {
                        func_000c6678();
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
                            D_801939E9[category].flags[cursor->position] ^= 1;
                            changed++;
                            break;
                        case 5: {
                            MenuList *order;
                            MenuList *table = D_801939E9;
                            u8 swap;
                            army_org_play_sound_effect(0);
                            WORK[0x60B] = 9;
                            order = &table[category];
                            swap = order->values[cursor->position];
                            order->values[cursor->position] = order->values[SAVED_ROW(cursor)];
                            order->values[SAVED_ROW(cursor)] = swap;
                            swap = order->flags[cursor->position];
                            order->flags[cursor->position] = order->flags[SAVED_ROW(cursor)];
                            order->flags[SAVED_ROW(cursor)] = swap;
                            WORK[0x9A] = 0;
                            break;
                        }
                        }
                    }
                    break;
                case 2:
                    army_org_play_sound_effect(1);
                    if (!WORK[0x9A]) {
                        MENU_PHASE = 99;
                    }
                    WORK[0x9A] = 0;
                    break;
                default:
                    func_000c8f04(&SELECTION(WORK));
                    if ((s16)previous != cursor->position) {
                        u8 *view = WORK;
                        s32 mode = view[0x9A];
                        if (mode == 3) {
                            *(s16 *)((u8 *)cursor + 8) = previous;
                            WORK[0x9A] = 5;
                        } else if (mode == 4) {
                            WORK[0x9A] = 0;
                        }
                    }
                    break;
                }
            }
            if (cursor->position >= 0) {
                WORK[0x1DFE] = D_801939E9[category].values[cursor->position];
            }
        }
        category = CATEGORY(WORK) - 1;
        if (old_category != category) {
            SortMenu *block;
            SavedCursor *old;
            u8 *workspace;
            s16 blank;
            u16 first;
            workspace = WORK;
            blank = -1;
            {
                block = SORT_MENU(workspace);
                old = &block->cursors[old_category];
                old->position = blank;
                {
                    {
                        entry = &block->cursors[category];
                        first = cursor->first_visible;
                    }
                    old->top = first;
                }
                cursor->position = entry->position;
            }
            cursor->first_visible = entry->top;
            {
                s32 count;
                cursor->last_index = D_801939E9[category].last;
                count = cursor->last_index + 1;
                if (count >= 6)
                    count = 5;
                cursor->visible_count = count;
            }
            WORK[0x1DFE] = D_801939E9[category].values[0];
            if (cursor->position < 0) {
                changed = 2;
            }
        }
    update_help:
        if (cursor->position >= 0 &&
            (changed == 1 || ((cursor->position == 0) & ((s16)previous == -1)) ||
             last_key != WORK[0x1DFE])) {
            SortHelpOffsets help = D_801F0118;
            u32 key = WORK[0x1DFE];
            changed = help.offsets[key] + D_801939E9[category].flags[cursor->position];
            if (key == 0) {
                changed += category * 2;
            } else if (key == 1) {
                if (category != key) {
                    changed += 2;
                }
            } else if (key == 2) {
                if (category == key) {
                    changed += 2;
                }
            }
            func_000b4b08(sort_help_message(changed));
            goto finish_help;
        } else if (changed == 2 && cursor->position < 0) {
            message = 0x190020;
        } else {
            goto finish_help;
        }
        func_000b4b08(message);
    finish_help:
        if (!refresh)
            return;
        goto transition;
    case 99:
        menu[0x9A] = 0;
        if (func_000b8e70(0x800)) {
            func_000b9234(0x800);
            func_000b93d4(3, 10, D_801A7940, 288, 24, 296, 32, 188, 24, 296, 174);
        transition:
            func_000ae30c(10, 0, 0);
        } else {
            SortMenu *sort;
            WORK[0x1DFE] = 3;
            show_inventory_entry(ROW_INDEX(WORK, SELECTION(WORK)));
            sort = SORT_MENU(WORK);
            resource_free(sort->resources[3]);
            resource_free(sort->resources[2]);
            resource_free(sort->resources[1]);
            resource_free(sort->resources[0]);
            resource_free(SORT_MENU(WORK));
            SORT_MENU(WORK) = 0;
            func_000b4bb8();
        }
        return;
    default:
        return;
    }
}
