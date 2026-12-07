/* Extract the equipped item's luck growth bonus. */
int equipment_get_luck_growth_bonus(int equipment_id) {
    return (*(unsigned char *)((signed char *)((((equipment_id & 0xFFFF) << 5) + 0x80190000)) + (-0x3BDB))) & 3;
}
