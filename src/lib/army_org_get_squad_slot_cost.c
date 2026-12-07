#include "game/character_record.h"

extern u8 *g_army_org_workspace;
u8 class_get_unit_size(int primary, int secondary);

u8 army_org_get_squad_slot_cost(u16 squad)
{
    int slot = 0;
    u8 count = 0;
    u8 *row = g_army_org_workspace + (0x117C + squad * 54);
    for (; slot < 9; slot++) {
        u8 member = (row + slot)[4];
        if ((member >= 100) & (member != 0xFF)) {
            member = 0;
        }
        if (member != 0xFF) {
            CharacterRecord *record = &g_player_character_records[member].record;
            if (class_get_unit_size(record->primary_class_id, record->secondary_class_id) == 2) {
                count += 2;
            } else {
                count++;
            }
        }
    }
    return count;
}

