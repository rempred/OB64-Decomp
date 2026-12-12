#include "game/army_org_legion_projection.h"
#include "game/army_org.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_six_column_projection.h"
#include "common/types.h"

typedef float f32;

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

typedef struct {
    s32 n;
    s32 unk4;
    s32 x;
    s32 y;
} Bob87;

typedef struct {
    u8 unk0000[0x12C];
    u16 h12C;
    u8 unk012E[0xF76];
    Bob87 bob[8];
} Menu87;

typedef struct {
    s16 x, y;
} CellOrigin;

extern CellOrigin D_801EE38C[];
extern const s32 D_801EF160[];
extern s16 D_801EF1BC[];
extern s16 D_801EF1BE[];

void func_000b3830(float *x, float *y, s32 legion_index, s32 slot_index)
{
    LegionSlotOrder order = D_801EFAFC;
    s32 count = ARMY_ORG_WORKSPACE->independent_squads;
    s32 start = count ? ((count + 2) / 3) * 3 + 3 : 3;
    s32 legion = ARMY_ORG_WORKSPACE->legion_count - legion_index - 1;
    s32 slot;
    s32 position;

    if (legion < 0) {
        legion = 0;
    }
    slot = order.position[slot_index];
    if (slot == 0) {
        position = start + legion * 6 + 2;
        {
            float column = position / 3;
            float row = position % 3;
            float column_x, row_x, row_y, column_y;
            column_x = column * 72.0f;
            row_x = row * 30.0f;
            row_y = row * 50.0f;
            column_y = column * 20.0f;
            *x = column_x + 36.0f + row_x + 0.5f;
            *y = row_y - column_y - 10.0f + 0.5f - 72.0f;
        }
    } else {
        s32 base_position;
        s32 adjusted;
        base_position = start + legion * 6;
        if (slot < 3) {
            base_position--;
        }
        adjusted = (slot & 1) ? base_position + 1 : base_position - 1;
        position = adjusted + slot;
        {
            float column = position / 3;
            float row = position % 3;
            float column_x, row_x, row_y, column_y;
            column_x = column * 72.0f;
            row_x = row * 30.0f;
            row_y = row * 50.0f;
            column_y = column * 20.0f;
            *x = column_x + row_x + 0.5f;
            *y = row_y - column_y + 0.5f - 72.0f;
        }
    }
}

void func_000b3a7c(f32 *x, f32 *y, s32 i, s32 slot_index) {
    CellOrigin *origin;
    func_000b3830(x, y, i, slot_index);
    origin = &D_801EE38C[*(u16 *)(g_army_org_workspace + 0x19A)];
    *x -= origin->x;
    *y -= origin->y;
}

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
    rows = D_801EF160[state->layout * 2];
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

void func_000b3f38(float *x, float *y, s32 index)
{
    army_org_project_six_column_slot(x, y, index);
}

void func_000b4084(float *x, float *y)
{
    s32 index = *(s16 *)(g_army_org_workspace + 0x186);
    army_org_project_six_column_slot(x, y, index);
    *x += 15.0f;
    *y += 25.0f;
}

void func_000b41fc(float *x, float *y, s32 index)
{
    s32 slot = index;
    float column = index / 4;
    float scale = 10.0f;
    float row = 3 - (slot % 4);

    *x = scale - column * 36.0f + row * 15.0f + 0.5f;
    /* Repeating the signed division keeps slot live across the X store in KMC. */
    *y = row * 25.0f + -5.0f + (slot / 4) * scale + 0.5f;
}

void func_000b42a0(f32 *x, f32 *y, s32 n) {
    CellOrigin *origin = &D_801EE38C[*(u16 *)(g_army_org_workspace + 0x19A)];
    s32 ci = (ARMY_ORG_WORKSPACE->independent_squads - 1) / 3 - n / 3;
    s32 ri = 2 - n % 3;
    f32 c = ci;
    f32 r = ri;
    *x = c * 72.0f + r * 30.0f - origin->x + 0.5f;
    *y = r * 50.0f - c * 20.0f - origin->y + 0.5f;
}

void func_000b43a4(f32 *x, f32 *y, s32 i, s32 slot_index) {
    CellOrigin *origin;
    func_000b4428(x, y, i, slot_index);
    origin = &D_801EE38C[*(u16 *)(g_army_org_workspace + 0x19A)];
    *x -= origin->x;
    *y -= origin->y;
}

