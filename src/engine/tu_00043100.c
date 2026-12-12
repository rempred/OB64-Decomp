#include "game/character_record.h"
#include "game/class_field_lookups.h"

/* The lookup uses the fixed class table address in this unit. */
#define CLASS_TABLE ((CharacterClassRecord *)0x80187C14)

/* Keep separate returns so KMC can load each field in the branch that selects it. */
#define RETURN_CLASS_FIELD(primary_id, secondary_id, field) \
    CharacterClassRecord *classes = CLASS_TABLE; \
    int primary = (primary_id) & 0xFF; \
    int alternate = (secondary_id) & 0xFF; \
    if (classes[primary].related_class_id == alternate) { \
        return classes[primary].field; \
    } \
    return classes[alternate].field

u8 class_get_item_capacity(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, item_capacity);
}

u8 class_get_element(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, element);
}

u8 func_000431a8(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_36);
}

u8 func_000431fc(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[0]);
}

u8 func_00043250(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[1]);
}

u8 func_000432a4(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[2]);
}

u8 func_000432f8(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, field_3D[3]);
}

u16 class_get_base_max_hp(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_max_hp);
}

u8 class_get_max_hp_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, max_hp_growth);
}

u16 class_get_base_strength(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_strength);
}

u8 class_get_strength_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, strength_growth);
}

u16 class_get_base_vitality(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_vitality);
}

u8 class_get_vitality_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, vitality_growth);
}

u16 class_get_base_intelligence(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_intelligence);
}

u8 class_get_intelligence_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, intelligence_growth);
}

u16 class_get_base_mentality(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_mentality);
}

u8 class_get_mentality_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, mentality_growth);
}

u16 class_get_base_agility(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_agility);
}

u8 class_get_agility_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, agility_growth);
}

u16 class_get_base_dexterity(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_dexterity);
}

u8 class_get_dexterity_growth(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, dexterity_growth);
}

u8 class_get_base_luck(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_luck);
}

u8 class_get_base_alignment(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, base_alignment);
}

u8 class_get_physical_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, physical_resistance);
}

u8 class_get_air_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, air_resistance);
}

u8 class_get_fire_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, fire_resistance);
}

u8 class_get_earth_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, earth_resistance);
}

u8 class_get_water_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, water_resistance);
}

u8 class_get_virtue_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, virtue_resistance);
}

u8 class_get_bane_resistance(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, bane_resistance);
}

u8 class_get_movement_type(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, movement_type);
}

u8 class_get_front_row_attack_id(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, front_row_attack_id);
}

u8 class_get_front_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, front_row_attack_count);
}

u8 class_get_middle_row_attack_id(int primary_class_id, int secondary_class_id)
{
    int alternate_class;
    int entry_offset;
    u8 related_class;

    related_class = CLASS_TABLE[primary_class_id & 0xFF].related_class_id;
    alternate_class = secondary_class_id & 0xFF;
    if (related_class != alternate_class) {
        entry_offset = alternate_class * sizeof(CharacterClassRecord);
    } else {
        entry_offset = related_class * sizeof(CharacterClassRecord);
    }

    return ((CharacterClassRecord *)(entry_offset + 0x80187C14))->middle_row_attack_id;
}

u8 class_get_middle_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, middle_row_attack_count);
}

u8 class_get_rear_row_attack_id(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, rear_row_attack_id);
}

u8 class_get_rear_row_attack_count(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, rear_row_attack_count);
}

u8 class_get_unit_size(int primary_class_id, int secondary_class_id)
{
    RETURN_CLASS_FIELD(primary_class_id, secondary_class_id, unit_size);
}
