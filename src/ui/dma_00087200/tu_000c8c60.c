#include "common/bcopy.h"
#include "game/army_org.h"
#include "game/army_org_inventory_menu.h"
#include "game/army_org_list_cursor.h"
#include "game/army_org_menu_list.h"
#include "game/army_org_sale_quantity.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_sprite_preview.h"
#include "game/army_org_window_calls.h"
#include "game/character_record.h"
#include "game/equipment_data.h"
#include "game/menu_cursor_stack.h"
#include "game/ovl00_image.h"

/* Keep the scenario views on their address aliases while using the shared army records. */
#define g_player_character_records D_80193BC0
#define ScenarioInventory ScenarioItemInventory
#define g_item_inventory D_80193AC0
#include "game/scenario_item_views.h"
#undef g_item_inventory
#undef ScenarioInventory
#undef g_player_character_records

typedef struct {
    s8 v[5][4];
} Moves7D;

typedef struct {
    s32 step[6];
} Steps5FC;

enum {
    CLASS_LIST_OFFSET = 0x1C0E
};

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

typedef struct {
    ArmyOrgListCursor cursor;
    s16 saved_row;
} SortCursor;

typedef struct {
    void *source;
    u8 pad_04[8];
    u8 item, pad_0D[2], field_0F;
} InventoryEffect;

typedef struct {
    u8 pad_00[0xA4];
    u16 field_A4;
    u8 pad_A6[0x120 - 0xA6];
    u16 field_120, phase, field_124;
    u8 pad_126[6];
    u16 field_12C, timer, menu_flags;
    u8 pad_132[0x5E8 - 0x132];
    u16 selected_class, class_position;
    u8 pad_5EC[0x10A9 - 0x5EC];
    u8 field_10A9;
    u8 pad_10AA[2];
    s32 field_10AC;
    u8 pad_10B0[0x14];
    u16 preview_open;
    u8 pad_10C6[0x1BDA - 0x10C6];
    SortCursor list, sort_list;
    u8 pad_1BEE[0x1BFC - 0x1BEE];
    u16 class_count;
    u8 pad_1BFE[0x1DEE - 0x1BFE];
    u8 first_visible[8], saved_row[8];
    u8 field_1DFE, category_count;
    u8 categories[8];
    u8 pad_1E08[0x1E24 - 0x1E08];
    SortMenu *sort;
    void **resources;
    u8 field_1E2C, effects_active, pad_1E2E[2];
    InventoryEffect effects[18];
    u8 pad_1F50[0x24FC - 0x1F50];
    s32 results[18];
} InventoryMenu;

#define INVENTORY(base) ((InventoryMenu *)(base))

extern Moves7D D_801EFF58;
extern Steps5FC D_801EFF6C;
extern u8 D_801939D4;
extern u8 D_801939D5;
extern u8 D_8019A384[];
extern u8 D_8019A3DC[];
extern u8 D_8019A41C[];
extern s32 D_801939DC[];
extern const SortHelpOffsets D_801F0118;
extern u32 g_player_goth;

s32 func_000b246c(void);
void func_000bc684(void);
void army_org_build_purchasable_class_list(void);
void func_000b8aec(void);
void func_000b8b60(void);
u8 *func_000b8e70(s32 id);
void func_000b9234(s32 id);
s32 func_000b31c0(void);
void *func_00001330(u32);
void *func_000016C4(void *);
void *resource_load_decompressed(u32 key);
s32 rand(void);
u8 item_get_target_mode(s32);
u8 item_get_use_flags(s32);
u16 func_000c4650(u16);
void func_000c4a40(void *, s32);
void func_000b1f00(void);
void func_000b4a70(s32 message);
void func_000b6b70(void);
void func_000b6ba8(void);
void func_000b8a94(void);
void func_000b8d70(void);
void func_000BA2C0(s32, s32);
u16 func_000bc464(u16 category);
void func_000bc7e4(s32, s32);
void func_000bc828(s32, s32);
u16 func_000bb584(u8 remove, u16 id);
u16 func_000bb694(u8 remove, u16 id);
void *resource_alloc(u32 size);
void *resource_free(void *pointer);
void D_801A7940(s32 first, s32 window, u8 alternate);
void func_00096eb4(s32 first, s32 window, u8 alternate);
void func_000c6678(void);
void func_000b90e4(u8 *window, ArmyOrgWindowCallback draw, s32 left, s32 top, s32 right, s32 bottom);
void func_00098e08(s32 first, s32 window, u8 mode);
void func_0009e084(s32 first, s32 window, u8 mode);

#define SELECTED_MEMBER ((ArmyOrgSelection *)g_army_org_workspace)->member
#define SELECTED_SQUAD ((ArmyOrgSelection *)g_army_org_workspace)->squad
#define SELECTED_LEGION ((ArmyOrgSelection *)g_army_org_workspace)->legion
#define SELECTED_SLOT ((ArmyOrgSelection *)g_army_org_workspace)->formation_slot
#define LEGION_SLOT ((ArmyOrgSelection *)g_army_org_workspace)->legion_slot
#define PREVIEW_OPEN INVENTORY(g_army_org_workspace)->preview_open
#define WORK g_army_org_workspace
#define SAVED_ROW(cursor) (((SortCursor *)(cursor))->saved_row)
#define CURSOR(base) (&INVENTORY(base)->sort_list.cursor)
#define SORT_MENU(base) (INVENTORY(base)->sort)
#define PHASE(base) (*(s16 *)((base) + 0x122))

void func_000c8c60(u16 legion)
{
    Moves7D moves = D_801EFF58;
    s32 direction = func_000b246c();
    s32 destination;
    u16 current;
    if (direction >= 0) {
        current = LEGION_SLOT;
        destination = moves.v[current][direction];
        if (destination >= 0) {
            if (current != destination) {
                army_org_play_sound_effect(2);
            }
            LEGION_SLOT = destination;
        }
    }
}

u16 func_000c8d28(s16 *selection)
{
    ArmyOrgListCursor *cursor = (ArmyOrgListCursor *)selection;
    u16 pressed = D_800E8100;
    u16 previous = cursor->position;
    u16 action = 0;

    if (pressed & 0x1000) {
        action = 3;
    } else if (pressed & 0x8000) {
        action = 1;
    } else if (pressed & 0x4000) {
        army_org_play_sound_effect(1);
        action = 2;
    } else if (D_800E8700 & 0x0800) {
        s16 next;
        if (previous != 0) {
            next = previous - 1;
        } else {
            next = 0;
        }
        cursor->position = next;
    } else if (D_800E8700 & 0x0400) {
        s16 advance = (s16)previous < cursor->last_index;
        cursor->position = advance + previous;
    }

    if (cursor->position < cursor->first_visible && cursor->position >= 0) {
        cursor->first_visible = cursor->position;
    } else if (cursor->position >= cursor->first_visible + cursor->visible_count) {
        cursor->first_visible++;
    }
    if (cursor->position != (s16)previous) {
        army_org_play_sound_effect(2);
    }
    return action;
}

