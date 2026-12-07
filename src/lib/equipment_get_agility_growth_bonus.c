/* Extract the equipped item's agility growth bonus. */
int equipment_get_agility_growth_bonus(int equipment_id) {
    return (*(unsigned char *)((signed char *)((((equipment_id & 0xFFFF) << 5) + 0x80190000)) + (-0x3BDC))) & 3;
}
