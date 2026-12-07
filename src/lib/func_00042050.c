#include "game/scenario_source_record.h"
extern u8 g_army_squad_order[];

void func_00042050(u8 selected)
{
    s32 largest = 0;
    s32 index;
    for (index = 0; index < 30; index++) {
        if ((g_squad_records[index].field_01 & 1) && index != selected) {
            s32 value = g_army_squad_order[index];
            if (value < 30) {
                if (largest < value)
                    largest = value;
            }
        }
    }
    g_army_squad_order[selected] = largest + 1;
}
