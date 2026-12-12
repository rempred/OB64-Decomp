#include "game/army_org.h"
#include "game/army_org_selection_list.h"
#include "game/army_org_six_column_projection.h"

void func_000b34c4(float *outX, float *outY, s32 index);
void func_000b362c(float *x, float *y, s32 n);
void func_000b3704(float *x, float *y, s32 i);
void func_000b3a7c(float *x, float *y, s32 i, s32 slot_index);
void func_000b3f38(float *x, float *y, s32 index);
void func_000b4084(float *x, float *y);
void func_000b41fc(float *x, float *y, s32 index);
void func_000b4650(s32 x, s32 y, s32 enabled);

extern const s32 D_801EF160[];
extern const s16 D_801EF188[];
extern const float D_801EF194[][2];

typedef struct {
    u8 reserved_000[0x97];
    u8 layout;
    u8 reserved_098;
    u8 detail_open;
    u8 reserved_09A[0x130 - 0x9A];
    u16 flags;
    u8 reserved_132[2];
    ArmyOrgSelectionCursor lists[2];
    u8 reserved_174[0x184 - 0x174];
    u16 selection;
    u16 first;
    u8 reserved_188[2];
    s16 member;
    u8 reserved_18C[0x198 - 0x18C];
    u16 legion_slot;
    u8 reserved_19A[0x2C0 - 0x19A];
    s32 independent_squads;
    u8 reserved_2C4[0x5DC - 0x2C4];
    s32 legion_count;
    u8 reserved_5E0[0x5EA - 0x5E0];
    u16 focus_index;
    u8 reserved_5EC[4];
    float base_x;
    float base_y;
    float cur_x;
    float cur_y;
    float step_x;
    float step_y;
    u8 lerp_steps;
    u8 reserved_609;
    u8 reset_lerp;
    u8 reserved_60B[0x10A8 - 0x60B];
    s8 indicator_flag;
    u8 reserved_10A9[0x1872 - 0x10A9];
    ArmyOrgMember members[256];
} CameraWorkspace;

#define CAM_WS ((CameraWorkspace *)g_army_org_workspace)

static inline s32 negative_grid_column(s32 index)
{
    s32 quotient = index / 6;
    s32 rem = index - quotient * 6;

    if (rem != 0) {
        return 6 - __builtin_abs(rem);
    }
    return 0;
}

