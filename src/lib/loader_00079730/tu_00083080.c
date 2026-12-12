#include "game/character_equipment_preview.h"
#include "game/character_record.h"

extern CharacterClassRecord D_80187BCC[];

static inline void remove_equipped(u16 item)
{
    g_equipment_inventory[(u16)inventory_find_equipment_index(item)].equipped_count--;
}

static inline void change_default(u16 old_item, u16 new_item)
{
    InventoryEntry *entry;
    u16 index;
    s32 slot;
    if (old_item == new_item) {
        return;
    }
    remove_equipped(old_item);
    index = inventory_find_equipment_index(new_item);
    if (index == 0x1FF) {
        for (slot = 0; slot < 0x116; ++slot) {
            entry = &g_equipment_inventory[slot];
            if (!entry->equipment_id) {
                index = slot;
                entry->equipment_id = new_item;
                entry->total_count = 0;
                entry->equipped_count = 0;
                break;
            }
        }
    }
    entry = &g_equipment_inventory[index];
    if (entry->total_count < 99) {
        ++entry->total_count;
    }
    ++entry->equipped_count;
}

static inline void replace_default_equipment(CharacterRecord *character)
{
    CharacterClassRecord *old_class = &D_80187BCC[character->primary_class_id];
    CharacterClassRecord *new_class = &D_80187BCC[1] + character->primary_class_id;
    if (character->equipment_slot_0) {
        remove_equipped(character->equipment_slot_0);
    }
    if (character->equipment_slot_1) {
        remove_equipped(character->equipment_slot_1);
    }
    if (character->equipment_slot_2) {
        remove_equipped(character->equipment_slot_2);
    }
    if (character->equipment_slot_3) {
        remove_equipped(character->equipment_slot_3);
    }
    character->equipment_slot_0 = 0;
    character->equipment_slot_1 = 0;
    character->equipment_slot_2 = 0;
    character->equipment_slot_3 = 0;
    change_default(old_class->default_equipment_slot_0, new_class->default_equipment_slot_0);
    change_default(old_class->default_equipment_slot_1, new_class->default_equipment_slot_1);
    change_default(old_class->default_equipment_slot_2, new_class->default_equipment_slot_2);
    change_default(old_class->default_equipment_slot_3, new_class->default_equipment_slot_3);
}

static void func_00083080(CharacterRecord56 *entry)
{
    replace_default_equipment(&entry->record);
}

void func_000834f8(u16 mode)
{
    s32 index;
    CharacterRecord56 *entries = g_player_character_records;

    for (index = 1; index < PLAYER_CHARACTER_TABLE_COUNT; index++) {
        CharacterRecord56 *entry = &entries[index];
        s32 primary_class = entry->record.primary_class_id;
        s32 secondary_class = entry->record.secondary_class_id;

        if ((u32)(primary_class - 0x52) < 6 && (u8)primary_class == secondary_class) {
            switch (mode) {
            case 3:
                switch ((u8)primary_class) {
                case 0x52:
                case 0x55:
                case 0x57:
                    func_00083080(entry);
                    break;
                }
                break;
            case 4:
                if ((u8)primary_class == 0x53) {
                    func_00083080(entry);
                }
                break;
            }
        }
    }
}
