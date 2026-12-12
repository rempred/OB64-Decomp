#include "game/character_equipment_preview.h"

static inline s32 count_roster_equipment(u16 equipment, u16 count, s32 member_index, u32 address)
{
    CharacterRecord56 *record;
    u32 held;
    s32 slot;
    u32 players;

    /* Reuse the incoming address for the selector table after saving the roster base. */
    players = address;
    address = (u32)g_army_org_default_equipment_getters - sizeof(EquipmentSelector);
    record = (CharacterRecord56 *)players + member_index;
    while (member_index < PLAYER_CHARACTER_TABLE_COUNT) {
        if (record->record.secondary_class_id) {
            for (slot = 1; slot <= 4; slot++) {
                u8 slot_number = slot;
                const CharacterRecord *character =
                    (const CharacterRecord *)((u8)member_index * sizeof(CharacterRecord56) + players);
                s32 primary = character->primary_class_id,
                    secondary = character->secondary_class_id;
                u32 equipment_id, lookup;
                switch (slot_number) {
                case 1:
                    equipment_id = character->equipment_slot_0;
                    break;
                case 2:
                    equipment_id = character->equipment_slot_1;
                    break;
                case 3:
                    equipment_id = character->equipment_slot_2;
                    break;
                default:
                    equipment_id = character->equipment_slot_3;
                    break;
                }
                if ((u16)equipment_id == 0) {
                    lookup = slot_number;
                    if ((lookup != 0) & (lookup < 5)) {
                        equipment_id = (*(EquipmentSelector *)(address +
                                                               lookup * sizeof(EquipmentSelector)))(
                            (u8)primary, (u8)secondary);
                    }
                }
                held = (u16)equipment_id;
                if (held == equipment) {
                    count++;
                }
            }
        }
        member_index++;
        record++;
    }
    return count;
}

s32 func_000be6ac(u16 equipment)
{
    return count_roster_equipment(equipment, 0, 1, (u32)g_player_character_records);
}
