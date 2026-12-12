#include "common/syncprintf.h"
#include "common/types.h"
#include "game/battle_clash.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_scene.h"
#include "game/character_record.h"

struct ActionStreamContext {
    u32 field_000;
    u32 field_004;
    u32 field_008;
    u8 pad_00C[0x804];
    u32 cursor;
    u32 length;
};

enum {
    PLAYER_SQUAD_LIMIT = 30,
    CHARACTER_TABLE_CAPACITY = 100,
    STAT_MAX = 999,
    LUCK_MAX = 100
};

extern u8 D_801E6AE0[];
extern u8 D_801E6B08[];
/* The leading double in the shared pool is 0.1. */
extern const double float_00229ef8;

u32 func_801D96A0(u32);
s32 battle_roster_find_actor_index(void *);
void func_001CD01C(void *, void *, s32);
void func_801D98F4(int, int, void *, int, int, int, int, int, int);

u32 battle_command_next_offset(u32 offset)
{
    struct ActionStreamContext *context;
    u8 *record;
    u8 *scan_base;
    u8 type;

    context = *(struct ActionStreamContext **)0x801CE8C0;
    if (offset >= context->length) {
        goto fail;
    }
    record = (u8 *)((u32)context + offset);
    type = record[0x10];
    if (type != 0x16) {
        goto check_type_38;
    }
    offset += record[0x13] + 4;
    goto check_end;

check_type_38:
    if (type != 0x38) {
        goto check_type_0;
    }
    offset += record[0x13];
    goto check_end;

check_type_0:
    if (type != 0) {
        goto regular_record;
    }
    scan_base = (u8 *)context;
    do {
        offset++;
    } while (*(u8 *)((u32)scan_base + offset + 0x10) == 0);
    return offset;

regular_record:
    offset += ((u8 *)0x801E5C70)[type];

check_end:
    if (offset < (*(struct ActionStreamContext **)0x801CE8C0)->length) {
        return offset;
    }

fail:
    return -1;
}

u32 func_0021CA18(s32 target)
{
    volatile u32 stack_gap[2];
    u32 cursor;
    u32 previous;
    u32 result;

    previous = -1;
    cursor = 0;
    if (*(u32 *)(*(s8 **)0x801CE8C0 + 0x814) != 0) {
loop:
        result = previous;
        if (cursor != target) {
            previous = cursor;
            cursor = func_801D96A0(cursor);
            if (cursor >= *(u32 *)(*(s8 **)0x801CE8C0 + 0x814)) {
                goto done;
            }
            goto loop;
        }
    } else {
done:
        result = previous;
    }
    return result;
}

u32 func_0021CA88(u32 remaining)
{
    volatile u32 stack_gap[2];
    s8 *context;
    s8 *base;
    u32 cursor;
    u32 amount;
    u32 type;
    u32 type_16;
    u32 type_38;

    context = *(s8 **)0x801CE8C0;
    cursor = 0;
    if (*(u32 *)(context + 0x814) == 0) {
        goto done;
    }
    type_16 = 0x16;
    type_38 = 0x38;
    base = context;

loop:
    amount = *(u8 *)(context + cursor + 0x12);
    if (amount >= remaining) {
        goto done;
    }
    type = *(u8 *)(context + cursor + 0x10);
    remaining -= amount;
    if (type == type_16) {
        goto type_16_record;
    }
    if (type == type_38) {
        goto type_38_record;
    }
    goto regular_record;

type_16_record:
    cursor += *(u8 *)(context + cursor + 0x13) + 4;
    goto next_record;

type_38_record:
    cursor += *(u8 *)(context + cursor + 0x13);
    goto next_record;

regular_record:
    cursor += ((u8 *)0x801E5C70)[*(u8 *)(base + cursor + 0x10)];

next_record:
    context = *(s8 **)0x801CE8C0;
    if (cursor < *(u32 *)(context + 0x814)) {
        goto loop;
    }

done:
    return cursor;
}

