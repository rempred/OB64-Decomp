typedef unsigned char u8;

typedef struct ClassEntry {
    u8 unknown_00[0x0D];
    u8 field_0D;
    u8 unknown_0E[0x3A];
} ClassEntry;

char *attack_get_name(int class_id);

char *class_get_middle_row_attack_name(int unused, int class_id)
{
    ClassEntry *classes = (ClassEntry *)0x80187C40;
    u8 value;

    do {
        value = classes[class_id & 0xFF].field_0D;
    } while (0);
    return attack_get_name(value);
}
