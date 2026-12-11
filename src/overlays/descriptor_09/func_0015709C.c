#include "game/scenario_item_views.h"
#include "game/ovl09_legion_list.h"
#include "game/map_unit.h"

#define FIELD(base, type, offset) (*(type)((u8 *)(base) + (offset)))
extern u16 D_800E79B0;
extern u16 D_800E7A30;
extern u8 D_800E7A32[];
extern u8 D_800E7A33;
extern s32 D_800E7A44;
extern s32 D_800E7A48;
extern u16 D_800E7A50;
extern s32 D_800E7A54;
extern u8 D_800E7AB8;
extern u8 D_800E91D0[];
extern u8 D_800E97C3;
extern u16 D_800E97D4;
extern u16 D_800E97D6;
extern u16 D_800E97DC;
extern u16 D_800E97DE;
extern u16 D_800E97E0;
extern u16 D_800E97E6;
extern u16 D_800E97E8;
extern u16 D_800E97EA;
extern u16 D_800E97F0;
extern u16 D_800E97F2;
extern u16 D_800E97F6;
extern u8 D_801951B0[];

extern s32 D_801F1070;
extern s32 D_801F367C;
extern u8 D_80206C70[];
extern u8 *D_80213778;
extern u8 D_80213781;
extern u8 D_80214E74;
void func_00157EE8(void);

static inline u8 build_legions(s32 limit, LegionRecord *groups, u8 *entries, s32 count) {
    count = FIELD(D_80213778, s16 *, 0x60A) = count;
    return func_00158E04(groups, limit, (LegionListEntry *)entries, (LegionListItem *)(D_80213778 + 0x60),
                         count);
}

static inline u8 build_other_groups(s32 group_count, s32 legion_count, s32 unit_count, u8 *entries, u8 *state,
                                    u8 *groups) {

    FIELD(state, s16 *, 0x61E) = legion_count;
    return func_001591FC((Group151 *)groups, group_count, (GroupOut151 *)entries, (Ref151 *)(state + 0x60),
                         unit_count);
}

typedef struct {
    u8 data[0x5F7];
    u8 units, all;
    u8 pad[0xB];
    struct {
        s16 selected, first, shown, last;
        u16 flags;
    } pages[4];
} LegionMenu;

