#include "common/bcopy.h"
#include "game/character_record.h"
#include "game/clock420.h"
#include "game/resource_probe_bits.h"

typedef struct {
    u8 bytes[16];
    s16 field_10;
} Opts42;

typedef struct BitRecordSet BitRecordSet;

extern u8 D_80187030;
extern u8 D_80187031;
extern Opts42 D_800ABD80;
extern Opts42 D_800E9C08;
extern BitRecordSet D_80187444;
extern Clock420 D_80196A28;
extern BitRecordSet D_80187618;

void func_00042800(void);
extern void boot_bitstream_descriptor_decode(u8 *buffer, BitRecordSet *set);
extern void *func_00001330(unsigned int size);
extern void *func_000016C4(void *pointer);
extern void func_000509f4(u8 *bytes, u8 *output);
extern void func_8016B774(void);
extern void func_8016BA10(int value);
extern void func_8016CC2C(void *value);
extern void boot_bitstream_descriptor_encode(u8 *buffer, BitRecordSet *set);
extern void func_00050918(u8 *bytes, u8 *record);
extern void func_80093380(void *destination, int size);

void save_encode_player_roster(void *save_buffer);

void func_00042c90(Bits42 *bits)
{
    bits->flag = D_80187030 = 0;
    bits->mode = D_80187031 = 0;
}

void func_00042ccc(Bits42 *bits)
{
    D_80187030 = bits->flag;
    D_80187031 = bits->mode;
}

void func_00042cf4(Bits42 *bits)
{
    bits->flag = D_80187030;
    bits->mode = D_80187031;
}

/* Copy the save options before encoding the 0x38-byte character table. */
void func_00042d40(void *save_buffer)
{
    func_00042800();
    D_800E9C08 = D_800ABD80;
    save_encode_player_roster(save_buffer);
}

/* Decode the 56-byte character table from the save buffer and expand its names. */
void func_00042dc4(u8 *save_buffer)
{
    u8 *encoded_name;
    int record_index;
    CharacterRecord56 *record;

    boot_bitstream_descriptor_decode(save_buffer, &D_80187444);
    encoded_name = func_00001330(16);
    for (record_index = 0, record = g_player_character_records; record_index < PLAYER_CHARACTER_TABLE_COUNT; record_index++, record++) {
        func_00023460(record, encoded_name, 16);
        func_000509f4(encoded_name, record->record.name);
    }
    func_000016C4(encoded_name);
    func_8016B774();
    func_8016BA10(1);
    func_8016CC2C(&D_80196A28);
}

/* Encode the 56-byte character table, then restore the live names. */
void save_encode_player_roster(void *save_buffer)
{
    u8 **saved_names;
    int record_index;

    func_8016BA10(0);
    saved_names = func_00001330(PLAYER_CHARACTER_TABLE_COUNT * sizeof(*saved_names));
    for (record_index = 0; record_index < PLAYER_CHARACTER_TABLE_COUNT; record_index++) {
        saved_names[record_index] = func_00001330(16);
        func_00023460(&g_player_character_records[record_index], saved_names[record_index], 16);
        func_00050918(saved_names[record_index], g_player_character_records[record_index].record.name);
    }
    boot_bitstream_descriptor_encode(save_buffer, &D_80187444);
    for (record_index = 0; record_index < PLAYER_CHARACTER_TABLE_COUNT; record_index++) {
        func_00023460(saved_names[record_index], &g_player_character_records[record_index], 16);
        func_000016C4(saved_names[record_index]);
    }
    func_000016C4(saved_names);
    func_8016BA10(1);
}

/* Decode the 52-byte character table from the save buffer and expand its names. */
void save_decode_scenario_roster(u8 *save_buffer)
{
    u8 *encoded_name;
    int record_index;
    CharacterRecord *record;

    record = g_scenario_character_records;
    func_80093380(record, 100 * sizeof(*record));
    boot_bitstream_descriptor_decode(save_buffer, &D_80187618);
    encoded_name = func_00001330(16);
    for (record_index = 0; record_index < 100; record_index++, record++) {
        func_00023460(record, encoded_name, 16);
        func_000509f4(encoded_name, record->name);
    }
    func_000016C4(encoded_name);
}

/* Encode the 52-byte character table, then restore the live names. */
void func_00043000(void *save_buffer)
{
    u8 **saved_names;
    int record_index;

    saved_names = func_00001330(100 * sizeof(*saved_names));
    for (record_index = 0; record_index < 100; record_index++) {
        saved_names[record_index] = func_00001330(16);
        func_00023460(&g_scenario_character_records[record_index], saved_names[record_index], 16);
        func_00050918(saved_names[record_index], g_scenario_character_records[record_index].name);
    }
    boot_bitstream_descriptor_encode(save_buffer, &D_80187618);
    for (record_index = 0; record_index < 100; record_index++) {
        func_00023460(saved_names[record_index], &g_scenario_character_records[record_index], 16);
        func_000016C4(saved_names[record_index]);
    }
    func_000016C4(saved_names);
}
