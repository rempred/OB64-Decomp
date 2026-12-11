#include "game/army_org.h"
#include "game/army_org_selection_list.h"

typedef struct {
    u8 reserved_000[0x97];
    u8 layout;
    u8 reserved_098[0x134 - 0x98];
    u16 page;
    u8 reserved_136[0x14D - 0x136];
    u8 mode;
    u8 reserved_14E[0x184 - 0x14E];
    u16 selection;
    u16 first;
    u8 reserved_188[0x60A - 0x188];
    u8 reset;
} ListState;

extern s32 D_801EF160[][2];
extern int __builtin_abs(int);
#define LIST ((ListState *)g_army_org_workspace)

static inline s32 negative_grid_column(s32 index)
{
    s32 remainder = index - (index / 6) * 6;
    if (remainder) {
        return 6 - __builtin_abs(remainder);
    }
    return 0;
}

void func_000b3b00(void)
{
    s32 first;
    s32 first_column;
    s32 last_offset;
    s32 selected;
    s32 column;
    u16 source;
    ListState *state;
    ArmyOrgSelectionCursor *list;
    s32 rows;

    state = LIST;
    rows = D_801EF160[state->layout][0];
    last_offset = rows * 6 - 1;
    source = state->first;
    first = (s16)source;
    list = &((ArmyOrgListWorkspace *)state)->selection.lists[0];
    if (first < 0) {
        s32 rem = first - (first / 6) * 6;
        if (rem) {
            first_column = 6 - __builtin_abs(rem);
        } else {
            first_column = 0;
        }
    } else {
        first_column = first % 6;
    }

    switch (list->page) {
    case 0:
    case 1:
    case 2:
        source = LIST->selection;
        selected = (u16)source;
        if (selected < 0) {
            s32 q = selected / 6;
            s32 rem = selected - q * 6;
            if ((int)rem != 0) {
                column = 6 - __builtin_abs(rem);
            } else {
                column = 0;
            }
        } else {
            column = (int)((long)selected % 6);
        }
        if (((LIST->reset != 0) | (selected < 0)) || column < first_column ||
            first_column + 3 < column || ((first + last_offset < selected) | (selected < first))) {
            first = selected;
        }
        break;
    case 3:
        source = LIST->selection;
        selected = ((ARMY_ORG_WORKSPACE->independent_squads - 1) / 3 - (u16)(source / 3u)) * 3;
        column = (u16)(source % 3u) * 2 - 12;
        selected = column - (selected / 3) * 12;
        column = negative_grid_column((s32)selected);
        if (((LIST->reset != 0) | (column < first_column)) || first_column + 3 < column ||
            (s16)LIST->first + last_offset < selected || selected / 6 < (s16)LIST->first / 6) {
            first = selected;
        }
        break;
    case 4: {
        s32 q = (ARMY_ORG_WORKSPACE->independent_squads + 2) / 3;
        u32 span = q * 12;
        u32 base = 0u - span;
        s32 cursor = (s32)LIST->selection + 1;
        u32 step = cursor * 24;
        step -= 2;
        selected = (s32)base - (s32)step;
        column = negative_grid_column((s32)selected);
        if (list->mode == 0) {
            first = selected;
        } else if (((LIST->reset != 0) | (column < first_column)) ||
                   first_column + 3 < column || first + last_offset < selected ||
                   selected / 6 < first / 6) {
            first = selected;
        }
        break;
    }
    }

    LIST->first = first;
}
