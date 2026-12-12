#include "common/types.h"
#include "game/class_comparison.h"
#include "game/army_records.h"

extern u8 g_chaos_frame;
extern u8 D_80197810[][6];
extern u16 g_calendar_date[];
extern u8 g_event_flags[];
extern u8 g_scenario_character_records[][0x34];
extern u16 D_801953F4[];

extern void bzero(void *p, s32 n);

void chaos_frame_adjust(s8 delta) {
    u8 *p = &g_chaos_frame;
    s16 v = *p;
    v += delta;
    if (v < 0) {
        *p = 0;
    } else if (v > 100) {
        *p = 100;
    } else {
        *p = v;
    }
}

void func_00045cfc(u8 id) {
    s16 i;
    for (i = 0; i < 121; i++) {
        u8 *e = D_80197810[i];
        if (e[0] == 0xFF) {
            e[0] = id;
            *(u16 *)(e + 2) = g_calendar_date[0];
            e[4] = ((u8 *)g_calendar_date)[2];
            e[5] = ((u8 *)g_calendar_date)[3];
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

int event_flag_test(s16 arg0)
{
    s16 magnitude;
    int byte_index;
    int result;
    int was_negative;

    magnitude = arg0;
    was_negative = 0;
    if (arg0 < 0) {
        magnitude = -arg0;
        was_negative = 1;
    }

    byte_index = magnitude / 8;
    if (((*(u8 *)((s8 *)(byte_index + 0x80190000) + 0x3686)) >>
         (magnitude - (byte_index * 8))) & 1) {
        result = 1 - was_negative;
        goto done;
    }

    result = was_negative;

done:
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
        bzero(g_scenario_character_records[index], 0x34);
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
