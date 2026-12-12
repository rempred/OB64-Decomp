#include "common/syncprintf.h"
#include "common/types.h"
#include "game/boot_command_stream.h"
#include "game/map_unit.h"
#include "game/stage_map_events.h"
#include "game/stage_site.h"
#include "game/unit_cleanup.h"

typedef struct {
    u8 pad[0x1C];
    u16 flags;
    u16 pad1E;
    u16 size;
    u16 pad22;
} Loc127;

typedef float f32;

typedef struct RuntimeUnit RuntimeUnit;

extern u8 D_800E7AC5;
extern u8 D_8018F481;
extern u8 D_801F1038;
extern u8 D_801E7E15[];
extern u8 D_80196A38[];
extern u8 D_801EE7D0[];
extern s32 D_801F1070;
extern u8 D_801951B0[][0x24];
static const double D_801EE7F0;
/* Selector byte at +0x33 and four-byte pointer entries share this bank.
 * Their observed addressing assigns no entry capacity. */
extern u8 g_scenario_resource_containers[];
extern u16 D_801F36D8[];

extern char *strncpy(char *, const char *, u32);
extern void *resource_alloc(u32);
extern void *resource_free(void *);
extern void memset_00023780(void *, s32);
extern s32 func_0005c110(s32);
extern s32 func_0016C454(void);
extern void func_001070F4(RuntimeUnit *unit);

#define FIELD(p, type, off) (*(type *)((u8 *)(p) + (off)))