s32 func_000c8e48(ArmyOrgListCursor *c) {
    u16 b = D_800E8700;
    u16 old = c->position;
    if (b & 8) {
        s16 v;
        if (old != 0) {
            v = old - 1;
        } else {
            v = 0;
        }
        c->position = v;
    } else if (b & 4) {
        s16 t = (s16)old < c->last_index;
        c->position = t + old;
    }
    if (c->position < c->first_visible && c->position >= 0) {
        c->first_visible = c->position;
    } else if (c->position >= c->first_visible + c->visible_count) {
        c->first_visible++;
    }
    if (c->position != (s16)old) {
        army_org_play_sound_effect(2);
    }
    return 0;
}

void func_000c8f04(s16 *selection)
{
    ArmyOrgListCursor *cursor = (ArmyOrgListCursor *)selection;
    u16 previous = cursor->first_visible;
    u8 paged = 0;

    if (!(D_800E79B0 & 0xDF00)) {
        u16 buttons = D_800E8700;
        if (buttons & 8) {
            s16 next;
            if (previous != 0) {
                next = previous - 1;
            } else {
                next = 0;
            }
            cursor->first_visible = next;
        } else if (buttons & 4) {
            cursor->first_visible = previous + cursor->visible_count <= cursor->last_index
                ? previous + 1 : previous;
        } else if (buttons & 2) {
            cursor->first_visible = previous - cursor->visible_count < 0
                ? 0 : previous - cursor->visible_count;
            paged++;
        } else if (buttons & 1) {
            if (previous + cursor->visible_count <= cursor->last_index) {
                cursor->first_visible = previous + cursor->visible_count <= cursor->last_index - cursor->visible_count
                    ? previous + cursor->visible_count : cursor->last_index - cursor->visible_count + 1;
            }
            paged++;
        }
    }
    if (cursor->first_visible > cursor->position && cursor->position >= 0) {
        cursor->position = cursor->first_visible;
    } else if (cursor->position >= cursor->first_visible + cursor->visible_count) {
        cursor->position = cursor->first_visible + cursor->visible_count - 1;
    }
    if (cursor->first_visible != (s16)previous) {
        if (paged) {
            army_org_play_sound_effect(11);
        } else {
            army_org_play_sound_effect(2);
        }
    }
}

void func_000c905c(Spin5FC *quantity)
{
    Steps5FC steps = D_801EFF6C;
    s32 step = steps.step[quantity->speed];
    s32 direction = func_000b246c();
    s32 previous = quantity->pos;
    s32 value = previous;
    switch (direction) {
    case 1:
        value = previous - step;
        break;
    case 0:
        value = previous + step;
        break;
    case 2:
        if (quantity->max >= (u32)steps.step[quantity->speed + 1]) {
            quantity->speed++;
        }
        break;
    case 3:
        quantity->speed = (quantity->speed != 0) ? quantity->speed - 1 : 0;
        break;
    }
    if (quantity->max < value) {
        quantity->pos = quantity->max;
    } else if (value < quantity->min) {
        quantity->pos = quantity->min;
    } else {
        quantity->pos = value;
    }
    if (previous != quantity->pos) {
        army_org_play_sound_effect(2);
    }
}

s32 func_000c91a0(void)
{
    u8 *menu = g_army_org_workspace;
    u16 buttons = D_800E8100;
    u16 selected = INVENTORY(menu)->class_position;
    u8 previous = selected;
    s32 action = 0;

    if (buttons & 0x1000) {
        action = 3;
    } else if (buttons & 0x8000) {
        action = 1;
    } else if (buttons & 0x4000) {
        army_org_play_sound_effect(1);
        action = 2;
    } else {
        buttons = D_800E8700;
        if (buttons & 0x0800) {
            if (selected & 3)
                INVENTORY(menu)->class_position = selected - 1;
        } else if (buttons & 0x0400) {
            if ((selected & 3) != 3)
                INVENTORY(menu)->class_position = selected + 1;
        } else if (buttons & 0x0200) {
            if (selected - 4 >= 0)
                INVENTORY(menu)->class_position = selected - 4;
        } else if (buttons & 0x0100) {
            if (selected / 4 < (INVENTORY(menu)->class_count - 1) / 4)
                INVENTORY(menu)->class_position = selected + 4;
        }
    }
    {
        u8 *changed = g_army_org_workspace;
        if (previous != INVENTORY(changed)->class_position) {
            if (INVENTORY(changed)->class_position >= INVENTORY(changed)->class_count) {
                INVENTORY(changed)->class_position = INVENTORY(changed)->class_count - 1;
            }
            changed = g_army_org_workspace;
            {
                s32 offset = INVENTORY(changed)->class_position * 2;
                INVENTORY(changed)->selected_class =
                    *(u16 *)((u32)changed + offset + CLASS_LIST_OFFSET) & 0x7F;
            }
            func_000bc684();
            if (INVENTORY(g_army_org_workspace)->menu_flags & 0x200)
                army_org_build_purchasable_class_list();
        }
    }
    return action;
}

static inline void close_member_preview(void)
{
    func_000b8b60();
    PREVIEW_OPEN = 0;
}

