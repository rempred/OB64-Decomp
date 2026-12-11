#include "game/army_org_inventory_menu.h"
#include "game/equipment_data.h"

u8 func_00045400(s32 item_id);
s32 equipment_is_weapon(s32 equipment_id);

static inline s32 item_matches_filter(u16 filter, u8 category)
{
    if (filter == 6) {
        return (u8)(category - 3) >= 2;
    }
    return (u8)(category - 3) < 2;
}

u16 func_000bc464(u16 filter)
{
    u8 category;
    s32 available;
    u16 count = 0;
    s32 capacity = EQUIPMENT_INVENTORY_CAPACITY;
    s32 item_mode = filter >= 6;
    u16 *output;
    s32 index;
    s32 include_entry;

    if (item_mode) {
        capacity = 40;
    }
    output = (u16 *)ARMY_ORG_WORKSPACE->list_entries;
    for (index = 0; index < capacity; index++) {
        if (item_mode) {
            u16 id = g_item_inventory[index].field00;
            s32 present, stocked;

            available = g_item_inventory[index].field03;
            present = id != 0;
            stocked = available != 0;
            if (!(present & stocked)) {
                continue;
            }
            category = func_00045400(id);
            include_entry = item_matches_filter(filter, category);
        } else {
            u16 id = g_equipment_inventory[index].equipment_id;
            s32 present, stocked;

            available = g_equipment_inventory[index].total_count;
            present = id != 0;
            stocked = available != 0;
            if (!(present & stocked)) {
                continue;
            }
            include_entry = 0;
            category = equipment_get_category(id);
            switch (filter) {
            case 0:
                include_entry += (u8)(category - 21) < 2;
                break;
            case 1:
                include_entry += equipment_is_weapon(id) != 0;
                break;
            case 2:
                include_entry += category == 23;
                break;
            case 3:
                include_entry += (u8)(category - 14) < 2;
                break;
            case 4:
                if ((((u8)(category - 16) < 2) | (category == 18)) ||
                    (u8)(category - 19) < 2) {
                    include_entry++;
                }
                break;
            case 5:
                include_entry += category == 25;
                break;
            }
        }
        if (include_entry) {
            /* KMC keeps the output cursor and count together in this block. */
            do {
                *output++ = index;
                count++;
            } while (0);
        }
    }
    *output = 0;
    return count;
}
