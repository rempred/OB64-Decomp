#include "common/bcopy.h"
#include "game/character_record.h"

extern u8 D_80196A28[];
extern u8 D_801936AA, D_801936AB;
extern void *D_80186FC4[];
extern u8 D_80186FBC[];

extern u8 character_find_protagonist_index(void);
extern s32 event_flag_test(s16 index);

void func_00040e90(u8 *destination)
{
    s16 flag_index = 1;
    const u32 name_size = sizeof(g_player_character_records[0].record.name);
    u8 count;

    g_player_character_records[character_find_protagonist_index()].record.name[name_size - 1] = 0;
    bcopy(g_player_character_records[character_find_protagonist_index()].record.name,
          destination + 8, name_size);
    bcopy(D_80196A28, destination + 4, 4);
    destination[2] = D_801936AA;
    destination[1] = D_801936AB;
    count = 0;
    for (; flag_index < 5; flag_index++) {
        if (!event_flag_test(flag_index)) {
            break;
        }
        count++;
    }
    destination[0] = count;
}

static void *func_00040F70(u8 index)
{
    return D_80186FC4[index];
}

s32 army_resolve_squad_movement_type(u8 first, u8 second, u8 third, u8 fourth, u8 fifth)
{
    u8 values[5];
    u32 order_index;
    s32 slot;

    values[0] = first;
    values[1] = second;
    values[2] = third;
    values[3] = fourth;
    values[4] = fifth;
    for (order_index = 0; order_index < 7; order_index++) {
        const u8 *cursor = values;
        for (slot = 0; slot < 5; slot++) {
            /* A word temporary avoids an extra byte mask in this leaf. */
            u32 value = *cursor++;
            if (value == D_80186FBC[order_index]) {
                return value;
            }
        }
    }
    return 7;
}
