/* Extract the equipped item's dexterity growth bonus. */
unsigned int equipment_get_dexterity_growth_bonus(int equipment_id) {
    return (unsigned char) (*(unsigned char *)((signed char *)((((equipment_id & 0xFFFF) << 5) + 0x80190000)) + (-0x3BDB))) >> 6;
}