void func_00127830(s32 refresh)
{
    u8 members[80];
    s32 index;
    s32 count;
    s32 unit_index;
    s32 offset;
    u32 copy_offset;
    u8 *descriptor_resource;
    volatile u8 *descriptor;
    u8 *records;
    u8 *destination;
    u8 *tail;
    u16 *flags;
    u8 *scan, *copy;
    MapUnit **units, **unit_table;
    u8 *buffer_start, *buffer_last;
    s32 record_id;
    u32 record_offset;
    s32 addend;
    s32 scenario, special;
    s32 limit;
    u32 context_offset;
    u8 *context, *record1, *record2, *old, *allocation, *end, *terminator_slot;
    s32 lo, hi, add_lo, add_hi;
    u32 high;
    u32 field_value;
    u8 member, metadata;

    /* The separate negation folds away after CSE, preserving the retail
     * base-first addition in KMC 2.7.2. Address sums below use target-width
     * integers for the same operand-order requirement. */
    context = &D_800E7AC5;
    context_offset = *context;
    context_offset <<= 2;
    context_offset = -context_offset;
    context = (u8 *)((u32)context - context_offset);
    D_801F1070 = FIELD(FIELD(context, u8 *, -0x35), s32, 0x18);
    scenario = D_8018F481;
    if ((scenario & 0xFF) == 0x27) {
        D_801F1070 = 3;
    } else if ((u32)(scenario - 0x2F) < 2 || (u32)(scenario - 0x3C) < 2) {
        D_801F1070 = 6;
    } else if ((scenario & 0xFF) == 0x33) {
        D_801F1070 = 4;
    }

    if (!refresh) {
        special = D_801E7E15[D_8018F481 * 12];
        descriptor_resource = boot_command_stream_dispatch(0x021AF9F8, 2, -3, special);
        index = 0;
        destination = (u8 *)D_801951B0;
        records = boot_command_stream_dispatch(0x021AF9F8, 2, -3, 0);
        descriptor_resource++;

        if (D_801F1070 > 0) {
            flags = (u16 *)((u8 *)D_801951B0 + 28);
            descriptor = descriptor_resource;
            /* KMC barrier: preserves tail cursor and record_loop register scheduling. */
            do {
                tail = (u8 *)D_801951B0 + 32;
record_loop:
                /* The high-byte qualifiers and ordinary low-byte reads keep
                 * KMC's retail load widening and addition forms. */
                hi = descriptor[0];
                lo = ((u8 *)descriptor)[1];
                add_hi = descriptor[2];
                add_lo = ((u8 *)descriptor)[3];
                hi <<= 8;
                hi += lo;
                record_id = hi - 1;
                record_offset = (record_id & 0xFFFF) * 28;
                add_hi <<= 8;
                addend = add_hi + add_lo;
                strncpy((char *)destination,
                        (const char *)(records + (record_offset + 1)), 21);
                if (!D_801F1038 &&
                    (record1 = (u8 *)(record_offset + (u32)records),
                     high = record1[25],
                     FIELD(tail, u16, -4) = high,
                     FIELD(tail, u16, -4) = record1[26] + (high << 8) + addend,
                     func_0005c110(0x11))) {
                    *flags = (*flags & 0xFFF9) | 2;
                }
                destination += 36;
                flags = (u16 *)((u8 *)flags + 36);
                {
                    record2 = (u8 *)(((record_id & 0xFFFF) * 28) + (u32)records);
                    FIELD(tail, u8, -11) = 0;
                    FIELD(tail, s32, -8) = 0;
                    metadata = record2[24];
                    descriptor += 4;
                    index++;
                    FIELD(tail, u8, -2) = metadata;
                    field_value = record2[23] | (record2[22] << 8);
                    limit = D_801F1070;
                    FIELD(tail, u16, 0) = field_value;
                }
                tail += 36;
                if (index < limit) {
                    goto record_loop;
                }
            } while (0);
        }
        boot_command_stream_resource_node_dispatch(0x021AF9F8, 2, -17);
        if (func_0016C454()) {
            memset_00023780(D_80196A38, 32);
        }
    } else {
        index = 0;
        if (D_801F1070 > 0) {
            unit_table = g_map_unit_ptrs;
            buffer_start = members;
            buffer_last = (u8 *)((u32)members - 1);
            offset = 0;
site_loop:
            {
                unit_index = 0;
                count = 0;
                if (g_map_unit_active_count > 0) {
                    units = unit_table;
                    scan = buffer_start;
                    do {
                        if ((*units)->location == index) {
                            /* KMC barrier: preserves counter/cursor register allocation. */
                            do {
                                *scan++ = unit_index;
                                count++;
                            } while (0);
                        }
                        unit_index++;
                        units++;
                    } while (unit_index < g_map_unit_active_count);
                }
                old = FIELD((void *)(0x80190000U + offset), u8 *volatile, 0x51C8);
                if (old) {
                    resource_free(old);
                    FIELD((void *)(0x80190000U + offset), u8 *volatile, 0x51C8) = 0;
                }
                if (count) {
                    FIELD((void *)(0x80190000U + offset), u8, 0x51C5) = count;
                    allocation = resource_alloc(count + 1);
                    FIELD((void *)(0x80190000U + offset), u8 *volatile, 0x51C8) = allocation;
                    if (!allocation) {
                        func_00023940((const char *)D_801EE7D0);
                    }
                    /* A separate pointer keeps the terminator's lifetime out
                     * of the reverse-copy loop's pointer quantity. */
                    terminator_slot = FIELD((void *)(0x80190000U + offset), u8 *volatile, 0x51C8);
                    copy_offset = offset;
                    copy = (u8 *)((u32)count + (u32)buffer_last);
                    terminator_slot += count;
                    *terminator_slot = 0xFF;
                    do {
                        member = *copy;
                        copy = (u8 *)((u32)copy - 1);
                        end = (u8 *)((u32)count + (u32)FIELD((void *)(0x80190000U + copy_offset), u8 *volatile, 0x51C8));
                        count--;
                        end[-1] = member;
                    } while (count);
                    goto site_next;
                }
                /* KMC barrier: preserves site_loop register allocation weights. */
                do {
                    FIELD((void *)(0x80190000U + offset), u8, 0x51C5) = 0;
                    FIELD((void *)(0x80190000U + offset), u8 *volatile, 0x51C8) = 0;
site_next:
                    index++;
                    offset += 36;
                    if (index < D_801F1070) {
                        goto site_loop;
                    }
                } while (0);
            }
        }
    }
}

s32 stage_site_sum_liberated_base(void) {
    s32 i;
    s32 sum = 0;
    for (i = 0; i < D_801F1070; i++) {
        if (((Loc127 *)D_801951B0)[i].flags & 2) {
            sum += ((Loc127 *)D_801951B0)[i].size;
        }
    }
    return sum;
}