void func_0021CB30(u32 remaining)
{
    volatile u32 stack_gap[2];
    s8 *context;
    s8 *output_context;
    s32 consumed;
    u32 cursor;
    u32 amount;

    context = *(s8 **)0x801CE8C0;
    consumed = 0;
    cursor = 0;
    if (*(u32 *)(context + 0x814) == 0) {
        goto done;
    }
loop:
    amount = *(u8 *)(context + cursor + 0x12);
    if (amount >= remaining) {
        goto done;
    }
    remaining -= amount;
    consumed += amount;
    cursor = func_801D96A0(cursor);
    context = *(s8 **)0x801CE8C0;
    if (cursor < *(u32 *)(context + 0x814)) {
        goto loop;
    }

done:
    output_context = *(s8 **)0x801CE8C0;
    *(s32 *)(output_context + 8) = consumed + remaining;
    *(u32 *)(output_context + 4) = remaining;
    *(u32 *)(output_context + 0x810) = cursor;
}

/* Command 0x16 reads three list addresses from payload words 5 through 7.
 * Other commands may serialize the low byte of those same words. */
static void func_0021CBC4(
    s32 arg0,
    s32 arg1,
    void *arg2,
    s32 arg3,
    s32 arg4,
    s32 arg5,
    s32 arg6,
    s32 arg7,
    s32 arg8)
{
    volatile u8 stack_pad[8];
    s32 *list_a_ptr;
    s32 *list_b_ptr;
    s32 *list_c_ptr;
    s32 *scan_ptr;
    s32 list_val;
    s32 list_b_count;
    s32 arg5_count;
    s32 zero_fill_rem;
    u8 fits_single_delay;
    s32 pad_kind;
    s32 pad_marker;
    u8 *list_c_out;
    u8 *tail_byte_ptr;
    s32 delay_rem;
    s32 tail_byte_val;
    u32 write_offset;
    u8 existing_delay;
    u32 cmd_size;
    u8 *stream_entries;
    u8 *insert_pos;
    BattleCommandStream *stream_ctx;
    u8 *next_entry_ptr;
    u8 *pad_write_ptr;
    u8 *entry_ptr;

    delay_rem = arg1;
    stream_entries = g_battle_command_stream->commands;
    if (arg0 == 0x16) {
        goto type_16_size;
    }
    cmd_size = arg3;
    if (arg0 == 0x38) {
        goto size_done;
    }
    goto regular_size;

type_16_size:
    cmd_size = 5;
    scan_ptr = (s32 *)arg4 + 1;
    if (*(s32 *)arg4 != -1) {
        do {
            cmd_size += 1;
        } while (*scan_ptr++ != -1);
    }
    cmd_size += 1;
    arg5_count = 0;
    scan_ptr = (s32 *)arg5 + 1;
    if (*(s32 *)arg5 != -1) {
        do {
            arg5_count += 1;
        } while (*scan_ptr++ != -1);
    }
    arg5_count += 1;
    cmd_size += arg5_count * 2;
    goto size_done;

regular_size:
    cmd_size = *(u8 *)(arg0 + 0x801E5C70);

size_done:
    write_offset = 0;
    if ((u32)g_battle_command_stream->length == 0) {
        goto set_to_end;
    }
loop_13:
    entry_ptr = (u8 *)((s32)write_offset - -(u32)stream_entries);
    existing_delay = *(u8 *)(entry_ptr + 2);
    if (delay_rem < (s32)existing_delay) {
        goto check_cursor;
    }
    delay_rem -= existing_delay;
    write_offset = func_801D96A0(write_offset);
    if (write_offset < (u32)g_battle_command_stream->length) {
        goto loop_13;
    }
check_cursor:
    if (write_offset >= (u32)g_battle_command_stream->length) {
set_to_end:
        write_offset = g_battle_command_stream->length;
    }
    fits_single_delay = delay_rem < 0xFF;
    if (fits_single_delay == 0) {
        cmd_size += (delay_rem / 255) * 3;
    }
    insert_pos = stream_entries + write_offset;
    func_001CD01C(
        insert_pos + cmd_size,
        insert_pos,
        (u32)g_battle_command_stream->length - write_offset);
    stream_ctx = g_battle_command_stream;
    stream_ctx->length += cmd_size;
    if (fits_single_delay == 0) {
        pad_kind = 0x1E;
        pad_marker = 0xFF;
        pad_write_ptr = insert_pos;
        do {
            *(u8 *)pad_write_ptr = pad_kind;
            pad_write_ptr += 1;
            write_offset += 3;
            delay_rem -= 0xFF;
            *(u8 *)pad_write_ptr = g_battle_command_stream->wait;
            pad_write_ptr += 1;
            *(u8 *)pad_write_ptr = pad_marker;
            pad_write_ptr += 1;
        } while (delay_rem >= 0xFF);
    }
    stream_entries[write_offset++] = arg0;
    stream_entries[write_offset++] = g_battle_command_stream->wait;
    stream_entries[write_offset++] = delay_rem;
    switch (arg0) {
    case 0x16:
        stream_entries[write_offset++] = cmd_size - 4;
        stream_entries[write_offset++] = arg3;
        list_a_ptr = (s32 *)arg4;
        if (*(s32 *)arg4 != -1) {
            do {
                stream_entries[write_offset++] = *list_a_ptr;
                list_a_ptr += 1;
            } while (*list_a_ptr != -1);
        }
        stream_entries[write_offset++] = 0xFF;
        list_b_ptr = (s32 *)arg5;
        list_b_count = 0;
        if (*list_b_ptr != -1) {
            do {
                list_val = *list_b_ptr;
                list_b_ptr += 1;
                stream_entries[write_offset++] = list_val;
                list_b_count += 1;
            } while (*list_b_ptr != -1);
        }
        stream_entries[write_offset++] = 0xFF;
        list_c_ptr = (s32 *)arg6;
        if (list_b_count-- != 0) {
            list_c_out = (u8 *)((s32)write_offset - -(u32)stream_entries);
            do {
                if (list_c_ptr != 0) {
                    list_val = *list_c_ptr;
                    list_c_ptr += 1;
                    write_offset += 1;
                    *list_c_out = list_val;
                    list_c_out += 1;
                } else {
                    *list_c_out = 0;
                    list_c_out += 1;
                    write_offset += 1;
                }
            } while (list_b_count-- != 0);
        }
        tail_byte_ptr = stream_entries + write_offset;
        tail_byte_val = 0xFF;
        goto block_51;
    case 0x38:
        stream_entries[write_offset++] = arg3;
        zero_fill_rem = arg3 - 5;
        if (zero_fill_rem != -1) {
            do {
                stream_entries[write_offset++] = 0;
                zero_fill_rem -= 1;
            } while (zero_fill_rem != -1);
        }
        goto block_54;
    case 0x17:
        stream_entries[write_offset++] = arg3;
        stream_entries[write_offset++] = (u8)arg4;
        stream_entries[write_offset++] = (u8)arg5;
        stream_entries[write_offset++] = 0xFF;
        stream_entries[write_offset++] = (u8)arg6;
        stream_entries[write_offset++] = 0xFF;
        goto block_54;
    case 0x20:
        stream_entries[write_offset++] = arg3;
        goto block_54;
    case 0x1F:
        stream_entries[write_offset++] = battle_roster_find_actor_index(arg2);
        stream_entries[write_offset++] = arg3;
        stream_entries[write_offset++] = (u8)arg4;
        stream_entries[write_offset++] = (u8)arg5;
        stream_entries[write_offset++] = (u8)arg6;
        stream_entries[write_offset++] = arg7;
        stream_entries[write_offset++] = arg8;
        goto block_54;
    case 0xB:
    case 0xC:
    case 0x10:
    case 0x32:
    case 0x3B:
        stream_entries[write_offset++] = battle_roster_find_actor_index(arg2);
        stream_entries[write_offset++] = arg3;
        stream_entries[write_offset++] = (u8)arg4;
        stream_entries[write_offset++] = (u8)arg5;
        stream_entries[write_offset++] = (u8)arg6;
        goto block_54;
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x6:
    case 0x7:
    case 0xA:
    case 0x18:
    case 0x1A:
    case 0x21:
    case 0x36:
        stream_entries[write_offset++] = battle_roster_find_actor_index(arg2);
        stream_entries[write_offset++] = arg3;
        stream_entries[write_offset++] = (u8)arg4;
        stream_entries[write_offset++] = (u8)arg5;
        goto block_54;
    case 0x5:
    case 0x8:
    case 0x9:
    case 0x11:
    case 0x1D:
    case 0x34:
    case 0x39:
        stream_entries[write_offset++] = battle_roster_find_actor_index(arg2);
        stream_entries[write_offset++] = arg3;
        stream_entries[write_offset++] = (u8)arg4;
        goto block_54;
    case 0x1:
    case 0xD:
    case 0xE:
    case 0xF:
    case 0x12:
    case 0x13:
    case 0x14:
    case 0x15:
    case 0x19:
    case 0x1B:
    case 0x23:
    case 0x24:
    case 0x25:
    case 0x26:
    case 0x27:
    case 0x28:
    case 0x29:
    case 0x2A:
    case 0x2B:
    case 0x2D:
    case 0x2E:
    case 0x2F:
    case 0x30:
    case 0x31:
    case 0x35:
    case 0x3A:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x3F:
        stream_entries[write_offset++] = battle_roster_find_actor_index(arg2);
        stream_entries[write_offset++] = arg3;
        goto block_54;
    case 0x1C:
    case 0x22:
    case 0x2C:
    case 0x33:
    case 0x37:
        tail_byte_val = battle_roster_find_actor_index(arg2);
        tail_byte_ptr = stream_entries + write_offset;
        goto block_51;
    case 0x1E:
    case 0x40:
    case 0x41:
        goto block_54;
block_51:
        *tail_byte_ptr = tail_byte_val;
        write_offset += 1;
        goto block_54;
    default:
        func_00093540((const char *)D_801E6AE0, arg0);
loop_53:
        goto loop_53;
    }

block_54:
    if (write_offset < (u32)g_battle_command_stream->length) {
        entry_ptr = (u8 *)(write_offset + (u32)stream_entries);
        if (*(volatile u8 *)(entry_ptr + 2) < delay_rem) {
            func_00093540((const char *)D_801E6B08);
loop_57:
            goto loop_57;
        }
        next_entry_ptr = (u8 *)((s32)write_offset - -(u32)stream_entries);
        next_entry_ptr[2] -= delay_rem;
    }
}