static inline void initialize_limits(u8 second_page_count, u16 *second_page_last, s16 *third_page_last,
                                     u32 first_page_count, u8 *state) {
    s16 stored_second_count;
    u32 total_count;
    s32 current_first_count;
    s32 first_last;
    s16 second_last;
    u32 third_last;
    first_last = first_page_count - 1;
    total_count = state[0x5f8];
    *second_page_last = second_page_count;
    FIELD(state, s16 *, 0x60a) = first_last;
    current_first_count = state[0x5f7];
    third_last = total_count - current_first_count - 1;
    *third_page_last = third_last;
    stored_second_count = *second_page_last;
    second_last = stored_second_count - 1;
    *second_page_last = second_last;
}
static inline void init_page(const u8 *bounds) {
    u8 saved_page;
    u8 *menu_state;
    u8 bound;
    u8 clamped_page;
    u32 page_index;
    saved_page = D_80213781;
    menu_state = D_800E91D0;
    page_index = (u32)(u8)saved_page;
    bound = bounds[0x5c];
    if (page_index < bound)
        clamped_page = bound;
    else if ((bound = bounds[0x5d]) < page_index)
        clamped_page = bound;
    else
        clamped_page = saved_page;
    menu_state[0x5e] = clamped_page;
}
static inline void set_restored_count(u8 count, u8 *after, u8 *before) {
    FIELD(before, s16 *, 0x628) = (s16)((u8)count - 1);
    after[0x5D] = 3;
}
static inline void reset_list_panels(u8 *current, u8 *next) {
    FIELD(current, void **, 0x5fc) = 0;
    FIELD(current, void **, 0x600) = 0;
    D_80214E74 = 0;
    next[0x638] = 0;
}
typedef struct {
    u8 from_start[0x622];
    ScenarioCursor cursor;
} SavedMenuState;
static inline u16 last_available_page(void) {
    s32 value;
    value = (s32)((LegionMenu *)D_80213778)->pages[2].last + 1;
    if (!(value))
        value = 1;
    else
        value = 2;
    return value;
}
static inline void restore_window(s16 last, u8 checked_index, u8 saved_index) {
    s16 first_visible;
    u8 *state;
    s32 threshold;
    state = D_800E91D0;
    threshold = (s32)last - 5;
    if (checked_index >= threshold)
        first_visible = last - 5;
    else
        first_visible = saved_index - 5;
    FIELD(state, s16 *, 0x624) = first_visible;
}
void func_0015709C(s32 slot) {

    s32 entry_count;

    s32 legion_count;
    u8 other_count;

    u8 *entries;
    u8 restored_count;

    *D_800E7A32 |= 8;
    D_800E7A33 |= 1;
    *D_800E7A32 |= 1;
    D_800E7A30 |= 0x200;
    D_800E7A44 = (s32)func_001574B0;
    D_800E7A48 = (s32)D_80206C70;
    D_800E7A50 = 0x644;
    D_800E7A54 = 0;
    FIELD(D_800E91D0, s16 *, 0) = (s16)slot;
    FIELD(D_80213778, u8 *, 0x5F7) = 0U;
    FIELD(D_80213778, u8 *, 0x5F8) = 0U;
    FIELD(D_80213778, s8 *, 0x5F9) = 0;
    entries = D_800E91D0 + 0x60;
    entry_count = func_001587DC(g_map_unit_ptrs, D_801F367C, (SortRec *)entries);
    legion_count = build_legions(10, g_legion_records, D_800E91D0 + 0x2b8, entry_count);
    other_count = build_other_groups(D_801F1070, legion_count, FIELD(D_80213778, s16 *, 0x60A),
                                     D_800E91D0 + 0x358, D_80213778, D_801951B0);
    initialize_limits(other_count, (u16 *)(D_80213778 + 0x614), (s16 *)(D_80213778 + 0x61e),
                      D_80213778[0x5f7], D_80213778);
    if (D_80213781 == 3) {
        restored_count = func_00159474((SortRec *)entries, FIELD(D_80213778, s16 *, 0x60A) + 1,
                                       (CompactSelectionEntry *)(D_800E91D0 + 0x3D8), g_map_unit_ptrs);
        {
            u8 *before = D_80213778;
            FIELD(before, u8 *, 0x5C) = 3;
            set_restored_count(restored_count, D_80213778, before);
        }
    } else {
        FIELD(D_80213778, s16 *, 0x628) = 0;
        if ((FIELD(D_80213778, s16 *, 0x60A) + 1) != 0) {
            FIELD(D_80213778, u8 *, 0x5C) = 0U;
        } else {
            FIELD(D_80213778, u8 *, 0x5C) = 1U;
        }
        {
            u8 *menu = D_80213778;
            FIELD(menu, u8 *, 0x5d) = last_available_page();
        }
    }
    init_page(D_80213778);
    D_800E97D4 = 0;
    D_800E97DE = 0;
    D_800E97E8 = 0;
    D_800E97D6 = 0;
    D_800E97E0 = 0;
    D_800E97EA = 0;
    FIELD(D_80213778, s16 *, 0x608) = 6;
    FIELD(D_80213778, s16 *, 0x612) = 6;
    FIELD(D_80213778, s16 *, 0x61C) = 6;
    D_800E97DC = 0xFF;
    D_800E97E6 = 0xFF;
    D_800E97F0 = 0xFF;
    D_800E97C3 = 0;
    FIELD(D_80213778, u8 *, 0x5F4) = 0x90;
    FIELD(D_80213778, s8 *, 0x5F5) = 0;
    FIELD(D_80213778, s8 *, 0x5F6) = 1;
    {
        u8 *current = D_80213778;
        current[0x636] = 0;
        reset_list_panels(current, D_80213778);
    }
    {
        SavedMenuState *out;
        u8 *menu;
        s32 raw = D_800E7AB8;
        u8 index = (u8)raw;
        s16 confirmed;
        out = ((SavedMenuState *)D_800E91D0);
        if (index == 255 || FIELD((menu = D_80213778), s16 *, 0x628) < index) {
            D_800E97F2 = 0;
        } else {
            confirmed = index;
            out->cursor.field00 = confirmed;
            if ((u32)index >= 6) {
                restore_window(FIELD(menu, s16 *, 0x628), index, (u8)raw);
                goto restored_selection;
            }
        }
        FIELD(D_800E91D0, s16 *, 0x624) = 0;
    restored_selection:;
    }
    D_800E97F6 = 6;
    ((SavedMenuState *)(void *)D_800E91D0)->cursor.field08 = 0xFF;
    func_00157EE8();
    func_00157F2C(FIELD(D_80213778, u8 *, 0x5D8), D_80213778 + 0x62C, 1);
    FIELD(D_80213778, s8 *, 0x640) = 0;
    if (D_800E79B0 & 0x2020) {
        FIELD(D_80213778, s8 *, 0x637) = 1;
        return;
    }
    FIELD(D_80213778, s8 *, 0x637) = 0;
}