u8 stage_site_calc_bonus_soldiers(void)
{
    s32 site;
    s32 total = 0;

    for (site = 0; site < D_801F1070; site++) {
        if (g_stage_site_records[site].flags & 2) {
            float base, fraction;
            s32 rate, amount;

            base = g_stage_site_records[site].base;
            rate = g_stage_site_records[site].rate;
            if (rate == 0xFF) {
                fraction = 50.0f;
            } else {
                fraction = rate & 0x7F;
            }
            fraction = base * (fraction / 100.0f);
            amount = (s32)(fraction * D_801EE7F0);
            if (amount == 0) {
                amount = 1;
            }
            total += amount;
        }
    }
    return total;
}

#define UNIT_FIELD(type, offset) (*(type *)((u8 *)unit + (offset)))

s32 map_unit_find_nearest_reachable_target(RuntimeUnit *unit)
{
    /* Keep the actual bank address calculation before the single list-base
       load. KMC schedules these genuine single-set inputs differently from
       the loop's walking pointer. */
    u32 selector = g_scenario_resource_containers[0x33];
    s32 field24 = UNIT_FIELD(s32, 0x24);
    u8 **entry = (u8 **)(g_scenario_resource_containers + selector * 4);
    s32 *list = UNIT_FIELD(s32 *, 0xA8);
    u8 *lookup = *entry;
    u32 byte20 = UNIT_FIELD(u8, 0x20);

    f32 minimum;
    s32 best;
    s32 position;
    s32 index;

    if (field24 != byte20) {
        u32 offset = ((u32)field24 - 1) * 12;
        f32 dx = *(f32 *)((u32)unit + offset + 0x28) - UNIT_FIELD(f32, 0x08);
        f32 dz = *(f32 *)((u32)unit + offset + 0x30) - UNIT_FIELD(f32, 0x10);

        minimum = dx * dx + dz * dz;
    } else {
        minimum = 4050.0f;
    }

    best = -1;
    position = 0;

    /* The returned list position also indexes its actual candidate. A separate
       explicit walking pointer adds a move at the common loop entry in KMC. */
    for (index = list[position]; index != -1; index = list[position]) {
        MapUnit *target = g_map_unit_ptrs[index];

        if ((UNIT_FIELD(u32, 0x00) & 0x204) == 4 && UNIT_FIELD(s32, 0x80) == index) {
            if (UNIT_FIELD(u8, 0x20) == UNIT_FIELD(s32, 0x24)) {
                best = position;
                break;
            }
            goto next_record;
        }
        if ((target->flags & 0x31) == 0x31) {
            u32 column = lookup[target->map_cell];
            u16 *row = D_801F36D8 + (UNIT_FIELD(u32, 0x70) << 5);
            u16 value = row[column];

            if (value != 0xFFFF) {
                f32 dx = UNIT_FIELD(f32, 0x08) - target->pos[0];
                f32 dz = UNIT_FIELD(f32, 0x10) - target->pos[2];
                f32 distance = dx * dx + dz * dz;

                if (distance <= minimum) {
                    minimum = distance;
                    best = position;
                }
            }
        }
next_record:

        position++;
    }
    return best;
}

void func_00127E98(void *arg0) {
    (*(signed char *)((signed char *)(arg0) + (0x91))) = 1;
    (*(int *)((signed char *)(arg0) + (0x84))) = -1;
}

void map_unit_acquire_pursuit_target(RuntimeUnit *unit)
{
    s32 prior_index = UNIT_FIELD(s32, 0x84);

    if (prior_index == -1 && UNIT_FIELD(s32 *, 0xA8) != 0) {
        s32 position = map_unit_find_nearest_reachable_target(unit);

        /* The original preserves the prior -1 value across the selector call. */
        if (position != prior_index) {
            MapUnit *target;

            UNIT_FIELD(s32, 0x84) = UNIT_FIELD(s32 *, 0xA8)[position];
            func_001072B8(unit);
            target = g_map_unit_ptrs[UNIT_FIELD(s32, 0x84)];
            UNIT_FIELD(f32, 0x4C) = target->pos[0];
            UNIT_FIELD(f32, 0x54) = target->pos[2];
            UNIT_FIELD(f32, 0x50) = target->pos[1];
            UNIT_FIELD(s32, 0x64) = target->map_cell;
            func_001070F4(unit);
        }
    }
}

/* Define these after use so KMC loads the named constants directly. */
static const double D_801EE7F0 = 0.01;