void func_000b4428(float *x, float *y, s32 legion_index, s32 slot_index)
{
    LegionSlotOrder order = D_801EFAFC;
    s32 count = ARMY_ORG_WORKSPACE->independent_squads;
    s32 start = count ? ((count + 2) / 3) * 3 : 0;
    s32 legion = ARMY_ORG_WORKSPACE->legion_count - legion_index - 1;
    s32 slot;
    s32 position;

    if (legion < 0) {
        legion = 0;
    }
    slot = order.position[slot_index];
    if (slot == 0) {
        position = start + legion * 6 + 2;
        {
            float column = position / 3;
            float row = position % 3;
            float column_x, row_x, row_y, column_y;
            column_x = column * 72.0f;
            row_x = row * 30.0f;
            row_y = row * 50.0f;
            column_y = column * 20.0f;
            *x = column_x + 36.0f + row_x + 0.5f;
            *y = row_y - column_y - 10.0f + 0.5f;
        }
    } else {
        s32 base_position;
        s32 adjusted;
        base_position = start + legion * 6;
        if (slot < 3) {
            base_position--;
        }
        adjusted = (slot & 1) ? base_position + 1 : base_position - 1;
        position = adjusted + slot;
        {
            float column = position / 3;
            float row = position % 3;
            float column_x, row_x, row_y, column_y;
            column_x = column * 72.0f;
            row_x = row * 30.0f;
            row_y = row * 50.0f;
            column_y = column * 20.0f;
            *x = column_x + row_x + 0.5f;
            *y = row_y - column_y + 0.5f;
        }
    }
}

void func_000b4650(s32 x, s32 y, s32 i) {
    Bob87 *b = &((Menu87 *)g_army_org_workspace)->bob[i];
    s32 k = b->n++;
    s32 v = D_801EF1BC[k];
    if (v == 99) {
        b->n = 2;
        v = D_801EF1BC[1];
    }
    b->x = x;
    b->y = y + v;
}

void func_000b46ac(s32 x, s32 y) {
    Menu87 *m = (Menu87 *)g_army_org_workspace;
    s32 v = D_801EF1BE[m->h12C % 10];
    m->bob[0].x = x;
    m->bob[0].y = y + v;
}

void func_000b4700(s16 *x, s16 *y, s16 *w, s16 *h) {
    s32 mode = *(u16 *)(g_army_org_workspace + 0x182);
    u8 sub;
    if (mode == 3) {
        sub = *(g_army_org_workspace + 0x14D);
        if (sub == 1) {
            mode = 2;
        }
    } else if (mode == 4) {
        sub = *(g_army_org_workspace + 0x14D);
        if (sub == 2) {
            mode = 3;
        } else if (sub == 1) {
            mode = 2;
        }
    }
    switch (mode) {
        case 0:
        case 1:
        case 2:
            *x = 0x18;
            *y = 0x14;
            *w = 0x128;
            *h = 0x38;
            break;
        case 3:
            *x = 0x18;
            *y = 0x14;
            *w = 0x128;
            *h = 0x38;
            break;
        case 4:
            *x = 0x9A;
            *y = 0x14;
            *w = 0x128;
            *h = 0x42;
            break;
    }
}

void func_000b47d8(signed short *arg0, signed short *arg1, signed short *arg2, signed short *arg3) {
    *arg0 = 0x18;
    *arg1 = 0x14;
    *arg2 = 0x128;
    *arg3 = 0x9A;
}

#define DISTANCE(value, center) (((value) - (center) > 0) ? (value) - (center) : (center) - (value))

void func_000b47fc(s16 x0, s16 y0, s16 x1, s16 y1,
                   s16 *left, s16 *top, s16 *right, s16 *bottom)
{
    if (DISTANCE(x0, 160) >= DISTANCE(x1, 160)) {
        *left = x0;
        *right = x0 + 8;
    } else {
        *left = x1 - 8;
        *right = x1;
    }
    if (DISTANCE(y0, 120) > DISTANCE(y1, 120)) {
        *top = y0;
        *bottom = y0 + 8;
    } else {
        *top = y1 - 8;
        *bottom = y1;
    }
}