void func_000b24bc(void)
{
    float target_x;
    float target_y;
    float cursor_x;
    float cursor_y;
    u8 moved;
    u8 layout;
    s32 grid_idx;
    const float *offset;
    ArmyOrgSelectionCursor *cursor;
    s32 sel_col;
    s32 first;
    s32 first_col;
    s32 page_span;
    s32 selection;

    moved = 0;
    layout = CAM_WS->layout;
    grid_idx = layout * 2;
    offset = D_801EF194[layout];
    cursor = &CAM_WS->lists[0];

    if (CAM_WS->flags & 0x300) {
        func_000b41fc(&target_x, &target_y, CAM_WS->focus_index);
        target_x = target_x + 24.0f + 8.0f;
        target_y = target_y + 32.0f + 4.0f;
        if (CAM_WS->flags & 0x100) {
            target_y -= 40.0f;
        }
        moved++;
    } else if (CAM_WS->lists[0].active != 0) {
        switch (CAM_WS->lists[0].page) {
        case 0:
        case 1:
        {
            s16 first = (s16)CAM_WS->first;
            if ((s16)(first % 6) != 0) {
                CAM_WS->first = (s16)(first / 6) * 6;
            }
            func_000b4084(&target_x, &target_y);
            target_x = CAM_WS->base_x + target_x - offset[0];
            target_y = CAM_WS->base_y + target_y - offset[1];
            moved++;
            break;
        }
        case 2:
        {
            CameraWorkspace *ws = CAM_WS;
            selection = ws->selection;
            if (ws->detail_open != 0) {
                func_000b34c4(&target_x, &target_y, selection);
                target_x = CAM_WS->base_x + target_x + 24.0f;
                target_y = CAM_WS->base_y + target_y + 80.0f + 4.0f;
                moved++;
            } else {
                sel_col = selection % 6;
                sel_col = sel_col < 0 ? sel_col + 6 : sel_col;
                first = (s16)ws->first;
                first_col = first % 6;
                first_col = first_col < 0 ? first_col + 6 : first_col;
                page_span = D_801EF160[grid_idx] * 6 - 1;

                if (sel_col < first_col) {
                    first -= 1;
                } else if (first_col + D_801EF160[grid_idx + 1] - 1 < sel_col) {
                    first += 1;
                }

                if (first + page_span < selection) {
                    first += 6;
                } else if (selection < first) {
                    first = first >= 6 ? first - 6 : first - 12;
                } else if (((cursor->active & 0xC) == 0) & (selection < 6)) {
                    if (first + 5 < selection) {
                        first += 6;
                    }
                }

                CAM_WS->first = first;
                func_000b3f38(&target_x, &target_y, (s16)first);
                target_x -= offset[0];
                target_y -= offset[1];
                moved++;
            }
            break;
        }
        case 3:
        {
            CameraWorkspace *ws;
            u8 open;

            do {
                ws = CAM_WS;
                open = ws->detail_open;
            } while (0);
            if (open != 0) {
                func_000b3704(&target_x, &target_y, ws->selection);
                target_x = CAM_WS->base_x + target_x + 8.0f + 4.0f;
                target_y = CAM_WS->base_y + target_y + 110.0f + 4.0f;
                moved++;
            } else {
                s32 group_count, col_offset;
                u16 sel;

                group_count = (ws->independent_squads - 1) / 3;
                sel = ws->selection;
                selection = (group_count - (u16)(sel / 3u)) * 3;
                col_offset = (u16)(sel % 3u) * 2 - 12;
                selection = col_offset - (selection / 3) * 12;
                sel_col = selection % 6;
                sel_col = sel_col < 0 ? sel_col + 6 : sel_col;
                first = (s16)ws->first;
                first = ((u32)(first + 6) < 6u) ? (first - 6) : first;
                if (first >= 0) {
                    first %= 6;
                    first -= 12;
                } else if (selection / 3 != group_count && ((__builtin_abs(first + 1) / 6) & 1) == 0) {
                    first -= 6;
                } else if (first >= -6 && first < 0) {
                    first -= 6;
                }
                first -= first & 1;
                first_col = first % 6;
                first_col = first_col < 0 ? first_col + 6 : first_col;
                page_span = D_801EF160[grid_idx] * 6 - 1;

                if (sel_col < first_col) {
                    first -= 2;
                } else if (first_col + D_801EF160[grid_idx + 1] - 1 < sel_col) {
                    first += 2;
                }

                if (first + page_span < selection) {
                    first += 12;
                } else if (selection / 6 < first / 6) {
                    first -= 12;
                }

                CAM_WS->first = first;
                func_000b3f38(&target_x, &target_y, (s16)first);
                target_x -= offset[0];
                target_y -= offset[1];
                moved++;
            }
            break;
        }
        case 4:
        {
            CameraWorkspace *ws = CAM_WS;
            if (ws->detail_open != 0) {
                func_000b3a7c(&target_x, &target_y, cursor->cursor, ws->legion_slot);
                target_x = CAM_WS->base_x + target_x + 8.0f + 4.0f;
                target_y = CAM_WS->base_y + target_y + 110.0f + 4.0f;
                moved++;
            } else {
                s32 rows = (ws->independent_squads + 2) / 3;
                s32 neg_rows;
                s32 step;
                float *px, *py;
                s32 row;

                first = (s16)ws->first;
                neg_rows = -(rows * 12);
                step = (ws->legion_count - ws->selection) * 24 - 2;
                selection = neg_rows - step;

                /* Keep the output pair together and sign-extend the row in two steps for KMC. */
                if (cursor->mode == 0) {
                    do {
                        px = &target_x;
                        py = &target_y;
                    } while (0);
                    row = (u32)selection << 16;
                    row >>= 16;
                    ws->first = selection;
                } else {
                    selection = selection + D_801EF188[ws->legion_slot];
                    sel_col = negative_grid_column(selection);
                    first_col = first < 0 ? negative_grid_column(first) : first % 6;
                    page_span = D_801EF160[grid_idx] * 6 - 1;

                    if (sel_col < first_col) {
                        first -= first & 1;
                        first -= 2;
                    } else if (first_col + 3 < sel_col) {
                        first -= first & 1;
                        first += 2;
                    }

                    if (first + page_span < selection) {
                        if (first >= 6) {
                            first %= 6;
                        }
                        first += 12;
                    } else if (selection / 6 < first / 6) {
                        if (first >= 6) {
                            first %= 6;
                        }
                        first -= 12;
                    }

                    do {
                        px = &target_x;
                        py = &target_y;
                    } while (0);
                    CAM_WS->first = first;
                    row = (u32)first << 16;
                    row >>= 16;
                }
                func_000b3f38(px, py, row);
                target_x -= offset[0];
                target_y -= offset[1];
                /* This boundary keeps the two projection paths separate in the late jump pass. */
                do {
                    moved++;
                } while (0);
            }
            break;
        }
        }
    }

    {
        CameraWorkspace *ws = CAM_WS;
        u8 reset = ws->reset_lerp;
        u8 steps;
        if (reset != 0) {
            moved++;
        }
        steps = ws->lerp_steps;
        if (steps == 0) {
            if (moved != 0) {
                if (reset != 0) {
                    ws->lerp_steps = 0;
                } else {
                    float denom;
                    ws->lerp_steps = 4;
                    ws = CAM_WS;
                    denom = (float)ws->lerp_steps;
                    ws->step_x = (target_x - ws->cur_x) / denom;
                    ws->step_y = (target_y - ws->cur_y) / denom;
                    ws->lerp_steps--;
                }
            }
        } else if (reset != 0) {
            ws->lerp_steps = 0;
        } else {
            float denom;
            moved++;
            denom = (float)steps;
            ws->step_x = (target_x - ws->cur_x) / denom;
            ws->step_y = (target_y - ws->cur_y) / denom;
            ws->lerp_steps--;
        }
    }

    CAM_WS->reset_lerp = 0;
    if (moved != 0) {
        if (CAM_WS->lerp_steps == 0) {
            CAM_WS->cur_x = target_x;
            CAM_WS->cur_y = target_y;
        } else {
            CAM_WS->cur_x += CAM_WS->step_x;
            CAM_WS->cur_y += CAM_WS->step_y;
        }
    }

    cursor_x = target_x;
    cursor_y = target_y;
    if (CAM_WS->flags & 0x300) {
        func_000b41fc(&cursor_x, &cursor_y, CAM_WS->focus_index);
        cursor_x += 32.0f;
        cursor_y += 32.0f;
    } else {
        switch (cursor->page) {
        case 0:
            CAM_WS->indicator_flag = 0;
            func_000b4084(&cursor_x, &cursor_y);
            cursor_x += 32.0f;
            cursor_y += -40.0f;
            break;
        case 1:
            CAM_WS->indicator_flag = 0;
            func_000b4084(&cursor_x, &cursor_y);
            cursor_x += -4.0f;
            cursor_y += -30.0f;
            break;
        case 2:
            CAM_WS->indicator_flag = (CAM_WS->members[CAM_WS->member].flags >> 7);
            func_000b34c4(&cursor_x, &cursor_y, CAM_WS->selection);
            cursor_x += 32.0f;
            cursor_y += 32.0f;
            break;
        case 3:
            if (cursor->mode == 1) {
                if (CAM_WS->member == 0xFF || (CAM_WS->members[CAM_WS->member].flags & 0x80)) {
                    CAM_WS->indicator_flag = 1;
                } else {
                    CAM_WS->indicator_flag = 0;
                }
                func_000b3704(&cursor_x, &cursor_y, CAM_WS->selection);
                cursor_x += 20.0f;
                cursor_y += 64.0f;
            } else {
                func_000b362c(&cursor_x, &cursor_y, CAM_WS->selection);
            }
            break;
        case 4:
            if (CAM_WS->detail_open != 0) {
                if (CAM_WS->member == 0xFF || (CAM_WS->members[CAM_WS->member].flags & 0x80)) {
                    CAM_WS->indicator_flag = 1;
                } else {
                    CAM_WS->indicator_flag = 0;
                }
                func_000b3a7c(&cursor_x, &cursor_y, cursor->cursor, CAM_WS->legion_slot);
                cursor_x += 20.0f;
                cursor_y += 64.0f;
            } else if (cursor->mode == 1) {
                if (CAM_WS->member == 0xFF || (CAM_WS->members[CAM_WS->member].flags & 0x80)) {
                    CAM_WS->indicator_flag = 1;
                } else {
                    CAM_WS->indicator_flag = 0;
                }
                func_000b3a7c(&cursor_x, &cursor_y, cursor->cursor, CAM_WS->legion_slot);
                cursor_x += 20.0f;
                cursor_y += 64.0f;
            }
            break;
        }
    }

    cursor_x = CAM_WS->cur_x + 160.0f - cursor_x;
    cursor_y = CAM_WS->cur_y + 120.0f - cursor_y;
    func_000b4650((s32)cursor_x, (s32)cursor_y, 0);
}
