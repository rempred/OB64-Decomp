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
    MENU_FLAGS_OFFSET = 0x130,
    SELECTED_CLASS_OFFSET = 0x5E8,
    POSITION_OFFSET = 0x5EA,
    CLASS_COUNT_OFFSET = 0x1BFC,
    CLASS_LIST_OFFSET = 0x1C0E
};

typedef struct ArmyOrgPanelSelection {
    u16 mode;
    u8 reserved_02[4];
    u16 position;
    u16 saved_position;
    u16 saved_mode;
    u8 reserved_0C[13];
    u8 submode;
} ArmyOrgPanelSelection;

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
u8 func_00045440(s32);
u8 func_00045460(s32);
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

#define MENU_U16(base, offset) (*(u16 *)((base) + (offset)))
#define SELECTED_MEMBER MENU_U16(g_army_org_workspace, 0x18A)
#define SELECTED_SQUAD MENU_U16(g_army_org_workspace, 0x18C)
#define SELECTED_LEGION MENU_U16(g_army_org_workspace, 0x18E)
#define SELECTED_SLOT MENU_U16(g_army_org_workspace, 0x19A)
#define LEGION_SLOT MENU_U16(g_army_org_workspace, 0x198)
#define PREVIEW_OPEN MENU_U16(g_army_org_workspace, 0x10C4)
#define B(p,o) (*(u8 *)((p)+(o)))
#define SH(p,o) (*(s16 *)((p)+(o)))
#define W(p,o) (*(s32 *)((p)+(o)))
#define PTR(p,o) (*(void **)((p)+(o)))
#define WORK g_army_org_workspace
#define SAVED_ROW(cursor) (*(s16 *)((u8 *)(cursor) + sizeof(ArmyOrgListCursor)))
#define CURSOR(base) ((ArmyOrgListCursor *)((base) + 0x1BE4))
#define SORT_MENU(base) (*(SortMenu **)((base) + 0x1E24))
#define PHASE(base) (*(s16 *)((base) + 0x122))