void func_0021D1CC(int arg0, int arg1)
{
    func_801D98F4(arg0, arg1, 0, 0, 0, 0, 0, 0, 0);
}

void func_0021D200(int arg0, int arg1, void *arg2)
{
    func_801D98F4(arg0, arg1, arg2, 0, 0, 0, 0, 0, 0);
}

void func_0021D230(int arg0, int arg1, void *arg2, int arg3)
{
    func_801D98F4(arg0, arg1, arg2, arg3, 0, 0, 0, 0, 0);
}

void func_0021D25C(int arg0, int arg1, void *arg2, int arg3, int arg4)
{
    func_801D98F4(arg0, arg1, arg2, arg3, arg4, 0, 0, 0, 0);
}

void func_0021D28C(int arg0, int arg1, void *arg2, int arg3, int arg4, int arg5)
{
    func_801D98F4(arg0, arg1, arg2, arg3, arg4, arg5, 0, 0, 0);
}

void func_0021D2C0(int arg0, int arg1, void *arg2, int arg3, int arg4, int arg5, int arg6)
{
    func_801D98F4(arg0, arg1, arg2, arg3, arg4, arg5, arg6, 0, 0);
}

void func_0021D2F8(int arg0, int arg1, void *arg2, int arg3, int arg4, int arg5, int arg6, int arg7)
{
    func_801D98F4(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, 0);
}