u8 func_000c9324(void)
{
    u8 selection_changed = 0;
    u8 *panel = func_000b8e70(0);

    if (panel != 0 && ((ArmyOrgWindow *)panel)->type == 0) {
        if (D_800E8100 & 0x8000) {
            u8 *state, *active_state;
            ArmyOrgSelectionCursor *selection;
            u8 previous_preview;

            army_org_play_sound_effect(6);
            state = g_army_org_workspace;
            selection = &((ArmyOrgSelection *)state)->lists[0];
            state[0x609] = 0;
            active_state = g_army_org_workspace;
            INVENTORY(state)->field_A4 |= 0x800;
            previous_preview = active_state[0x99];
            selection->previous_page = selection->page;
            selection->previous_cursor = selection->cursor;

            switch (selection->page) {
            case 2:
                active_state[0x99] ^= 1;
                selection->mode = g_army_org_workspace[0x99] != 0;
                break;
            case 3:
                active_state[0x99] ^= 1;
                selection->mode = g_army_org_workspace[0x99] != 0;
                if (g_army_org_workspace[0x99]) {
                    u16 squad = ((ArmyOrgSelection *)g_army_org_workspace)->squad_indices[selection->cursor];
                    SELECTED_SQUAD = squad;
                    SELECTED_SLOT = ARMY_ORG_WORKSPACE->squads[SELECTED_SQUAD].leader;
                    SELECTED_MEMBER = ARMY_ORG_WORKSPACE->squads[SELECTED_SQUAD].members[SELECTED_SLOT];
                }
                break;
            case 4:
                switch (selection->mode) {
                case 0:
                    selection->mode = 2;
                    selection_changed++;
                    break;
                case 2:
                    active_state[0x99] ^= 1;
                    selection->mode = 1;
                    if (g_army_org_workspace[0x99]) {
                        u8 squad;
                        SELECTED_LEGION = ((ArmyOrgSelection *)g_army_org_workspace)->legion_indices[selection->cursor];
                        squad = ARMY_ORG_WORKSPACE->legions[SELECTED_LEGION].squads[LEGION_SLOT];
                        if (squad == ARMY_ORG_EMPTY_SLOT) {
                            SELECTED_SLOT = 4;
                            SELECTED_MEMBER = 0;
                        } else {

                            SELECTED_SQUAD = squad;
                            SELECTED_SLOT = ARMY_ORG_WORKSPACE->squads[squad].leader;
                            SELECTED_MEMBER = ARMY_ORG_WORKSPACE->squads[squad].members[SELECTED_SLOT];
                        }
                    }
                    break;
                case 1:
                    selection->mode = 2;
                    g_army_org_workspace[0x99] ^= 1;
                    close_member_preview();
                    break;
                }
                break;
            }
            if (previous_preview != g_army_org_workspace[0x99]) {
                if (g_army_org_workspace[0x99] == 1) {
                    func_000c6fe8(SELECTED_MEMBER);
                    func_000b8aec();
                    PREVIEW_OPEN = 1;
                } else {
                    close_member_preview();
                }
            }
        } else if (D_800E8100 & 0x4000) {
            u8 *state = g_army_org_workspace;
            u8 previous_preview = g_army_org_workspace[0x99];
            ArmyOrgSelectionCursor *selection = &((ArmyOrgSelection *)state)->lists[0];

            army_org_play_sound_effect(1);
            g_army_org_workspace[0x609] = 0;
            if (!g_army_org_workspace[0x99]) {
                if (!selection->mode) {
                    INVENTORY(g_army_org_workspace)->field_120 = 2;
                    MENU_PHASE = 2;
                    func_000b9234(0);
                    func_000ae30c(10, 0, 0);
                    goto finished;
                }
            } else if (!selection->mode) {
                goto finished;
            }
            if (g_army_org_workspace[0x99]) {
                g_army_org_workspace[0x99] ^= 1;
            }
            switch (selection->page) {
            case 2: case 3:
                selection->mode = 0;
                break;
            case 4:
                selection->mode = selection->mode == 1 ? 2 : 0;
                break;
            }
            if (previous_preview != g_army_org_workspace[0x99]) {
                close_member_preview();
            } else {
                selection_changed++;
            }
        }
    }

finished:
    return selection_changed;
}

typedef struct {
    u8 values[4];
    u16 field_04;
} MenuRow;

void func_000c9708(s32 count, u8 *source)
{
    s32 i;
    for (i = 0; i < count; i++) {
        MenuRow *entry = &((MenuRow *)(g_army_org_workspace + 0x1E08))[i];
        entry->values[0] = *source++;
        entry->values[1] = *source++;
        entry->values[2] = *source++;
        entry->values[3] = *source++;
        entry->field_04 = *source++;
    }
}

s32 func_000c977c(u8 *moves, u16 *selection, u8 alternate)
{
    s32 action = 0;
    u16 buttons = D_800E8100;
    u16 value = *selection;
    if (buttons & 0x1000) {
        action = 3;
    } else if (buttons & 0x8000) {
        action = 1;
    } else if (buttons & 0x4000) {
        army_org_play_sound_effect(1);
        action = 2;
    } else {
        s32 direction;
        if (alternate) {
            direction = func_000b31c0();
        } else {
            direction = func_000b246c();
        }
        if (direction >= 0) {
            value = (moves + value * 6 + direction)[-6];
        }
    }
    if (value != 0) {
        *selection = value;
    }
    return action;
}