void func_000c8c60(u16 legion) {
    Moves7D t = D_801EFF58;
    s32 d = func_000b246c();
    s32 to;
    u16 cur;
    if (d >= 0) {
        cur = (*(u16 *)((u8 *)(g_army_org_workspace) + (0x198)));
        to = t.v[cur][d];
        if (to >= 0) {
            if (cur != to) {
                army_org_play_sound_effect(2);
            }
            (*(u16 *)((u8 *)(g_army_org_workspace) + (0x198))) = to;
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

void func_000c905c(Spin5FC *c) {
    Steps5FC t = D_801EFF6C;
    s32 step = t.step[c->speed];
    s32 d = func_000b246c();
    s32 old = c->pos;
    s32 v = old;
    switch (d) {
        case 1:
            v = old - step;
            break;
        case 0:
            v = old + step;
            break;
        case 2:
            if (c->max >= (u32)t.step[c->speed + 1]) {
                c->speed++;
            }
            break;
        case 3:
            c->speed = (c->speed != 0) ? c->speed - 1 : 0;
            break;
    }
    if (c->max < v) {
        c->pos = c->max;
    } else if (v < c->min) {
        c->pos = c->min;
    } else {
        c->pos = v;
    }
    if (old != c->pos) {
        army_org_play_sound_effect(2);
    }
}

s32 func_000c91a0(void)
{
    u8 *menu = g_army_org_workspace;
    u16 buttons = D_800E8100;
    u16 selected = MENU_U16(menu, POSITION_OFFSET);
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
            if (selected & 3) MENU_U16(menu, POSITION_OFFSET) = selected - 1;
        } else if (buttons & 0x0400) {
            if ((selected & 3) != 3) MENU_U16(menu, POSITION_OFFSET) = selected + 1;
        } else if (buttons & 0x0200) {
            if (selected - 4 >= 0) MENU_U16(menu, POSITION_OFFSET) = selected - 4;
        } else if (buttons & 0x0100) {
            if (selected / 4 < (MENU_U16(menu, CLASS_COUNT_OFFSET) - 1) / 4)
                MENU_U16(menu, POSITION_OFFSET) = selected + 4;
        }
    }
    {
        u8 *changed = g_army_org_workspace;
        if (previous != MENU_U16(changed, POSITION_OFFSET)) {
            if (MENU_U16(changed, POSITION_OFFSET) >= MENU_U16(changed, CLASS_COUNT_OFFSET)) {
                MENU_U16(changed, POSITION_OFFSET) = MENU_U16(changed, CLASS_COUNT_OFFSET) - 1;
            }
            changed = g_army_org_workspace;
            {
                s32 offset = MENU_U16(changed, POSITION_OFFSET) * 2;
                MENU_U16(changed, SELECTED_CLASS_OFFSET) = *(u16 *)((u32)changed + offset + CLASS_LIST_OFFSET) & 0x7F;
            }
            func_000bc684();
            if (MENU_U16(g_army_org_workspace, MENU_FLAGS_OFFSET) & 0x200) army_org_build_purchasable_class_list();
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

    if (panel != 0 && MENU_U16(panel, 0xEA) == 0) {
        if (D_800E8100 & 0x8000) {
            u8 *state, *active_state;
            ArmyOrgPanelSelection *selection;
            u8 previous_preview;

            army_org_play_sound_effect(6);
            state = g_army_org_workspace;
            selection = (ArmyOrgPanelSelection *)(state + 0x134);
            state[0x609] = 0;
            active_state = g_army_org_workspace;
            MENU_U16(state, 0xA4) |= 0x800;
            previous_preview = active_state[0x99];
            selection->saved_mode = selection->mode;
            selection->saved_position = selection->position;

            switch (selection->mode) {
            case 2:
                active_state[0x99] ^= 1;
                selection->submode = g_army_org_workspace[0x99] != 0;
                break;
            case 3:
                active_state[0x99] ^= 1;
                selection->submode = g_army_org_workspace[0x99] != 0;
                if (g_army_org_workspace[0x99]) {
                    u16 squad = (g_army_org_workspace + selection->position)[0x1A92];
                    SELECTED_SQUAD = squad;
                    SELECTED_SLOT = ARMY_ORG_WORKSPACE->squads[SELECTED_SQUAD].leader;
                    SELECTED_MEMBER = ARMY_ORG_WORKSPACE->squads[SELECTED_SQUAD].members[SELECTED_SLOT];
                }
                break;
            case 4:
                switch (selection->submode) {
                case 0:
                    selection->submode = 2;
                    selection_changed++;
                    break;
                case 2:
                    active_state[0x99] ^= 1;
                    selection->submode = 1;
                    if (g_army_org_workspace[0x99]) {
                        u8 squad;
                        SELECTED_LEGION = (g_army_org_workspace + selection->position)[0x1AB0];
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
                    selection->submode = 2;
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
            ArmyOrgPanelSelection *selection = (ArmyOrgPanelSelection *)(state + 0x134);

            army_org_play_sound_effect(1);
            g_army_org_workspace[0x609] = 0;
            if (!g_army_org_workspace[0x99]) {
                if (!selection->submode) {
                    MENU_U16(g_army_org_workspace, 0x120) = 2;
                    MENU_U16(g_army_org_workspace, 0x122) = 2;
                    func_000b9234(0);
                    func_000ae30c(10, 0, 0);
                    goto finished;
                }
            } else if (!selection->submode) {
                goto finished;
            }
            if (g_army_org_workspace[0x99]) {
                g_army_org_workspace[0x99] ^= 1;
            }
            switch (selection->mode) {
            case 2: case 3:
                selection->submode = 0;
                break;
            case 4:
                selection->submode = selection->submode == 1 ? 2 : 0;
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

void func_000c9708(s32 n, u8 *src) {
    s32 i;
    for (i = 0; i < n; i++) {
        u8 *d = g_army_org_workspace + 0x1E08 + i * 6;
        d[0] = *src++;
        d[1] = *src++;
        d[2] = *src++;
        d[3] = *src++;
        (*(u16 *)((u8 *)(d) + (4))) = *src++;
    }
}

s32 func_000c977c(u8 *tbl, u16 *cur, u8 alt) {
    s32 r = 0;
    u16 b = D_800E8100;
    u16 v = *cur;
    if (b & 0x1000) {
        r = 3;
    } else if (b & 0x8000) {
        r = 1;
    } else if (b & 0x4000) {
        army_org_play_sound_effect(1);
        r = 2;
    } else {
        s32 d;
        if (alt) {
            d = func_000b31c0();
        } else {
            d = func_000b246c();
        }
        if (d >= 0) {
            v = (tbl + v * 6 + d)[-6];
        }
    }
    if (v != 0) {
        *cur = v;
    }
    return r;
}

void func_000c9850(void)
{
    u8 *state = g_army_org_workspace;
    s16 *selection = (s16 *)(state + 0x1BDA);
    s32 index, output, active, value, next_state, slot_index;
    /* Item remains shared across selection and consumption states; state 5 has its own item lifetime. */
    u16 item, entry, buttons, action;
    u8 old_entry;
    u8 *base, *other, *squad;
    void **resources;
    ScenarioInventory *record;
    switch (SH(state,0x122)) {
    case 0: {

        u8 *base1, *base2, *base3, *base4, *base5;

        PTR(g_army_org_workspace,0x1E28) = 0;
        for(slot_index=0;slot_index<7;slot_index++) if(B((u32)g_army_org_workspace + (u32)slot_index,0x1E00)==7) break;
        if(slot_index==7) {
            MENU_U16(g_army_org_workspace,0x122)=99;
            func_000b4a70(0x40016);
            break;
        }
        B(g_army_org_workspace,0x1DFE)=3;
        base1=g_army_org_workspace;
        B((u32)base1 + (u32)B(base1,0x9D),0x1DF6)=selection[0];
        base2=g_army_org_workspace;
        B((u32)base2 + (u32)B(base2,0x9D),0x1DEE)=selection[1];
        B(g_army_org_workspace,0x9D)=slot_index;
        resources=func_00001330(0xD0);
        PTR(g_army_org_workspace,0x1E28)=resources;
        resources[0]=resource_load_decompressed(0x1DE9BC0);
        resources[1]=resource_load_decompressed(0x1DE9FA4);
        base3=g_army_org_workspace;
        selection[0]=B((u32)base3 + (u32)B(base3,0x9D),0x1DF6);
        selection[1]=B((u32)base3 + (u32)B(base3,0x9D),0x1DEE);
        value=func_000bc464((u16)(B((u32)base3 + (u32)B(base3,0x9D),0x1E00)-1));
        ARMY_ORG_WORKSPACE->field_1DED=value;
        base4=g_army_org_workspace;
        func_000b4b08(g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)base4)->list_entries[selection[0]]].field00|0x140000);
        B(g_army_org_workspace,0x9C)=1;
        base5=g_army_org_workspace;
        selection[3]=((ArmyOrgWorkspace *)base5)->field_1DED-1;
        B(base5,0x1E2C)=1;
        B(g_army_org_workspace,0x9A)=1;
        { u8 *next = g_army_org_workspace; MENU_U16(next,0x122)++; break; }
    }
    case 1: {

        u8 target_mode, group_mode;
        u8 *base, *other, *state, *squad;
        u8 *selection_state;
        s32 entry;
        selection_state=g_army_org_workspace;
        selection=(s16 *)(selection_state+0x1BDA);
        old_entry=((ArmyOrgWorkspace *)(selection_state + selection[0]*2))->list_entries[0].value;
        action=func_000c8d28(selection);
        switch (action) {
        case 1: {
            entry=*(u16 *)&ARMY_ORG_WORKSPACE->list_entries[SH(selection_state,0x1BDA)];
            if(!(func_00045460(g_item_inventory[entry].field00)&1)) func_000b4a70(0x40018);
            else if(g_item_inventory[entry].field03==g_item_inventory[entry].field02) func_000b4a70(0x40017);
            else {
                army_org_play_sound_effect(6);
                B(g_army_org_workspace,0x9A)=2;
                MENU_U16(selection_state,0x1BE2)=MENU_U16(selection_state,0x1BDA);
                func_000b6b70();
                item=g_item_inventory[entry].field00;
                slot_index=0;
                func_000c4650(item);
                for(;slot_index<10;slot_index++) {
                    u8 *clear_state=g_army_org_workspace;
                    W(clear_state,0x24FC + slot_index*4)=0;
                    /* Stage the record address to preserve the legacy local-register allocation. */
                    clear_state+=slot_index*16; B(clear_state,0x1E3F)=0;
                }
                target_mode=func_00045440(item);
                group_mode=2;
                if(target_mode==1) {
                    u8 *single_state, *single_current;
                    next_state=2;
                    single_state=g_army_org_workspace;
                    B(single_state,0x14D)=1;
                    single_current=g_army_org_workspace;
                    MENU_U16(single_state,0x136)=14;
                    MENU_U16(single_current,0x130)=14;
                    W(single_current,0x10AC)=777;
                    MENU_U16(single_current,0x10C4)=1;
                    B(single_current,0x10A9)=3;
                    func_000b1f4c(0,0,2);
                } else {
                    u8 *group_state, *group_current;
                    group_state=g_army_org_workspace;
                    B(group_state,0x14D)=2;
                    group_current=g_army_org_workspace;
                    next_state=3;
                    MENU_U16(group_state,0x136)=12;
                    MENU_U16(group_current,0x130)=12;
                }
                func_000BA2C0(0,next_state);
                func_000b8a94();
                func_000b8d70();
                B(g_army_org_workspace,0x9C)=0;
                base=g_army_org_workspace;
                MENU_U16(base,0x122)++;
                func_000ae30c(10,0,0);
            }
            break;
        }
        case 2:
            army_org_play_sound_effect(8);
            MENU_U16(g_army_org_workspace,0x122)=99;
            break;
        default: func_000c8f04(selection); break;
        }
        base=g_army_org_workspace;
        entry=*(u16 *)&((ArmyOrgWorkspace *)base)->list_entries[selection[0]];
        if(entry!=old_entry) func_000b4b08(g_item_inventory[entry].field00|0x140000);
        break;
    }
    case 2: {
        u8 *details_base, *confirm_base, *cancel_base, *other, *state, *squad;
        buttons=D_800E8100;
        if(buttons&0x1000) {
            details_base=g_army_org_workspace;
            if(B(details_base,0x14D)==1) {
                /* Keep the loaded character narrow: this also preserves the retail compiler frame. */
                s16 selected_character=SH(details_base,0x18A);
                if(selected_character==255) { army_org_play_sound_effect(7); break; }
                D_801939D4=selected_character;
                func_000c4a40(details_base+0x610,0); func_000ae30c(13,1,0); break;
            } else {
                entry=MENU_U16(details_base,0x18C);
                if(entry>=128) { army_org_play_sound_effect(7); break; }
                D_801939D5=entry;
                func_000c4a40(details_base+0x610,2); func_000ae30c(13,1,0); break;
            }

        } else if(buttons&0x8000) {
            confirm_base=g_army_org_workspace;
            if(B(confirm_base,0x14D)==1) {
                s32 confirmed_character=SH(confirm_base,0x18A);
                if(confirmed_character==255) { army_org_play_sound_effect(7); break; }
                buttons=((ArmyOrgWorkspace *)confirm_base)->members[confirmed_character].flags;
                if(buttons&0x10) { func_000b4a70(0x4001F); break; }
                if(buttons&0x80) { func_000b4a70(0x4001E); break; }
                army_org_play_sound_effect(6);
                B(g_army_org_workspace,0x99)=1;
                func_000c6fe8(MENU_U16(g_army_org_workspace,0x18A));
                B(g_army_org_workspace,0x609)=0;
                func_000b8aec();
                { u8 *next = g_army_org_workspace; MENU_U16(next,0x122)++; break; }
            } else {
                entry=MENU_U16(confirm_base,0x18C);
                if(entry&0x80) { army_org_play_sound_effect(7); break; }
                if(((ArmyOrgWorkspace *)confirm_base)->squads[entry].flags&0x10) { func_000b4a70(0x4001F); break; }
                army_org_play_sound_effect(6);
                B(g_army_org_workspace,0x9C)=1;
                { u8 *next = g_army_org_workspace; MENU_U16(next,0x122)+=2; }
            }
        } else if(buttons&0x4000) {
            army_org_play_sound_effect(1);
            func_000bc828(128,2);
            func_000bc7e4(128,2);
            B(g_army_org_workspace,0x10A9)=0;
            cancel_base=g_army_org_workspace;
            MENU_U16(cancel_base,0x10C4)=0;
            B(cancel_base,0x9A)=1;
            func_000b9234(0);
            func_000b6ba8();
            func_000b9234(17);
            B(g_army_org_workspace,0x9C)=1;
            { u8 *next = g_army_org_workspace; MENU_U16(next,0x122)--; }
            func_000ae30c(10,0,0);
        } else func_000b1f00();
        break;

    }
    case 3: {
        s32 result, effect;
        u8 *cancel_next;
        u8 *phase0, *phase1, *phase2, *phase3, *phase4, *phase5, *phase6, *phase7, *other, *state, *squad;
        buttons=D_800E8100;
        if(buttons&0x1000) {
            phase0=g_army_org_workspace;
            D_801939D4=MENU_U16(phase0,0x18A);
            func_000c4a40(phase0+0x610,5);
            { func_000ae30c(13,1,0); break; }
        } else if(buttons&0x8000) {
            B(g_army_org_workspace,0x10A9)=0;
            phase1=g_army_org_workspace;
            MENU_U16(phase1,0x10C4)=0;
            g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)phase1)->list_entries[selection[0]]].field03--;
            func_000bc7e4(128,2);
            phase2=g_army_org_workspace;
            item=g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)phase2)->list_entries[selection[0]]].field00;
            result=func_00041098(0,0,item,B(phase2,0x18B));
            phase3=g_army_org_workspace;
            W(phase3,0x24FC)=result;
            W(phase3,0x2500)=result;
            other=D_8019A41C;
            PTR(phase3,0x1E30)=D_8019A384;
            if(W(phase3,0x24FC)>0) other=D_8019A3DC;
            B(phase3,0x1E3F)=128;
            state=g_army_org_workspace;
            PTR(phase3,0x1E40)=other;
            B(state,0x1E4F)=128;
            phase4=g_army_org_workspace;
            B(phase4,0x1E4C)=g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)phase4)->list_entries[selection[0]]].field00;
            if(item<6) army_org_play_sound_effect(19); else if(item>=8) army_org_play_sound_effect(21); else army_org_play_sound_effect(20);
            phase5=g_army_org_workspace;
            B(phase5,0xA0)|=128;
            phase6=g_army_org_workspace;
            MENU_U16(phase6,0x12E)=10;
            MENU_U16(phase6,0x122)=5;
        } else if(buttons&0x4000) {
            army_org_play_sound_effect(1);
            func_000b8b60();
            B(g_army_org_workspace,0x99)=0;
            phase7=g_army_org_workspace;
            B(phase7,0x10A9)=3;
            cancel_next=g_army_org_workspace;
            W(phase7,0x10AC)=777;
            MENU_U16(phase7,0x10C4)=1;
            MENU_U16(cancel_next,0x122)--;
        }
        break;
    }
    case 4: {
        u8 *initial, *members, *effect, *flags, *duration;
        army_org_play_sound_effect(19);
        initial=g_army_org_workspace;
        entry=*(u16 *)&((ArmyOrgWorkspace *)initial)->list_entries[selection[0]];

        item=g_item_inventory[entry].field00;

        g_item_inventory[entry].field03--;
        func_000bc7e4(128,2);
        func_000bc828(128,2);
        output=0;
        for(value=0;value<9;value++) {
            members=g_army_org_workspace;
            { u8 *group_members=members+MENU_U16(members,0x18C)*(s32)sizeof(ArmyOrgSquad);
            if(((ArmyOrgWorkspace *)((u32)group_members+(u32)value))->squads[0].members[0]!=255) {
                if(item==20 && output==0) {
                    s32 random=rand();
                    u8 *result_base=g_army_org_workspace;
                    s32 result=random%5+1;
                    W(result_base,0x24FC + output*4)=result;
                    W(result_base,0x2500 + output*4)=result;
                } else {
                    s32 result=func_00041098(0,0,item,B(members,0x18B));
                    u8 *result_base=g_army_org_workspace;
                    W(result_base,0x24FC + output*4)=result;
                    W(result_base,0x2500 + output*4)=result;
                }
                /* Form the complete record base before either store. */
                effect=g_army_org_workspace + output*16;
                PTR(effect,0x1E30)=D_8019A384;
                B(effect,0x1E3F)=128;
                output+=2;
            }
        }
        }
        flags=g_army_org_workspace;
        B(flags,0xA0)|=128;
        duration=g_army_org_workspace;
        MENU_U16(duration,0x12E)=10;
        MENU_U16(duration,0x122)++;
        break;
    }
    case 5: {
        u16 item;
        s32 timer;
        s32 effect_offset;
        u8 *other, *state, *squad;

        active=0;
        slot_index=0;
        effect_offset=0x1E30;
        for(;slot_index<10;slot_index++,effect_offset+=16) if(func_00066e10(g_army_org_workspace+effect_offset)) active++;

        timer=MENU_U16(g_army_org_workspace,0x12E);
        if(timer==1) {
            item=g_item_inventory[*(u16 *)&ARMY_ORG_WORKSPACE->list_entries[selection[0]]].field00;
            if(func_00045440(item)==timer) {
                s32 value;
                if(W(g_army_org_workspace,0x24FC)<0) value=W(g_army_org_workspace,0x24FC);
                else { value=0; if(W(g_army_org_workspace,0x24FC)>0) value=W(g_army_org_workspace,0x24FC); }
                func_00041098(1,value,item,B(g_army_org_workspace,0x18B));
            } else if(item==20) {
                s32 value;

                squad=g_army_org_workspace; value=W(squad,0x24FC);
                if(value!=0) {
                    squad+=MENU_U16(squad,0x18C)*(s32)sizeof(ArmyOrgSquad);
                    if(((ArmyOrgWorkspace *)squad)->squads[0].field_1F+value>100) ((ArmyOrgWorkspace *)squad)->squads[0].field_1F=100;
                    else ((ArmyOrgWorkspace *)squad)->squads[0].field_1F+=value;
                    W(g_army_org_workspace,0x24FC)=0;
                }
            } else {
                /* Separate the group-use lifetime so the legacy allocator can reuse the timer register. */
                u16 group_item=item;
                output=0;
                for(slot_index=0;slot_index<9;slot_index++) {

                    u8 *member_state=g_army_org_workspace;
                    u8 *member_group=member_state+MENU_U16(member_state,0x18C)*(s32)sizeof(ArmyOrgSquad);
                    if(((ArmyOrgWorkspace *)((u32)member_group+(u32)slot_index))->squads[0].members[0]!=255) {
                        s32 value;
                        if(W(g_army_org_workspace,0x24FC + output*4)<0) { value=W(g_army_org_workspace,0x24FC + output*4); goto apply_group_value; }
                        value=W(g_army_org_workspace,0x24FC + output*4);
                        { s32 positive=0; if(value>0) positive=value; value=positive; }
apply_group_value:

                        { u8 *apply_state=g_army_org_workspace; apply_state+=MENU_U16(apply_state,0x18C)*(s32)sizeof(ArmyOrgSquad); func_00041098(1,value,group_item,((ArmyOrgWorkspace *)((u32)apply_state+(u32)slot_index))->squads[0].members[0]); }
                        output+=2;
                    }
                }
            }
        }
        if(active) B(g_army_org_workspace,0x1E2D)=1;
        else { B(g_army_org_workspace,0x1E2D)=0; { u8 *next = g_army_org_workspace; MENU_U16(next,0x122)++; break; } }
        break;
    }
    case 6: {
        u8 *base, *other, *state, *squad;
        B(g_army_org_workspace,0x1E2D)=0;
        base=g_army_org_workspace;
        MENU_U16(base,0x12E)=16;
        MENU_U16(base,0x122)++;
        break;
    }
    case 7: {
        u8 *base, *other, *state, *squad;
        base=g_army_org_workspace;
        if(MENU_U16(base,0x12E)==0) MENU_U16(base,0x122)++;
        break;
    }
    case 8: {
        u16 last_entry;
        u8 remaining;
        u8 *phase0, *phase1, *phase2, *phase3, *phase4, *phase5, *phase6, *phase7, *other, *state, *squad;
        army_org_play_sound_effect(1);
        func_000b9234(0);
        B(g_army_org_workspace,0x10A9)=0;
        phase0=g_army_org_workspace;
        MENU_U16(phase0,0x10C4)=0;
        B(phase0,0x9A)=1;
        func_000b6ba8();
        B(g_army_org_workspace,0x99)=0;
        phase1=g_army_org_workspace;
        record=&g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)phase1)->list_entries[selection[0]]];
        if(record->field03==0) {
            record->field00=0;
            { u8 *slots=phase1+0x1E00; value=func_000bc464((u16)(slots[B(phase1,0x9D)]-1)); }
            ARMY_ORG_WORKSPACE->field_1DED=value;
            phase2=g_army_org_workspace;
            remaining=((ArmyOrgWorkspace *)phase2)->field_1DED;

            if(remaining==0) {
                B((u32)phase2 + (u32)B(phase2,0x9D),0x1E00)=0;
                do {
                    phase3=g_army_org_workspace;
                    B(phase3,0x9D)=(B(phase3,0x9D)+1)%B(phase3,0x1DFF);
                    phase4=g_army_org_workspace;
                } while(B((u32)phase4 + (u32)B(phase4,0x9D),0x1E00)==0);
                selection[0]=B((u32)phase4 + (u32)B(phase4,0x9D),0x1DF6);
                selection[1]=B((u32)phase4 + (u32)B(phase4,0x9D),0x1DEE);
                value=func_000bc464((u16)(B((u32)phase4 + (u32)B(phase4,0x9D),0x1E00)-1));
                ARMY_ORG_WORKSPACE->field_1DED=value;
                phase5=g_army_org_workspace;
                selection[3]=((ArmyOrgWorkspace *)phase5)->field_1DED-1;
                B(phase5,0x1DFF)--;
                MENU_U16(g_army_org_workspace,0x122)=99;
            } else {
                u16 first_entry;
                s32 first_index;
                last_entry=remaining-1;
                first_entry=selection[1];
                selection[3]=last_entry;
                first_index=first_entry & 0xFFFF;
                if(first_index+(u16)selection[2]-1>(last_entry & 0xFFFF)) {
                    u16 adjusted;
                    if(first_index==0) adjusted=0; else adjusted=first_entry-1;
                    selection[1]=adjusted;
                }
                if(selection[0]>(u16)selection[3]) selection[0]=(u16)selection[3];
                MENU_U16(g_army_org_workspace,0x122)=1;
            }
        } else MENU_U16(phase1,0x122)=1;
        phase6=g_army_org_workspace;
        if(SH(phase6,0x122)==1) {
            func_000b4b08(g_item_inventory[*(u16 *)&((ArmyOrgWorkspace *)phase6)->list_entries[selection[0]]].field00|0x140000);
            func_000b9234(17);
        }
        phase7=g_army_org_workspace;
        B(phase7,0xA0)&=127;
        func_000ae30c(10,0,0);
        break;
    }
    case 99: {
        u8 *base, *other, *state, *squad;
        if(!func_000b8e70(0x400)) {
            func_000b6ba8();
            func_000ae30c(10,0,0);
        } else {
            resources=PTR(g_army_org_workspace,0x1E28);
            if(resources) {
                func_000016C4(resources[0]);
                func_000016C4(resources[1]);
                func_000016C4(PTR(g_army_org_workspace,0x1E28));
                PTR(g_army_org_workspace,0x1E28)=0;
            }
            B(g_army_org_workspace,0x1E2C)=0;
            func_000b4bb8();
        }
        break;
    }
    }
    return;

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

    switch (*(s16 *)(menu + 0x122)) {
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
    ArmyOrgListCursor *cursor = (ArmyOrgListCursor *)(menu + 0x1BDA);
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
                    MENU_U16((u8 *)cursor, 8) = cursor->position;
                    window = func_000b8e70(0x400);
                    window[0xE6] &= ~4;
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
            MENU_U16(menu, 0x124) = 0;
            menu[0xA0] |= 0x80;
        } else if (D_800E8100 & 0x4000) {
            army_org_play_sound_effect(1);
            window = func_000b8e70(0x400);
            window[0xE6] |= 4;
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
        if ((u16)(MENU_U16(WORK, 0x12C) % 3) == 0) {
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
            MENU_U16(WORK, 0x124) = 1;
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
            window[0xE6] |= 4;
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
    ArmyOrgListCursor *cursor = (ArmyOrgListCursor *)(g_army_org_workspace + 0x1BDA);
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