void func_0021D334(int arg0, int arg1, void *arg2, int arg3, int arg4, int arg5, int arg6, int arg7, int arg8)
{
    func_801D98F4(arg0, arg1, arg2, arg3, arg4, arg5, arg6, arg7, arg8);
}

void func_0021D374(u32 offset)
{
    BattleCommandStream *context;
    BattleCommandStream *final_context;
    u8 *final_record;
    BattleCommandStream *initial_context;
    BattleCommandStream *regular_context;
    u8 *regular_record;
    u8 *record;
    u32 adjustment;
    u32 cursor;
    u32 size;
    u32 type;

    initial_context = g_battle_command_stream;
    record = (u8 *)initial_context + offset;
    type = record[0x10];
    adjustment = record[0x11];
    if (type == 0x16) {
        goto type_16;
    }
    if (type == 0x38) {
        goto type_38;
    }
    goto regular;

type_16:
    size = record[0x13] + 4;
    goto shift;

type_38:
    size = record[0x13];
    goto shift;

regular:
    regular_context = g_battle_command_stream;
    regular_record = (u8 *)regular_context + offset;
    size = ((u8 *)0x801E5C70)[regular_record[0x10]];

shift:
    context = g_battle_command_stream;
    cursor = offset;
    if (offset < (u32)context->length - size) {
        do {
            u8 *destination;
            u8 *source;
            u32 source_offset;

            source_offset = cursor + size;
            source = (u8 *)context + source_offset;
            destination = (u8 *)context + cursor;
            destination[0x10] = source[0x10];
            context = g_battle_command_stream;
            cursor++;
        } while (cursor < (u32)context->length - size);
    }
    final_context = g_battle_command_stream;
    final_context->length -= size;
    final_record = (u8 *)final_context + offset;
    final_record[0x11] += adjustment;
}

