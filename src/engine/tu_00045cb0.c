#include "common/types.h"
#include "game/army_records.h"
#include "game/character_record.h"
#include "game/class_comparison.h"

typedef struct {
    u8 id, field_01;
    u16 date;
    u8 date_02, date_03;
} DatedEntry;

extern u8 g_chaos_frame;
extern u8 D_80197810[][6];
extern u16 g_calendar_date[];
extern u8 g_event_flags[];
extern u16 D_801953F4[];

extern void bzero(void *destination, s32 size);

void chaos_frame_adjust(s8 delta) {
    u8 *frame = &g_chaos_frame;
    s16 adjusted = *frame;

    adjusted += delta;

    if (adjusted < 0) {
        *frame = 0;
    } else if (adjusted > 100) {
        *frame = 100;
    } else {
        *frame = adjusted;
    }
}

void func_00045cfc(u8 id) {
    s16 i;
    for (i = 0; i < 121; i++) {
        DatedEntry *entry = (DatedEntry *)D_80197810[i];
        if (entry->id == 0xFF) {
            entry->id = id;
            entry->date = g_calendar_date[0];
            entry->date_02 = ((u8 *)g_calendar_date)[2];
            entry->date_03 = ((u8 *)g_calendar_date)[3];
            return;
        }
    }
}

void event_flag_set(s32 flag, s32 value) {
    if (value == 1) {
        g_event_flags[flag / 8] |= 1 << (flag % 8);
    } else {
        g_event_flags[flag / 8] &= ~(1 << (flag % 8));
    }
}

int event_flag_test(s16 flag)
{
    s16 magnitude;
    int byte_index;
    int result;
    int was_negative;

    magnitude = flag;
    was_negative = 0;
    if (flag < 0) {
        magnitude = -flag;
        was_negative = 1;
    }

    byte_index = magnitude / 8;
    if ((((const u8 *)0x80193686)[byte_index] >> (magnitude - byte_index * 8)) & 1) {
        result = 1 - was_negative;
    } else {
        result = was_negative;
    }
    return result;
}

/* Compare two class IDs, including the retail groups of equivalent IDs. */
u8 class_ids_are_equivalent(u8 primary_class_id, u8 secondary_class_id)
{
    if (primary_class_id == secondary_class_id) {
        return 1;
    }
    if ((u8)(secondary_class_id - 0x51) < 3 && (u8)(primary_class_id - 0x51) < 3) {
        return 1;
    }
    if ((u8)(secondary_class_id - 0x54) < 2 && (u8)(primary_class_id - 0x54) < 2) {
        return 1;
    }
    if ((u8)(secondary_class_id - 0x56) < 2 && (u8)(primary_class_id - 0x56) < 2) {
        return 1;
    }
    if ((u8)(secondary_class_id - 0x5F) < 2 && (u8)(primary_class_id - 0x5F) < 2) {
        return 1;
    }
    if ((u8)(secondary_class_id - 0x63) < 2 && (u8)(primary_class_id - 0x63) < 2) {
        return 1;
    }
    return 0;
}

/* Clear transient character rows, special-slot values and related deployment entries. */
void army_clear_scenario_records(void) {
    s16 index;
    for (index = 1; index < 99; index++) {
        bzero(&g_scenario_character_records[index], sizeof(CharacterRecord));
    }
    for (index = 0; index < 120; index++) {
        D_801953F4[index] = 0;
    }
    for (index = 30; index < 50; index++) {
        bzero(&g_squad_records[index], sizeof(SquadRecord));
    }
    for (index = 0; index < 10; index++) {
        if (g_legion_records[index].flags & 0x80) {
            bzero(&g_legion_records[index], sizeof(LegionRecord));
        }
    }
}