void func_000c9850(void)
{
    u8 *state = g_army_org_workspace;
    ArmyOrgListCursor *selection = &INVENTORY(state)->list.cursor;
    s32 output, active, value, next_state, slot_index;
    /* KMC shares the item across selection and consumption, with a separate lifetime in case 5. */
    u16 item, entry, buttons, action;
    u8 old_entry;
    void **resources;
    ScenarioInventory *record;
    switch (PHASE(state)) {
    case 0: {

        u8 *row_state, *scroll_state, *category_state, *entry_state, *list_state;

        INVENTORY(g_army_org_workspace)->resources = 0;
        for (slot_index = 0; slot_index < 7; slot_index++)
            if (INVENTORY(g_army_org_workspace)->categories[slot_index] == 7)
                break;
        if (slot_index == 7) {
            INVENTORY(g_army_org_workspace)->phase = 99;
            func_000b4a70(0x40016);
            break;
        }
        INVENTORY(g_army_org_workspace)->field_1DFE = 3;
        row_state = g_army_org_workspace;
        INVENTORY(row_state)->saved_row[row_state[0x9D]] = selection->position;
        scroll_state = g_army_org_workspace;
        INVENTORY(scroll_state)->first_visible[scroll_state[0x9D]] = selection->first_visible;
        g_army_org_workspace[0x9D] = slot_index;
        resources = func_00001330(0xD0);
        INVENTORY(g_army_org_workspace)->resources = resources;
        resources[0] = resource_load_decompressed(0x1DE9BC0);
        resources[1] = resource_load_decompressed(0x1DE9FA4);
        category_state = g_army_org_workspace;
        selection->position = INVENTORY(category_state)->saved_row[category_state[0x9D]];
        selection->first_visible = INVENTORY(category_state)->first_visible[category_state[0x9D]];
        value = func_000bc464((u16)(CATEGORY(category_state) - 1));
        ARMY_ORG_WORKSPACE->field_1DED = value;
        entry_state = g_army_org_workspace;
        func_000b4b08(g_item_inventory[ROW_INDEX(entry_state, selection->position)].field00 | 0x140000);
        g_army_org_workspace[0x9C] = 1;
        list_state = g_army_org_workspace;
        selection->last_index = ((ArmyOrgWorkspace *)list_state)->field_1DED - 1;
        INVENTORY(list_state)->field_1E2C = 1;
        g_army_org_workspace[0x9A] = 1;
        MENU_PHASE++;
        break;
    }
    case 1: {

        u8 target_mode;
        u8 *base, *selection_state;
        s32 entry;
        selection_state = g_army_org_workspace;
        selection = &INVENTORY(selection_state)->list.cursor;
        old_entry =
            ((ArmyOrgWorkspace *)(selection_state + selection->position * 2))->list_entries[0].value;
        action = func_000c8d28(&selection->position);
        switch (action) {
        case 1: {
            entry = ROW_INDEX(g_army_org_workspace, SELECTION(selection_state));
            if (!(item_get_use_flags(g_item_inventory[entry].field00) & 1))
                func_000b4a70(0x40018);
            else if (g_item_inventory[entry].field03 == g_item_inventory[entry].field02)
                func_000b4a70(0x40017);
            else {
                army_org_play_sound_effect(6);
                g_army_org_workspace[0x9A] = 2;
                SAVED_SELECTION(selection_state) = SELECTION(selection_state);
                func_000b6b70();
                item = g_item_inventory[entry].field00;
                slot_index = 0;
                func_000c4650(item);
                for (; slot_index < 10; slot_index++) {
                    u8 *clear_state = g_army_org_workspace;
                    INVENTORY(clear_state)->results[slot_index] = 0;
                    INVENTORY(clear_state)->effects[slot_index].field_0F = 0;
                }
                target_mode = item_get_target_mode(item);
                if (target_mode == 1) {
                    u8 *single_state, *single_current;
                    next_state = 2;
                    single_state = g_army_org_workspace;
                    ((ArmyOrgSelection *)single_state)->lists[0].mode = 1;
                    single_current = g_army_org_workspace;
                    ((ArmyOrgSelection *)single_state)->lists[0].active = 14;
                    INVENTORY(single_current)->menu_flags = 14;
                    INVENTORY(single_current)->field_10AC = 777;
                    INVENTORY(single_current)->preview_open = 1;
                    INVENTORY(single_current)->field_10A9 = 3;
                    func_000b1f4c(0, 0, 2);
                } else {
                    u8 *group_state, *group_current;
                    group_state = g_army_org_workspace;
                    ((ArmyOrgSelection *)group_state)->lists[0].mode = 2;
                    group_current = g_army_org_workspace;
                    next_state = 3;
                    ((ArmyOrgSelection *)group_state)->lists[0].active = 12;
                    INVENTORY(group_current)->menu_flags = 12;
                }
                func_000BA2C0(0, next_state);
                func_000b8a94();
                func_000b8d70();
                g_army_org_workspace[0x9C] = 0;
                base = g_army_org_workspace;
                INVENTORY(base)->phase++;
                func_000ae30c(10, 0, 0);
            }
            break;
        }
        case 2:
            army_org_play_sound_effect(8);
            INVENTORY(g_army_org_workspace)->phase = 99;
            break;
        default:
            func_000c8f04(&selection->position);
            break;
        }
        base = g_army_org_workspace;
        entry = ROW_INDEX(base, selection->position);
        if (entry != old_entry)
            func_000b4b08(g_item_inventory[entry].field00 | 0x140000);
        break;
    }
    case 2: {
        u8 *details_base, *confirm_base, *cancel_base;
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            details_base = g_army_org_workspace;
            if (((ArmyOrgSelection *)details_base)->lists[0].mode == 1) {
                /* Keep the loaded character narrow: this also preserves the retail compiler frame. */
                s16 selected_character = (s16)((ArmyOrgSelection *)details_base)->member;
                if (selected_character == 255) {
                    army_org_play_sound_effect(7);
                    break;
                }
                D_801939D4 = selected_character;
                func_000c4a40(details_base + 0x610, 0);
                func_000ae30c(13, 1, 0);
                break;
            } else {
                entry = ((ArmyOrgSelection *)details_base)->squad;
                if (entry >= 128) {
                    army_org_play_sound_effect(7);
                    break;
                }
                D_801939D5 = entry;
                func_000c4a40(details_base + 0x610, 2);
                func_000ae30c(13, 1, 0);
                break;
            }

        } else if (buttons & 0x8000) {
            confirm_base = g_army_org_workspace;
            if (((ArmyOrgSelection *)confirm_base)->lists[0].mode == 1) {
                s32 confirmed_character = (s16)((ArmyOrgSelection *)confirm_base)->member;
                if (confirmed_character == 255) {
                    army_org_play_sound_effect(7);
                    break;
                }
                buttons = ((ArmyOrgWorkspace *)confirm_base)->members[confirmed_character].flags;
                if (buttons & 0x10) {
                    func_000b4a70(0x4001F);
                    break;
                }
                if (buttons & 0x80) {
                    func_000b4a70(0x4001E);
                    break;
                }
                army_org_play_sound_effect(6);
                g_army_org_workspace[0x99] = 1;
                func_000c6fe8(((ArmyOrgSelection *)g_army_org_workspace)->member);
                g_army_org_workspace[0x609] = 0;
                func_000b8aec();
                MENU_PHASE++;
                break;
            } else {
                entry = ((ArmyOrgSelection *)confirm_base)->squad;
                if (entry & 0x80) {
                    army_org_play_sound_effect(7);
                    break;
                }
                if (((ArmyOrgWorkspace *)confirm_base)->squads[entry].flags & 0x10) {
                    func_000b4a70(0x4001F);
                    break;
                }
                army_org_play_sound_effect(6);
                g_army_org_workspace[0x9C] = 1;
                MENU_PHASE += 2;
            }
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000bc828(128, 2);
            func_000bc7e4(128, 2);
            INVENTORY(g_army_org_workspace)->field_10A9 = 0;
            cancel_base = g_army_org_workspace;
            INVENTORY(cancel_base)->preview_open = 0;
            cancel_base[0x9A] = 1;
            func_000b9234(0);
            func_000b6ba8();
            func_000b9234(17);
            g_army_org_workspace[0x9C] = 1;
            MENU_PHASE--;
            func_000ae30c(10, 0, 0);
        } else
            func_000b1f00();
        break;
    }
    case 3: {
        s32 result;
        u8 *cancel_next;
        u8 *details, *inventory, *item_state, *effects, *effect_item, *flags, *timer, *preview,
            *result_image, *secondary_effect;
        buttons = D_800E8100;
        if (buttons & 0x1000) {
            details = g_army_org_workspace;
            D_801939D4 = ((ArmyOrgSelection *)details)->member;
            func_000c4a40(details + 0x610, 5);
            {
                func_000ae30c(13, 1, 0);
                break;
            }
        } else if (buttons & 0x8000) {
            INVENTORY(g_army_org_workspace)->field_10A9 = 0;
            inventory = g_army_org_workspace;
            INVENTORY(inventory)->preview_open = 0;
            g_item_inventory[ROW_INDEX(inventory, selection->position)].field03--;
            func_000bc7e4(128, 2);
            item_state = g_army_org_workspace;
            item = g_item_inventory[ROW_INDEX(item_state, selection->position)].field00;
            result = func_00041098(0, 0, item, item_state[0x18B]);
            effects = g_army_org_workspace;
            INVENTORY(effects)->results[0] = result;
            INVENTORY(effects)->results[1] = result;
            result_image = D_8019A41C;
            INVENTORY(effects)->effects[0].source = D_8019A384;
            if (INVENTORY(effects)->results[0] > 0)
                result_image = D_8019A3DC;
            INVENTORY(effects)->effects[0].field_0F = 128;
            secondary_effect = g_army_org_workspace;
            INVENTORY(effects)->effects[1].source = result_image;
            INVENTORY(secondary_effect)->effects[1].field_0F = 128;
            effect_item = g_army_org_workspace;
            INVENTORY(effect_item)->effects[1].item =
                g_item_inventory[ROW_INDEX(effect_item, selection->position)].field00;
            if (item < 6)
                army_org_play_sound_effect(19);
            else if (item >= 8)
                army_org_play_sound_effect(21);
            else
                army_org_play_sound_effect(20);
            flags = g_army_org_workspace;
            flags[0xA0] |= 128;
            timer = g_army_org_workspace;
            INVENTORY(timer)->timer = 10;
            INVENTORY(timer)->phase = 5;
        } else if (buttons & 0x4000) {
            army_org_play_sound_effect(1);
            func_000b8b60();
            g_army_org_workspace[0x99] = 0;
            preview = g_army_org_workspace;
            INVENTORY(preview)->field_10A9 = 3;
            cancel_next = g_army_org_workspace;
            INVENTORY(preview)->field_10AC = 777;
            INVENTORY(preview)->preview_open = 1;
            INVENTORY(cancel_next)->phase--;
        }
        break;
    }
    case 4: {
        u8 *initial, *members, *effect, *flags, *duration;
        army_org_play_sound_effect(19);
        initial = g_army_org_workspace;
        entry = ROW_INDEX(initial, selection->position);

        item = g_item_inventory[entry].field00;

        g_item_inventory[entry].field03--;
        func_000bc7e4(128, 2);
        func_000bc828(128, 2);
        output = 0;
        for (value = 0; value < 9; value++) {
            members = g_army_org_workspace;
            {
                u8 *group_members =
                    members + ((ArmyOrgSelection *)members)->squad * (s32)sizeof(ArmyOrgSquad);
                if (((ArmyOrgWorkspace *)group_members)->squads[0].members[value] != 255) {
                    if (item == 20 && output == 0) {
                        s32 random = rand();
                        u8 *result_base = g_army_org_workspace;
                        s32 result = random % 5 + 1;
                        INVENTORY(result_base)->results[output] = result;
                        INVENTORY(result_base)->results[output + 1] = result;
                    } else {
                        s32 result = func_00041098(0, 0, item, members[0x18B]);
                        u8 *result_base = g_army_org_workspace;
                        INVENTORY(result_base)->results[output] = result;
                        INVENTORY(result_base)->results[output + 1] = result;
                    }
                    effect = g_army_org_workspace;
                    INVENTORY(effect)->effects[output].source = D_8019A384;
                    INVENTORY(effect)->effects[output].field_0F = 128;
                    output += 2;
                }
            }
        }
        flags = g_army_org_workspace;
        flags[0xA0] |= 128;
        duration = g_army_org_workspace;
        INVENTORY(duration)->timer = 10;
        INVENTORY(duration)->phase++;
        break;
    }
    case 5: {
        u16 item;
        s32 timer;
        u8 *squad;

        active = 0;
        for (slot_index = 0; slot_index < 10; slot_index++) {
            if (func_00066e10((u8 *)&INVENTORY(g_army_org_workspace)->effects[slot_index]))
                active++;
        }

        timer = INVENTORY(g_army_org_workspace)->timer;
        if (timer == 1) {
            item = g_item_inventory[ROW_INDEX(g_army_org_workspace, selection->position)].field00;
            if (item_get_target_mode(item) == timer) {
                s32 value;
                if (INVENTORY(g_army_org_workspace)->results[0] < 0)
                    value = INVENTORY(g_army_org_workspace)->results[0];
                else {
                    value = 0;
                    if (INVENTORY(g_army_org_workspace)->results[0] > 0)
                        value = INVENTORY(g_army_org_workspace)->results[0];
                }
                func_00041098(1, value, item, g_army_org_workspace[0x18B]);
            } else if (item == 20) {
                s32 value;

                squad = g_army_org_workspace;
                value = INVENTORY(squad)->results[0];
                if (value != 0) {
                    squad += ((ArmyOrgSelection *)squad)->squad * (s32)sizeof(ArmyOrgSquad);
                    if (((ArmyOrgWorkspace *)squad)->squads[0].field_1F + value > 100)
                        ((ArmyOrgWorkspace *)squad)->squads[0].field_1F = 100;
                    else
                        ((ArmyOrgWorkspace *)squad)->squads[0].field_1F += value;
                    INVENTORY(g_army_org_workspace)->results[0] = 0;
                }
            } else {
                /* Separate the group-use lifetime so the legacy allocator can reuse the timer register. */
                u16 group_item = item;
                output = 0;
                for (slot_index = 0; slot_index < 9; slot_index++) {

                    u8 *member_state = g_army_org_workspace;
                    u8 *member_group = member_state + ((ArmyOrgSelection *)member_state)->squad *
                                                          (s32)sizeof(ArmyOrgSquad);
                    if (((ArmyOrgWorkspace *)member_group)->squads[0].members[slot_index] != 255) {
                        s32 value;
                        if (INVENTORY(g_army_org_workspace)->results[output] < 0) {
                            value = INVENTORY(g_army_org_workspace)->results[output];
                        } else {
                            value = INVENTORY(g_army_org_workspace)->results[output];
                            {
                                s32 positive = 0;
                                if (value > 0)
                                    positive = value;
                                value = positive;
                            }
                        }

                        {
                            u8 *apply_state = g_army_org_workspace;
                            apply_state +=
                                ((ArmyOrgSelection *)apply_state)->squad * (s32)sizeof(ArmyOrgSquad);
                            func_00041098(1, value, group_item,
                                          ((ArmyOrgWorkspace *)apply_state)->squads[0].members[slot_index]);
                        }
                        output += 2;
                    }
                }
            }
        }
        if (active)
            INVENTORY(g_army_org_workspace)->effects_active = 1;
        else {
            INVENTORY(g_army_org_workspace)->effects_active = 0;
            MENU_PHASE++;
        }
        break;
    }
    case 6: {
        u8 *base;
        INVENTORY(g_army_org_workspace)->effects_active = 0;
        base = g_army_org_workspace;
        INVENTORY(base)->timer = 16;
        INVENTORY(base)->phase++;
        break;
    }
    case 7: {
        u8 *base;
        base = g_army_org_workspace;
        if (INVENTORY(base)->timer == 0)
            INVENTORY(base)->phase++;
        break;
    }
    case 8: {
        u16 last_entry;
        u8 remaining;
        u8 *preview, *inventory, *list, *cycle, *category_state, *new_list, *help, *flags;
        army_org_play_sound_effect(1);
        func_000b9234(0);
        INVENTORY(g_army_org_workspace)->field_10A9 = 0;
        preview = g_army_org_workspace;
        INVENTORY(preview)->preview_open = 0;
        preview[0x9A] = 1;
        func_000b6ba8();
        g_army_org_workspace[0x99] = 0;
        inventory = g_army_org_workspace;
        record = &g_item_inventory[ROW_INDEX(inventory, selection->position)];
        if (record->field03 == 0) {
            record->field00 = 0;
            {
                u8 *slots = inventory + 0x1E00;
                value = func_000bc464((u16)(slots[inventory[0x9D]] - 1));
            }
            ARMY_ORG_WORKSPACE->field_1DED = value;
            list = g_army_org_workspace;
            remaining = ((ArmyOrgWorkspace *)list)->field_1DED;

            if (remaining == 0) {
                CATEGORY(list) = 0;
                do {
                    cycle = g_army_org_workspace;
                    cycle[0x9D] = (cycle[0x9D] + 1) % INVENTORY(cycle)->category_count;
                    category_state = g_army_org_workspace;
                } while (CATEGORY(category_state) == 0);
                selection->position = INVENTORY(category_state)->saved_row[category_state[0x9D]];
                selection->first_visible = INVENTORY(category_state)->first_visible[category_state[0x9D]];
                value = func_000bc464((u16)(CATEGORY(category_state) - 1));
                ARMY_ORG_WORKSPACE->field_1DED = value;
                new_list = g_army_org_workspace;
                selection->last_index = ((ArmyOrgWorkspace *)new_list)->field_1DED - 1;
                INVENTORY(new_list)->category_count--;
                INVENTORY(g_army_org_workspace)->phase = 99;
            } else {
                u16 first_entry;
                s32 first_index;
                last_entry = remaining - 1;
                first_entry = selection->first_visible;
                selection->last_index = last_entry;
                first_index = first_entry & 0xFFFF;
                if (first_index + (u16)selection->visible_count - 1 > (last_entry & 0xFFFF)) {
                    u16 adjusted;
                    if (first_index == 0)
                        adjusted = 0;
                    else
                        adjusted = first_entry - 1;
                    selection->first_visible = adjusted;
                }
                if (selection->position > (u16)selection->last_index)
                    selection->position = (u16)selection->last_index;
                INVENTORY(g_army_org_workspace)->phase = 1;
            }
        } else
            INVENTORY(inventory)->phase = 1;
        help = g_army_org_workspace;
        if (PHASE(help) == 1) {
            func_000b4b08(g_item_inventory[ROW_INDEX(help, selection->position)].field00 | 0x140000);
            func_000b9234(17);
        }
        flags = g_army_org_workspace;
        flags[0xA0] &= 127;
        func_000ae30c(10, 0, 0);
        break;
    }
    case 99: {
        if (!func_000b8e70(0x400)) {
            func_000b6ba8();
            func_000ae30c(10, 0, 0);
        } else {
            resources = INVENTORY(g_army_org_workspace)->resources;
            if (resources) {
                func_000016C4(resources[0]);
                func_000016C4(resources[1]);
                func_000016C4(INVENTORY(g_army_org_workspace)->resources);
                INVENTORY(g_army_org_workspace)->resources = 0;
            }
            INVENTORY(g_army_org_workspace)->field_1E2C = 0;
            func_000b4bb8();
        }
        break;
    }
    }
}

