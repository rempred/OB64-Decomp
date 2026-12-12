#include "game/character_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"

u8 class_get_body_code(int primary_class_id, int secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].body_code;
    }

    return classes[alternate_class].body_code;
}

u8 class_get_leadership(int primary_class_id, int secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].leadership;
    }

    return classes[alternate_class].leadership;
}

int func_00043e18(int primary_class_id, int secondary_class_id)
{
    int primary_class;

    primary_class = primary_class_id & 0xFF;
    if ((*(u8 *)(primary_class * 6 + 0x8018ECE4) & 0x80) != 0) {
        if (*(u8 *)(primary_class * 0x48 + 0x80187C59) == (secondary_class_id & 0xFF)) {
            secondary_class_id = primary_class_id;
        }
    }

    return *(u8 *)((secondary_class_id & 0xFF) * 6 + 0x8018ECE4) & 0x3F;
}

u32 class_get_default_equipment_slot_0(s32 primary_class_id, s32 secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].default_equipment_slot_0;
    }

    return classes[alternate_class].default_equipment_slot_0;
}

u32 class_get_default_equipment_slot_1(s32 primary_class_id, s32 secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].default_equipment_slot_1;
    }

    return classes[alternate_class].default_equipment_slot_1;
}

u32 class_get_default_equipment_slot_2(s32 primary_class_id, s32 secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].default_equipment_slot_2;
    }

    return classes[alternate_class].default_equipment_slot_2;
}

u32 class_get_default_equipment_slot_3(s32 primary_class_id, s32 secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        return classes[primary_class].default_equipment_slot_3;
    }

    return classes[alternate_class].default_equipment_slot_3;
}

char *class_get_front_row_attack_name(int primary_class_id, int secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;
    u8 attack_id;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        attack_id = classes[primary_class].front_row_attack_id;
    } else {
        attack_id = classes[alternate_class].front_row_attack_id;
    }

    return attack_get_name(attack_id);
}

char *class_get_middle_row_attack_name(int primary_class_id, int secondary_class_id)
{
    CharacterClassRecord *classes = (CharacterClassRecord *)0x80187C14;
    u8 attack_id;

    /* KMC barrier: preserves prologue sw $ra scheduling before index masking. */
    do {
        attack_id = classes[secondary_class_id & 0xFF].middle_row_attack_id;
    } while (0);
    return attack_get_name(attack_id);
}

char *class_get_rear_row_attack_name(int primary_class_id, int secondary_class_id)
{
    CharacterClassRecord *classes;
    int primary_class;
    int alternate_class;
    u8 attack_id;

    classes = (CharacterClassRecord *)0x80187C14;
    primary_class = primary_class_id & 0xFF;
    alternate_class = secondary_class_id & 0xFF;
    if (classes[primary_class].related_class_id == alternate_class) {
        attack_id = classes[primary_class].rear_row_attack_id;
    } else {
        attack_id = classes[alternate_class].rear_row_attack_id;
    }

    return attack_get_name(attack_id);
}

/* Return the name from the class selected by the character's two class IDs. */
const u8 *class_get_name(s32 primary_class_id, s32 secondary_class_id)
{
    /* Bias by one record (0x80187BCC) so name_ptr sits at a nonzero offset (+0x48),
     * preventing KMC from hoisting the base address into a separate register. */
    CharacterClassRecord *classes = (CharacterClassRecord *)(0x80187C14 - sizeof(CharacterClassRecord));
    int primary_class = primary_class_id & 0xFF;
    int alternate_class = secondary_class_id & 0xFF;

    if (classes[primary_class + 1].related_class_id == alternate_class) {
        return classes[primary_class + 1].name_ptr;
    }

    return classes[alternate_class + 1].name_ptr;
}

int class_get_row_attack_id(int primary_class_id, int secondary_class_id, int row_index)
{
    CharacterClassRecord *classes = (CharacterClassRecord *)0x80187C14;
    int selected_class = primary_class_id;
    int alternate_class = secondary_class_id & 0xFF;
    int attack_id;

    if (classes[selected_class & 0xFF].related_class_id != alternate_class) {
        selected_class = secondary_class_id;
    }

    row_index &= 0xFF;
    if (row_index == 0) {
        attack_id = classes[selected_class & 0xFF].front_row_attack_id;
        return (attack_id == 0xFF) ? classes[alternate_class].front_row_attack_id : attack_id;
    } else if (row_index == 1) {
        attack_id = classes[selected_class & 0xFF].middle_row_attack_id;
        return (attack_id == 0xFF) ? classes[alternate_class].middle_row_attack_id : attack_id;
    } else {
        attack_id = classes[selected_class & 0xFF].rear_row_attack_id;
        return (attack_id == 0xFF) ? classes[alternate_class].rear_row_attack_id : attack_id;
    }
}

static inline int lookup_row_attack_count(
    CharacterClassRecord *classes, int selected_class, int alternate_class, int row_index)
{
    int attack_count;

    if (row_index == 0) {
        attack_count = classes[selected_class & 0xFF].front_row_attack_count;
        return (attack_count == 0xFF) ? classes[alternate_class].front_row_attack_count : attack_count;
    } else if (row_index == 1) {
        attack_count = classes[selected_class & 0xFF].middle_row_attack_count;
        return (attack_count == 0xFF) ? classes[alternate_class].middle_row_attack_count : attack_count;
    } else {
        attack_count = classes[selected_class & 0xFF].rear_row_attack_count;
        return (attack_count == 0xFF) ? classes[alternate_class].rear_row_attack_count : attack_count;
    }
}

s32 class_get_row_attack_count(s32 primary_class_id, s32 secondary_class_id, s32 row_index)
{
    CharacterClassRecord *classes = (CharacterClassRecord *)0x80187C14;
    int selected_class = primary_class_id;
    int alternate_class = secondary_class_id & 0xFF;

    if (classes[selected_class & 0xFF].related_class_id != alternate_class) {
        selected_class = secondary_class_id;
    }

    return lookup_row_attack_count(classes, selected_class, alternate_class, row_index & 0xFF);
}
