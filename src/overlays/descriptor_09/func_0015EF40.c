#include "game/scenario_item_views.h"

typedef struct ShopCategoryRow {
    s16 first_index;
    u16 field_02;
    u16 field_04;
    s16 last_index;
    u16 field_08;
} ShopCategoryRow;

extern u16 *D_800C4C4C;
void func_0015DF10(u32 sound);

void func_0015EF40(ShopCategoryRow *row_arg) {
    ScenarioCursor *row = (ScenarioCursor *)row_arg;
    s16 selected = row->field00;
    s16 first = row->field02;
    u16 keys = *D_800C4C4C;

    if (keys & 0x800) {
        if (selected == first) {
            if (selected != 0) {
                row->field02 = first - 1;
            }
        }
        row->field00 = (row->field00 > 0) ? (row->field00 - 1) : 0;
        if (selected != row->field00) {
            func_0015DF10(2);
        }
    } else if (keys & 0x400) {
        if (selected == (row->field04 - 1) + first) {
            if (first < row->field06 - (row->field04 - 1)) {
                row->field02 = first + 1;
            }
        }
        row->field00 = (row->field00 < row->field06) ? (row->field00 + 1) : row->field06;
        if (selected != row->field00) {
            func_0015DF10(2);
        }
    } else if (keys & 0x2) {
        row->field02 = (first - row->field04 >= 0) ? (first - row->field04) : 0;
        row->field00 = (row->field00 - (row->field04 - 1) > 0)
            ? ((row->field04 - 1) + row->field02)
            : row->field00;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x1) {
        row->field02 = (first + row->field04 < row->field06 - (row->field04 - 1))
            ? (first + row->field04)
            : ((row->field06 - (row->field04 - 1) < 0) ? 0 : row->field06 - (row->field04 - 1));
        row->field00 = (row->field00 + (row->field04 - 1) < row->field06)
            ? row->field02
            : row->field00;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x8) {
        if (selected == (row->field04 - 1) + first) {
            if (row->field02 != 0) {
                row->field00 = selected - 1;
            }
        }
        row->field02 = (row->field02 > 0) ? (row->field02 - 1) : 0;
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    } else if (keys & 0x4) {
        if (selected == first) {
            if (selected < row->field06 - (row->field04 - 1)) {
                row->field00 = selected + 1;
            }
        }
        row->field02 = (row->field02 < row->field06 - (row->field04 - 1))
            ? (row->field02 + 1)
            : ((row->field06 - (row->field04 - 1) < 0) ? 0 : row->field06 - (row->field04 - 1));
        if (selected != row->field00 || first != row->field02) {
            func_0015DF10(2);
        }
    }
}