static inline u16 check_inventory(u8 remove, u16 index)
{
    if (CATEGORY(g_army_org_workspace) >= 7) {
        return func_000bb584(remove, g_item_inventory[index].field00);
    }
    return func_000bb694(remove, g_equipment_inventory[index].equipment_id);
}

void func_000ca7e8(void)
{
    u8 *menu = g_army_org_workspace;
    s16 *cursor;
    u8 previous_category, previous_index;
    u16 action, current, removable, equipped, buttons;

    switch (PHASE(menu)) {
    case 0:
        menu[0x9A] = 1;
        g_army_org_workspace[0x1DFE] = 8;
        g_army_org_workspace[0x9C] = 1;
        g_army_org_workspace[0x1E2C] = 2;
        current = ROW_INDEX(g_army_org_workspace, SELECTION(g_army_org_workspace));
        show_inventory_entry(current);
        MENU_PHASE++;
        break;
    case 1:
        cursor = &SELECTION(menu);
        buttons = D_800E8700;
        previous_category = menu[0x9D];
        previous_index = (u8)ROW_INDEX(menu, SELECTION(menu));
        if (buttons & 0x200) {
            func_000cc2ac(-1);
        } else if (buttons & 0x100) {
            func_000cc2ac(1);
        } else {
            action = func_000c8d28(cursor);
            switch (action) {
            case 1:
                army_org_play_sound_effect(6);
                current = ROW_INDEX(g_army_org_workspace, *cursor);
                if (CATEGORY(g_army_org_workspace) >= 7) {
                    equipped = g_item_inventory[current].field02;
                } else {
                    equipped = g_equipment_inventory[current].equipped_count;
                }
                if (!equipped) {
                    if (CATEGORY(g_army_org_workspace) >= 7) {
                        func_000b4a70(0x40076);
                    } else {
                        func_000b4a70(0x40015);
                    }
                } else {
                    removable = check_inventory(0, current);
                    if (!removable) {
                        func_000b4a70(CATEGORY(g_army_org_workspace) >= 7 ? 0x40029 : 0x40028);
                    } else {
                        MENU_PHASE++;
                        D_801939DC[0] = removable;
                        D_801939DC[1] = equipped;
                        func_000b4a70(equipped != removable ? 0x4002F : 0x4002E);
                        func_000b8e70(0x100);
                    }
                }
                break;
            case 2:
                army_org_play_sound_effect(8);
                MENU_PHASE = 99;
                break;
            default:
                func_000c8f04(cursor);
            }
        }
        current = ROW_INDEX(g_army_org_workspace, *cursor);
        if (current != previous_index || g_army_org_workspace[0x9D] != previous_category) {
            show_inventory_entry(current);
        }
        break;
    case 2:
        if (menu[0x9B] == 0) {
            current = ROW_INDEX(menu, SELECTION(menu));
            check_inventory(1, current);
        }
        MENU_PHASE--;
        break;
    case 99:
        menu[0x1DFE] = 3;
        g_army_org_workspace[0x1E2C] = 0;
        func_000b4bb8();
        break;
    }
}

