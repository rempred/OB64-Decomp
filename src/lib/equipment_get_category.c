unsigned char equipment_get_category(int arg0) {
    return (*(unsigned char *)((signed char *)((((arg0 & 0xFFFF) << 5) + 0x80190000)) + (-0x3BF0)));
}