static inline float *actor_stat_modifier_slot(BattleRosterRecord *actor)
{
    return (float *)&actor->unknown44;
}

static inline s16 clamp_stat(s16 value, s16 minimum, s16 maximum)
{
    if (value < minimum) {
        return minimum;
    }
    if (value <= maximum) {
        return value;
    }
    return maximum;
}

static inline s16 adjusted_stat(s32 base, float adjustment, s16 maximum)
{
    s16 scaled = (s16)(s32)(base + base * adjustment);

    return clamp_stat(scaled, 0, maximum);
}

static void battle_actor_apply_stat_modifier(BattleRosterRecord *actor, float adjustment)
{
    CharacterRecord *character;
    s32 source_index;

    if (battle_actor_is_side_zero(actor)) {
        source_index = g_battle_side0_source.squad_index;
    } else {
        source_index = g_battle_side1_source.squad_index;
    }

    if (source_index < PLAYER_SQUAD_LIMIT) {
        if ((u32)actor->member_index < CHARACTER_TABLE_CAPACITY) {
            character = &g_player_character_records[actor->member_index].record;
        } else {
            character = &g_player_character_records[0].record;
        }
    } else {
        if ((u32)actor->member_index < CHARACTER_TABLE_CAPACITY) {
            character = &g_scenario_character_records[actor->member_index];
        } else {
            character = &g_scenario_character_records[0];
        }
    }

    *actor_stat_modifier_slot(actor) += adjustment;
    adjustment = *actor_stat_modifier_slot(actor);
    if (battle_actor_has_flag_4(actor)) {
        adjustment -= float_00229ef8;
    }

    actor->strength = adjusted_stat((s16)character->strength, adjustment, STAT_MAX);
    actor->vitality = adjusted_stat((s16)character->vitality, adjustment, STAT_MAX);
    actor->intelligence = adjusted_stat((s16)character->intelligence, adjustment, STAT_MAX);
    actor->mentality = adjusted_stat((s16)character->mentality, adjustment, STAT_MAX);
    actor->agility = adjusted_stat((s16)character->agility, adjustment, STAT_MAX);
    actor->dexterity = adjusted_stat((s16)character->dexterity, adjustment, STAT_MAX);
    actor->luck = adjusted_stat(character->luck, adjustment, LUCK_MAX);
}

void func_0021D784(void *record)
{
    battle_actor_apply_stat_modifier(record, 0.1f);
}

void func_0021D7A8(void *record)
{
    battle_actor_apply_stat_modifier(record, -0.1f);
}

void func_0021D7CC(void *record)
{
    battle_actor_apply_stat_modifier(record, 0.0f);
}