void func_000cac4c(void)
{
    u8 *menu = g_army_org_workspace;
    s16 phase = *(s16 *)(menu + 0x122);
    s16 *cursor;
    u8 previous_category, previous_index;
    s32 changed;
    u16 buttons;
    u16 action, current, saved, selected;

    switch (phase) {
    case 0:
        menu[0x1DFE] = 3;
        g_army_org_workspace[0x9A] = 1;
        selected = ROW_INDEX(g_army_org_workspace, SELECTION(g_army_org_workspace));
        show_inventory_entry(selected);
        MENU_PHASE++;
        break;
    case 1:
        cursor = &SELECTION(menu);
        previous_index = (u8)ROW_INDEX(menu, SELECTION(menu));
        changed = 0;
        buttons = D_800E8700;
        previous_category = menu[0x9D];
        if (buttons & 0x200) {
            func_000cc2ac(-1);
        } else if (buttons & 0x100) {
            func_000cc2ac(1);
        } else {
            action = func_000c8d28(cursor);
            switch (action) {
            case 1:
                g_army_org_workspace[0x60B] = 9;
                if (g_army_org_workspace[0x9A] == 1) {
                    u8 *active;
                    army_org_play_sound_effect(6);
                    active = g_army_org_workspace;
                    SAVED_SELECTION(menu) = *cursor;
                    active[0x9A] = 2;
                } else {
                    army_org_play_sound_effect(0);
                    current = ROW_INDEX(g_army_org_workspace, *cursor);
                    saved = ROW_INDEX(g_army_org_workspace, SAVED_SELECTION(menu));
                    changed = 1;
                    if (CATEGORY(g_army_org_workspace) >= 7) {
                        ScenarioInventory entry;
                        memcpy(&g_item_inventory[current], &entry, sizeof(entry));
                        memcpy(&g_item_inventory[saved], &g_item_inventory[current], sizeof(entry));
                        memcpy(&entry, &g_item_inventory[saved], sizeof(entry));
                    } else {
                        InventoryEntry entry;
                        memcpy(&g_equipment_inventory[current], &entry, sizeof(entry));
                        memcpy(&g_equipment_inventory[saved], &g_equipment_inventory[current], sizeof(entry));
                        memcpy(&entry, &g_equipment_inventory[saved], sizeof(entry));
                    }
                    g_army_org_workspace[0x9A] = 1;
                }
                break;
            case 2:
                army_org_play_sound_effect(8);
                if (g_army_org_workspace[0x9A] == 2) {
                    g_army_org_workspace[0x9A] = 1;
                } else {
                    MENU_PHASE = 99;
                }
                break;
            case 3:
                break;
            default:
                func_000c8f04(cursor);
            }
        }
        selected = ROW_INDEX(g_army_org_workspace, *cursor);
        if (changed || selected != previous_index || g_army_org_workspace[0x9D] != previous_category) {
            show_inventory_entry(selected);
        }
        break;
    case 99:
        func_000b4bb8();
        break;
    }
}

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
                            INVENTORY(menu)->sort_list.saved_row = previous;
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
                            SAVED_ROW(cursor) = previous;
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
        } else if (changed == 2 && cursor->position < 0) {
            message = 0x190020;
            func_000b4b08(message);
        }
        if (refresh)
            func_000ae30c(10, 0, 0);
        return;
    case 99:
        menu[0x9A] = 0;
        if (func_000b8e70(0x800)) {
            func_000b9234(0x800);
            func_000b93d4(3, 10, D_801A7940, 288, 24, 296, 32, 188, 24, 296, 174);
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

static inline s32 sellable(u16 index)
{
    if (CATEGORY(WORK) >= 7) {
        return g_item_inventory[index].field03 - g_item_inventory[index].field02;
    }
    return g_equipment_inventory[index].total_count - g_equipment_inventory[index].equipped_count;
}

static inline InventoryEntry *sale_entry(u8 *menu, u16 index)
{
    if (CATEGORY(menu) < 7) {
        return &g_equipment_inventory[index];
    }
    return (InventoryEntry *)&g_item_inventory[index];
}

void func_000cb92c(void)
{
    u8 *menu = WORK;
    Spin5FC *quantity = (Spin5FC *)(menu + 0x174);
    ArmyOrgListCursor *cursor = &INVENTORY(menu)->list.cursor;
    s16 phase = PHASE(menu);
    u8 *window;
    u8 category, previous_row;
    u16 index, action, previous_quantity;
    InventoryEntry *entry;
    u32 price;

    switch (phase) {
    case 0:
        menu[0x1DFE] = 3;
        WORK[0x9A] = 1;
        WORK[0x9C] = 1;
        quantity->min = 1;
        quantity->pos = 1;
        quantity->speed = 0;
        index = ROW_INDEX(WORK, SELECTION(WORK));
        {
            s16 maximum = sellable(index);
            /* KMC barrier: store the bound before setting up the window lookup. */
            do {
                ((Spin5FC *)(menu + 0x174))->max = maximum;
            } while (0);
        }
        {
            ArmyOrgWindow *bounds;
            s16 left;
            window = func_000b8e70(5);
            bounds = (ArmyOrgWindow *)window;
            left = bounds->current[0];
            func_000b90e4(window, func_00098e08, left, (s16)(bounds->current[1] + 4),
                          (s16)(bounds->current[0] + 156), (s16)(bounds->current[3] - 8));
        }
        func_000b93d4(6, 10, func_0009e084, 292, 214, 296, 222, 210, 202, 296, 222);
        WORK[0x1E2C] = 4;
        MENU_PHASE++;
        func_000ae30c(10, 0, 0);
        break;
    case 1:
        previous_row = ROW_INDEX(menu, cursor->position);
        category = menu[0x9D];
        if (D_800E8700 & 0x200) {
            func_000cc2ac(-1);
        } else if (D_800E8700 & 0x100) {
            func_000cc2ac(1);
        } else {
            action = func_000c8d28(&cursor->position);
            switch (action) {
            case 1:
                index = ROW_INDEX(WORK, cursor->position);
                if (CATEGORY(WORK) >= 7 ? g_item_inventory[index].field03 == g_item_inventory[index].field02 : g_equipment_inventory[index].total_count == g_equipment_inventory[index].equipped_count) {
                    func_000b4a70(0x40014);
                } else {
                    army_org_play_sound_effect(6);
                    SAVED_ROW(cursor) = cursor->position;
                    window = func_000b8e70(0x400);
                    ((ArmyOrgWindow *)window)->flags &= ~4;
                    WORK[0x9A] = 2;
                    quantity->speed = 0;
                    MENU_PHASE++;
                }
                break;
            case 2:
                army_org_play_sound_effect(8);
                WORK[0x1DFE] = 3;
                MENU_PHASE = 99;
                break;
            default:
                func_000c8f04(&cursor->position);
                break;
            }
            index = ROW_INDEX(WORK, cursor->position);
            quantity->max = sellable(index);
        }
        index = ROW_INDEX(WORK, cursor->position);
        if (index != previous_row || WORK[0x9D] != category) {
            show_inventory_entry(index);
        }
        break;
    case 2:
        if (D_800E8100 & 0x8000) {
            PHASE(menu)++;
            INVENTORY(menu)->field_124 = 0;
            menu[0xA0] |= 0x80;
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            window = func_000b8e70(0x400);
            ((ArmyOrgWindow *)window)->flags |= 4;
            WORK[0x9A] = 1;
            quantity->pos = 1;
            MENU_PHASE--;
        } else {
            func_000c905c(quantity);
        }
        break;
    case 3:
        index = ROW_INDEX(menu, cursor->position);
        entry = sale_entry(menu, index);
        previous_quantity = quantity->pos;
        if (CATEGORY(WORK) < 7) {
            price = g_equipment_table[entry->equipment_id].price >> 2;
        } else {
            price = ITEM_TABLE[entry->equipment_id].price >> 2;
        }
        if ((u16)(INVENTORY(WORK)->field_12C % 3) == 0) {
            s32 step;
            u32 goth, credited;
            u32 *funds;
            step = quantity->pos >= 11 ? 10 : 1;
            entry->total_count -= step;
            quantity->pos -= step;
            /* KMC shares the balance address across this load and store. */
            funds = &g_player_goth;
            credited = *funds + price * step;
            goth = credited > 9999999U ? 9999999U : credited;
            *funds = goth;
        }
        if (!(*(s16 *)(WORK + 0x124)) || previous_quantity != quantity->pos) {
            INVENTORY(WORK)->field_124 = 1;
            army_org_play_sound_effect(18);
        }
        if (!quantity->pos) {
            if (!entry->total_count) {
                u16 last_index;
                u8 remaining;
                ARMY_ORG_WORKSPACE->field_1DED = func_000bc464(CATEGORY(WORK) - 1);
                remaining = ARMY_ORG_WORKSPACE->field_1DED;
                if (remaining == 0) {
                    u8 *category_state;
                    CATEGORY(WORK) = 0;
                    do {
                        WORK[0x9D] = (WORK[0x9D] + 1) % WORK[0x1DFF];
                        category_state = WORK + WORK[0x9D];
                    } while (!category_state[0x1E00]);
                    category_state[0x1DF6] = cursor->position;
                    (WORK + WORK[0x9D])[0x1DEE] = cursor->first_visible;
                    ARMY_ORG_WORKSPACE->field_1DED = func_000bc464(CATEGORY(WORK) - 1);
                    cursor->last_index = ARMY_ORG_WORKSPACE->field_1DED - 1;
                    WORK[0x1DFF]--;
                } else {
                    u16 first_visible;
                    s32 page_start;
                    last_index = ARMY_ORG_WORKSPACE->field_1DED - 1;
                    first_visible = cursor->first_visible;
                    cursor->last_index = last_index;
                    page_start = first_visible & 0xFFFF;
                    if (page_start + cursor->visible_count - 1 > (last_index & 0xFFFF)) {
                        u16 adjusted;
                        if (page_start == 0) {
                            adjusted = 0;
                        } else {
                            adjusted = first_visible - 1;
                        }
                        cursor->first_visible = adjusted;
                    }
                }
                if (cursor->position > cursor->last_index) {
                    cursor->position = cursor->last_index;
                }
            }
            index = ROW_INDEX(WORK, cursor->position);
            show_inventory_entry(index);
            entry = sale_entry(WORK, index);
            {
                s32 remaining = entry->total_count - entry->equipped_count;
                quantity->pos = 1;
                quantity->max = remaining;
            }
            WORK[0xA0] &= ~0x80;
            window = func_000b8e70(0x400);
            ((ArmyOrgWindow *)window)->flags |= 4;
            WORK[0x9A] = 1;
            MENU_PHASE = 1;
        }
        break;
    case 99:
        if (func_000b8e70(6)) {
            func_000b9234(6);
            window = func_000b8e70(5);
            func_000b90e4(window, func_00090E54, (s16)((ArmyOrgWindow *)window)->current[0], 182, 296, 222);
            func_000ae30c(10, 0, 0);
        } else {
            WORK[0x1E2C] = 0;
            func_000b4bb8();
        }
        break;
    }
}

static inline void save_category_cursor(ArmyOrgListCursor *cursor)
{
    army_org_play_sound_effect(2);
    g_army_org_workspace[0x9A] = 1;
    (g_army_org_workspace + g_army_org_workspace[0x9D])[0x1DF6] = cursor->position;
    (g_army_org_workspace + g_army_org_workspace[0x9D])[0x1DEE] = cursor->first_visible;
}

void func_000cc2ac(s32 direction)
{
    ArmyOrgListCursor *cursor = &INVENTORY(g_army_org_workspace)->list.cursor;
    u8 *category_state;
    u8 *workspace;

    if (direction == -1) {
        save_category_cursor(cursor);
        do {
            u8 *source = g_army_org_workspace;
            u8 category = source[0x9D];
            if (category == 0) {
                category = 7;
            } else {
                category--;
            }
            source[0x9D] = category;
            workspace = g_army_org_workspace;
            category_state = workspace + workspace[0x9D];
        } while (!category_state[0x1E00]);
    } else if (direction == 1) {
        save_category_cursor(cursor);
        do {
            g_army_org_workspace[0x9D] = (g_army_org_workspace[0x9D] + 1) % 8;
            workspace = g_army_org_workspace;
            category_state = workspace + workspace[0x9D];
        } while (!category_state[0x1E00]);
    } else {
        return;
    }
    cursor->position = category_state[0x1DF6];
    cursor->first_visible = (workspace + workspace[0x9D])[0x1DEE];
    ARMY_ORG_WORKSPACE->field_1DED = func_000bc464((workspace + workspace[0x9D])[0x1E00] - 1);
    cursor->last_index = ARMY_ORG_WORKSPACE->field_1DED - 1;
}
