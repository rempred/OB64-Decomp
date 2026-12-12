#include "common/bcopy.h"
#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_art_lookup.h"
#include "game/battle_clash.h"
#include "game/battle_dispatch_descriptor.h"
#include "game/battle_panel_record.h"
#include "game/battle_position_lookup.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_resolution_record.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/class_field_lookups.h"
#include "game/combat_evaluator.h"
#include "game/combat_selector.h"
#include "game/loader_scene.h"

typedef float f32;

struct BattleUnit;

/* Each retail copy transfers five 16-byte groups: the full 0x50 bytes. */
typedef struct { u32 words[20]; } LocalCopy;

/* Retail clears six words beside the 80-byte work copy. The sentinel walk
 * retains that layout; a bound on all runtime program lengths is not inferred. */
typedef struct {
    union {
        LocalCopy copy;
        Func001F0E64Record record;
        Func001F197CState evaluator;
    } state;
    s32 buffer[6];
} LocalData;

typedef union {
    u8 bytes[128];
    u16 halves[64];
    s32 words[32];
} LocalPacket;

typedef struct ResolutionObject {
    u8 *first_primary_child;
    u8 unknown04[0x1C];
    u16 hp;
    u8 unknown22[0x12];
    u8 alignment;
    u8 unknown35[0xB];
    u32 battle_flags;
    u8 unknown44[4];
    int primary_class_id;
    int secondary_class_id;
    u8 unknown50[4];
    int formation_column;
    int formation_row;
    u8 unknown5C[0xC];
    int target_actor_index;
    int actions_used;
    int action_limit;
    u8 unknown74[4];
    u8 action_kind;
    u8 unknown79[3];
    u32 action_id;
    int field80;
    int field84;
    int field88;
    int field8C;
    int field90;
    int scheduled_time;
    u8 unknown98[0x60];
} ResolutionObject;

typedef struct ResolutionPointers { ResolutionObject *values[3]; } ResolutionPointers;

typedef struct StateBlock { int words[4]; } StateBlock;

typedef struct ResolutionRecord { u8 bytes[5]; } ResolutionRecord;

typedef struct InputRecord { u8 bytes[16]; } InputRecord;

/* This overlay retains the observed adjacent work/list storage. The evaluator
   clears six words but its terminated output has no established universal bound.
   The word view preserves writes into subsequent observed work fields. */
typedef union ResolutionTail {
    int words[50];
    struct {
        int evaluator[6];
        int selectedTimes[3];
        u8 unknown24[4];
        u8 mode;
        u8 unknown29[7];
        ResolutionPointers temporaryList;
        u8 unknown3C[4];
        int out0;
        int out1;
        int out2;
        int out3;
        u8 modifier;
        u8 unknown51[7];
        int selectedIds[4];
        int ids[12];
        int flags[12];
    } fields;
} ResolutionTail;

typedef struct ResolutionScratch {
    u8 raw[3];
    u8 unknown03[5];
    ResolutionPointers selectedList;
    u8 unknown14[4];
    ResolutionRecord records[3];
    u8 unknown27;
    ResolutionDescriptor descriptor;
    union {
        StateBlock blocks[5];
        Func001F0E64Record record;
        Func001F197CState evaluator;
    } copiedState;
    ResolutionTail tail;
} ResolutionScratch;

typedef struct A9CObject {
    u8 *primary_children[3];
    u8 unknown0C[0x3C];
    int primary_class_id;
    int secondary_class_id;
    u8 unknown50[7];
    u8 formation_column_low;
    u8 unknown58[3];
    u8 formation_row_low;
    int world_x;
    u8 unknown60[4];
    int world_z;
    int target_actor_index;
    int actions_used;
    int action_limit;
    u8 unknown74[8];
    u32 action_id;
    u8 unknown80[4];
    int field84;
    int field88;
    int field8C;
    u8 unknown90[4];
    int scheduled_time;
} A9CObject;

typedef struct A9CStateBlock { int words[4]; } A9CStateBlock;

/* Preserve the observed output/state adjacency, including evaluator writes
 * into the copied state. The 8-byte clear does not prove an output bound;
 * behavior beyond these 88 observed bytes remains a data-domain question. */
typedef union A9CWork {
    int words[22];
    struct {
        int output[2];
        union {
            A9CStateBlock blocks[5];
            Func001F0E64Record record;
            Panel1F panel;
            Func001F197CState evaluator;
        } state;
    } fields;
} A9CWork;

/* The side routines keep their existing object interface. The copy
 * initializes the complete roster record held by this object. */
typedef struct SideObject {
    BattleRosterRecord roster;
} SideObject;

typedef struct DispatchObject {
    u8 unknown00[0x20];
    u16 hp;
    u8 unknown22[0x26];
    int primary_class_id;
    int secondary_class_id;
    u8 unknown50[4];
    int formation_column;
    int formation_row;
    u8 unknown5C[0x1C];
    u8 action_kind;
    u8 unknown79[3];
    u32 action_id;
    u8 unknown80[0x14];
    int scheduled_time;
    u8 unknown98[0x60];
} DispatchObject;

/* Observed byte/list offsets: A8, B0, B8 and E8; gap bytes are unconsumed. */
typedef struct DispatchLists {
    u8 modifier;
    u8 unknown01[7];
    int single[2];
    int ids[12];
    int flags[12];
} DispatchLists;

struct Opt1F;

/* Retail byte access at 0x801CE8F8; the original data ASM owns its storage. */
extern u8 D_801CE8F8;
extern InputRecord g_battle_action_table[];
extern const ResolutionPointers D_801F6C74;
/* The ten accessed words span both existing original data owners. */
extern const float D_801F68D0[];
extern u8 D_801939CC;

void *battle_roster_lookup_actor(unsigned int actor_index);
void func_0021D230(s32 actor, s32 start_time, void *event_flags, s32 arg3);
void func_0021D25C(s32 actor, s32 start_time, void *event_flags, s32 arg3, s32 arg4);
s32 func_002224F4(void);
s32 func_0022257C(void *actor, s32 start_time, s32 *event_flags);
s32 func_00239AA4(struct BattleUnit *actor, unsigned int battle_flags);
s32 func_0020C24C(void *);
s32 func_0020C284(void *);
s32 func_0020D444(s32, s32);
void func_0021D200(s32, s32, void *);
void func_0021D28C(s32, s32, void *, s32, s32, s32);
s32 func_0002CBCC(void);
void func_0021D2C0(s32, s32, void *, s32, s32, s32, s32);
void func_0021D784(void *record);
void func_0021D7A8(void *record);
void func_0021D7CC(void *record);
unsigned int func_00022e60(void);
s32 equipment_get_element(s32);
s32 func_00201798(s32, s32, s32, s32);
s32 func_0020BFE4(void);
u16 battle_actor_find_weapon(void *);
s32 battle_roster_find_actor_index(void *);
int battle_compute_alignment_delta(BattleRosterRecord *, BattleRosterRecord *);
int battle_compute_physical_attack_power(BattleRosterRecord *, BattleRosterRecord *);
int battle_compute_evasion_power(BattleRosterRecord *);
int battle_compute_hit_chance(BattleRosterRecord *, BattleRosterRecord *, int, int);
int battle_find_triggered_class_change(BattleRosterRecord *, int);
void memset_00023780(void *, s32);
int rand(void);
s32 equipment_get_inflict_flags(s32);
s32 class_get_row_attack_id(s32, s32, s32);
s32 func_0020144C(u8);
u8 func_002014C4(u32);
s32 battle_formation_row_to_world_x(s32);
u8 battle_formation_row_to_rank(s32);
void func_0021D334(s32, s32, void *, s32, s32, s32, s32, s32, s32);
void battle_target_to_formation_pos(s32, s32 *, s32 *);
s32 attack_get_category(s32);
u8 attack_resolve_effective_category(u8 *, s32, s32, s32, u8, u16, u16, u16, u16);
s32 func_0020C120(void *);
s32 battle_actor_can_trigger_persuasion(void *);
void func_00023780(void *, u32);
int func_0020C364(int);
int func_0020F8DC(void);
int battle_choose_best_pattern_target(int, int, int, int);
u8 func_002397D4(ResolutionRecord *, u32, u8 *);
int battle_count_legion_support_soldiers(int);
u8 class_get_front_row_attack_id(int, int);
void func_002101DC(void *, int, int, int (*)(const void *, const void *));
int func_0020BF6C(void);
void func_0021D1CC(int, int);
void battle_load_lookup_tables(void);
void battle_free_lookup_tables(void);
struct Opt1F *func_001F21A4(int);
int func_0020BF7C(void);
/* The getter produces a full zero-extended word, as declared by its existing callers. */
    extern int func_0020BF8C(void);
int func_0020F80C(void);
int battle_choose_legion_support_first_side(void);

int func_002331AC(const void *left_slot, const void *right_slot);

void battle_actor_schedule_defeat(void *actor, s32 start_time, u8 event_flags)
{
    s32 battle_flags;
    s32 result;
    s32 actor_index;
    BattleRosterRecord *other_actor;
    s32 duration;
    s32 end_time;
    s32 first_end_time;
    battle_flags = *(s32 *)((u8 *)actor + 0x40) & ~0x3E;
    ((BattleRosterRecord *)actor)->hp = 0;
    *(s32 *)((u8 *)actor + 0x40) = battle_flags | 1;
    result = func_002224F4();
    *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A) = result;
    actor_index = 0;
    if ((u16)result != 0) {
        do {
            other_actor = battle_roster_lookup_actor(actor_index);
            result = battle_actor_is_absent_or_has_flag_0(other_actor);
            actor_index++;
            if (result == 0) {
                other_actor->actions_used = other_actor->action_limit;
            }
        } while (actor_index < 20);
        if (func_00239AA4(actor, *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A)) != 0) {
            func_0021D25C(0x1D, start_time, actor, 0xFF, 0x24);
            first_end_time = start_time + func_0022257C((u8 *)((BattleRosterRecord *)actor)->primary_children[0] + 0x44, 0x24, 0);
            if (((BattleRosterRecord *)actor)->scheduled_time < first_end_time) {
                ((BattleRosterRecord *)actor)->scheduled_time = first_end_time;
            }
            return;
        }
    }
    duration = func_0022257C((u8 *)((BattleRosterRecord *)actor)->primary_children[0] + 0x44, 0x1D, 0);
    if (battle_actor_secondary_class_is_45_to_48(actor) != 0 && (event_flags & 0x10)) {
        func_0021D230(0x30, start_time, actor, 0xFF);
        func_0021D230(0x31, start_time + duration, actor, 0xFF);
    } else {
        func_0021D230(0x13, start_time, actor, 0xFF);
        func_0021D230(0x14, start_time + duration, actor, 0xFF);
    }
    end_time = start_time + duration;
    if (((BattleRosterRecord *)actor)->scheduled_time < end_time) {
        ((BattleRosterRecord *)actor)->scheduled_time = end_time;
    }
}

static void battle_actor_shift_back_row(void *record)
{
    u32 index;
    s32 mode;
    u8 *cursor;
    u8 *entry;

    mode = battle_actor_is_side_zero(record);
    index = 0;
    if (mode != 0) {
        ((BattleRosterRecord *)record)->formation_row += 1;
        *(s32 *)((u8 *)record + 0x5C) += 0x26;
        cursor = record;
        do {
            entry = *(u8 **)cursor;
            index++;
            if (entry != 0) {
                *(u16 *)(entry + 0x1C) += 0x26;
                entry = *(u8 **)cursor;
                *(u16 *)(entry + 0x28) = *(u16 *)(entry + 0x1C);
            }
            cursor += 4;
        } while (index < 3);
    } else {
        ((BattleRosterRecord *)record)->formation_row -= 1;
        *(s32 *)((u8 *)record + 0x5C) -= 0x26;
        cursor = record;
        do {
            entry = *(u8 **)cursor;
            index++;
            if (entry != 0) {
                *(u16 *)(entry + 0x1C) -= 0x26;
                entry = *(u8 **)cursor;
                *(u16 *)(entry + 0x28) = *(u16 *)(entry + 0x1C);
            }
            cursor += 4;
        } while (index < 3);
    }
}

static s32 battle_actor_can_shift_back_row(void *record)
{
    s32 forward58, back58;
    s32 field54, field58, result, predicate;
    void *entry;
    result = 1;
    if (func_0020C24C(record) != 0) {
        return 0;
    }
    if (*(u8 *)0x801936E0 != 0) {
        return 0;
    }
    if (battle_actor_is_side_zero(record) != 0) {
        forward58 = ((BattleRosterRecord *)record)->formation_row;
        if (forward58 == 8) {
            result = 0;
            goto done;
        }
        if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, forward58 + 1)) == 0) {
            result = 0;
            goto done;
        }
        if (func_0020C284(record) != 0) {
            result = battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, ((BattleRosterRecord *)record)->formation_row + 2)) != 0;
            if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column + 1, ((BattleRosterRecord *)record)->formation_row + 2)) == 0) result = 0;
            if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column - 1, ((BattleRosterRecord *)record)->formation_row + 2)) == 0) result = 0;
            goto done;
        }
        entry = battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, ((BattleRosterRecord *)record)->formation_row + 2);
        if (battle_actor_is_absent_or_has_flag_0(entry) == 0) {
            result = func_0020C284(entry) == 0;
        }
        entry = battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column + 1, ((BattleRosterRecord *)record)->formation_row + 2);
        if (battle_actor_is_absent_or_has_flag_0(entry) == 0) {
            result &= 0 - (func_0020C284(entry) == 0);
        }
        field54 = ((BattleRosterRecord *)record)->formation_column;
        field58 = ((BattleRosterRecord *)record)->formation_row;
        field54--;
        field58 += 2;
        goto final_neighbor;
    }
    back58 = ((BattleRosterRecord *)record)->formation_row;
    if (back58 == 0) {
        result = 0;
        goto done;
    }
    if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, back58 - 1)) == 0) {
        result = 0;
        goto done;
    }
    if (func_0020C284(record) != 0) {
        result = battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, ((BattleRosterRecord *)record)->formation_row - 2)) != 0;
        if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column + 1, ((BattleRosterRecord *)record)->formation_row - 2)) == 0) result = 0;
        if (battle_actor_is_absent_or_has_flag_0(battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column - 1, ((BattleRosterRecord *)record)->formation_row - 2)) == 0) result = 0;
        goto done;
    }
    entry = battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column, ((BattleRosterRecord *)record)->formation_row - 2);
    if (battle_actor_is_absent_or_has_flag_0(entry) == 0) {
        result = func_0020C284(entry) == 0;
    }
    entry = battle_roster_find_actor_at_position(((BattleRosterRecord *)record)->formation_column + 1, ((BattleRosterRecord *)record)->formation_row - 2);
    if (battle_actor_is_absent_or_has_flag_0(entry) == 0) {
        result &= 0 - (func_0020C284(entry) == 0);
    }
    field54 = ((BattleRosterRecord *)record)->formation_column;
    field58 = ((BattleRosterRecord *)record)->formation_row;
    field54--;
    field58 -= 2;
final_neighbor:
    entry = battle_roster_find_actor_at_position(field54, field58);
    if (battle_actor_is_absent_or_has_flag_0(entry) == 0) {
        predicate = func_0020C284(entry) == 0;
        result = result & (0 - predicate);
    }
done:
    return result;
}

static void func_0022A7B8(void *record, s32 unused1, s32 field94, s32 amount, s32 unused4, s32 adjust)
{
    s32 result;
    s32 first;
    s32 second;
    s32 mask;
    s32 clearIndex;
    u8 *cursor;
    s32 remaining;
    s32 updated;
    BattleRosterRecord *entry;
    if (battle_actor_secondary_class_is_one(record) != 0) {
        remaining = ((BattleRosterRecord *)record)->hp;
        if (amount >= remaining) {
            clearIndex = 0;
            do {
                ((s32 *)record)[clearIndex] = 0;
                ((s32 *)record)[clearIndex + 3] = 0;
                clearIndex++;
            } while (clearIndex < 3);
            ((BattleRosterRecord *)record)->hp = 0;
            ((BattleRosterRecord *)record)->scheduled_time = field94;
            *(s32 *)((u8 *)record + 0x40) = (*(s32 *)((u8 *)record + 0x40) & ~0x3E) | 1;
            return;
        }
        /* Retail calls twice and reloads both fields between the calls. */
        first = func_0020D444(remaining - amount, ((BattleRosterRecord *)record)->max_hp);
        second = func_0020D444(((BattleRosterRecord *)record)->hp - amount, ((BattleRosterRecord *)record)->max_hp);
        remaining = 0;
        if (second != first) {
            mask = ((1 << second) - 1) ^ ((1 << first) - 1);
            cursor = record;
            do {
                result = (mask >> remaining) & 1;
                remaining++;
                if (result) {
                    *(s32 *)cursor = 0;
                    *(s32 *)(cursor + 0xC) = 0;
                }
                cursor += 4;
            } while ((u32)remaining < 3);
        }
        updated = ((BattleRosterRecord *)record)->hp - amount;
        goto store_remaining;
    }
    mask = ((BattleRosterRecord *)record)->hp;
    if (amount < mask) {
        updated = mask - amount;
store_remaining:
        ((BattleRosterRecord *)record)->hp = updated;
        if (adjust != 0) {
            battle_actor_shift_back_row(record);
        }
        ((BattleRosterRecord *)record)->scheduled_time = field94;
        return;
    }
    ((BattleRosterRecord *)record)->hp = 0;
    ((BattleRosterRecord *)record)->scheduled_time = field94;
    *(s32 *)((u8 *)record + 0x40) = (*(s32 *)((u8 *)record + 0x40) & ~0x3E) | 1;
    result = func_002224F4();
    *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A) = result;
    first = 0;
    if ((u16)result) {
        do {
            entry = battle_roster_lookup_actor(first);
            result = battle_actor_is_absent_or_has_flag_0(entry);
            first++;
            if (result == 0) {
                entry->actions_used = entry->action_limit;
            }
        } while (first < 20);
    }
}

static void func_0022A964(void *record, s32 initial_time, s32 mode, s32 parameter, u8 flags) {
    s32 event_code;
    u32 sample0;
    u32 sample1;
    s32 next_time;
    s32 scan_result;
    s32 index;
    s32 time;
    s32 mode_bits;
    s32 scan_mask;
    u32 field30;
    BattleRosterRecord *entry;
    time = initial_time;
    if (battle_actor_has_flag_1(record) == 0) {
        event_code = 0x12;
        if (mode != 0) {
            event_code = 0xD;
        }
        func_0021D230(event_code, time, record, 0xFF);
        time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, ((0 - (mode == 0)) & 0x1A) | 0x12, 0);
    } else {
        func_0021D200(0x2C, time, record);
    }
    if (mode != 0) {
        if (battle_actor_has_flag_2(record) != 0) {
            if (battle_actor_has_flag_3(record) == 0) {
                if (battle_actor_has_flag_1(record) == 0) {
                    field30 = ((BattleRosterRecord *)record)->luck;
                    sample0 = func_0002CBCC();
                    sample1 = func_0002CBCC();
                    if (field30 >= (u32) ((((sample0 << 0x12) & 0x0C000000) | (sample1 << 0xF) | func_0002CBCC()) % 100)) {
                        func_0021D230(0x26, time, record, 0xFF);
                        *(s32 *)((u8 *)record + 0x40) = (*(s32 *)((u8 *)record + 0x40) & ~4);
                        time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x23, 0);
                        if (battle_actor_has_flag_4(record) != 0) {
                            func_0021D230(0x27, time, record, 0xFF);
                        }
                    }
                }
            }
        }
    }
    mode_bits = flags & 0xE;
    if (mode_bits != 0) {
        if (flags & 8) {
            if (battle_actor_has_flag_1(record) == 0) {
                func_0021D230(0x23, time, record, 0xFF);
                time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x26, 0);
                time += 0x16;
                func_0021D200(0x2C, time, record);
                *(s32 *)((u8 *)record + 0x40) = ((*(s32 *)((u8 *)record + 0x40) & ~0x1C) | 2);
                if (((BattleRosterRecord *)record)->scheduled_time < time) {
                    ((BattleRosterRecord *)record)->scheduled_time = time;
                }
                scan_mask = func_002224F4();
                *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A) = scan_mask;
                if (scan_mask & 0xFFFF) {
                    index = 0;
                    do {
                        entry = battle_roster_lookup_actor(index);
                        scan_result = battle_actor_is_absent_or_has_flag_0(entry);
                        index += 1;
                        if (scan_result == 0) {
                            entry->actions_used = entry->action_limit;
                        }
                    } while (index < 0x14);
                    if (func_00239AA4(record, *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A)) != 0) {
                        func_0021D25C(0x1D, time, record, 0xFF, 0x24);
                        next_time = time + func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x24, 0);
                        if (((BattleRosterRecord *)record)->scheduled_time < next_time) {
                            ((BattleRosterRecord *)record)->scheduled_time = next_time;
                        }
                    }
                }
            } else {
                goto default_path;
            }
        } else if (flags & 4) {
            if ((battle_actor_has_flag_1(record) == 0) && (battle_actor_has_flag_3(record) == 0)) {
                func_0021D28C(0x1A, time, record, 0xFF, time + 0x64, parameter & 0xFF);
                time = time + func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x20, 0);
                *(s32 *)((u8 *)record + 0x40) = ((*(s32 *)((u8 *)record + 0x40) & ~0x14) | 8);
                if (((BattleRosterRecord *)record)->scheduled_time < time) {
                    ((BattleRosterRecord *)record)->scheduled_time = time;
                }
            } else {
                goto default_path;
            }
        } else if ((flags & 2) && (battle_actor_has_flag_1(record) == 0) && (battle_actor_has_flag_3(record) == 0) && (battle_actor_has_flag_2(record) == 0)) {
            func_0021D230(0x25, time, record, 0xFF);
            time = time + func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x22, 0);
            *(s32 *)((u8 *)record + 0x40) = ((*(s32 *)((u8 *)record + 0x40) & ~0x10) | 4);
            if (((BattleRosterRecord *)record)->scheduled_time < time) {
                ((BattleRosterRecord *)record)->scheduled_time = time;
            }
        } else {
            goto default_path;
        }
    } else {
default_path:
        if (battle_actor_has_flag_1(record) == 0) {
            if (battle_actor_has_flag_3(record) != 0) {
                func_0021D25C(0x1D, time, record, 0xFF, 0x20);
                time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x20, 0);
            } else if (battle_actor_has_flag_2(record) != 0) {
                func_0021D25C(0x1D, time, record, 0xFF, 0x22);
                time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x22, 0);
            }
        }
        if (((BattleRosterRecord *)record)->scheduled_time < time) {
            ((BattleRosterRecord *)record)->scheduled_time = time;
        }
    }
}

static void battle_actor_schedule_damage(void *record, s32 offset, s32 time, s32 amount, s32 parameter, u8 flags, s32 mode, s32 adjust) {
    s32 event_code;
    s32 changed_bits;
    s32 first_count;
    s32 second_count;
    s32 next_time;
    s32 bit;
    s32 delta;
    u16 field20;
    u16 current20;
    u32 index;
    u8 *cursor;

    if (battle_actor_has_flag_1(record) == 0) {
        delta = func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, ((0 - (mode == 0)) & 0x19) | 0x11, 0) + offset;
        if (mode != 0) {
            if (adjust == 0) {
                event_code = 0xC;
                goto emit_event;
            }
            goto adjust_record;
        }
        event_code = 0x10;
        goto emit_event;
    }
    delta = 6;
    if (adjust != 0) {
adjust_record:
        func_0021D2C0(0x32, time, record, 0xFF, amount >> 8, amount & 0xFF, parameter);
        battle_actor_shift_back_row(record);
    } else {
        event_code = 0xC;
emit_event:
        func_0021D2C0(event_code, time, record, 0xFF, amount >> 8, amount & 0xFF, parameter);
    }
    if (battle_actor_secondary_class_is_one(record) != 0) {
        field20 = ((BattleRosterRecord *)record)->hp;
        if (amount >= (s32) field20) {
            goto zero_remaining;
        }
        first_count = func_0020D444(field20 - amount, ((BattleRosterRecord *)record)->max_hp);
        second_count = func_0020D444(((BattleRosterRecord *)record)->hp, ((BattleRosterRecord *)record)->max_hp);
        ((BattleRosterRecord *)record)->hp = (((BattleRosterRecord *)record)->hp - amount);
        if (second_count != first_count) {
            changed_bits = ((1 << second_count) - 1) ^ ((1 << first_count) - 1);
            func_0021D230(0x13, time + delta, record, changed_bits);
            delta += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x1D, 0);
            func_0021D230(0x15, time + delta, record, changed_bits);
            index = 0;
            cursor = record;
            do {
                bit = (changed_bits >> index) & 1;
                index += 1;
                if (bit) {
                    *(s32 *)((u8 *)cursor + 0) = 0;
                    *(s32 *)((u8 *)cursor + 0xC) = 0;
                }
                cursor += 4;
            } while (index < 3U);
            next_time = time + delta;
            if (((BattleRosterRecord *)record)->scheduled_time < next_time) {
                ((BattleRosterRecord *)record)->scheduled_time = next_time;
            }
        }
        if (first_count != 0) {
            parameter &= 0xFF;
            time += delta;
            func_0022A964(record, time, mode, parameter, flags);
        }
    } else {
        current20 = ((BattleRosterRecord *)record)->hp;
        if (amount < (s32) current20) {
            ((BattleRosterRecord *)record)->hp = (current20 - amount);
            time += delta;
            func_0022A964(record, time, mode, parameter & 0xFF, flags);
            return;
        }
zero_remaining:
        time += delta;
        battle_actor_schedule_defeat(record, time, flags);
    }
}

static void func_0022B06C(void *record, u8 *state)
{
    s32 result;
    s32 index;
    s32 flags;
    if (battle_actor_is_absent_or_has_flag_0(record) != 0 && *state != 7) {
        *state = 0;
        return;
    }
    switch (*state) {
    case 3:
        if (battle_actor_has_flag_1(record) != 0) {
            *state = 0;
            break;
        }
        *(s32 *)((u8 *)record + 0x40) |= 2;
        result = func_002224F4();
        *(u16 *)((u8 *)*(void **)0x801CE8BC + 0x606A) = result;
        index = 0;
        if ((u16)result != 0) {
            for (;;) {
                record = battle_roster_lookup_actor(index);
                result = battle_actor_is_absent_or_has_flag_0(record);
                index++;
                if (result == 0) {
                    ((BattleRosterRecord *)record)->actions_used = ((BattleRosterRecord *)record)->action_limit;
                }
                if (index >= 20) {
                    break;
                }
            }
        }
        break;
    case 8:
        flags = *(s32 *)((u8 *)record + 0x40);
        if (flags & 0xA) {
            *state = 0;
            break;
        }
        *(s32 *)((u8 *)record + 0x40) = flags | 8;
        break;
    case 4:
        flags = *(s32 *)((u8 *)record + 0x40);
        if (flags & 0xE) {
            *state = 0;
            break;
        }
        *(s32 *)((u8 *)record + 0x40) = flags | 4;
        break;
    case 10:
        flags = *(s32 *)((u8 *)record + 0x40);
        if (flags & 0x1E) {
            *state = 0;
            break;
        }
        result = flags | 0x10;
        goto store_flags;
    case 5:
        func_0021D784(record);
        break;
    case 6:
        func_0021D7A8(record);
        break;
    case 11:
        flags = *(s32 *)((u8 *)record + 0x40);
        if (!(flags & 0x3E)) {
            goto clear;
        }
        result = flags & ~0x3E;
store_flags:
        *(s32 *)((u8 *)record + 0x40) = result;
        func_0021D7CC(record);
        break;
    case 7:
        if (battle_actor_secondary_class_is_45_to_48(record) != 0) {
            break;
        }
        /* Otherwise share the state reset with case 2. */
    case 2:
clear:
        *state = 0;
        break;
    }
}

s32 func_0022B1F4(BattleRosterRecord *sourceWords, s32 *outWord)
{
    LocalData data;
    u32 actionByte;
    s32 *last;
    s32 missMask;
    u32 earlyLoaded, defaultLoaded, loaded;
    s32 *outputWord;
    s32 entryCount;
    s32 anim_duration;
    s32 return_duration;
    s32 window_start;
    s32 window_end;
    u8 weapon_element;
    u8 target_col;
    u8 target_row;
    u8 secondary_class_change;
    s32 is_critical;
    s32 damage_amount;
    u8 *hit_scan_ptr;
    s32 art_mode;
    s32 miss_fx_id;
    BattleRosterRecord *target_actor;
    s32 target_sched_time;
    s32 min_start_time;
    s32 weapon_id;
    s32 evade_end_time;
    s32 idle_art_id;
    s32 attacker_accuracy;
    u32 rand_hi;
    s32 special_start_time;
    s32 last_hit_time;
    s32 multi_accuracy;
    s32 action_base_time;
    s32 miss_base_time;
    s32 evade_recover_time;
    s32 step_anim_time;
    u32 rand_mid;
    s32 can_guard;
    s32 start_time;
    s32 hit_react_duration;
    s32 attack_begin_time;
    s32 child_record_ptr;
    s32 move_child_ptr;
    s32 target_index;
    s32 attack_art_id;
    s32 eval_duration;
    s32 target_child_ptr;
    s32 recovery_delta;
    s32 hit_offset;
    s32 status_end_time;
    s32 target_end_time;
    s32 active_window;
    s32 next_out_time;
    s32 fx_end_time;
    s32 recover_anim_id;
    /* The three-record walk and buffer walk reuse this real index. */
    s32 index;
    s32 multi_hit_count;
    s32 approach_time;
    s32 result_flag;
    s32 sched_time;
    s32 early_sched_time;
    s32 recordWord6C;
    s32 fx_duration;
    s32 idle_sched_time;
    s32 crit_bonus;
    u32 multi_hit_chance;
    u32 hit_flag;
    u32 clamped_attack_time;
    u32 clamped_early_time;
    u32 clamped_idle_time;
    u8 action_category;
    u32 alignment_delta;

    outputWord = outWord;
    secondary_class_change = 0;
    action_category = (*(u8 *)((s8 *)((((*(s32 *)((s8 *)(sourceWords) + (0x7C))) * 0x10) + 0x80190000)) + (-0x557E)));
    memset_00023780(&data.buffer[0], 0x18);
    approach_time = 0;
    /* Zero before use, after buffer/offset initialization. This order retains
     * the original entry stores under the pinned compiler. */
    return_duration = 0;
    target_index = func_00233ED4(sourceWords);
    (*(s32 *)((s8 *)(sourceWords) + (0x68))) = target_index;
    if (target_index < 0) {
        early_sched_time = (sourceWords->scheduled_time);
        min_start_time = *outputWord;
        if (early_sched_time < min_start_time) {
            early_sched_time = min_start_time;
        }
        earlyLoaded = *(u32 *)0x801CE8C0;
        (sourceWords->scheduled_time) = early_sched_time;
        earlyLoaded = *(u32 *)(earlyLoaded + 0x828);
        if (earlyLoaded < (u32)early_sched_time) {
            clamped_early_time = (u32)early_sched_time;
        } else {
            clamped_early_time = earlyLoaded;
        }
        (sourceWords->scheduled_time) = (s32)clamped_early_time;
        func_0021D200(0x1C, (s32)clamped_early_time, sourceWords);
        recordWord6C = (sourceWords->actions_used);
        next_out_time = (sourceWords->scheduled_time);
        recordWord6C += 1;
        (sourceWords->actions_used) = recordWord6C;
        *outputWord = next_out_time;
        return 0;
    } else if (action_category == 0) {
        start_time = *outputWord;
        idle_sched_time = (sourceWords->scheduled_time);
        start_time = start_time & ((s32)~start_time >> 0x1F);
        if (start_time < idle_sched_time) {
            start_time = idle_sched_time;
        }
        if (idle_sched_time < start_time) {
            idle_sched_time = start_time;
        }
        defaultLoaded = *(u32 *)0x801CE8C0;
        (sourceWords->scheduled_time) = idle_sched_time;
        defaultLoaded = *(u32 *)(defaultLoaded + 0x828);
        if (defaultLoaded < (u32)idle_sched_time) {
            clamped_idle_time = (u32)idle_sched_time;
        } else {
            clamped_idle_time = defaultLoaded;
        }
        (sourceWords->scheduled_time) = (s32)clamped_idle_time;
        func_0021D200(0x1C, (s32)clamped_idle_time, sourceWords);
        start_time = (sourceWords->scheduled_time);
        (sourceWords->actions_used) = (s32)((sourceWords->actions_used) + 1);
        if (func_0020BFE4() != 0) {
            child_record_ptr = (*(s32 *)((s8 *)(sourceWords) + (0)));
            data.state.copy = *(LocalCopy *)(child_record_ptr + 0x44);
            idle_art_id = func_00201798((sourceWords->primary_class_id.word), (sourceWords->secondary_class_id.word), (*(s32 *)((s8 *)(sourceWords) + (0x7C))), 0) & 0xFF;
            func_001F0E64(&data.state.record, idle_art_id);
            anim_duration = func_001F197C(sourceWords, &data.state.evaluator, 0);
            func_0021D25C(0x1D, start_time, sourceWords, 0xFF, idle_art_id);
        } else {
            anim_duration = 0xA;
        }
        if (func_0020BFE4() == 0) {
            func_0021D28C(0x36, start_time, sourceWords, 0xE, 0, (*(s32 *)((s8 *)(sourceWords) + (0x7C))));
        }
        (*(s32 *)((s8 *)(sourceWords) + (0x88))) = anim_duration;
        (*(s32 *)((s8 *)(sourceWords) + (0x84))) = 0;
        (*(s32 *)((s8 *)(sourceWords) + (0x8C))) = 0;
        (sourceWords->scheduled_time) = (s32)(start_time + anim_duration);
        next_out_time = start_time + (*(s32 *)((s8 *)(sourceWords) + (0x88)));
        *outputWord = next_out_time;
        return 1;
    } else {
        target_actor = battle_roster_lookup_actor(target_index);
        target_col = (*(u8 *)((s8 *)(target_actor) + (0x57)));
        target_row = (*(u8 *)((s8 *)(target_actor) + (0x5B)));
        if (func_0020BFE4() != 0) {
            approach_time = func_0022222C(sourceWords, target_actor, (*(s32 *)((s8 *)(sourceWords) + (0x5C))), (*(s32 *)((s8 *)(sourceWords) + (0x64))));
            if (battle_actor_secondary_class_is_71_or_72(sourceWords) != 0) {
                approach_time -= 0xF;
            }
        }
        sched_time = (sourceWords->scheduled_time);
        start_time = *outputWord - approach_time;
        start_time = start_time & ((s32)~start_time >> 0x1F);
        if (start_time < sched_time) {
            start_time = sched_time;
        }
        target_sched_time = (*(s32 *)((s8 *)(target_actor) + (0x94)));
        if ((start_time + approach_time) < target_sched_time) {
            start_time = target_sched_time - approach_time;
        }
        if (sched_time < start_time) {
            sched_time = start_time;
        }
        loaded = *(u32 *)0x801CE8C0;
        (sourceWords->scheduled_time) = sched_time;
        loaded = *(u32 *)(loaded + 0x828);
        if (loaded < (u32)sched_time) {
            clamped_attack_time = (u32)sched_time;
        } else {
            clamped_attack_time = loaded;
        }
        (sourceWords->scheduled_time) = (s32)clamped_attack_time;
        func_0021D200(0x1C, (s32)clamped_attack_time, sourceWords);
        start_time = (sourceWords->scheduled_time);
        (sourceWords->actions_used) = (s32)((sourceWords->actions_used) + 1);
        if (func_0020BFE4() != 0) {
            if (battle_actor_secondary_class_is_one(sourceWords) != 0) {
                func_0021D28C(3, start_time, sourceWords, 0xFF, (*(s32 *)((s8 *)(sourceWords) + (0x68))), 5);
            } else {
                func_0021D28C(2, start_time, sourceWords, 0xFF, (*(s32 *)((s8 *)(sourceWords) + (0x68))), 5);
            }
            if (class_get_movement_type(sourceWords->primary_class_id.bytes.low,
                                        sourceWords->secondary_class_id.bytes.low) != 1) {
                move_child_ptr = (*(s32 *)((s8 *)(sourceWords) + (0)));
                data.state.copy = *(LocalCopy *)(move_child_ptr + 0x44);
                func_001F0E64(&data.state.record, 6);
                step_anim_time = func_001F197C(sourceWords, &data.state.evaluator, 0);
                func_0021D25C(5, start_time + approach_time, sourceWords, 0xFF, 6);
                approach_time += step_anim_time;
            }
        }
        attacker_accuracy = func_002361EC(sourceWords);
        hit_flag = battle_compute_hit_chance(sourceWords, target_actor, attacker_accuracy, battle_compute_evasion_power(target_actor));
        rand_hi = rand();
        rand_mid = rand();
        hit_flag = (u32)((((rand_hi << 0x12) & 0x0C000000) | (rand_mid << 0xF) | rand()) % 100) < hit_flag;
        data.state.copy = *(LocalCopy *)((u8 *)sourceWords->primary_children[0] + 0x44);
        art_mode = 0;
        if (hit_flag == 0) {
            if (func_00201584((*(s32 *)((s8 *)(target_actor) + (0x48))), (*(s32 *)((s8 *)(target_actor) + (0x4C)))) & 0xFF) {
                art_mode = 2;
            } else {
                art_mode = 1;
            }
        }
        attack_art_id = func_00201798((sourceWords->primary_class_id.word), (sourceWords->secondary_class_id.word), (*(s32 *)((s8 *)(sourceWords) + (0x7C))), art_mode);
        func_001F0E64(&data.state.record, attack_art_id & 0xFF);
        eval_duration = func_001F197C(sourceWords, &data.state.evaluator, &data.buffer[0]);
        entryCount = 0;
        anim_duration = eval_duration;
        if (data.buffer[0] >= 0) {
            hit_scan_ptr = (u8 *)&data;
            do {
                hit_scan_ptr += 4;
                entryCount += 1;
            } while ((*(s32 *)((s8 *)(hit_scan_ptr) + (0x50))) >= 0);
        }
        if (func_0020BFE4() != 0) {
            if (battle_actor_secondary_class_is_71_or_72(sourceWords) != 0) {
                func_0021D200(0x22, start_time + approach_time, sourceWords);
                approach_time += 5;
                special_start_time = start_time + approach_time;
                func_0021D28C(0x21, special_start_time, sourceWords, 0xFF, attack_art_id & 0xFF, (*(s32 *)((s8 *)(sourceWords) + (0x68))));
                func_0021D25C(5, special_start_time + data.buffer[0], sourceWords, 0xFF, 0xFF);
            } else {
                if (hit_flag != 0) {
                    func_0021D28C(6, start_time + approach_time, sourceWords, 0xFF, attack_art_id & 0xFF, (*(s32 *)((s8 *)(sourceWords) + (0x7C))));
                } else {
                    func_0021D28C(7, start_time + approach_time, sourceWords, 0xFF, attack_art_id & 0xFF, (*(s32 *)((s8 *)(sourceWords) + (0x7C))));
                }
            }
        } else {
            if (hit_flag != 0) {
                func_0021D28C(6, start_time + approach_time, sourceWords, 0, 0, (*(s32 *)((s8 *)(sourceWords) + (0x7C))));
            } else {
                func_0021D28C(7, start_time + approach_time, sourceWords, 0, 0, (*(s32 *)((s8 *)(sourceWords) + (0x7C))));
            }
            anim_duration = 0xF;
            data.buffer[0] = 0xA;
        }
        attack_begin_time = start_time + approach_time;
        window_start = attack_begin_time;
        window_end = attack_begin_time + anim_duration;
        weapon_id = battle_actor_find_weapon(sourceWords) & 0xFFFF;
        if (weapon_id != 0) {
            weapon_element = equipment_get_element(weapon_id);
        } else {
            weapon_element = 0;
        }
        last_hit_time = start_time + approach_time + data.buffer[entryCount - 1];
        if (hit_flag != 0) {
            func_0021D230(0x3E, last_hit_time, sourceWords, weapon_element);
            if (func_0020BFE4() != 0) {
                func_0021D2C0(0x17, last_hit_time, 0, 0x5D, (s32)weapon_element, battle_roster_find_actor_index(sourceWords), (*(s32 *)((s8 *)(sourceWords) + (0x68))));
            }
            if (last_hit_time < window_start) {
                window_start = last_hit_time;
            }
            if (func_0020BFE4() != 0) {
                fx_duration = 0x19;
            } else {
                fx_duration = 5;
            }
            fx_end_time = fx_duration + last_hit_time;
            if (window_end < fx_end_time) {
                window_end = fx_end_time;
            }
        } else if (func_00201584((*(s32 *)((s8 *)(target_actor) + (0x48))), (*(s32 *)((s8 *)(target_actor) + (0x4C)))) & 0xFF) {
            if (battle_actor_is_side_one(target_actor) != 0) {
                miss_fx_id = 0x60;
            } else {
                miss_fx_id = 0x5F;
            }
            if (func_0020BFE4() != 0) {
                func_0021D2C0(0x17, last_hit_time, 0, miss_fx_id, (s32)weapon_element, battle_roster_find_actor_index(sourceWords), (*(s32 *)((s8 *)(sourceWords) + (0x68))));
            }
            if (last_hit_time < window_start) {
                window_start = last_hit_time;
            }
            missMask = 0xF;
            if (func_0020BFE4() == 0) missMask = 0;
            missMask |= 5;
            fx_end_time = last_hit_time + missMask;
            if (window_end < fx_end_time) {
                window_end = fx_end_time;
            }
        }
        multi_hit_count = 0;
        if (hit_flag != 0) {
            is_critical = battle_actor_roll_luck_advantage(sourceWords, target_actor);
            if (battle_actor_secondary_class_is_one(sourceWords) != 0) {
                index = 0;
                do {
                    if (sourceWords->primary_children[index] != 0) {
                        multi_accuracy = func_002361EC(sourceWords);
                        multi_hit_chance = battle_compute_hit_chance(sourceWords, target_actor, multi_accuracy, battle_compute_evasion_power(target_actor));
                        multi_hit_count += ((s32)func_00022e60() % 100) < (s32)multi_hit_chance;
                    }
                    index += 1;
                } while ((u32)index < 3U);
                damage_amount = battle_compute_attack_amount(sourceWords, target_actor, (f32)(s32)((f32)battle_compute_physical_attack_power(sourceWords, target_actor) * (*(f32 *)((s8 *)(((multi_hit_count * 4) + 0x801F0000)) + (0x68D0)))), 0, 0, 0);
            } else {
                damage_amount = battle_resolve_single_attack_amount(sourceWords, target_actor, 0, 0, 0);
            }
            hit_react_duration = func_0022257C((u8 *)target_actor->primary_children[0] + 0x44, 0x11, 0);
            for (index = 0; index < entryCount - 1; index++) {
                if (battle_actor_has_flag_1(target_actor) != 0) {
                    func_0021D230(0x2D, start_time + approach_time + data.buffer[index], target_actor, 0xFFU);
                } else {
                    func_0021D25C(0x1D, start_time + approach_time + data.buffer[index], target_actor, 0xFF, 0x11);
                    {
                        s32 nextWord = data.buffer[index + 1];
                        hit_offset = data.buffer[index];
                        if (hit_react_duration < (nextWord - hit_offset)) {
                            func_0021D25C(0x1D, start_time + approach_time + hit_offset + hit_react_duration, target_actor, 0xFF, 0x12);
                        }
                    }
                }
            }
            if (is_critical != 0) {
                if (func_0020BFE4() != 0) {
                    func_0021D200(0x33, (start_time + approach_time + data.buffer[entryCount - 1]) - 0xA, target_actor);
                }
                func_0021D25C(0x34, start_time + approach_time + data.buffer[entryCount - 1], target_actor, 0xFF, (s32)weapon_element);
                damage_amount *= 2;
            }
            if (weapon_element == 2) {
                secondary_class_change = battle_find_triggered_class_change(target_actor, 2);
            }
            actionByte = weapon_element;
            {
                /* Keep the actual copy-tail base local to this block. Folding
                 * it into the index expression changes the call delay slots. */
                s32 *copyTailBase = (s32 *)((u8 *)&data + 76);
                last = copyTailBase + entryCount;
            }
            hit_flag = func_00237890(sourceWords, target_actor);
            if (is_critical != 0) {
                crit_bonus = battle_actor_can_shift_back_row(target_actor);
            } else {
                crit_bonus = 0;
            }
            action_base_time = start_time + approach_time;
            battle_actor_schedule_damage(target_actor, 0, action_base_time + *last, damage_amount, actionByte, hit_flag & 0xFF, 1, crit_bonus);
            if ((battle_actor_is_absent_or_has_flag_0(target_actor) != 0) && (battle_actor_is_side_zero(sourceWords) != 0) && (battle_actor_secondary_class_is_one(sourceWords) == 0)) {
                alignment_delta = battle_compute_alignment_delta(sourceWords, target_actor);
                if (alignment_delta != 0) {
                    (sourceWords->alignment) = (u8)((sourceWords->alignment) + alignment_delta);
                    func_0021D230(0x3F, action_base_time + anim_duration, sourceWords, alignment_delta);
                }
            }
            if ((secondary_class_change != 0) && (battle_actor_is_absent_or_has_flag_0(target_actor) == 0) && (battle_actor_has_flag_1(target_actor) == 0)) {
                func_0023431C(target_actor, start_time + approach_time + data.buffer[entryCount - 1], secondary_class_change);
                status_end_time = (*(s32 *)((s8 *)(target_actor) + (0x94)));
                if (window_end < status_end_time) {
                    window_end = status_end_time;
                    goto hit_bound_update;
                }
                goto after_bound_update;
            }
/* Keep the genuine hit and terminal joins separate. The pinned compiler
 * merges their tail after reload allocation; an early goto changes the later
 * spill registers and prevents the publication stores from merging. */
hit_bound_update:
            target_end_time = (*(s32 *)((s8 *)(target_actor) + (0x94)));
            if (window_end < target_end_time) {
                window_end = target_end_time;
            }
            goto after_bound_update;
        } else {
            can_guard = func_00201584((*(s32 *)((s8 *)(target_actor) + (0x48))), (*(s32 *)((s8 *)(target_actor) + (0x4C)))) & 0xFF;
            data.state.copy = *(LocalCopy *)((u8 *)target_actor->primary_children[0] + 0x44);
            func_001F0E64(&data.state.record, ((0 - (can_guard == 0)) & 0x17) | 0x15);
            hit_flag = func_001F197C(target_actor, &data.state.evaluator, 0);
            miss_base_time = start_time + approach_time;
            func_0021D230(0xE, miss_base_time + data.buffer[0], target_actor, 0xFFU);
            target_child_ptr = (*(s32 *)((s8 *)(target_actor) + (0)));
            evade_recover_time = miss_base_time + data.buffer[entryCount - 1] + hit_flag;
            data.state.copy = *(LocalCopy *)(target_child_ptr + 0x44);
            recover_anim_id = 0x18;
            if (can_guard != 0) {
                recover_anim_id = 0x16;
            }
            func_001F0E64(&data.state.record, recover_anim_id);
            step_anim_time = func_001F197C(target_actor, &data.state.evaluator, 0);
            func_0021D230(0xF, evade_recover_time, target_actor, 0xFFU);
            hit_flag += step_anim_time;
            evade_end_time = evade_recover_time + hit_flag;
            if ((*(s32 *)((s8 *)(target_actor) + (0x94))) < evade_end_time) {
                (*(s32 *)((s8 *)(target_actor) + (0x94))) = evade_end_time;
            }
block_149:
            target_end_time = (*(s32 *)((s8 *)(target_actor) + (0x94)));
            if (window_end < target_end_time) {
                window_end = target_end_time;
            }
        }
after_bound_update:
        if (func_0020BFE4() != 0) {
            return_duration = func_002223E0(sourceWords, target_actor, target_col, target_row, (*(s32 *)((s8 *)(sourceWords) + (0x5C))), (*(s32 *)((s8 *)(sourceWords) + (0x64))));
            func_0021D25C(8, start_time + approach_time + anim_duration, sourceWords, 0xFF,
                          ((sourceWords->secondary_class_id.word) == 0x4A) ? 7 : 0xB);
            func_0021D25C(9, start_time + approach_time + anim_duration + return_duration, sourceWords, 0xFF, 0xC);
        }
        (*(s32 *)((s8 *)(sourceWords) + (0x84))) = approach_time;
        active_window = window_end - window_start;
        (*(s32 *)((s8 *)(sourceWords) + (0x88))) = active_window;
        recovery_delta = (anim_duration + return_duration) - active_window;
        (*(s32 *)((s8 *)(sourceWords) + (0x8C))) = recovery_delta;
        if (recovery_delta < 0) {
            (*(s32 *)((s8 *)(sourceWords) + (0x8C))) = 0;
        }
        result_flag = 1;
        (sourceWords->scheduled_time) = (s32)(start_time + approach_time + anim_duration + return_duration);
        next_out_time = start_time + (*(s32 *)((s8 *)(sourceWords) + (0x84))) + (*(s32 *)((s8 *)(sourceWords) + (0x88)));
    }
    *outputWord = next_out_time;
    return 1;
}

static s32 func_0022BFF8(void *record, s32 *out_time) {
    s32 buffer[6];
    s32 *time_out;
    s32 first_time;
    s32 end_time;
    s32 duration;
    u16 selector_id;
    s32 secondary_result;
    s32 tail_end, tail_pre, tail_first, tail_duration, tail_last, result;
    u8 *bridge_data;
    s32 action_byte;
    u32 loaded;
    u32 early_loaded;
    s32 event_selector;
    s32 early_input_time;
    s32 target_time3;
    s32 source_value;
    u32 sample0;
    s32 source_code0;
    s32 source_code1;
    s32 source_code2;
    u32 sample1;
    s32 value;
    s32 stream_code;
    s32 target58_0;
    s32 target_index;
    s32 increment;
    s32 target58_1;
    s32 record_time1;
    s32 record58_0;
    s32 target_time2;
    s32 record58_1;
    s32 record_time0;
    s32 target_time0;
    s32 secondary_selector;
    s32 bridge_selector;
    s32 offset;
    s32 distance;
    s32 time;
    s32 field_code;
    s32 aux_value;
    s32 record_time2;
    s32 code_byte;
    s32 early_record_time;
    s32 adjust;
    u32 check_value;
    register u32 latest_time;
    register u32 early_latest_time;
    BattleRosterRecord *target;
    aux_value = 0;
    time_out = out_time;
    secondary_result = 0;
    memset_00023780(buffer, 0x18);
    target_index = func_00233F38(record);
    *(s32 *)((u8 *)record + 0x68) = target_index;
    if (target_index < 0) {
        early_record_time = ((BattleRosterRecord *)record)->scheduled_time;
        early_input_time = *time_out;
        if (early_record_time < early_input_time) {
            early_record_time = early_input_time;
        }
        early_loaded = *(u32 *)0x801CE8C0;
        ((BattleRosterRecord *)record)->scheduled_time = early_record_time;
        early_loaded = *(u32 *)(early_loaded + 0x828);
        if (early_loaded < (u32)early_record_time) early_latest_time = early_record_time;
        else early_latest_time = early_loaded;
        ((BattleRosterRecord *)record)->scheduled_time = early_latest_time;
        func_0021D200(0x1C, (s32) early_latest_time, record);
        ((BattleRosterRecord *)record)->actions_used = (((BattleRosterRecord *)record)->actions_used + 1);
        *time_out = ((BattleRosterRecord *)record)->scheduled_time;
        return 0;
    }
    target = battle_roster_lookup_actor(target_index);
    stream_code = func_00201798(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, *(s32 *)((u8 *)record + 0x7C), 0) & 0xFF;
    duration = func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, stream_code, buffer);
    if (func_0020BFE4() != 0) {
        record_time0 = ((BattleRosterRecord *)record)->scheduled_time;
        time = *time_out - buffer[0];
        time = time & ((s32) ~time >> 0x1F);
        if (time < record_time0) {
            time = record_time0;
        }
        target_time0 = target->scheduled_time;
        if ((time + buffer[0]) < target_time0) {
            time = target_time0 - buffer[0];
        }
    } else {
        time = *time_out;
        record_time1 = ((BattleRosterRecord *)record)->scheduled_time;
        time = time & ((s32) ~time >> 0x1F);
        if (time < record_time1) {
            time = record_time1;
        }
    }
    selector_id = battle_actor_find_weapon(record);
    field_code = 0;
    if (selector_id != 0) {
        field_code = equipment_get_element(selector_id);
    }
    record_time2 = ((BattleRosterRecord *)record)->scheduled_time;
    if (record_time2 < time) {
        record_time2 = time;
    }
    loaded = *(u32 *)0x801CE8C0;
    ((BattleRosterRecord *)record)->scheduled_time = record_time2;
    loaded = *(u32 *)(loaded + 0x828);
    if (loaded < (u32)record_time2) latest_time = record_time2;
    else latest_time = loaded;
    ((BattleRosterRecord *)record)->scheduled_time = latest_time;
    func_0021D200(0x1C, (s32) latest_time, record);
    time = ((BattleRosterRecord *)record)->scheduled_time;
    ((BattleRosterRecord *)record)->actions_used = (((BattleRosterRecord *)record)->actions_used + 1);
    source_value = func_002361EC(record);
    check_value = battle_compute_hit_chance(record, target,  source_value,  battle_compute_evasion_power(target));
    sample0 = rand();
    sample1 = rand();
    check_value = (u32) ((((sample0 << 0x12) & 0x0C000000) | (sample1 << 0xF) | rand()) % 100) < check_value;
    func_0021D230(0x3E, time, record, field_code & 0xFF);
    if (func_0020BFE4() != 0) {
        func_0021D28C(6, time, record, 0xFF, stream_code, *(s32 *)((u8 *)record + 0x7C));
    } else {
        func_0021D28C(6, time, record, 0, 0, *(s32 *)((u8 *)record + 0x7C));
        duration = 0xF;
        buffer[0] = 0xA;
    }
    end_time = time + duration;
    first_time = time + buffer[0];
    if (func_0020BFE4() != 0) {
        source_code0 = battle_roster_find_actor_index(record);
        func_0021D2C0(0x17, time + buffer[0], 0, 0x5E, field_code & 0xFF, source_code0, battle_roster_find_actor_index(target));
    }
    value = battle_resolve_single_attack_amount(record, target, 0, 0, 0);
    if (check_value != 0) {
        if (func_0020BFE4() != 0) {
            record58_0 = ((BattleRosterRecord *)record)->formation_row;
            target58_0 = target->formation_row;
            distance = record58_0 - target58_0;
            if (distance <= 0) {
                distance = target58_0 - record58_0;
            }
        } else { distance = 0; }
        check_value = battle_actor_roll_luck_advantage(record, target);
        if (check_value != 0) {
            if (func_0020BFE4() != 0) {
                func_0021D200(0x33, (time + buffer[0] + distance) - 0xA, target);
            }
            func_0021D25C(0x34, time + buffer[0] + distance, target, 0xFF, field_code & 0xFF);
            value *= 2;
        }
        if (selector_id != 0) {
            aux_value = equipment_get_inflict_flags(selector_id);
        }
        code_byte = field_code & 0xFF;
        if (code_byte == 2) {
            secondary_selector = 2;
        } else {
            secondary_selector = 0 - ((aux_value & 0xFF) != 8);
        }
        if (secondary_selector != -1) {
            secondary_result = battle_find_triggered_class_change(target,  secondary_selector);
        }
        aux_value = 0;
        if (secondary_result == 0) {
            aux_value = func_00237890(record, target);
        }
        action_byte = field_code & 0xFF;
        if (check_value != 0) {
            adjust = battle_actor_can_shift_back_row(target);
        } else {
            adjust = 0;
        }
        battle_actor_schedule_damage(target, 0, time + buffer[0] + distance, value, action_byte, aux_value & 0xFF, 1, adjust);
        if (func_0020BFE4() != 0) {
            source_code1 = battle_roster_find_actor_index(record);
            func_0021D2C0(0x17, (time + buffer[0] + distance) - 3, 0, 0x5D, field_code & 0xFF, source_code1, battle_roster_find_actor_index(target));
        }
        if ((battle_actor_is_absent_or_has_flag_0(target) != 0) && (battle_actor_is_side_zero(record) != 0) && (battle_actor_secondary_class_is_one(record) == 0)) {
            increment = battle_compute_alignment_delta(record, target);
            if (increment != 0) {
                ((BattleRosterRecord *)record)->alignment = (((BattleRosterRecord *)record)->alignment + increment);
                func_0021D230(0x3F, time + buffer[0] + distance, record, increment);
            }
        }
        if ((secondary_result != 0) && (battle_actor_is_absent_or_has_flag_0(target) == 0) && (battle_actor_has_flag_1(target) == 0)) {
            func_0023431C(target, time + buffer[0] + distance, secondary_result);
            target_time2 = target->scheduled_time;
            if (end_time < target_time2) {
                end_time = target_time2;
                goto merge_end_time;
            }
        } else {
            goto merge_end_time;
        }
    } else {
        aux_value = func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF;
        if (func_0020BFE4() != 0) {
            record58_1 = ((BattleRosterRecord *)record)->formation_row;
            target58_1 = target->formation_row;
            offset = record58_1 - target58_1;
            if (offset <= 0) {
                offset = target58_1 - record58_1;
            }
        } else { offset = 4; }
        offset = offset - ((func_00201584(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word) & 0xFF) ? 4 : 3);
        check_value = time + buffer[0] + offset;
        func_0021D230(0xE, check_value, target, 0xFF);
        value = func_0022257C((u8 *)target->primary_children[0] + 0x44, ((0 - (aux_value == 0)) & 0x17) | 0x15, 0);
        if ((func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF) && (func_0020BFE4() != 0)) {
            if (battle_actor_is_side_one(target) != 0) {
                event_selector = 0x60;
            } else { event_selector = 0x5F; }
            source_code2 = battle_roster_find_actor_index(record);
            func_0021D2C0(0x17, check_value, 0, event_selector, field_code & 0xFF, source_code2, battle_roster_find_actor_index(target));
        }
        func_0021D230(0xF, check_value + value, target, 0xFF);
        bridge_data = (u8 *)target->primary_children[0] + 0x44;
        bridge_selector = 0x18;
        if (aux_value != 0) {
            bridge_selector = 0x16;
        }
        value += func_0022257C(bridge_data, bridge_selector, 0);
        target->scheduled_time = check_value + value;
merge_end_time:
        target_time3 = target->scheduled_time;
        if (end_time < target_time3) {
            end_time = target_time3;
        }
    }
    tail_end = end_time - first_time;
    tail_pre = buffer[0];
    *(s32 *)((u8 *)record + 0x88) = tail_end;
    /* These accesses retain the three retail post-store field reloads. */
    tail_duration = *(volatile s32 *)((u8 *)record + 0x88);
    *(s32 *)((u8 *)record + 0x84) = tail_pre;
    tail_first = *(volatile s32 *)((u8 *)record + 0x84);
    tail_last = *(volatile s32 *)((u8 *)record + 0x88);
    result = 1;
    *(s32 *)((u8 *)record + 0x8C) = 0;
    ((BattleRosterRecord *)record)->scheduled_time = time + tail_duration;
    *time_out = time + tail_first + tail_last;
    return result;
}

static s32 func_0022C78C(void *record, s32 *out_time) {
    union {
        LocalCopy copy;
        Func001F0E64Record record;
        Func001F197CState evaluator;
    } local;
    s32 local_buffer[6];
    s32 * time_out;
    s32 local_duration;
    s32 local_returnDuration;
    s32 local_start;
    s32 buffer_add;
    u8 local_field57;
    u8 local_field5B;
    s32 local_effect;
    s32 local_hit;
    s32 action_byte, event_time, field57, field5B, tail84, tail88;
    s32 mode0;
    s32 mode1;
    s32 event_selector;
    s32 target_time0;
    s32 early_input_time;
    s32 stream_code1;
    s32 code_byte;
    s32 time0;
    s32 selector0;
    s32 duration0;
    s32 time1;
    s32 source_value;
    u32 sample0;
    s32 time2;
    s32 event_start;
    s32 time3;
    s32 time4;
    s32 time5;
    u32 sample1;
    s32 field_code;
    s32 offset;
    s32 stream_code0;
    s32 target_index;
    s32 increment;
    s32 tail_duration;

    s32 target_time1;
    s32 end_delta;
    s32 secondary_selector;
    s32 bridge_selector;
    s32 aux_value;
    s32 time;
    s32 end_time;
    s32 record_time;
    s32 early_record_time;
    s32 event_delta;
    s32 candidate_end_time, miss_mask;
    s32 adjust;
    u32 check_value;
    u32 loaded, early_loaded, allocation_value;
    register u32 latest_time;
    register u32 early_latest_time;
    void *entry0;
    void *entry1;
    BattleRosterRecord *target;
    time = 0;
    time_out = out_time;
    local_effect = 0;
    local_returnDuration = 0;
    memset_00023780(local_buffer, 0x18);
    target_index = func_00233ED4(record);
    *(s32 *)((u8 *)record + 0x68) = target_index;
    if (target_index < 0) {
        early_record_time = ((BattleRosterRecord *)record)->scheduled_time;
        early_input_time = *time_out;
        if (early_record_time < early_input_time) {
            early_record_time = early_input_time;
        }
        early_loaded = *(u32 *)0x801CE8C0;
        ((BattleRosterRecord *)record)->scheduled_time = early_record_time;
        early_loaded = *(u32 *)(early_loaded + 0x828);
        if (early_loaded < (u32)early_record_time) early_latest_time = early_record_time;
        else early_latest_time = early_loaded;
        ((BattleRosterRecord *)record)->scheduled_time = early_latest_time;
        func_0021D200(0x1C, (s32) early_latest_time, record);
        ((BattleRosterRecord *)record)->actions_used = (((BattleRosterRecord *)record)->actions_used + 1);
        *time_out = ((BattleRosterRecord *)record)->scheduled_time;
        return 0;
    }
    target = battle_roster_lookup_actor(target_index);
    local_field57 = *(u8 *)((u8 *)target + 0x57);
    local_field5B = *(u8 *)((u8 *)target + 0x5B);
    source_value = func_002361EC(record);
    check_value = battle_compute_hit_chance(record, target,  source_value,  battle_compute_evasion_power(target));
    sample0 = rand();
    sample1 = rand();
    check_value = (u32) ((((sample0 << 0x12) & 0x0C000000) | (sample1 << 0xF) | rand()) % 100) < check_value;
    local.copy = *(LocalCopy *)((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44);
    mode0 = 0;
    if (check_value == 0) {
        if (func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF) {
            mode0 = 2;
        } else {
            mode0 = 1;
        }
    }
    stream_code0 = func_00201798(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, *(s32 *)((u8 *)record + 0x7C), mode0);
    func_001F0E64(&local.record, stream_code0 & 0xFF);
    func_001F197C(record, &local.evaluator, local_buffer);
    if (func_0020BFE4() != 0) {
        entry0 = ((BattleRosterRecord *)record)->primary_children[1];
        time = func_0022222C(record, target, *(s16 *)((u8 *)entry0 + 0x1C), *(s16 *)((u8 *)entry0 + 0x20));
    } else {
        local_buffer[0] = 0;
    }
    offset = time + local_buffer[0];
    record_time = *time_out;
    time = record_time - offset;
    if (time < 0) time = 0;
    record_time = ((BattleRosterRecord *)record)->scheduled_time;
    if (time < record_time) {
        time = record_time;
    }
    target_time0 = target->scheduled_time;
    if ((time + offset) < target_time0) {
        time = target_time0 - offset;
    }
    if (record_time < time) {
        record_time = time;
    }
    loaded = *(u32 *)0x801CE8C0;
    ((BattleRosterRecord *)record)->scheduled_time = record_time;
    loaded = *(u32 *)(loaded + 0x828);
    if (loaded < (u32)record_time) latest_time = record_time;
    else latest_time = loaded;
    ((BattleRosterRecord *)record)->scheduled_time = latest_time;
    func_0021D200(0x1C, (s32) latest_time, record);
    time = ((BattleRosterRecord *)record)->scheduled_time;
    ((BattleRosterRecord *)record)->actions_used = (((BattleRosterRecord *)record)->actions_used + 1);
    if (func_0020BFE4() != 0) {
        func_0021D25C(0x1D, time, record, 1, stream_code0 & 0xFF);
        func_0021D25C(0x1D, time, record, 2, 7);
        func_0021D28C(2, time + local_buffer[0], record, 2, *(s32 *)((u8 *)record + 0x68), 5);
    }
    entry1 = ((BattleRosterRecord *)record)->primary_children[1];
    local.copy = *(LocalCopy *)((u8 *)((BattleRosterRecord *)record)->primary_children[1] + 0x44);
    mode1 = 0;
    if (check_value == 0) {
        if (func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF) {
            mode1 = 2;
        } else {
            mode1 = 1;
        }
    }
    time2 = time + offset;
    stream_code1 = func_00201798(((BattleRosterRecord *)record)->primary_class_id.word, ((BattleRosterRecord *)record)->secondary_class_id.word, *(s32 *)((u8 *)record + 0x7C), mode1) & 0xFF;
    func_001F0E64(&local.record, stream_code1);
    local_duration = func_001F197C(record, &local.evaluator, local_buffer);
    if (func_0020BFE4() != 0) {
        if (check_value != 0) {
            func_0021D28C(6, time2, record, 2, stream_code1, *(s32 *)((u8 *)record + 0x7C));
        } else {
            func_0021D28C(7, time2, record, 2, stream_code1, *(s32 *)((u8 *)record + 0x7C));
        }
    } else {
        if (check_value != 0) {
            func_0021D28C(6, time2, record, 0, 0, *(s32 *)((u8 *)record + 0x7C));
        } else {
            func_0021D28C(7, time2, record, 0, 0, *(s32 *)((u8 *)record + 0x7C));
        }
        local_duration = 0x14;
        local_buffer[0] = 0xF;
    }
    field_code = equipment_get_element(battle_actor_find_weapon(record) & 0xFFFF);
    buffer_add = local_buffer[0];
    end_time = time2;
    end_time += local_duration;
    /* Unsigned negation/subtraction retains the word-sized sum and pinned
     * GCC operand order. Direct sums commute the addu at retail +0x450. */
    buffer_add = (s32)(0U - (u32)buffer_add);
    buffer_add = (s32)((u32)time2 - (u32)buffer_add);
    event_start = buffer_add - 5;
    local_start = time2;
    if (check_value != 0) {
        code_byte = field_code & 0xFF;
        /* Pinned GCC allocation: the equivalent simpler form changes retail
         * register allocation (15 native word differences). */
        allocation_value = (u32)code_byte | (u32)event_start;
        code_byte = allocation_value & (u32)code_byte;
        func_0021D230(0x3E, time, record, code_byte);
        if (func_0020BFE4() != 0) {
            func_0021D2C0(0x17, event_start, 0, 0x5D, code_byte, battle_roster_find_actor_index(record), *(s32 *)((u8 *)record + 0x68));
        }
        if (event_start < local_start) {
            local_start = event_start;
        }
        if (func_0020BFE4() != 0) {
            event_delta = 0x19;
        } else {
            event_delta = 5;
        }
        candidate_end_time = event_delta + event_start;
        goto merge_event_end;
    }
    if (func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF) {
        if (battle_actor_is_side_one(target) != 0) {
            event_selector = 0x60;
        } else {
            event_selector = 0x5F;
        }
        if (func_0020BFE4() != 0) {
            func_0021D2C0(0x17, event_start, 0, event_selector, field_code & 0xFF, battle_roster_find_actor_index(record), *(s32 *)((u8 *)record + 0x68));
        }
        if (event_start < local_start) {
            local_start = event_start;
        }
        miss_mask = 0xF;
        if (func_0020BFE4() == 0) miss_mask = 0;
        miss_mask |= 5;
        candidate_end_time = event_start + miss_mask;
merge_event_end:
        if (end_time < candidate_end_time) {
            end_time = candidate_end_time;
        }
    }
    if (check_value != 0) {
        local_hit = battle_actor_roll_luck_advantage(record, target);
        check_value = battle_resolve_single_attack_amount(record, target, 0, 0, 0);
        if (local_hit != 0) {
            if (func_0020BFE4() != 0) {
                func_0021D200(0x33, (time + offset + local_buffer[0]) - 0xA, target);
            }
            func_0021D25C(0x34, time + offset + local_buffer[0], target, 0xFF, field_code & 0xFF);
            check_value *= 2;
        }
        selector0 = equipment_get_inflict_flags(battle_actor_find_weapon(record) & 0xFFFF);
        if ((field_code & 0xFF) == 2) {
            secondary_selector = 2;
        } else {
            secondary_selector = 0 - ((selector0 & 0xFF) != 8);
        }
        if (secondary_selector != -1) {
            local_effect = battle_find_triggered_class_change(target,  secondary_selector);
        }
        aux_value = 0;
        if (local_effect == 0) {
            aux_value = func_00237890(record, target);
        }
        action_byte = field_code & 0xFF;
        if (local_hit != 0) {
            adjust = battle_actor_can_shift_back_row(target);
        } else {
            adjust = 0;
        }
        time0 = time + offset;
        /* Pinned GCC allocation: the equivalent simpler form changes retail
         * register allocation (42 native word differences). */
        allocation_value = check_value | (u32)end_time;
        check_value = allocation_value & check_value;
        battle_actor_schedule_damage(target, 0, time0 + local_buffer[0], check_value, action_byte, aux_value & 0xFF, 1, adjust);
        if ((battle_actor_is_absent_or_has_flag_0(target) != 0) && (battle_actor_is_side_zero(record) != 0) && (battle_actor_secondary_class_is_one(record) == 0)) {
            increment = battle_compute_alignment_delta(record, target);
            if (increment != 0) {
                event_time = time0 + local_duration;
                ((BattleRosterRecord *)record)->alignment = (((BattleRosterRecord *)record)->alignment + increment);
                func_0021D230(0x3F, event_time, record, increment);
            }
        }
        if ((local_effect != 0) && (battle_actor_is_absent_or_has_flag_0(target) == 0) && (battle_actor_has_flag_1(target) == 0)) {
            func_0023431C(target, time + offset + local_duration, local_effect);
            goto merge_target_end;
        }
    } else {
        selector0 = func_00201584(target->primary_class_id.word, target->secondary_class_id.word) & 0xFF;
        time3 = time + offset + local_buffer[0];
        local.copy = *(LocalCopy *)((u8 *)target->primary_children[0] + 0x44);
        func_001F0E64(&local.record, ((0 - (selector0 == 0)) & 0x17) | 0x15);
        check_value = func_001F197C(target, &local.evaluator, 0);
        func_0021D230(0xE, time3, target, 0xFF);
        time4 = time3 + check_value;
        local.copy = *(LocalCopy *)((u8 *)target->primary_children[0] + 0x44);
        bridge_selector = 0x18;
        if (selector0 != 0) {
            bridge_selector = 0x16;
        }
        func_001F0E64(&local.record, bridge_selector);
        duration0 = func_001F197C(target, &local.evaluator, 0);
        func_0021D230(0xF, time4, target, 0xFF);
        check_value += duration0;
        candidate_end_time = time4 + check_value;
        if (target->scheduled_time < candidate_end_time) {
            target->scheduled_time = candidate_end_time;
        }
merge_target_end:
        target_time1 = target->scheduled_time;
        if (end_time < target_time1) {
            end_time = target_time1;
        }
    }
    time1 = time + offset;
    /* Pinned GCC allocation: the equivalent simpler form changes retail
     * register allocation (5 native word differences). */
    allocation_value = (u32)time1 | (u32)local_duration;
    time1 = allocation_value & (u32)time1;
    /* Pinned GCC allocation: the equivalent simpler form changes retail
     * register allocation (5 native word differences). */
    allocation_value = (u32)time1 | (u32)local_start;
    time1 = allocation_value & (u32)time1;
    time5 = time1 + local_duration;
    if (func_0020BFE4() != 0) {
        field57 = local_field57;
        field5B = local_field5B;
        local_returnDuration = func_002223E0(record, target, field57, field5B, (s32) (*(s16 *)((u8 *)(((BattleRosterRecord *)record)->primary_children[1]) + (0x1C))), (s32) (*(s16 *)((u8 *)(((BattleRosterRecord *)record)->primary_children[1]) + (0x20))));
        func_0021D25C(8, time5, record, 2, 0xB);
    }
    func_0021D25C(9, time5 + local_returnDuration, record, 2, 0xC);
    *(s32 *)((u8 *)record + 0x84) = offset;
    end_delta = end_time - local_start;
    *(s32 *)((u8 *)record + 0x88) = end_delta;
    tail_duration = (local_duration + local_returnDuration) - end_delta;
    *(s32 *)((u8 *)record + 0x8C) = tail_duration;
    if (tail_duration < 0) {
        *(s32 *)((u8 *)record + 0x8C) = 0;
    }
    tail84 = *(s32 *)((u8 *)record + 0x84);
    tail88 = *(s32 *)((u8 *)record + 0x88);
    time5 = local_returnDuration;
    ((BattleRosterRecord *)record)->scheduled_time = (time1 + local_duration + time5);
    *time_out = time + tail84 + tail88;
    return 1;
}

static s32 func_0022D14C(void *arg0, s32 *arg1)
{
    struct {
        LocalPacket packet;
        s32 buffer[6];
        void *excluded[6];
    } prefix;
    struct {
        s32 x0, y0, x1, y1;
        u8 value;
    } coords;
    s32 pair[2];
    s32 ids[12];
    s32 effects[12];
    s32 emitCode;
    s32 emitExtra;

    s32 *out_time_ptr;
    s32 effect_id;
    s32 start_time;
    s32 action_time;
    s32 anim_duration;
    s32 approach_time;
    s32 step_anim_time;
    s32 return_duration;
    s32 mid_x;
    s32 mid_z;
    s32 max_end_time;
    u8 cast_anim_id;
    u32 effect_amount;
    u8 element_id;
    s32 excluded_count;
    u8 has_target_slot;
    s32 retained_count;
    s32 class_change_id;
    s32 *packet_next_words;
    s32 element_arg;
    s32 *packet_words;
    s16 outcome_flags;
    s32 *target_word_ptr;
    s32 *sched_word_ptr;
    s32 *scan_word_ptr;
    s32 min_start_time;
    s32 actor_z;
    s32 actor_sched_time;
    s32 target_slot_id;
    s32 raw_target_slot;
    u32 rand_lo_qtr;
    s32 row_slot;
    s32 recoil_base_time;
    s32 emit_base_time;
    u32 rand_hi_excl;
    s32 row_attack_id;
    u32 rand_hi_dodge;
    u32 rand_hi_hit;
    u32 rand_hi_half;
    u32 rand_mid_excl;
    s32 excl_return_time;
    u32 rand_mid_dodge;
    u32 rand_mid_hit;
    u32 rand_mid_half;
    u32 rand_hi_qtr;
    u32 rand_mid_qtr;
    s32 hit_base_time;
    s32 halved_amount;
    s32 transform_class;
    s32 recoil_damage;
    s32 recoil_heal;
    s32 actor_end_time;
    s32 next_global_time;
    s32 src_x;
    s32 src_z;
    s32 step_dur;
    s32 target_end_time;
    s32 impact_time;
    s32 elapsed_window;
    s32 excl_end_time;
    s32 dst_x;
    s32 dst_z;
    s32 start_x;
    s32 adjusted_out_time;
    s32 clamped_out_time;
    s32 member_sched_time;
    s32 excl_sched_time;
    u8 effect_elem_byte;
    s32 dup_scan_idx;
    s32 dodge_time;
    s32 dup_count;
    s32 out_list_len;
    s32 delta_z;
    s32 class_change_mode;
    s32 finish_idx;
    s32 table_byte_off;
    s32 delta_x;
    s32 target_idx;
    s32 compact_idx;
    s32 mid_dx;
    s32 empty_sched_time;
    s32 final_sched_time;
    s32 apply_secondary;
    s32 target_hit;
    u16 *compact_acc_src;
    u16 *compact_dmg_src;
    u16 shifted_dmg;
    u32 hit_chance;
    u32 half_hp;
    u32 clamped_empty_time;
    u32 clamped_final_time;
    u8 *compact_flag_src;
    u8 *compact_flag_dst;
    u8 base_anim_id;
    u8 action_kind_val;
    u32 alignment_delta;
    u8 anim_flags;
    s32 raw_element;
    void *anim_entry;
    void *excluded_actor;
    void *pos_actor;
    void *target_half_ptr;
    BattleRosterRecord *filter_actor;
    void *finish_actor;
    void *stream_ctx_inc;
    void *stream_ctx_end;
    BattleRosterRecord *target_actor;
    BattleRosterRecord *sched_actor;

    out_time_ptr = arg1;
    anim_duration = 0;
    mid_x = 0;
    mid_z = 0;
    cast_anim_id = 0;
    effect_amount = 0;
    memset_00023780(&prefix.buffer[0], 0x18);
    effect_id = func_0020144C((*(u8 *)((s8 *)(arg0) + (0x7F)))) & 0xFF;
    excluded_count = 0;
    has_target_slot = 0;
    battle_build_action_target_packet((BattleDispatchDescriptor *)&prefix.packet, (*(u8 *)((s8 *)(arg0) + (0x7F))), (BattleRosterRecord *)arg0);
    raw_element = (*(u8 *)((s8 *)((((*(s32 *)((s8 *)(arg0) + (0x7C))) * 0x10) + 0x80190000)) + (-0x557F)));
    element_id = raw_element;
    target_actor = 0;
    return_duration = 0;
    step_anim_time = 0;
    approach_time = 0;
    max_end_time = 0;
    if ((u32)(raw_element - 9) < 6U) {
        switch (element_id) {
        case 11:
            element_id = 3;
            break;
        case 12:
            element_id = 4;
            break;
        case 9:
        case 13:
            element_id = 1;
            break;
        case 10:
        default:
            element_id = 2;
            break;
        }
    } else if (element_id == 8) {
        element_id = (u8)func_00233568(arg0);
    }
    if ((*(s32 *)((s8 *)(arg0) + (0x7C))) == 0x29) {
        retained_count = 0;
        excluded_count = 0;
        target_idx = 0;
        while (target_idx < prefix.packet.words[3]) {
            s32 *filterWordSource = prefix.packet.words + target_idx;
            filter_actor = battle_roster_lookup_actor(*(s32 *)((u8 *)filterWordSource + 0x10));
            if ((battle_actor_has_flag_1(filter_actor) != 0) || (battle_actor_has_flag_3(filter_actor) != 0) || (battle_actor_has_flag_2(filter_actor) != 0) || ((class_get_movement_type((filter_actor->primary_class_id.bytes.low), (filter_actor->secondary_class_id.bytes.low)) & 0xFF) != 1)) {
                u8 *retainedWord = (u8 *)prefix.packet.words + retained_count * 4;
                u8 *retainedHalf = (u8 *)prefix.packet.words + retained_count * 2;
                u8 *filterHalfSource = (u8 *)prefix.packet.words + target_idx * 2;
                *(s32 *)(retainedWord + 0x10) = *(s32 *)((u8 *)filterWordSource + 0x10);
                *(u16 *)(retainedHalf + 0x38) = *(u16 *)(filterHalfSource + 0x38);
                prefix.packet.bytes[retained_count + 86] = prefix.packet.bytes[target_idx + 86];
                retained_count += 1;
            } else {
                {
                    u8 *excludedSlot = (u8 *)prefix.packet.words + excluded_count * 4;
                    *(void **)(excludedSlot + 152) = filter_actor;
                }
                excluded_count += 1;
            }
            target_idx += 1;
        }
        prefix.packet.words[3] = retained_count;
    }
    if (prefix.packet.words[3] == 0) {
        if ((*(s32 *)((s8 *)(arg0) + (0x7C))) != 0x29) {
            empty_sched_time = (((BattleRosterRecord *)arg0)->scheduled_time);
            min_start_time = *out_time_ptr;
            if (empty_sched_time < min_start_time) {
                empty_sched_time = min_start_time;
            }
            {
                void *emptyStateContext = *(void **)0x801CE8C0;
                u32 emptyGlobalBound;
                (((BattleRosterRecord *)arg0)->scheduled_time) = empty_sched_time;
                emptyGlobalBound = *(u32 *)((s8 *)emptyStateContext + 0x828);
                clamped_empty_time = emptyGlobalBound < (u32)empty_sched_time
                    ? (u32)empty_sched_time : emptyGlobalBound;
            }
            (((BattleRosterRecord *)arg0)->scheduled_time) = (s32)clamped_empty_time;
            func_0021D200(0x1C, (s32)clamped_empty_time, arg0);
            (((BattleRosterRecord *)arg0)->actions_used) = (s32)((((BattleRosterRecord *)arg0)->actions_used) + 1);
            *out_time_ptr = (((BattleRosterRecord *)arg0)->scheduled_time);
            return 0;
        }
        goto block_32;
    }
block_32:
    battle_evaluate_combined_attack_amounts((BattleDispatchDescriptor *)&prefix.packet, (BattleRosterRecord *)arg0, (BattleRosterRecord *)0, (BattleRosterRecord *)0);
    if (func_0020BFE4() != 0) {
        if ((u32)((((BattleRosterRecord *)arg0)->action_kind) - 4) < 2U) {
            void *scanBase073C = *(void **)0x801D073C;
            prefix.buffer[0] = 0;
            cast_anim_id = 0;
            anim_duration = 0;
            if (*(u8 *)scanBase073C != 0) {
                table_byte_off = 0;
                do {
                    anim_entry = (void *)((u32)table_byte_off + (u32)scanBase073C);
                    if (((*(u8 *)((s8 *)(anim_entry) + (0))) == (*(s32 *)((s8 *)(arg0) + (0x7C)))) && ((*(u8 *)((s8 *)(anim_entry) + (1))) == (((BattleRosterRecord *)arg0)->secondary_class_id.word))) {
                        anim_flags = (*(u8 *)((s8 *)(anim_entry) + (2)));
                        base_anim_id = anim_flags & 0x3F;
                        cast_anim_id = base_anim_id;
                        if ((anim_flags & 0x80) && (func_0020D6F8(arg0, battle_roster_lookup_actor(prefix.packet.words[4])) == 0)) {
                            cast_anim_id = base_anim_id + 1;
                        }
                        if (((*(u8 *)((s8 *)(((void *)((u32)table_byte_off + (u32)*(void **)0x801D073C))) + (2))) & 0x40) && (func_0020D6F8(arg0, battle_roster_lookup_actor(prefix.packet.words[4])) != 0)) {
                            cast_anim_id += 1;
                        }
                        anim_duration = func_0022257C((void *)((*(s32 *)((s8 *)(arg0) + (0))) + 0x44), cast_anim_id, 0);
                        prefix.buffer[0] = (s32)(*(u8 *)((s8 *)(((void *)((u32)table_byte_off + (u32)*(void **)0x801D073C))) + (3)));
                    }
                    table_byte_off += 4;
                    scanBase073C = *(void **)0x801D073C;
                } while (*((u8 *)((u32)table_byte_off + (u32)scanBase073C)) != 0);
            }
        }
        if ((((BattleRosterRecord *)arg0)->action_kind) == 5) {
            if (func_0020C24C(arg0) == 0) {
                target_actor = battle_roster_lookup_actor(prefix.packet.words[4]);
                dst_x = (*(s32 *)((s8 *)(target_actor) + (0x5C)));
                src_x = (*(s32 *)((s8 *)(arg0) + (0x5C)));
                delta_x = dst_x - src_x;
                if (delta_x <= 0) {
                    delta_x = src_x - dst_x;
                }
                dst_z = (*(s32 *)((s8 *)(target_actor) + (0x64)));
                src_z = (*(s32 *)((s8 *)(arg0) + (0x64)));
                delta_z = dst_z - src_z;
                if (delta_z <= 0) {
                    delta_z = src_z - dst_z;
                }
                mid_x = battle_formation_row_to_world_x(
                    battle_actor_is_side_zero(arg0) != 0 ? 5 : 3);
                start_x = (*(s32 *)((s8 *)(arg0) + (0x5C)));
                mid_dx = mid_x - start_x;
                /* The real divide/store tails merge after reload in GCC 2.7.2.
                 * Their join keeps the predicate loads out of the divide block
                 * and preserves the required quotient reload in both Y arms. */
                if (mid_dx > 0) {
                    mid_z = (s32)(delta_z * mid_dx) / delta_x;
                } else {
                    mid_dx = start_x - mid_x;
                    mid_z = (s32)(delta_z * mid_dx) / delta_x;
                }
                actor_z = (*(s32 *)((s8 *)(arg0) + (0x64)));
                if ((target_actor->formation_column) < (((BattleRosterRecord *)arg0)->formation_column)) {
                    mid_z = actor_z - mid_z;
                } else {
                    mid_z += actor_z;
                }
                approach_time = func_00222190(arg0, (*(s32 *)((s8 *)(arg0) + (0x5C))), (*(s32 *)((s8 *)(arg0) + (0x64))), mid_x, mid_z);
                step_dur = func_0022257C((void *)((*(s32 *)((s8 *)(arg0) + (0))) + 0x44), 6U, 0);
                step_anim_time = step_dur;
                approach_time += step_dur;
            } else {
                goto block_65;
            }
        } else {
block_65:
            if ((((BattleRosterRecord *)arg0)->action_kind) == 3) {
                cast_anim_id = func_00201798((((BattleRosterRecord *)arg0)->primary_class_id.word), (((BattleRosterRecord *)arg0)->secondary_class_id.word), class_get_row_attack_id((((BattleRosterRecord *)arg0)->primary_class_id.bytes.low), (((BattleRosterRecord *)arg0)->secondary_class_id.bytes.low), battle_formation_row_to_rank((((BattleRosterRecord *)arg0)->formation_row)) & 0xFF) & 0xFF, 0);
                anim_duration = func_0022257C((void *)((*(s32 *)((s8 *)(arg0) + (0))) + 0x44), cast_anim_id, &prefix.buffer[0]);
            }
        }
    } else {
        prefix.buffer[0] = 5;
        approach_time = 0;
    }
    actor_sched_time = (((BattleRosterRecord *)arg0)->scheduled_time);
    adjusted_out_time = *out_time_ptr - (prefix.buffer[0] + approach_time);
    clamped_out_time = adjusted_out_time & ((s32)~adjusted_out_time >> 0x1F);
    start_time = clamped_out_time;
    if (clamped_out_time < actor_sched_time) {
        start_time = actor_sched_time;
    }
    target_idx = 0;
    if (target_idx < prefix.packet.words[3]) {
        sched_word_ptr = prefix.packet.words;
        do {
            target_slot_id = (*(s32 *)((s8 *)(sched_word_ptr) + (0x10)));
            if (target_slot_id < 0x14) {
                sched_actor = battle_roster_lookup_actor(target_slot_id);
            } else {
                battle_target_to_formation_pos(target_slot_id, &coords.x0, &coords.y0);
                sched_actor = battle_roster_find_actor_at_position(coords.x0, coords.y0);
            }
            member_sched_time = (sched_actor->scheduled_time);
            if (start_time < member_sched_time) {
                start_time = member_sched_time;
            }
            target_idx += 1;
            sched_word_ptr++;
        } while (target_idx < prefix.packet.words[3]);
    }
    final_sched_time = (((BattleRosterRecord *)arg0)->scheduled_time);
    if (final_sched_time < start_time) {
        final_sched_time = start_time;
    }
    {
        void *stateContext = *(void **)0x801CE8C0;
        u32 globalBound;
        (((BattleRosterRecord *)arg0)->scheduled_time) = final_sched_time;
        globalBound = *(u32 *)((s8 *)stateContext + 0x828);
        clamped_final_time = globalBound < (u32)final_sched_time
            ? (u32)final_sched_time : globalBound;
    }
    (((BattleRosterRecord *)arg0)->scheduled_time) = (s32)clamped_final_time;
    func_0021D200(0x1C, (s32)clamped_final_time, arg0);
    start_time = (((BattleRosterRecord *)arg0)->scheduled_time);
    action_time = start_time;
    (((BattleRosterRecord *)arg0)->actions_used) = (s32)((((BattleRosterRecord *)arg0)->actions_used) + 1);
    if ((((BattleRosterRecord *)arg0)->secondary_class_id.word) == 0xA4) {
        func_0021D230(0x3E, start_time, arg0, 8);
    } else {
        func_0021D230(0x3E, start_time, arg0, element_id);
    }
    if (func_0020BFE4() != 0) {
        s32 normalEmitCode;
        action_kind_val = (((BattleRosterRecord *)arg0)->action_kind);
        if (action_kind_val == 5) {
            /* Keep this local result separate across the real lookup call;
             * folding it into the persistent value changes retail registers. */
            s32 type5SumValue = start_time + approach_time;
            row_slot = battle_formation_row_to_rank((((BattleRosterRecord *)arg0)->formation_row)) & 0xFF;
            action_time = type5SumValue;
            row_attack_id = class_get_row_attack_id((((BattleRosterRecord *)arg0)->primary_class_id.bytes.low), (((BattleRosterRecord *)arg0)->secondary_class_id.bytes.low), row_slot);
            func_0021D28C(4, start_time, arg0, 0xFF, prefix.packet.words[4], (s32)action_kind_val);
            func_0021D25C(5, action_time - step_anim_time, arg0, 0xFF, 6);
            func_0021D2C0(0xB, action_time, arg0, 0xFF, row_attack_id & 0xFF, effect_id, cast_anim_id);
            goto event_b_done;
        }
        normalEmitCode = class_get_row_attack_id((((BattleRosterRecord *)arg0)->primary_class_id.bytes.low), (((BattleRosterRecord *)arg0)->secondary_class_id.bytes.low), battle_formation_row_to_rank((((BattleRosterRecord *)arg0)->formation_row)) & 0xFF) & 0xFF;
        emitExtra = cast_anim_id;
        func_0021D2C0(0xB, start_time, arg0, 0xFF, normalEmitCode, effect_id, emitExtra);
        if ((((BattleRosterRecord *)arg0)->primary_class_id.word) == 0x87) {
            func_0021D2C0(0xB, start_time, (u8 *)arg0 + 0xF8, 0xFF, normalEmitCode, effect_id, emitExtra);
        }
    } else {
        emitCode = class_get_row_attack_id((((BattleRosterRecord *)arg0)->primary_class_id.bytes.low), (((BattleRosterRecord *)arg0)->secondary_class_id.bytes.low), battle_formation_row_to_rank((((BattleRosterRecord *)arg0)->formation_row)) & 0xFF) & 0xFF;
        func_0021D2C0(0xB, start_time, arg0, 0, emitCode, effect_id, 0);
        if ((((BattleRosterRecord *)arg0)->primary_class_id.word) == 0x87) {
            func_0021D2C0(0xB, start_time, (u8 *)arg0 + 0xF8, 0, emitCode, effect_id, 0);
        }
    }
event_b_done:
    stream_ctx_inc = *(void **)0x801CE8C0;
    (*(u8 *)((s8 *)(stream_ctx_inc) + (0x823))) = (u8)((*(u8 *)((s8 *)(stream_ctx_inc) + (0x823))) + 1);
    raw_target_slot = (*(s32 *)((s8 *)(arg0) + (0x68)));
    start_time += 1;
    if (raw_target_slot >= 0x2F) {
        has_target_slot = 1;
    } else if (raw_target_slot >= 0x14) {
        battle_target_to_formation_pos(raw_target_slot, &coords.x1, &coords.y1);
        pos_actor = battle_roster_find_actor_at_position(coords.x1, coords.y1);
        if (battle_roster_lookup_actor(prefix.packet.words[4]) != pos_actor) {
            has_target_slot = 1;
        }
    }
    if (func_0020BFE4() != 0) {
        s32 excludedTimeBase;
        target_idx = 0;
        if (target_idx < excluded_count) {
            excludedTimeBase = start_time + approach_time;
            do {
                rand_hi_dodge = rand();
                rand_mid_dodge = rand();
                {
                    u32 thirdRandom = rand();
                    rand_hi_dodge <<= 0x12;
                    rand_hi_dodge &= 0x0C000000;
                    rand_mid_dodge <<= 0xF;
                    rand_hi_dodge |= rand_mid_dodge;
                    rand_hi_dodge |= thirdRandom;
                }
                dodge_time = excludedTimeBase + prefix.buffer[0] + (rand_hi_dodge % 3);
                excluded_actor = prefix.excluded[target_idx];
                excl_sched_time = (*(s32 *)((s8 *)(excluded_actor) + (0x94)));
                if (dodge_time < excl_sched_time) {
                    dodge_time = excl_sched_time;
                }
                func_0021D230(0x2E, dodge_time, excluded_actor, 0xFFU);
                target_idx += 1;
            } while (target_idx < excluded_count);
        }
    }
    target_idx = 0;
    if (target_idx < prefix.packet.words[3]) {
        packet_words = prefix.packet.words;
        packet_next_words = &prefix.packet.words[5];
        hit_base_time = start_time + approach_time;
        element_arg = (s32)element_id;
        do {
            u32 mainWordOffset = (u32)(target_idx * 4);
            s32 *target_slot_ptr = (s32 *)(mainWordOffset + (u32)packet_words);
            class_change_id = 0;
            target_actor = battle_roster_lookup_actor((*(s32 *)((s8 *)(target_slot_ptr) + (0x10))));
            if (target_actor != 0) {
                if (battle_actor_is_absent_or_has_flag_0(target_actor) != 0) {
                    compact_idx = target_idx;
                    if (target_idx < (prefix.packet.words[3] - 1)) {
                        {
                            u32 fieldBase = (u32)&prefix.packet.halves[49];
                            compact_dmg_src = (u16 *)((u32)(target_idx * 2) + fieldBase);
                        }
                        {
                            u32 fieldBase = (u32)&prefix.packet.bytes[86];
                            compact_flag_dst = (u8 *)((u32)target_idx + fieldBase);
                        }
                        {
                            u32 fieldBase = (u32)&prefix.packet.bytes[87];
                            compact_flag_src = (u8 *)((u32)target_idx + fieldBase);
                        }
                        {
                            u32 fieldBase = (u32)&prefix.packet.halves[29];
                            compact_acc_src = (u16 *)((u32)(target_idx * 2) + fieldBase);
                        }
                        do {
                            s32 *compactionWordDestination = (s32 *)((u32)(compact_idx * 4) + (u32)packet_words);
                            s32 *compactionWordSource = (s32 *)((u32)(compact_idx * 4) + (u32)packet_next_words);
                            compactionWordDestination[4] = *compactionWordSource;
                            (*(u16 *)((u8 *)packet_words + compact_idx * 2 + 0x38)) = (u16)*compact_acc_src;
                            compact_acc_src++;
                            *compact_flag_dst = *compact_flag_src;
                            shifted_dmg = *compact_dmg_src;
                            compact_flag_src += 1;
                            compact_dmg_src++;
                            (*(u16 *)((u8 *)packet_words + compact_idx * 2 + 0x60)) = shifted_dmg;
                            compact_flag_dst += 1;
                            compact_idx += 1;
                        } while (compact_idx < (prefix.packet.words[3] - 1));
                    }
                    target_idx -= 1;
                    prefix.packet.words[3] -= 1;
                } else {
                    u32 mixedRandomWord;
                    s32 helperResult363 = battle_compute_evasion_power(target_actor);
                    target_half_ptr = (void *)((u32)(target_idx * 2) + (u32)packet_words);
                    hit_chance = battle_compute_hit_chance(arg0, target_actor, (*(u16 *)((s8 *)(target_half_ptr) + (0x38))), helperResult363);
                    rand_hi_hit = rand();
                    rand_mid_hit = rand();
                    mixedRandomWord = ((rand_hi_hit << 0x12) & 0x0C000000) | (rand_mid_hit << 0xF) | rand();
                    effect_amount = (u32)(*(s16 *)((s8 *)(target_half_ptr) + (0x60)));
                    target_hit = hit_chance > (mixedRandomWord % 100U);
                    if (prefix.packet.bytes[2] == 4) {
                        half_hp = (u16)target_actor->hp >> 1;
                        effect_amount = half_hp;
                        if (half_hp == 0) {
                            effect_amount = 1;
                        }
                        if ((s32)effect_amount >= 0x2710) {
                            effect_amount = 0x270F;
                        }
                    }
                    if (prefix.packet.bytes[3] == 9) {
                        effect_amount &= 0 - (battle_actor_secondary_class_is_45_to_48(target_actor) == 0);
                    } else if (prefix.packet.bytes[3] == 3) {
                        target_hit = func_0020C3B4(target_actor) == 0;
                    }
                    if (target_hit != 0) {
                        target_hit = func_002379AC(prefix.packet.bytes[1], target_actor);
                    }
                    apply_secondary = 0;
                    coords.value = 0;
                    if (prefix.packet.bytes[4] == 8) {
                        coords.value = prefix.packet.bytes[5];
                        switch (prefix.packet.bytes[7]) {
                        case 4:
                            if (target_hit != 0) {
                                u32 halfMixedRandomWord;
                                rand_hi_half = rand();
                                rand_mid_half = rand();
                                halfMixedRandomWord = ((rand_hi_half << 0x12) & 0x0C000000) | (rand_mid_half << 0xF) | rand();
                                apply_secondary = (s32)hit_chance / 2;
                                if ((halfMixedRandomWord % 100U) < (u32)apply_secondary) {
                                    apply_secondary = 1;
                                } else {
                                    apply_secondary = 0;
                                }
                            }
                            break;
                        case 5:
                            apply_secondary = target_hit;
                            break;
                        case 6:
                            if ((target_hit != 0) && ((s32)effect_amount >= (s32)target_actor->hp)) {
                            case 2:
                                apply_secondary = 1;
                            }
                            break;
                        case 11:
                            if (target_hit != 0) {
                                rand_hi_qtr = rand();
                                rand_mid_qtr = rand();
                                rand_lo_qtr = rand();
                                apply_secondary = (s32)hit_chance / 4;
                                apply_secondary = (u32)((((rand_hi_qtr << 0x12) & 0x0C000000) | (rand_mid_qtr << 0xF) | rand_lo_qtr) % 100) < apply_secondary;
                            }
                            break;
                        }
                        if (apply_secondary != 0) {
                            apply_secondary = func_002379AC(coords.value, target_actor);
                        }
                    }
                    {
                        u8 *publicationByte = &prefix.packet.bytes[116];
                        publicationByte += target_idx;
                        *publicationByte = apply_secondary;
                    }
                    {
                        if (prefix.packet.bytes[1] == 1) {
                            /* Keep the time store in each real hit arm. The pinned
                             * compiler retains their join during scheduling, then
                             * merges the tails; hoisting the store changes the call
                             * delay slot. */
                            if (target_hit != 0) {
                                func_0022A7B8(target_actor, 0, hit_base_time + prefix.buffer[0], effect_amount, element_arg, 0);
                                class_change_mode = -1;
                                effect_elem_byte = (*(u8 *)((s8 *)((((func_002014C4((u8)effect_id) & 0xFF) * 0x10) + 0x80190000)) + (-0x557F))) & 0xFF;
                                if (coords.value == 3) {
                                    class_change_mode = 0;
                                } else {
                                    if (effect_elem_byte == 10) {
                                        class_change_mode = 1;
                                    } else if (effect_elem_byte == 2) {
                                        class_change_mode = 2;
                                    }
                                }
                                if (class_change_mode != -1) {
                                    s32 *scanPacketBase;
                                    /* Late index birth preserves its short lifetime. The real
                                     * packet base is initialized before the empty-scan guard
                                     * so GCC 2.7.2 can fill both branch delay slots. */
                                    dup_scan_idx = target_idx;
                                    scanPacketBase = prefix.packet.words;
                                    dup_count = 0;
                                    if (target_idx < prefix.packet.words[3]) {
                                        s32 currentWord;
                                        target_word_ptr = (s32 *)((u32)(target_idx * 4) + (u32)scanPacketBase);
                                        currentWord = target_word_ptr[4];
                                        scan_word_ptr = target_word_ptr;
                                        do {
                                            dup_scan_idx += 1;
                                            dup_count += currentWord == scan_word_ptr[4];
                                            scan_word_ptr++;
                                        } while (dup_scan_idx < prefix.packet.words[3]);
                                    }
                                    if ((dup_count ^ 1) == 0) {
                                        class_change_id = battle_find_triggered_class_change(target_actor, class_change_mode);
                                    }
                                }
                                if ((class_change_id != 0) && (battle_actor_is_absent_or_has_flag_0(target_actor) == 0) && (battle_actor_has_flag_1(target_actor) == 0)) {
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0xD, (s32)effect_amount >> 8, (s32)((u8)effect_amount), element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), (s32)((u8)class_change_id));
                                    battle_roster_change_actor_secondary_class(target_actor, class_change_id);
                                } else {
                                    if (apply_secondary != 0) {
                                        func_0022B06C(target_actor, &coords.value);
                                    }
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0, (s32)effect_amount >> 8, ((u8)effect_amount), element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), apply_secondary ? coords.value : 0);
                                }
                                target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            } else {
                                halved_amount = (s32)effect_amount / 2;
                                effect_amount = halved_amount;
                                if (halved_amount <= 0) {
                                    effect_amount = 1;
                                }
                                if ((s32)effect_amount >= 0x2710) {
                                    effect_amount = 0x270F;
                                }
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 1, (s32)effect_amount >> 8, (s32)((u8)effect_amount), element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0);
                                func_0022A7B8(target_actor, 0, hit_base_time + prefix.buffer[0], effect_amount, element_arg, 0);
                                target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            }
                            if ((battle_actor_is_absent_or_has_flag_0(target_actor) != 0) && (battle_actor_is_side_zero(arg0) != 0) && (battle_actor_secondary_class_is_one(arg0) == 0)) {
                                alignment_delta = battle_compute_alignment_delta(arg0, target_actor);
                                if (alignment_delta != 0) {
                                    (*(u8 *)((s8 *)(arg0) + (0x34))) = (u8)((*(u8 *)((s8 *)(arg0) + (0x34))) + alignment_delta);
                                    func_0021D230(0x3F, action_time, arg0, alignment_delta);
                                }
                            }
                            goto mode_done;
                        } else if (prefix.packet.bytes[1] == 2) {
                            target_actor->hp = (u16)(target_actor->hp + func_0020D4C8(target_actor, effect_amount));
                            func_0022B06C(target_actor, &coords.value);
                            func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 2, (s32)effect_amount >> 8, ((u8)effect_amount), element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), coords.value);
                            target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            goto mode_done;
                        } else if (prefix.packet.bytes[1] == 8) {
                            if (target_hit != 0) {
                                (*(s32 *)((s8 *)(target_actor) + (0x40))) = (s32)((*(s32 *)((s8 *)(target_actor) + (0x40))) | 8);
                                if (apply_secondary != 0) {
                                    func_0022B06C(target_actor, &coords.value);
                                }
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 3, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), apply_secondary ? coords.value : 0);
                            } else if ((battle_actor_has_flag_1(target_actor) != 0) || (battle_actor_has_flag_3(target_actor) != 0) || (battle_actor_has_flag_2(target_actor) != 0)) {
                                /* Retain the real buffer copy before reusing the scalar
                                 * for argument nine; this preserves local allocation. */
                                s32 mode8Extra = prefix.buffer[0];
                                s32 mode8Buffer = mode8Extra;
                                mode8Extra = 0xD;
                                func_0021D334(0x1F, hit_base_time + mode8Buffer, target_actor, 0xF, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), mode8Extra);
                            } else {
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 6, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0);
                            }
                            target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            goto mode_done;
                        } else if (prefix.packet.bytes[1] == 10) {
                            if (target_hit != 0) {
                                (*(s32 *)((s8 *)(target_actor) + (0x40))) = (s32)((*(s32 *)((s8 *)(target_actor) + (0x40))) | 0x10);
                                func_0021D7CC(target_actor);
                                if (apply_secondary != 0) {
                                    func_0022B06C(target_actor, &coords.value);
                                }
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 7, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), apply_secondary ? coords.value : 0);
                            } else if ((battle_actor_has_flag_1(target_actor) != 0) || (battle_actor_has_flag_3(target_actor) != 0) || (battle_actor_has_flag_2(target_actor) != 0)) {
                                /* Same real buffer/extra phases as the mode8 arm. */
                                s32 mode10Extra = prefix.buffer[0];
                                s32 mode10Buffer = mode10Extra;
                                mode10Extra = 0xD;
                                func_0021D334(0x1F, hit_base_time + mode10Buffer, target_actor, 0xF, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), mode10Extra);
                            } else {
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 6, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0);
                            }
                            target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            goto mode_done;
                        } else if (prefix.packet.bytes[1] == 4) {
                            if (target_hit != 0) {
                                (*(s32 *)((s8 *)(target_actor) + (0x40))) = (s32)((*(s32 *)((s8 *)(target_actor) + (0x40))) | 4);
                                if (apply_secondary != 0) {
                                    func_0022B06C(target_actor, &coords.value);
                                }
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 4, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), apply_secondary ? coords.value : 0);
                            } else if ((battle_actor_has_flag_1(target_actor) != 0) || (battle_actor_has_flag_3(target_actor) != 0) || (battle_actor_has_flag_2(target_actor) != 0)) {
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0xF, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0xD);
                            } else {
                                /* Keep each default call in its real mode arm. Sharing the call
                                 * in C changes later scratch-register choices in GCC 2.7.2. */
                                func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 6, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), coords.value);
                            }
                            target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                            goto mode_done;
                        } else if (prefix.packet.bytes[1] == 3) {
                            if (target_hit != 0) {
                                transform_class = battle_find_triggered_class_change(target_actor, 0);
                                class_change_id = transform_class;
                                if (transform_class != 0) {
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0xE, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), (s32)((u8)class_change_id));
                                    battle_roster_change_actor_secondary_class(target_actor, class_change_id);
                                } else {
                                    (*(s32 *)((s8 *)(target_actor) + (0x40))) = (s32)((*(s32 *)((s8 *)(target_actor) + (0x40))) | 2);
                                    if (apply_secondary != 0) {
                                        func_0022B06C(target_actor, &coords.value);
                                    }
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0xB, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), apply_secondary ? coords.value : 0);
                                }
                                (*(s32 *)((s8 *)(target_actor) + (0x94))) = (s32)(hit_base_time + prefix.buffer[0]);
                                outcome_flags = func_002224F4();
                                (*(s16 *)((s8 *)(*(void **)0x801CE8BC) + (0x606A))) = outcome_flags;
                                finish_idx = 0;
                                if (outcome_flags & 0xFFFF) {
loop_241:
                                    finish_actor = battle_roster_lookup_actor(finish_idx);
                                    if (battle_actor_is_absent_or_has_flag_0(finish_actor) == 0) {
                                        (*(s32 *)((s8 *)(finish_actor) + (0x6C))) = (s32)(*(s32 *)((s8 *)(finish_actor) + (0x70)));
                                    }
                                    finish_idx += 1;
                                    if (finish_idx < 0x14) {
                                        goto loop_241;
                                    }
                                }
                            } else {
                                if ((battle_actor_has_flag_1(target_actor) != 0) || (battle_actor_has_flag_3(target_actor) != 0) || (battle_actor_has_flag_2(target_actor) != 0)) {
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 0xF, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0xD);
                                } else {
                                    func_0021D334(0x1F, hit_base_time + prefix.buffer[0], target_actor, 6, 0, 0, element_arg, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), coords.value);
                                }
                                target_actor->scheduled_time = hit_base_time + prefix.buffer[0];
                                goto mode_done;
                            }
                            goto mode_done;
                        }
                    }
                    goto mode_done;
mode_done:;
                    target_end_time = (*(s32 *)((s8 *)(target_actor) + (0x94)));
                    if (max_end_time < target_end_time) {
                        max_end_time = target_end_time;
                    }
                }
            }
            target_idx += 1;
        } while (target_idx < prefix.packet.words[3]);
    }

    if (prefix.packet.bytes[4] == 0xB) {
        if (prefix.packet.bytes[5] == 1) {
            recoil_damage = battle_resolve_single_attack_amount(arg0, target_actor, 1, effect_amount, 0);
            effect_amount = recoil_damage;
            recoil_base_time = start_time + approach_time;
            func_0021D334(0x1F, recoil_base_time + prefix.buffer[0], arg0, 0, recoil_damage >> 8, (s32)((u8)effect_amount), (s32)element_id, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0);
            func_0022A7B8(arg0, 0, recoil_base_time + prefix.buffer[0], (u32)effect_amount, (s32)element_id, 0);
        } else if (prefix.packet.bytes[5] == 2) {
            recoil_heal = battle_resolve_single_attack_amount(arg0, target_actor, 1, effect_amount, 0);
            effect_amount = recoil_heal;
            func_0021D334(0x1F, start_time + approach_time + prefix.buffer[0], arg0, 2, recoil_heal >> 8, (s32)((u8)effect_amount), (s32)element_id, (s32)(*(u8 *)((s8 *)(*(void **)0x801CE8C0) + (0x823))), 0);
            (*(u16 *)((s8 *)(arg0) + (0x20))) = (u16)((*(u16 *)((s8 *)(arg0) + (0x20))) + func_0020D4C8(arg0, effect_amount));
        }
    }
    pair[0] = battle_roster_find_actor_index(arg0);
    out_list_len = 0;
    start_time -= 1;
    if ((prefix.packet.bytes[8] == 8) || (prefix.packet.bytes[8] == 9)) {
        goto output_copy;
    }
    if ((prefix.packet.bytes[8] & 0xFF) == 0xA) {
        goto output_copy;
    }
    if (has_target_slot == 0) {
        goto output_copy;
    }
    ids[0] = (*(s32 *)((s8 *)(arg0) + (0x68)));
    out_list_len = 1;
    effects[0] = 0;
output_copy:
    for (target_idx = 0; target_idx < prefix.packet.words[3]; target_idx++) {
        ids[out_list_len] = prefix.packet.words[4 + target_idx];
        effects[out_list_len] = prefix.packet.bytes[116 + target_idx];
        out_list_len++;
    }
    effects[out_list_len] = -1;
    ids[out_list_len] = -1;
    pair[1] = -1;
    emit_base_time = start_time + approach_time;
    func_0021D2C0(0x16, emit_base_time + prefix.buffer[0], 0, effect_id, (s32)&pair[0], (s32)&ids[0], (s32)&effects[0]);
    if ((func_0020BFE4() != 0) && ((((BattleRosterRecord *)arg0)->action_kind) == 5) && (func_0020C24C(arg0) == 0)) {
        return_duration = func_00222344(arg0, mid_x, mid_z, (*(s32 *)((s8 *)(arg0) + (0x5C))), (*(s32 *)((s8 *)(arg0) + (0x64))));
        func_0021D28C(0xA, emit_base_time + anim_duration, arg0, 0xFF, 0xB, return_duration);
        return_duration += func_0022257C((void *)((*(s32 *)((s8 *)(arg0) + (0))) + 0x44), 0xCU, 0);
    }
    impact_time = start_time + approach_time + prefix.buffer[0];
    if (max_end_time < impact_time) {
        max_end_time = impact_time;
    }
    (*(s32 *)((s8 *)(arg0) + (0x84))) = (s32)(approach_time + prefix.buffer[0]);
    elapsed_window = ((max_end_time - start_time) - approach_time) - prefix.buffer[0];
    (*(s32 *)((s8 *)(arg0) + (0x88))) =
        anim_duration < elapsed_window ? elapsed_window : anim_duration;
    (*(s32 *)((s8 *)(arg0) + (0x8C))) = return_duration;
    actor_end_time = start_time + approach_time + prefix.buffer[0] + (*(s32 *)((s8 *)(arg0) + (0x88)));
    (((BattleRosterRecord *)arg0)->scheduled_time) = actor_end_time;
    next_global_time = actor_end_time + 0x200;
    *out_time_ptr = next_global_time;
    stream_ctx_end = *(void **)0x801CE8C0;
    (*(u32 *)((s8 *)(stream_ctx_end) + (0x828))) = (u32)next_global_time;
    func_0021D230(0x20, *out_time_ptr, 0, (*(u8 *)((s8 *)(stream_ctx_end) + (0x823))));
    start_time = *out_time_ptr;
    if (func_0020BFE4() != 0) {
        for (target_idx = 0; target_idx < excluded_count; target_idx++) {
            rand_hi_excl = rand();
            rand_mid_excl = rand();
            excl_return_time = *out_time_ptr + ((((rand_hi_excl << 0x12) & 0x0C000000) | (rand_mid_excl << 0xF) | rand()) % 6);
            func_0021D230(0x2F, excl_return_time, prefix.excluded[target_idx], 0xFFU);
            (*(s32 *)((u8 *)prefix.excluded[target_idx] + 0x94)) = excl_return_time + 0xA;
            excl_end_time = (*(s32 *)((u8 *)prefix.excluded[target_idx] + 0x94));
            if (start_time < excl_end_time) {
                start_time = excl_end_time;
            }
        }
    }
    *out_time_ptr = start_time;
    return 1;
}

static s32 func_0022EC08(void *record, s32 *out_time)
{
    s32 time;
    s32 current;
    u32 loaded;
    register u32 cap;
    u32 chance;
    u32 random0;
    u32 random1;
    s32 result;

    time = *out_time;
    current = ((BattleRosterRecord *)record)->scheduled_time;
    if (time < current) {
        time = current;
    }
    if (current < time) {
        current = time;
    }
    loaded = *(u32 *)0x801CE8C0;
    ((BattleRosterRecord *)record)->scheduled_time = current;
    loaded = *(u32 *)(loaded + 0x828);
    if (loaded < (u32)current) {
        cap = current;
    } else {
        cap = loaded;
    }
    *(u32 *)((u8 *)record + 0x94) = cap;
    func_0021D200(0x1C, cap, record);

    time = ((BattleRosterRecord *)record)->scheduled_time;
    chance = ((BattleRosterRecord *)record)->luck;
    ((BattleRosterRecord *)record)->actions_used += 1;
    random0 = func_0002CBCC();
    random1 = func_0002CBCC();
    if (chance >= ((((random0 << 18) & 0x0C000000U) |
                    (random1 << 15) | (u32)func_0002CBCC()) % 100U)) {
        func_0021D230(0x1B, time, record, 0xFF);
        *(s32 *)((u8 *)record + 0x40) &= ~8;
        time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x21, 0);
        if (battle_actor_has_flag_2(record) != 0) {
            func_0021D230(0x25, time, record, 0xFF);
            time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x22, 0);
        } else if (battle_actor_has_flag_4(record) != 0) {
            func_0021D230(0x27, time, record, 0xFF);
        }
        current = ((BattleRosterRecord *)record)->scheduled_time;
        result = 1;
        *(s32 *)((u8 *)record + 0x84) = 0;
        *(s32 *)((u8 *)record + 0x8C) = 0;
        ((BattleRosterRecord *)record)->scheduled_time = time;
        *(s32 *)((u8 *)record + 0x88) = time - current;
        *out_time = time;
        return result;
    }
    return 1;
}

static s32 func_0022EDD4(void *record, s32 *out_time)
{
    s32 time;
    s32 current;
    u32 loaded;
    register u32 cap;
    u32 chance;
    u32 random0;
    u32 random1;
    s32 result;

    time = *out_time;
    current = ((BattleRosterRecord *)record)->scheduled_time;
    if (time < current) {
        time = current;
    }
    if (current < time) {
        current = time;
    }
    loaded = *(u32 *)0x801CE8C0;
    ((BattleRosterRecord *)record)->scheduled_time = current;
    loaded = *(u32 *)(loaded + 0x828);
    if (loaded < (u32)current) {
        cap = current;
    } else {
        cap = loaded;
    }
    *(u32 *)((u8 *)record + 0x94) = cap;
    func_0021D200(0x1C, cap, record);

    time = ((BattleRosterRecord *)record)->scheduled_time;
    chance = ((BattleRosterRecord *)record)->luck;
    ((BattleRosterRecord *)record)->actions_used += 1;
    random0 = func_0002CBCC();
    random1 = func_0002CBCC();
    if (chance >= ((((random0 << 18) & 0x0C000000U) |
                    (random1 << 15) | (u32)func_0002CBCC()) % 100U)) {
        func_0021D230(0x26, time, record, 0xFF);
        *(s32 *)((u8 *)record + 0x40) &= ~4;
        time += func_0022257C((u8 *)((BattleRosterRecord *)record)->primary_children[0] + 0x44, 0x23, 0);
        if (battle_actor_has_flag_4(record) != 0) {
            func_0021D230(0x27, time, record, 0xFF);
        }
        result = 1;
        ((BattleRosterRecord *)record)->scheduled_time = time;
        *out_time = time;
        return result;
    }
    return 1;
}

void func_0022EF50(void *record)
{
    BattleRosterRecord *actor = record;
    u8 selected_code;
    s32 score_5d;
    s32 initial_code;
    void *other_record;
    s32 score_49;
    s32 score_39;
    s32 score_41;
    s32 score_51;
    s32 kind_range;
    s32 kind;
    s8 selected_kind;
    u32 table_index;
    u8 initial_selection;
    u8 special_selection;
    u8 chosen_code;
    u8 table_code;
    initial_selection = class_get_row_attack_id(
        actor->primary_class_id.bytes.low, actor->secondary_class_id.bytes.low,
        battle_formation_row_to_rank(actor->formation_row) & 0xFF);
    selected_code = initial_selection;
    kind = attack_get_category(initial_selection & 0xFF);
    if (actor->secondary_class_id.word == 0xA4) {
        special_selection = class_get_row_attack_id(
            actor->primary_class_id.bytes.low, 0xA4U, (*(u8 *)0x801CE8F8 % 3) & 0xFF);
        selected_code = special_selection;
        kind = attack_get_category(special_selection & 0xFF);
    }
    kind_range = kind - 3;
    if ((((u32) (kind_range & 0xFF) < 2U) | ((kind & 0xFF) == 5)) == 0) {
        goto unchanged;
    }
    initial_code = selected_code;
    if ((u32) (initial_code - 0x31) < 2U) {
        *(s8 *)((u8 *)record + 0x78) = 3;
        other_record = battle_roster_lookup_actor(func_00233F94(record));
        selected_code = 0x39;
        if (other_record != 0) {
            *(s32 *)((u8 *)record + 0x7C) = 0x39;
            score_39 = battle_resolve_single_attack_amount(record, other_record, 0, 0, 2);
            *(s32 *)((u8 *)record + 0x7C) = 0x41;
            score_41 = battle_resolve_single_attack_amount(record, other_record, 0, 0, 2);
            *(s32 *)((u8 *)record + 0x7C) = 0x49;
            score_49 = battle_resolve_single_attack_amount(record, other_record, 0, 0, 2);
            *(s32 *)((u8 *)record + 0x7C) = 0x51;
            score_51 = battle_resolve_single_attack_amount(record, other_record, 0, 0, 2);
            *(s32 *)((u8 *)record + 0x7C) = 0x5D;
            score_5d = battle_resolve_single_attack_amount(record, other_record, 0, 0, 2);
            if ((score_39 >= score_41) & (score_39 >= score_49)) {
                if ((score_39 >= score_51) & (score_39 >= score_5d)) {
                    selected_code = 0x39;
                    goto selected;
                }
            }
            if ((score_41 >= score_49) & (score_41 >= score_51)) {
                if (score_41 >= score_5d) {
                    chosen_code = 0x41;
                    goto chosen;
                }
            }
            if ((score_49 >= score_51) & (score_49 >= score_5d)) {
                chosen_code = 0x49;
            } else if (score_51 >= score_5d) {
                /* Publishing directly in these final two arms preserves the
                 * retail branch. Joining them through chosen_code lets the
                 * pinned compiler replace it with arithmetic selection. */
                selected_code = 0x51;
                goto selected;
            } else {
                selected_code = 0x5D;
                goto selected;
            }
chosen:
            selected_code = chosen_code;
        }
    } else {
        initial_code &= 0xFF;
        if (initial_code == 0x91) {
            table_index = equipment_get_element(battle_actor_find_weapon(record) & 0xFFFF) & 0xFF;
            switch (table_index) {
            case 1:
                table_code = 0x93;
                break;
            case 2:
                table_code = 0x94;
                break;
            case 3:
                table_code = 0x95;
                break;
            case 4:
                table_code = 0x96;
                break;
            case 5:
                table_code = 0x97;
                break;
            case 6:
                table_code = 0x98;
                break;
            default:
            case 0:
                table_code = 0x92;
                break;
            }
            selected_code = table_code;
            selected_kind = 4;
        } else {
            selected_kind = attack_resolve_effective_category(
                &selected_code, actor->primary_class_id.bytes.low,
                actor->secondary_class_id.bytes.low, initial_code,
                (s32)actor->element,
                (s32)actor->equipment_slot_0,
                (s32)actor->equipment_slot_1,
                (s32)actor->equipment_slot_2,
                (s32)actor->equipment_slot_3);
        }
        *(s8 *)((u8 *)record + 0x78) = selected_kind;
    }
selected:
    *(s32 *)((u8 *)record + 0x7C) = (s32) selected_code;
    /* Retail reloads this byte at the common publication tail. The local
     * volatile read preserves that observed load instead of reusing its value. */
    *(s32 *)((u8 *)record + 0x80) =
        (s32)(func_0020144C(*(volatile u8 *)&selected_code) & 0xFF);
    return;
unchanged:
    *(s8 *)((u8 *)record + 0x78) = kind;
    kind_range = selected_code;
    *(s32 *)((u8 *)record + 0x80) = -1;
    *(s32 *)((u8 *)record + 0x7C) = kind_range;
    return;
}

static s32 battle_actor_resolve_turn(void *record, s32 *out_time)
{
    s32 count, limit, current, requested, flags, scan_index, predicate, result;
    s32 final_count, final_time;
    s32 scan_current, scan_requested, initial_count, return_time;
    BattleSceneContext *return_global;
    u32 early_loaded, middle_loaded, scan_loaded;
    register u32 cap;
    register u32 scan_cap;
    u8 mode;
    BattleCommandStream *global;
    BattleCommandStream *owner;
    BattleRosterRecord *entry;

    if (record == 0) {
        return 0;
    }
    initial_count = ((BattleRosterRecord *)record)->actions_used;
    limit = ((BattleRosterRecord *)record)->action_limit;
    *(s32 *)((u8 *)record + 0x8C) = 0;
    *(s32 *)((u8 *)record + 0x88) = 0;
    *(s32 *)((u8 *)record + 0x84) = 0;
    if (initial_count >= limit) {
        return 0;
    }

    global = g_battle_command_stream;
    global->wait++;
    if (battle_actor_is_absent_or_has_flag_0(record) != 0 || battle_actor_has_flag_1(record) != 0) {
        current = ((BattleRosterRecord *)record)->scheduled_time;
        requested = *out_time;
        if (current < requested) current = requested;
        early_loaded = (u32)g_battle_command_stream;
        ((BattleRosterRecord *)record)->scheduled_time = current;
        early_loaded = *(u32 *)(((BattleCommandStream *)early_loaded)->field_825 + 3);
        if (early_loaded < (u32)current) cap = current;
        else cap = early_loaded;
        *(u32 *)((u8 *)record + 0x94) = cap;
        func_0021D200(0x1C, cap, record);
        count = ((BattleRosterRecord *)record)->actions_used;
        return_time = ((BattleRosterRecord *)record)->scheduled_time;
        result = 0;
        count++;
        ((BattleRosterRecord *)record)->actions_used = count;
        *out_time = return_time;
        return result;
    }
    flags = *(s32 *)((u8 *)record + 0x40);
    if (flags & 8) return func_0022EC08(record, out_time);
    if (flags & 4) return func_0022EDD4(record, out_time);

    owner = g_battle_command_stream;
    count = ((BattleRosterRecord *)record)->actions_used;
    if (count != (s32)owner->word_00 || ((BattleRosterRecord *)record)->action_limit < count) {
        current = ((BattleRosterRecord *)record)->scheduled_time;
        requested = *out_time;
        if (current < requested) current = requested;
        ((BattleRosterRecord *)record)->scheduled_time = current;
        middle_loaded = *(u32 *)(owner->field_825 + 3);
        if (middle_loaded < (u32)current) cap = current;
        else cap = middle_loaded;
        *(u32 *)((u8 *)record + 0x94) = cap;
        func_0021D200(0x1C, cap, record);
        count = ((BattleRosterRecord *)record)->actions_used;
        return_time = ((BattleRosterRecord *)record)->scheduled_time;
        result = 0;
        count++;
        ((BattleRosterRecord *)record)->actions_used = count;
        *out_time = return_time;
        return result;
    }
    if (battle_actor_can_trigger_persuasion(record) != 0) {
        scan_index = 0;
        do {
            entry = battle_roster_lookup_actor(scan_index);
            predicate = battle_actor_is_absent_or_has_flag_0(entry);
            scan_index++;
            if (predicate == 0) entry->actions_used = entry->action_limit;
        } while (scan_index < 20);
        scan_current = ((BattleRosterRecord *)record)->scheduled_time;
        scan_requested = *out_time;
        if (scan_current < scan_requested) scan_current = scan_requested;
        scan_loaded = (u32)g_battle_command_stream;
        ((BattleRosterRecord *)record)->scheduled_time = scan_current;
        scan_loaded = *(u32 *)(((BattleCommandStream *)scan_loaded)->field_825 + 3);
        if (scan_loaded < (u32)scan_current) scan_cap = scan_current;
        else scan_cap = scan_loaded;
        *(u32 *)((u8 *)record + 0x94) = scan_cap;
        func_0021D200(0x1C, scan_cap, record);
        final_count = ((BattleRosterRecord *)record)->actions_used;
        final_time = ((BattleRosterRecord *)record)->scheduled_time;
        final_count++;
        ((BattleRosterRecord *)record)->actions_used = final_count;
        *out_time = final_time;
        return_global = g_battle_scene_context;
        result = 1;
        return_global->field_6088 = 1;
        return result;
    }
    if (((BattleRosterRecord *)record)->secondary_class_id.word == 0xA4) D_801CE8F8++;
    func_0022EF50(record);
    mode = ((BattleRosterRecord *)record)->action_kind;
    if (mode == 0) {
        if (func_0020C120(record) != 0) result = func_0022C78C(record, out_time);
        else result = func_0022B1F4(record, out_time);
    } else if (mode == 1) result = func_0022BFF8(record, out_time);
    else result = func_0022D14C(record, out_time);
    if (result != 0) return result;
    *(s32 *)((u8 *)record + 0x68) = -1;
    return 0;
}

int func_0022F580(BattleResolutionRecord *input, int *outTime)
{
    ResolutionScratch local;
    ResolutionObject *excluded;
    ResolutionObject *first_actor;
    ResolutionObject *object;
    ResolutionObject *resolved_actor;
    ResolutionDescriptor *repeatedDescriptor;
    const SquadRecord *initial;
    ResolutionRecord *recordPointer;
    int rawResultWord;
    int objectTime;
    int contextZero;
    int contextSelected;
    u32 i;
    int compactCount;
    int deletionIndex;
    int repeatedIndex;
    int transferIndex;
    int outputCount;
    int k;
    int copyWord;
    int idOffset;
    int producer;
    u32 survivors;
    int side;
    u32 selectedCount;
    u8 rawResult;
    int duration;
    int maximum;
    int time;
    int identifier;
    int quotientWork;
    int descriptorId;
    int initialThreshold;
    int threshold;
    int quarterWorking;
    int value;
    int halfAddress;
    int primary;
    int secondary;
    int mode;
    int repeated;
    StateBlock *source;
    StateBlock *sourceEnd;
    StateBlock *destination;
    u8 narrowed;
    u8 rawInput;
    u8 suppress;
    int special;
    int action;
    int actionResult;
    u32 first;
    u32 second;
    u32 third;
    u32 mix;
    u32 mainMix;
    u32 mainFirst;
    u32 mainSecond;
    u32 rerollFirst;
    u32 rerollSecond;
    u32 rerollThird;
    u32 rerollMix;
    u32 halfFirst;
    u32 halfSecond;
    u32 halfMix;

    local.selectedList = D_801F6C74;
    func_00023780(local.tail.words, 0x18);
    excluded = 0;
    suppress = 0;
    maximum = 0;
    if (battle_actor_is_side_zero((ResolutionObject *)input->actors[0]) != 0)
        initial = &g_squad_records[g_battle_side0_source.squad_index];
    else
        initial = &g_squad_records[g_battle_side1_source.squad_index];
    identifier = (int)func_00022e60();
    /* The real quotient and later guard share one work word. This keeps
     * KMC's guard promotion in the retail register without an extra move. */
    quotientWork = identifier / 100;
    identifier -= quotientWork * 100;
    if (initial->field_0C < identifier)
        return 0;

    survivors = 0;
    selectedCount = 0;
    for (i = 0; i < 3; ++i) {
        first_actor = (ResolutionObject *)input->actors[i];
        if (battle_actor_is_absent_or_has_flag_0(first_actor) != 0 || battle_actor_has_flag_1(first_actor) != 0 ||
            battle_actor_has_flag_3(first_actor) != 0 || battle_actor_has_flag_2(first_actor) != 0)
            continue;
        if (first_actor->actions_used != (int)g_battle_command_stream->word_00 || first_actor->actions_used >= first_actor->action_limit)
            continue;
        func_0022EF50(first_actor);
        ++survivors;
        if (first_actor->action_kind != 3) {
            excluded = first_actor;
        } else {
            local.raw[selectedCount] = g_battle_action_table[first_actor->action_id].bytes[1];
            if (local.raw[selectedCount] >= 7) {
                excluded = first_actor;
            } else {
                if (func_0020C364(first_actor->field80) != 0)
                    first_actor->target_actor_index = func_002340EC(first_actor);
                else
                    first_actor->target_actor_index = func_00233F94((BattleRosterRecord *)first_actor);
                local.selectedList.values[selectedCount++] = first_actor;
            }
        }
    }
    if (selectedCount < 2)
        return 0;
    if (func_0020D814(local.selectedList.values[0]) == 1)
        return 0;
    if (selectedCount == 2) {
        if (local.selectedList.values[0]->target_actor_index != local.selectedList.values[1]->target_actor_index)
            return 0;
    } else {
        if (local.selectedList.values[0]->target_actor_index == local.selectedList.values[1]->target_actor_index) {
            if (local.selectedList.values[0]->target_actor_index != local.selectedList.values[2]->target_actor_index) {
                excluded = local.selectedList.values[2];
                selectedCount = 2;
            }
        } else if (local.selectedList.values[0]->target_actor_index == local.selectedList.values[2]->target_actor_index) {
            excluded = local.selectedList.values[1];
            selectedCount = 2;
            local.selectedList.values[1] = local.selectedList.values[2];
        } else if (local.selectedList.values[1]->target_actor_index == local.selectedList.values[2]->target_actor_index &&
                   local.selectedList.values[0]->target_actor_index != local.selectedList.values[2]->target_actor_index) {
            excluded = local.selectedList.values[0];
            selectedCount = 2;
            local.selectedList.values[0] = local.selectedList.values[1];
            local.selectedList.values[1] = local.selectedList.values[2];
        }
    }
    for (i = 0; i < selectedCount; ++i) {
        /* This body-local base preserves separate record/list induction. */
        ResolutionRecord *recordBase = local.records;
        recordBase[i].bytes[0] = local.selectedList.values[i]->field80;
    }
    recordPointer = local.records;
    rawResult = func_002397D4(recordPointer, selectedCount, &local.tail.fields.mode);
    quotientWork = rawResult;
    if (quotientWork == 0xFF)
        return 0;
    rawInput = func_002014C4(quotientWork);
    if (selectedCount == 2 && survivors == 3) {
        battle_actor_resolve_turn(excluded, outTime);
        if (func_0020F8DC() != 0)
            return 1;
    } else if (selectedCount == 3 && survivors == 3) {
        local.tail.fields.temporaryList = D_801F6C74;
        compactCount = 0;
        for (i = 0; i < 3; ++i) {
            if ((recordPointer[i].bytes[3] & 1) != 0)
                local.tail.fields.temporaryList.values[compactCount++] = local.selectedList.values[i];
            else {
                battle_actor_resolve_turn(local.selectedList.values[i], outTime);
                if (func_0020F8DC() != 0)
                    return 1;
            }
        }
        selectedCount = compactCount;
        func_00023460(local.tail.fields.temporaryList.values, local.selectedList.values, 12);
    }
    for (i = 0; i < selectedCount; ++i) {
        local.raw[i] = g_battle_action_table[local.selectedList.values[i]->action_id].bytes[1];
        if (local.raw[i] == 8)
            local.raw[i] = func_00233568(local.selectedList.values[i]);
    }
    func_00023780(&local.descriptor, 0x80);
    rawResultWord = rawResult;
    local.descriptor.header[0] = g_battle_action_table[rawInput].bytes[2];
    local.descriptor.header[1] = g_battle_action_table[rawInput].bytes[3];
    local.descriptor.header[2] = g_battle_action_table[rawInput].bytes[4];
    local.descriptor.header[3] = g_battle_action_table[rawInput].bytes[5];
    local.descriptor.header[4] = g_battle_action_table[rawInput].bytes[6];
    local.descriptor.header[5] = g_battle_action_table[rawInput].bytes[7];
    local.descriptor.header[6] = g_battle_action_table[rawInput].bytes[8];
    local.descriptor.header[7] = g_battle_action_table[rawInput].bytes[9];
    if (func_0020C364(rawResultWord) != 0) {
        producer = func_002340EC(local.selectedList.values[0]);
        side = battle_actor_is_side_zero(local.selectedList.values[0]) == 0;
        producer = battle_choose_best_pattern_target(producer, local.tail.fields.mode, side, rawResultWord);
    } else {
        producer = func_00233F94((BattleRosterRecord *)local.selectedList.values[0]);
        side = battle_actor_is_side_zero(local.selectedList.values[0]);
        producer = battle_choose_best_pattern_target(producer, local.tail.fields.mode, side, rawResultWord);
    }
    local.descriptor.header[8] = local.tail.fields.mode;
    battle_expand_target_pattern(&local.descriptor, local.tail.fields.mode, producer);
    if (local.descriptor.count == 0) {
        for (i = 0; i < selectedCount; ++i) {
            g_battle_command_stream->wait++;
            first_actor = local.selectedList.values[i];
            {
                int incomingTime;
                int zeroWork;
                zeroWork = first_actor->scheduled_time;
                incomingTime = *outTime;
                if (zeroWork < incomingTime)
                    zeroWork = incomingTime;
                first_actor->scheduled_time = zeroWork;
                contextZero = *(int *)&g_battle_command_stream->field_825[3];
                {
                    int publication = contextZero;
                    if ((u32)contextZero < (u32)zeroWork)
                        publication = zeroWork;
                    first_actor->scheduled_time = publication;
                    func_0021D200(0x1C, publication, first_actor);
                }
            }
            first_actor->actions_used++;
            contextZero = first_actor->scheduled_time;
            objectTime = contextZero;
            *outTime = objectTime;
        }
        return 0;
    }
    battle_evaluate_combined_attack_amounts(&local.descriptor, (BattleRosterRecord *)local.selectedList.values[0], (BattleRosterRecord *)local.selectedList.values[1], (BattleRosterRecord *)local.selectedList.values[2]);
    narrowed = func_0025FD00((u16)rawResult);
    source = (StateBlock *)(local.selectedList.values[0]->first_primary_child + 0x44);
    destination = local.copiedState.blocks;
    sourceEnd = (StateBlock *)(local.selectedList.values[0]->first_primary_child + 0x94);
    do {
        *destination++ = *source++;
    } while (source != sourceEnd);
    func_001F0E64(&local.copiedState.record,
        func_00201798(local.selectedList.values[0]->primary_class_id, local.selectedList.values[0]->secondary_class_id,
                      local.selectedList.values[0]->action_id, 0) & 0xFF);
    duration = func_001F197C(local.selectedList.values[0], &local.copiedState.evaluator, local.tail.words);
    if (func_0020BFE4() == 0) {
        duration = 10;
        local.tail.words[0] = 5;
    }
    time = *outTime - local.tail.words[0];
    for (i = 0; i < selectedCount; ++i)
        if (time < local.selectedList.values[i]->scheduled_time)
            time = local.selectedList.values[i]->scheduled_time;
    for (i = 0; i < local.descriptor.count; ++i) {
        descriptorId = local.descriptor.ids[i];
        if (descriptorId < 20)
            resolved_actor = battle_roster_lookup_actor(descriptorId);
        else {
            battle_target_to_formation_pos(descriptorId, &local.tail.fields.out0, &local.tail.fields.out1);
            resolved_actor = battle_roster_find_actor_at_position(local.tail.fields.out0, local.tail.fields.out1);
        }
        if (time < resolved_actor->scheduled_time)
            time = resolved_actor->scheduled_time;
    }
    g_battle_command_stream->wait++;
    for (i = 0; i < selectedCount; ++i) {
        action = (u8)class_get_row_attack_id(((u8 *)&local.selectedList.values[i]->primary_class_id)[3],
                              ((u8 *)&local.selectedList.values[i]->secondary_class_id)[3],
                              battle_formation_row_to_rank(local.selectedList.values[i]->formation_row) & 0xFF);
        actionResult = func_00201798(local.selectedList.values[i]->primary_class_id,
                                    local.selectedList.values[i]->secondary_class_id, action, 0) & 0xFF;
        first_actor = local.selectedList.values[i];
        objectTime = first_actor->scheduled_time;
        if (objectTime < time)
            objectTime = time;
        first_actor->scheduled_time = objectTime;
        contextSelected = *(int *)&g_battle_command_stream->field_825[3];
        {
            int publication = contextSelected;
            if ((u32)contextSelected < (u32)objectTime)
                publication = objectTime;
            first_actor->scheduled_time = publication;
            func_0021D200(0x1C, publication, first_actor);
        }
        first_actor->actions_used++;
        contextSelected = first_actor->scheduled_time;
        time = contextSelected;
        local.tail.fields.selectedTimes[i] = time;
        if (func_0020BFE4() != 0)
            func_0021D2C0(0xB, time, local.selectedList.values[i], 0xFF, action, rawResult, actionResult);
        else
            func_0021D2C0(0xB, time, local.selectedList.values[i], 0, action, rawResult, 0);
        func_0021D230(0x3E, time, local.selectedList.values[i], local.raw[i]);
    }
    g_battle_command_stream->group++;
    ++time;
    if (local.descriptor.header[8] != 8 && local.descriptor.header[8] != 9 &&
        local.descriptor.header[8] != 10) {
        if (producer >= 47)
            suppress = 1;
        else if (producer >= 20) {
            battle_target_to_formation_pos(producer, &local.tail.fields.out2, &local.tail.fields.out3);
            first_actor = battle_roster_find_actor_at_position(local.tail.fields.out2, local.tail.fields.out3);
            if (battle_actor_is_absent_or_has_flag_0(first_actor) != 0)
                suppress = 1;
        }
    }
    for (i = 0; i < local.descriptor.count; ++i) {
        special = 0;
        idOffset = i * 4;
        /* The actual ID address, then the later secondary result, share a word. */
        secondary = idOffset + (int)&local;
        object = battle_roster_lookup_actor(((int *)secondary)[14]);
        if (object == 0)
            continue;
        if (battle_actor_is_absent_or_has_flag_0(object) != 0) {
            deletionIndex = i;
            if (deletionIndex < local.descriptor.count - 1) {
                copyWord = secondary;
                do {
                    ((int *)copyWord)[14] = local.descriptor.ids[deletionIndex + 1];
                    local.descriptor.halfwords[deletionIndex] = local.descriptor.halfwords[deletionIndex + 1];
                    local.descriptor.bytes[deletionIndex] = local.descriptor.bytes[deletionIndex + 1];
                    local.descriptor.values[deletionIndex] = local.descriptor.values[deletionIndex + 1];
                    ++deletionIndex;
                    copyWord += 4;
                } while (deletionIndex < local.descriptor.count - 1);
            }
            --i;
            --local.descriptor.count;
            continue;
        }
        initialThreshold = battle_compute_evasion_power((BattleRosterRecord *)object);
        /* The real halfword address stays live through the three random calls. */
        halfAddress = i * 2;
        halfAddress += (int)&local;
        threshold = battle_compute_hit_chance((BattleRosterRecord *)local.selectedList.values[0], (BattleRosterRecord *)object,
                                  ((u16 *)halfAddress)[48],  initialThreshold);
        mainFirst = rand();
        mainSecond = rand();
        third = rand();
        mainMix = ((mainFirst << 18) & 0x0C000000U) | (mainSecond << 15) | third;
        value = ((s16 *)halfAddress)[68];
        primary = (u32)threshold > (mainMix % 100U);
        if (local.descriptor.header[3] == 9) {
            if (battle_actor_secondary_class_is_45_to_48(object) != 0) {
                value = 0;
                primary = 0;
            }
        } else if (local.descriptor.header[3] == 8) {
            rerollFirst = rand();
            rerollSecond = rand();
            rerollThird = rand();
            primary = threshold * 3 / 4;
            rerollMix = ((rerollFirst << 18) & 0x0C000000U) | (rerollSecond << 15) | rerollThird;
            primary = (u32)primary > (rerollMix % 100U);
        }
        if (primary != 0)
            primary = func_002379AC(local.descriptor.header[1], object);
        local.descriptor.primary[i] = primary;
        secondary = 0;
        local.tail.fields.modifier = 0;
        if (local.descriptor.header[4] == 8) {
            local.tail.fields.modifier = local.descriptor.header[5];
            switch (local.descriptor.header[7]) {
            case 4:
                if (primary != 0) {
                    halfFirst = rand();
                    halfSecond = rand();
                    third = rand();
                    secondary = threshold / 2;
                    halfMix = ((halfFirst << 18) & 0x0C000000U) | (halfSecond << 15) | third;
                    secondary = (u32)secondary > (halfMix % 100U);
                }
                break;
            case 5:
                secondary = primary;
                break;
            case 6:
                if (primary != 0 && value >= object->hp)
                    secondary = 1;
                break;
            case 2:
                secondary = 1;
                break;
            case 11:
                if (primary != 0) {
                    quarterWorking = threshold;
                    first = rand();
                    second = rand();
                    third = rand();
                    secondary = quarterWorking / 4;
                    mix = ((first << 18) & 0x0C000000U) | (second << 15) | third;
                    secondary = (u32)secondary > (mix % 100U);
                }
                break;
            default:
                break;
            }
            if (secondary != 0)
                secondary = func_002379AC(local.tail.fields.modifier, object);
        }
        local.descriptor.secondary[i] = secondary;
        if (local.descriptor.header[1] == 1) {
            if (primary != 0) {
                func_0022A7B8(object, 0, time + local.tail.words[0], value, narrowed, 0);
                mode = -1;
                if (g_battle_action_table[rawInput].bytes[1] == 10)
                    mode = 1;
                else if (g_battle_action_table[rawInput].bytes[1] == 2)
                    mode = 2;
                if (mode != -1) {
                    repeatedDescriptor = &local.descriptor;
                    /* The real counter initialization follows the index here
                     * to preserve KMC scheduling before delay-slot filling. */
                    for (repeatedIndex = i, repeated = 0; repeatedIndex < local.descriptor.count; ++repeatedIndex)
                        repeated += repeatedDescriptor->ids[i] == repeatedDescriptor->ids[repeatedIndex];
                    if ((repeated ^ 1) == 0)
                        special = battle_find_triggered_class_change((BattleRosterRecord *)object,  mode);
                }
                if (special != 0 && battle_actor_is_absent_or_has_flag_0(object) == 0 && battle_actor_has_flag_1(object) == 0) {
                    func_0021D334(0x1F, time + local.tail.words[0], object, 13,
                        value >> 8, value & 0xFF, narrowed, g_battle_command_stream->group, (u8)special);
                    battle_roster_change_actor_secondary_class(object, special);
                } else {
                    if (secondary != 0)
                        func_0022B06C(object, &local.tail.fields.modifier);
                    else
                        local.tail.fields.modifier = 0;
                    func_0021D334(0x1F, time + local.tail.words[0], object, 0,
                        value >> 8, value & 0xFF, narrowed, g_battle_command_stream->group,
                        local.tail.fields.modifier);
                    object->scheduled_time = time + local.tail.words[0];
                }
            } else {
                value /= 2;
                if (value <= 0)
                    value = 1;
                if (value >= 10000)
                    value = 9999;
                func_0021D334(0x1F, time + local.tail.words[0], object, 1,
                    value >> 8, value & 0xFF, narrowed, g_battle_command_stream->group, 0);
                func_0022A7B8(object, 0, time + local.tail.words[0], value, narrowed, 0);
                object->scheduled_time = time + local.tail.words[0];
            }
            if (battle_actor_is_absent_or_has_flag_0(object) != 0 && battle_actor_is_side_zero(local.selectedList.values[0]) != 0) {
                for (transferIndex = 0; transferIndex < selectedCount; ++transferIndex) {
                    k = battle_compute_alignment_delta((BattleRosterRecord *)local.selectedList.values[transferIndex], (BattleRosterRecord *)object);
                    if (k != 0) {
                        local.selectedList.values[transferIndex]->alignment += k;
                        func_0021D230(0x3F, local.tail.fields.selectedTimes[transferIndex], local.selectedList.values[transferIndex], k);
                    }
                }
            }
        } else if (local.descriptor.header[1] == 2) {
            k = func_0020D4C8(object, value);
            object->hp += k;
            if (secondary != 0)
                func_0022B06C(object, &local.tail.fields.modifier);
            else
                local.tail.fields.modifier = 0;
            func_0021D334(0x1F, time + local.tail.words[0], object, 2,
                value >> 8, value & 0xFF, narrowed, g_battle_command_stream->group, local.tail.fields.modifier);
            object->scheduled_time = time + local.tail.words[0];
        } else if (local.descriptor.header[1] == 8) {
            if (primary != 0) {
                object->battle_flags |= 8;
                if (secondary != 0)
                    func_0022B06C(object, &local.tail.fields.modifier);
                else
                    local.tail.fields.modifier = 0;
                func_0021D334(0x1F, time + local.tail.words[0], object, 3,
                    0, 0, narrowed, g_battle_command_stream->group, local.tail.fields.modifier);
            } else {
                func_0021D334(0x1F, time + local.tail.words[0], object, 6,
                    0, 0, narrowed, g_battle_command_stream->group, 0);
            }
            object->scheduled_time = time + local.tail.words[0];
        } else if (local.descriptor.header[1] == 10) {
            if (primary != 0) {
                object->battle_flags |= 16;
                if (secondary != 0)
                    func_0022B06C(object, &local.tail.fields.modifier);
                else
                    local.tail.fields.modifier = 0;
                func_0021D334(0x1F, time + local.tail.words[0], object, 7,
                    0, 0, narrowed, g_battle_command_stream->group, local.tail.fields.modifier);
            } else {
                func_0021D334(0x1F, time + local.tail.words[0], object, 6,
                    0, 0, narrowed, g_battle_command_stream->group, 0);
            }
            object->scheduled_time = time + local.tail.words[0];
        } else if (local.descriptor.header[1] == 4) {
            if (primary != 0) {
                object->battle_flags |= 4;
                if (secondary != 0)
                    func_0022B06C(object, &local.tail.fields.modifier);
                else
                    local.tail.fields.modifier = 0;
                func_0021D334(0x1F, time + local.tail.words[0], object, 4,
                    0, 0, narrowed, g_battle_command_stream->group, local.tail.fields.modifier);
            } else {
                func_0021D334(0x1F, time + local.tail.words[0], object, 6,
                    0, 0, narrowed, g_battle_command_stream->group, local.tail.fields.modifier);
            }
            object->scheduled_time = time + local.tail.words[0];
        }
        if (maximum < object->scheduled_time)
            maximum = object->scheduled_time;
    }
    --time;
    outputCount = 0;
    for (i = 0; i < selectedCount; ++i)
        local.tail.fields.selectedIds[i] = battle_roster_find_actor_index(local.selectedList.values[i]);
    local.tail.fields.selectedIds[i] = -1;
    if (local.descriptor.header[8] != 8 && local.descriptor.header[8] != 9 &&
        local.descriptor.header[8] != 10) {
        if (suppress != 0) {
            local.tail.fields.ids[outputCount] = producer;
            local.tail.fields.flags[outputCount++] = 0;
        }
    }
    for (i = 0; i < local.descriptor.count; ++i) {
        local.tail.fields.ids[outputCount] = local.descriptor.ids[i];
        local.tail.fields.flags[outputCount++] = local.descriptor.secondary[i];
    }
    local.tail.fields.flags[outputCount] = -1;
    local.tail.fields.ids[outputCount] = -1;
    func_0021D2C0(0x16, time + local.tail.words[0], 0, rawResult,
        (int)local.tail.fields.selectedIds, (int)local.tail.fields.ids, (int)local.tail.fields.flags);
    if (maximum < time + local.tail.words[0])
        maximum = time + local.tail.words[0];
    for (i = 0; i < selectedCount; ++i) {
        local.selectedList.values[i]->field84 = local.tail.words[0];
        if (duration >= maximum - time - local.tail.words[0])
            local.selectedList.values[i]->field88 = duration;
        else
            local.selectedList.values[i]->field88 = maximum - time - local.tail.words[0];
        local.selectedList.values[i]->field8C = 0;
        local.selectedList.values[i]->scheduled_time = time + local.tail.words[0] + local.selectedList.values[i]->field88;
        if ((u32)*outTime < (u32)local.selectedList.values[i]->scheduled_time)
            *outTime = local.selectedList.values[i]->scheduled_time;
    }
    *outTime += 0x200;
    *(int *)&g_battle_command_stream->field_825[3] = *outTime;
    func_0021D230(0x20, *outTime, 0, g_battle_command_stream->group);
    return 1;
}

int func_00230A9C(BattleResolutionRecord *input, int *outTime)
{
    int raw[3];
    A9CObject *selected[3];
    int scheduled[3];
    int values[3];
    A9CWork work;
    A9CObject *object;
    A9CObject *firstDestination;
    int firstResult;
    A9CObject *target;
    A9CObject *pendingTarget;
    A9CObject *excluded;
    A9CStateBlock *source;
    A9CStateBlock *sourceEnd;
    A9CStateBlock *destination;
    A9CStateBlock *failureState;
    A9CStateBlock *failureSourceEnd;
    u32 selectedCount;
    u32 i;
    u32 j;
    int base;
    int publication;
    int objectTime;
    int deficitObjectTime;
    int publicationTime;
    int narrowed;
    int firstEvaluation;
    int duration;
    /* Separate single-definition operands preserve retail call scheduling. */
    int firstOperand;
    int innerOperand;
    int innerResult;
    int threshold;
    int decision;
    int rawMode;
    int selector;
    int startTime;
    int endTime;
    int endpoint;
    int successExtra;
    int failureExtra;
    int subtype;
    int hitCount;
    int randomWord;
    int secondEvaluation;
    int followup;
    int failureSelector;
    int auxiliary;
    int helperResult;
    u32 first;
    u32 second;
    u32 third;
    u32 mixed;
    int result;
    int auxiliaryGuard;
    float rounded;
    u8 formation_column_low;
    u8 formation_row_low;

    func_00023780(work.words, 8);
    auxiliaryGuard = 0;
    for (i = 0; i < 3; ++i) {
        raw[i] = -1;
        if (battle_actor_secondary_class_is_one(input->actors[i]) == 0)
            continue;
        if (battle_actor_is_absent_or_has_flag_0(input->actors[i]) != 0)
            continue;
        if (battle_actor_has_flag_1(input->actors[i]) != 0)
            continue;
        if (battle_actor_has_flag_3(input->actors[i]) != 0)
            continue;
        if (battle_actor_has_flag_2(input->actors[i]) != 0)
            continue;
        if (((A9CObject *)input->actors[i])->actions_used != (int)g_battle_command_stream->word_00)
            continue;
        if (((A9CObject *)input->actors[i])->actions_used >= ((A9CObject *)input->actors[i])->action_limit)
            continue;
        firstResult = func_00233ED4(input->actors[i]);
        firstDestination = ((A9CObject *)input->actors[i]);
        raw[i] = firstResult;
        firstDestination->target_actor_index = firstResult;
    }

    if (raw[0] != -1 && raw[0] == raw[1] && raw[0] == raw[2]) {
        for (i = 0; i < 3; ++i)
            selected[i] = ((A9CObject *)input->actors[i]);
        selectedCount = 3;
        pendingTarget = battle_roster_lookup_actor(raw[0]);
        target = pendingTarget;
    } else {
        if (raw[0] != -1 && raw[0] == raw[1]) {
            raw[2] = -1;
            selected[0] = (A9CObject *)input->actors[0];
            selected[1] = (A9CObject *)input->actors[1];
            pendingTarget = battle_roster_lookup_actor(raw[0]);
            excluded = (A9CObject *)input->actors[2];
        } else if (raw[0] != -1 && raw[0] == raw[2]) {
            raw[1] = -1;
            selected[0] = (A9CObject *)input->actors[0];
            selected[1] = (A9CObject *)input->actors[2];
            pendingTarget = battle_roster_lookup_actor(raw[0]);
            excluded = (A9CObject *)input->actors[1];
        } else {
            if (raw[1] == -1 || raw[1] != raw[2])
                return 0;
            raw[0] = -1;
            selected[0] = (A9CObject *)input->actors[1];
            selected[1] = (A9CObject *)input->actors[2];
            pendingTarget = battle_roster_lookup_actor(raw[1]);
            excluded = (A9CObject *)input->actors[0];
        }
        selectedCount = 2;
        target = pendingTarget;
        if (excluded != 0) {
            battle_actor_resolve_turn(excluded, outTime);
            if (func_0020F8DC() != 0)
                return 1;
        }
    }
    if (func_0020D814(selected[0]) == 1)
        return 0;
    if (battle_actor_is_absent_or_has_flag_0(target) != 0)
        return 0;
    formation_column_low = target->formation_column_low;
    formation_row_low = target->formation_row_low;
    for (i = 0; i < selectedCount; ++i)
        func_0022EF50(selected[i]);

    if ((u32)target->scheduled_time < (u32)*outTime)
        base = *outTime;
    else
        base = target->scheduled_time;
    if (func_0020BFE4() != 0) {
        for (i = 0; i < selectedCount; ++i) {
            values[i] = func_0022222C((BattleRosterRecord *)selected[i], (BattleRosterRecord *)target,
                                     selected[i]->world_x, selected[i]->world_z);
            scheduled[i] = base - values[i];
        }
    } else {
        for (i = 0; i < selectedCount; ++i) {
            values[i] = 0;
            scheduled[i] = base;
        }
    }
    base = 0;
    for (i = 0; i < selectedCount; ++i) {
        deficitObjectTime = selected[i]->scheduled_time;
        if (scheduled[i] < deficitObjectTime && base < deficitObjectTime - scheduled[i])
            base = deficitObjectTime - scheduled[i];
    }
    g_battle_command_stream->wait++;
    if (selectedCount != 0) {
        i = 0;
        do {
            scheduled[i] += base;
            object = selected[i];
            publicationTime = object->scheduled_time;
            if (publicationTime < scheduled[i])
                publicationTime = scheduled[i];
            object->scheduled_time = publicationTime;
            if ((u32)*(int *)&g_battle_command_stream->field_825[3] < (u32)publicationTime)
                publication = publicationTime;
            else
                publication = *(int *)&g_battle_command_stream->field_825[3];
            object->scheduled_time = publication;
            func_0021D200(0x1C, publication, object);
            object->actions_used++;
            scheduled[i] = object->scheduled_time;
            ++i;
        } while (i < selectedCount);
    }
    narrowed = equipment_get_element((u16)battle_actor_find_weapon(selected[0]));
    for (i = 0; i < selectedCount; ++i)
        func_0021D230(0x3E, scheduled[i], selected[i], (u8)narrowed);

    if (func_0020BFE4() != 0) {
        for (i = 0; i < selectedCount; ++i)
            func_0021D28C(3, scheduled[i], selected[i], 0xFF,
                         selected[i]->target_actor_index, 5);
        source = (A9CStateBlock *)(selected[0]->primary_children[0] + 0x44);
        sourceEnd = (A9CStateBlock *)(selected[0]->primary_children[0] + 0x94);
        destination = work.fields.state.blocks;
        do {
            *destination++ = *source++;
        } while (source != sourceEnd);
        func_001F0E64(&work.fields.state.record, 6);
        base = func_001F197C(selected[0], &work.fields.state.evaluator, 0);
        for (i = 0; i < selectedCount; ++i) {
            func_0021D25C(5, scheduled[i] + values[i], selected[i], 0xFF, 6);
            values[i] += base;
        }
    }

    firstOperand = func_002361EC((BattleRosterRecord *)selected[0]);
    threshold = battle_compute_evasion_power((BattleRosterRecord *)target);
    /* The cutoff is consumed before this word becomes the decision. */
    decision = battle_compute_hit_chance((BattleRosterRecord *)selected[0], (BattleRosterRecord *)target,  firstOperand,  threshold);
    first = rand();
    second = rand();
    third = rand();
    mixed = ((first << 18) & 0x0C000000U) | (second << 15) | third;
    mixed %= 100U;
    decision = mixed < (u32)decision;
    source = (A9CStateBlock *)(selected[0]->primary_children[0] + 0x44);
    sourceEnd = (A9CStateBlock *)(selected[0]->primary_children[0] + 0x94);
    destination = work.fields.state.blocks;
    do {
        *destination++ = *source++;
    } while (source != sourceEnd);
    rawMode = 0;
    if (decision == 0) {
        if (func_00201584(target->primary_class_id, target->secondary_class_id) != 0)
            rawMode = 2;
        else
            rawMode = 1;
    }
    selector = (u8)func_00201798(selected[0]->primary_class_id, selected[0]->secondary_class_id,
                                selected[0]->action_id, rawMode);
    func_001F0E64(&work.fields.state.record, selector);
    duration = func_001F197C(selected[0], &work.fields.state.evaluator, work.words);
    if (func_0020BFE4() == 0) {
        duration = 15;
        work.words[0] = 10;
    }
    for (i = 0; i < selectedCount; ++i) {
        if (func_0020BFE4() != 0) {
            if (decision != 0)
                func_0021D28C(6, scheduled[i] + values[i], selected[i], 0xFF,
                             selector, selected[i]->action_id);
            else
                func_0021D28C(7, scheduled[i] + values[i], selected[i], 0xFF,
                             selector, selected[i]->action_id);
        } else {
            if (decision != 0)
                func_0021D28C(6, scheduled[i], selected[i], 0,
                             0, selected[i]->action_id);
            else
                func_0021D28C(7, scheduled[i], selected[i], 0,
                             0, selected[i]->action_id);
        }
    }
    startTime = scheduled[0] + values[0];
    endTime = startTime + duration;
    endpoint = startTime + work.words[0] - 5;
    if (decision != 0) {
        if (func_0020BFE4() != 0) {
            helperResult = battle_roster_find_actor_index(selected[0]);
            func_0021D2C0(0x17, endpoint, 0, 0x5D, (u8)narrowed,
                         helperResult, selected[0]->target_actor_index);
        }
        if (endpoint < startTime)
            startTime = endpoint;
        successExtra = func_0020BFE4() != 0 ? 25 : 5;
        if (endTime < successExtra + endpoint)
            endTime = successExtra + endpoint;
    } else if (func_00201584(target->primary_class_id, target->secondary_class_id) != 0) {
        subtype = battle_actor_is_side_one(target) != 0 ? 0x60 : 0x5F;
        if (func_0020BFE4() != 0) {
            helperResult = battle_roster_find_actor_index(selected[0]);
            func_0021D2C0(0x17, endpoint, 0, subtype, (u8)narrowed,
                         helperResult, selected[0]->target_actor_index);
        }
        if (endpoint < startTime)
            startTime = endpoint;
        failureExtra = func_0020BFE4() != 0 ? 15 : 5;
        if (endTime < endpoint + failureExtra)
            endTime = endpoint + failureExtra;
    }

    if (decision != 0) {
        hitCount = 0;
        for (i = 0; i < selectedCount; ++i) {
            for (j = 0; j < 3; ++j) {
                if (selected[i]->primary_children[j] != 0) {
                    innerOperand = func_002361EC((BattleRosterRecord *)selected[0]);
                    threshold = battle_compute_evasion_power((BattleRosterRecord *)target);
                    innerResult = battle_compute_hit_chance((BattleRosterRecord *)selected[0], (BattleRosterRecord *)target,
                                              innerOperand,  threshold);
                    randomWord = (int)func_00022e60();
                    randomWord %= 100;
                    hitCount += randomWord < innerResult;
                }
            }
        }
        rounded = (float)(int)((float)battle_compute_physical_attack_power((BattleRosterRecord *)selected[0], (BattleRosterRecord *)target) *
                              D_801F68D0[hitCount]);
        /* Retail has a zero guard separate from the one-word result.
         * The guard's original source-level purpose is unknown. */
        result = battle_compute_attack_amount((BattleRosterRecord *)selected[0], (BattleRosterRecord *)target, rounded, 0, 0, 0);
        if (auxiliaryGuard != 0)
            auxiliary = battle_actor_can_shift_back_row(target);
        else
            auxiliary = 0;
        battle_actor_schedule_damage(target, 0, scheduled[0] + values[0] + work.words[0],
                     result, 0, 0, 1, auxiliary);
        if (endTime < target->scheduled_time)
            endTime = target->scheduled_time;
    } else {
        followup = (u8)func_00201584(target->primary_class_id, target->secondary_class_id);
        source = (A9CStateBlock *)(target->primary_children[0] + 0x44);
        sourceEnd = (A9CStateBlock *)(target->primary_children[0] + 0x94);
        destination = work.fields.state.blocks;
        do {
            *destination++ = *source++;
        } while (source != sourceEnd);
        failureState = work.fields.state.blocks;
        func_001F0E04(&work.fields.state.panel, followup == 0 ? 0x17 : 0x15);
        firstEvaluation = func_001F197C(target, &work.fields.state.evaluator, 0);
        func_0021D230(0xE, scheduled[0] + values[0] + work.words[0], target, 0xFF);
        objectTime = scheduled[0] + values[0] + work.words[0] + firstEvaluation;
        source = (A9CStateBlock *)(target->primary_children[0] + 0x44);
        failureSourceEnd = (A9CStateBlock *)(target->primary_children[0] + 0x94);
        do {
            *failureState++ = *source++;
        } while (source != failureSourceEnd);
        failureSelector = 0x18;
        failureState = work.fields.state.blocks; /* Keeps the state-address load in the retail branch delay slot. */
        if (followup != 0)
            failureSelector = 0x16;
        func_001F0E64(&work.fields.state.record, failureSelector);
        secondEvaluation = func_001F197C(target, &work.fields.state.evaluator, 0);
        func_0021D230(0xF, objectTime, target, 0xFF);
        firstEvaluation += secondEvaluation;
        if (target->scheduled_time < objectTime + firstEvaluation)
            target->scheduled_time = objectTime + firstEvaluation;
        if (endTime < target->scheduled_time)
            endTime = target->scheduled_time;
    }
    for (i = 0; i < selectedCount; ++i) {
        secondEvaluation = 0;
        if (func_0020BFE4() != 0) {
            secondEvaluation = func_002223E0((BattleRosterRecord *)selected[i], (BattleRosterRecord *)target, formation_column_low, formation_row_low,
                                             selected[i]->world_x, selected[i]->world_z);
            func_0021D25C(8, scheduled[i] + values[i] + duration, selected[i], 0xFF, 11);
            func_0021D25C(9, scheduled[i] + values[i] + duration + secondEvaluation,
                         selected[i], 0xFF, 12);
        }
        selected[i]->field84 = values[i];
        selected[i]->field88 = endTime - startTime;
        selected[i]->field8C = duration + secondEvaluation - selected[i]->field88;
        if (selected[i]->field8C < 0)
            selected[i]->field8C = 0;
        selected[i]->scheduled_time = scheduled[i] + values[i] + duration + secondEvaluation;
    }
    *outTime = scheduled[0] + selected[0]->field84 + selected[0]->field88;
    return 1;
}

static int battle_schedule_legion_support_attack(int *outTime, int side_selector)
{
    SideObject temporary_actor;
    SideObject *allocated[4];
    /* Six is a storage hypothesis, not a proved selected-count bound.
       Preserve the original uncapped scan and all consumers. */
    SideObject *selected[6];
    int free_actor_indices[4];
    int prior[6];
    int calculated[6];
    int duration[6];
    int difference;
    SideObject *actor;
    SideObject *candidate_actor;
    SideObject *free_actor;
    SideObject *scheduled_actor;
    BattleCommandStream *context;
    u8 *scene_bytes;
    int quantity;
    /* The growing count dies at its snapshot; this word then holds the scale. */
    int countOrAmount;
    int count;
    int requested;
    int i;
    int accepted;
    int bit;
    int value;
    int clamped;
    int maximum;
    int offset;
    int chunk;
    int remaining;
    /* Free-record count dies before this word becomes the object duration. */
    int objectDuration;
    int capturedDuration;
    int stepTime;
    int stepValue;
    /* Signed prior difference dies before the reloaded field is compared unsigned. */
    int previousDifference;
    u32 currentTime;

    difference = 0;
    /* difference is still zero: this tests every nonzero 32-bit selector.
       KMC retains this comparison allocation after folding the test,
       preserving the retail frame without another emitted instruction. */
    if ((u32)side_selector > (u32)difference)
        bit = g_battle_command_stream->resolution_byte & 2;
    else
        bit = g_battle_command_stream->resolution_byte & 1;
    if (bit != 0)
        return 0;
    quantity = battle_count_legion_support_soldiers(side_selector);
    countOrAmount = 0;
    if ((u32)countOrAmount >= (u32)quantity)
        return 0;
    for (i = 0; i < 20; ++i) {
        candidate_actor = battle_roster_lookup_actor(i);
        if (battle_actor_is_absent_or_has_flag_0(candidate_actor) != 0)
            continue;
        if (side_selector != 0)
            accepted = battle_actor_is_side_zero(candidate_actor);
        else
            accepted = battle_actor_is_side_one(candidate_actor);
        if (accepted != 0) {
            selected[countOrAmount] = candidate_actor;
            ++countOrAmount;
        }
    }
    count = countOrAmount;
    if (count == 0)
        return 0;

    requested = 1;
    if ((u32)(quantity - 1) >= 3) {
        if ((u32)(quantity - 4) < 3)
            requested = 2;
        else {
            requested = 4;
            if ((u32)(quantity - 7) < 3)
                requested = 3;
        }
    }
    func_00023780(&calculated[0], 20);
    func_00023780(&duration[0], 20);
    func_00023780(&prior[0], 20);
    func_00023780(&temporary_actor, 0xF8);
    if (side_selector != 0) {
        battle_roster_init_actor_from_scenario_member(&temporary_actor.roster, 0);
        context = g_battle_command_stream;
        bit = context->resolution_byte | 2;
        context->resolution_byte = bit;
    } else {
        battle_roster_init_actor_from_army_member(&temporary_actor.roster, 0);
        context = g_battle_command_stream;
        bit = context->resolution_byte | 1;
        context->resolution_byte = bit;
    }
    temporary_actor.roster.action_kind = 0;
    temporary_actor.roster.action_id = class_get_front_row_attack_id(1, 1) & 0xFF;
    countOrAmount = (int)(((float)((count + 5) / (count * 2)) *
                        (float)quantity) / 12.0f);
    maximum = *outTime;
    for (i = 0; i < count; ++i) {
        if (maximum < selected[i]->roster.scheduled_time)
            maximum = selected[i]->roster.scheduled_time;
        value = countOrAmount * battle_resolve_single_attack_amount(&temporary_actor.roster, &selected[i]->roster, 0, 0, 0);
        calculated[i] = value;
        if (value <= 0)
            value = 1;
        clamped = value;
        if (clamped >= 10000)
            clamped = 9999;
        calculated[i] = clamped;
    }

    g_battle_command_stream->wait++;
    objectDuration = 0;
    i = 0;
    offset = 0x1C4;
    scene_bytes = (u8 *)g_battle_scene_context;
    for (; i < 20; ++i, offset += 0xF8) {
        free_actor = (SideObject *)(scene_bytes + offset);
        if (free_actor->roster.primary_class_id.word == 0) {
            allocated[objectDuration] = free_actor;
            free_actor_indices[objectDuration] = i;
            ++objectDuration;
            if (objectDuration == requested)
                break;
        }
    }
    func_002101DC(&selected[0], count, 4, func_002331AC);
    for (i = 0; i < requested; ++i) {
        remaining = quantity - 3;
        chunk = 3;
        if (remaining < 0)
            chunk = quantity;
        func_0021D2C0(0x3B, maximum, allocated[i], 0xFF,
                     chunk, side_selector, i);
        func_0021D230(0x3C, maximum + 45, allocated[i], 0xFF);
        quantity = remaining;
    }
    maximum += 45;
    if (side_selector != 0)
        temporary_actor.roster.formation_row = 14;
    else
        temporary_actor.roster.formation_row = -6;
    /* Keep the capture, index reset and unconditional copy separate.
       The explicit positive-count entry avoids KMC folding the index test
       and moving its reset past the return-value capture. */
    capturedDuration = battle_actor_scaled_distance_from_center_row(&temporary_actor.roster, 15);
    i = 0;
    objectDuration = capturedDuration;
    if (count > 0) {
        do {
            actor = selected[i];
            duration[i] = battle_actor_scaled_distance_from_center_row(&actor->roster, 15);
            stepValue = calculated[i];
            prior[i] = actor->roster.scheduled_time;
            stepTime = maximum + duration[i];
            battle_actor_schedule_damage(actor, 0, stepTime, stepValue, 0, 0, 1, 0);
            ++i;
        } while (i < count);
    }
    for (i = 0; i < requested; ++i) {
        scheduled_actor = allocated[i];
        difference = objectDuration - duration[0];
        func_0021D230(0x3D, maximum + objectDuration, scheduled_actor, 0xFF);
    }
    *outTime = maximum + duration[0] + difference;
    for (i = 0; i < count; ++i) {
        actor = selected[i];
        previousDifference = actor->roster.scheduled_time - prior[i];
        if (previousDifference < difference)
            actor->roster.scheduled_time += difference - previousDifference;
        previousDifference = actor->roster.scheduled_time;
        currentTime = *outTime;
        if (currentTime < (u32)previousDifference)
            *outTime = previousDifference;
        else
            actor->roster.scheduled_time = currentTime;
    }
    return 1;
}

static inline int object_qualified(BattleRosterRecord *actor)
{
    if (actor == 0)
        return 0;
    if ((actor->battle_flags & 3) != 0)
        return 0;
    if (actor->actions_used >= actor->action_limit)
        return 0;
    return actor->actions_used == (int)g_battle_command_stream->word_00;
}

/* Group eligible actors by formation row and prioritize groups by agility. */
void battle_build_row_action_order(BattleResolutionRecord *records)
{
    BattleRosterRecord *actor;
    BattleRosterRecord *displaced_actor;
    BattleResolutionRecord swap_record;
    int i;
    int record_index;
    int lower_side_record;
    int upper_side_record;

    func_00023780(records, 6 * sizeof(*records));
    records[0].formation_row = 0;
    records[1].formation_row = 1;
    records[2].formation_row = 2;
    records[3].formation_row = 6;
    records[4].formation_row = 7;
    records[5].formation_row = 8;

    for (i = 0; i < 20; ++i) {
        actor = battle_roster_lookup_actor(i);
        if (actor == 0 || battle_actor_is_absent_or_has_flag_0(actor) ||
            actor->actions_used != (int)g_battle_command_stream->word_00 ||
            actor->actions_used >= actor->action_limit)
            continue;

        /* The raw slot domain is an upstream precondition of the original path. */
        record_index = actor->formation_row;
        if (record_index >= 6)
            record_index -= 3;

        if (records[record_index].actors[0] == 0) {
            records[record_index].actors[0] = actor;
            continue;
        }
        displaced_actor = records[record_index].actors[0];
        if (displaced_actor->agility < actor->agility) {
            records[record_index].actors[0] = actor;
            actor = displaced_actor;
        }

        if (records[record_index].actors[1] == 0) {
            records[record_index].actors[1] = actor;
            continue;
        }
        displaced_actor = records[record_index].actors[1];
        if (displaced_actor->agility < actor->agility) {
            records[record_index].actors[1] = actor;
            actor = displaced_actor;
        }
        records[record_index].actors[2] = actor;
    }

    for (i = 0; i < 6; ++i) {
        int score;
        if (object_qualified(records[i].actors[0])) {
            if (object_qualified(records[i].actors[1])) {
                if (object_qualified(records[i].actors[2])) {
                    score = records[i].actors[2]->agility +
                        ((records[i].actors[1]->agility + records[i].actors[0]->agility) >> 1);
                } else {
                    score = records[i].actors[1]->agility + records[i].actors[0]->agility;
                }
            } else if (object_qualified(records[i].actors[2])) {
                score = records[i].actors[2]->agility + records[i].actors[0]->agility;
            } else {
                score = records[i].actors[0]->agility;
            }
        } else if (object_qualified(records[i].actors[1])) {
            if (object_qualified(records[i].actors[2])) {
                score = records[i].actors[2]->agility + records[i].actors[1]->agility;
            } else {
                score = records[i].actors[1]->agility;
            }
        } else if (object_qualified(records[i].actors[2])) {
            score = records[i].actors[2]->agility;
        } else {
            score = 0;
        }
        records[i].agility_score = score;
    }

    lower_side_record = -1;
    upper_side_record = -1;
    for (i = 0; i < 6; ++i) {
        if (records[i].actors[0] != 0) {
            if (records[i].formation_row >= 6) {
                if (upper_side_record < 0 || records[i].formation_row < records[upper_side_record].formation_row)
                    upper_side_record = i;
            } else {
                if (lower_side_record < 0 || records[lower_side_record].formation_row < records[i].formation_row)
                    lower_side_record = i;
            }
        }
    }

    if (upper_side_record >= 0 && lower_side_record < 0) {
        i = upper_side_record;
    } else if (lower_side_record >= 0 && upper_side_record < 0) {
        i = lower_side_record;
    } else if (upper_side_record >= 0 && lower_side_record >= 0) {
        /* KMC reverses the two ADD operands for ordinary indexed pointers here.
         * Form the real 36-byte offsets first to retain the original order;
         * both category indices have already been bounded to 0..5. */
        BattleResolutionRecord *aboveRecord = (BattleResolutionRecord *)
            ((u32)(upper_side_record * 0x24) + (u32)records);
        BattleResolutionRecord *belowRecord = (BattleResolutionRecord *)
            ((u32)(lower_side_record * 0x24) + (u32)records);
        int aboveScore = aboveRecord->agility_score;
        int belowScore = belowRecord->agility_score;
        i = lower_side_record;
        if (aboveScore >= belowScore)
            i = upper_side_record;
    } else {
        i = 0;
    }

    while (i != 0) {
        swap_record = records[i];
        records[i] = records[i - 1];
        records[i - 1] = swap_record;
        --i;
    }
}

/* Move the selected actor's row to the front, rebuilding the list if needed. */
void battle_prioritize_side_one_row(BattleResolutionRecord *records)
{
    BattleRosterRecord *actor;
    BattleResolutionRecord temporary;
    int i;
    u32 j;

    if (!func_0020BF6C())
        return;
    if (!g_battle_scene_context->field_6074)
        return;

    for (i = 0; i < 20; ++i) {
        actor = battle_roster_lookup_actor(i);
        if (!battle_actor_is_absent_or_has_flag_0(actor) && !battle_actor_is_side_zero(actor))
            break;
    }
    if (i >= 20)
        return;

    for (i = 0; i < 6; ++i) {
        for (j = 0; j < 3; ++j) {
            if (records[i].actors[j] == actor) {
                while (i != 0) {
                    temporary = records[i];
                    records[i] = records[i - 1];
                    records[i - 1] = temporary;
                    --i;
                }
                g_battle_scene_context->field_6074 = 0;
                return;
            }
        }
    }

    --actor->actions_used;
    battle_build_row_action_order(records);
    battle_prioritize_side_one_row(records);
}

static int func_00232458(u8 *input, int *outTime)
{
    DispatchDescriptor descriptor;
    DispatchLists lists;
    BattleRosterRecord *temporary_actor;
    DispatchObject *actor;
    DispatchObject *scanObject;
    u8 *global;
    int i;
    int j;
    int copyWord;
    int offset;
    int idOffset;
    int identifierOrNumerator;
    int initialInput2;
    int side;
    int producer;
    int narrowed;
    int time;
    int maximum;
    int threshold;
    int value;
    u8 *valueAddress;
    int primary;
    int secondary;
    int mode;
    int repeated;
    int producerInputOrRepeatLimit;
    int repeatPredicate;
    int special;
    /* The early identifier and later signed quarter numerator have disjoint uses.
       Keeping their real phases in one word preserves the call-crossing constraint. */
    u32 third;
    u32 mainMix;
    u32 mainFirst;
    u32 mainSecond;

    func_00023780(&descriptor, 0x80);
    descriptor.header[0] = g_battle_action_table[input[2]].bytes[2];
    descriptor.header[1] = g_battle_action_table[input[2]].bytes[3];
    descriptor.header[2] = g_battle_action_table[input[2]].bytes[4];
    descriptor.header[3] = g_battle_action_table[input[2]].bytes[5];
    descriptor.header[4] = g_battle_action_table[input[2]].bytes[6];
    descriptor.header[5] = g_battle_action_table[input[2]].bytes[7];
    descriptor.header[6] = g_battle_action_table[input[2]].bytes[8];
    descriptor.header[7] = g_battle_action_table[input[2]].bytes[9];
    descriptor.header[8] = 10;
    i = 0;
    global = (u8 *)g_battle_scene_context;
    offset = 0x1C4;
    for (; i < 20; ++i, offset += 0xF8) {
        temporary_actor = (BattleRosterRecord *)(global + offset);
        if (temporary_actor->primary_class_id.word == 0 && temporary_actor->secondary_class_id.word == 0)
            break;
    }
    battle_roster_init_actor_from_army_member(temporary_actor, 1);
    temporary_actor->formation_row = 7;
    temporary_actor->formation_column = 1;
    initialInput2 = input[2];
    temporary_actor->action_kind = 3;
    temporary_actor->action_id = initialInput2;
    identifierOrNumerator = func_00233F94(temporary_actor);
    side = battle_actor_is_side_zero(temporary_actor);
    /* The real fourth producer argument and later scan limit have disjoint uses. */
    producerInputOrRepeatLimit = input[1];
    producer = battle_choose_best_pattern_target(identifierOrNumerator, descriptor.header[8], side, producerInputOrRepeatLimit);
    /* Hard mode10 selects six producer iterations; later deletion only shrinks it. */
    battle_expand_target_pattern(&descriptor, descriptor.header[8], producer);
    if (descriptor.count == 0) {
        func_00023780(temporary_actor, 0xF8);
        return 0;
    }
    battle_evaluate_combined_attack_amounts(&descriptor, temporary_actor, temporary_actor, temporary_actor);
    narrowed = (s16)func_0025FD00((u16)input[1]);
    time = 1;
    g_battle_command_stream->wait++;
    func_0021D1CC(0x40, 0);
    g_battle_command_stream->group++;
    maximum = 0;
    for (i = 0; i < descriptor.count; ++i) {
        special = 0;
        idOffset = i * 4;
        /* Actual ID address precedes the random/result phase of this MIPS word. */
        secondary = idOffset + (int)&descriptor;
        actor = battle_roster_lookup_actor(((int *)secondary)[4]);
        if (actor == 0)
            continue;
        if (battle_actor_is_absent_or_has_flag_0(actor) != 0) {
            j = i;
            if (j < descriptor.count - 1) {
                do {
                    descriptor.ids[j] = descriptor.ids[j + 1];
                    descriptor.halfwords[j] = descriptor.halfwords[j + 1];
                    descriptor.bytes[j] = descriptor.bytes[j + 1];
                    descriptor.values[j] = descriptor.values[j + 1];
                    ++j;
                } while (j < descriptor.count - 1);
            }
            --i;
            --descriptor.count;
            continue;
        }
        threshold = battle_compute_evasion_power((BattleRosterRecord *)actor);
        valueAddress = (u8 *)(i * 2 + (int)&descriptor);
        threshold = battle_compute_hit_chance((BattleRosterRecord *)temporary_actor, (BattleRosterRecord *)actor,  ((u16 *)valueAddress)[28],  threshold);
        mainFirst = rand();
        mainSecond = rand();
        third = rand();
        mainMix = ((mainFirst << 18) & 0x0C000000U) | (mainSecond << 15) | third;
        value = ((s16 *)valueAddress)[48];
        primary = (u32)threshold > mainMix % 100U;
        descriptor.primary[i] = primary;
        secondary = 0;
        lists.modifier = 0;
        if (descriptor.header[4] == 8) {
            lists.modifier = descriptor.header[5];
            switch (descriptor.header[7]) {
            case 4:
                if (primary != 0) {
                    u32 halfFirst;
                    u32 halfSecond;
                    u32 halfMix;
                    halfFirst = rand();
                    halfSecond = rand();
                    third = rand();
                    halfMix = ((halfFirst << 18) & 0x0C000000U) | (halfSecond << 15) | third;
                    secondary = threshold / 2;
                    secondary = (u32)secondary > halfMix % 100U;
                }
                break;
            case 5:
                secondary = primary;
                break;
            case 6:
                if (primary != 0 && value >= actor->hp)
                    secondary = 1;
                break;
            case 2:
                secondary = 1;
                break;
            case 11:
                if (primary != 0) {
                    u32 quarterSecond;
                    u32 quarterMix;
                    u32 quarterThird;
                    secondary = rand();
                    quarterSecond = rand();
                    quarterThird = rand();
                    identifierOrNumerator = threshold;
                    if (identifierOrNumerator < 0)
                        identifierOrNumerator += 3;
                    quarterMix = (((u32)secondary << 18) & 0x0C000000U) | (quarterSecond << 15) | quarterThird;
                    secondary = identifierOrNumerator >> 2;
                    secondary = (u32)secondary > quarterMix % 100U;
                }
                break;
            default:
                break;
            }
            if (secondary != 0)
                secondary = func_002379AC(lists.modifier, actor);
        }
        descriptor.secondary[i] = secondary;
        if (primary != 0) {
            func_0022A7B8(actor, 0, time, value, narrowed, 0);
            mode = -1;
            if (g_battle_action_table[input[2]].bytes[1] == 10)
                mode = 1;
            else if (g_battle_action_table[input[2]].bytes[1] == 2)
                mode = 2;
            if (mode != -1) {
                producerInputOrRepeatLimit = descriptor.count;
                {
                    DispatchDescriptor *repeatDescriptor = &descriptor;
                    int repeatCursor;
                    int repeatCount;
                    repeatCursor = i;
                    repeatCount = 0;
                    for (; repeatCursor < producerInputOrRepeatLimit; ++repeatCursor)
                        repeatCount += repeatDescriptor->ids[i] == repeatDescriptor->ids[repeatCursor];
                    repeated = repeatCount;
                }
                repeatPredicate = repeated ^ 1;
                if (repeatPredicate == 0)
                    special = battle_find_triggered_class_change((BattleRosterRecord *)actor,  mode);
            }
            if (special != 0 && battle_actor_is_absent_or_has_flag_0(actor) == 0 && battle_actor_has_flag_1(actor) == 0) {
                func_0021D334(0x1F, time, actor, 13, value >> 8, value & 0xFF,
                             narrowed, g_battle_command_stream->group, (u8)special);
                battle_roster_change_actor_secondary_class(actor, special);
            } else {
                if (secondary != 0)
                    func_0022B06C(actor, &lists.modifier);
                func_0021D334(0x1F, time, actor, 0, value >> 8, value & 0xFF,
                             narrowed, g_battle_command_stream->group, lists.modifier);
                actor->scheduled_time = time;
            }
        } else {
            value /= 2;
            if (value <= 0)
                value = 1;
            if (value >= 10000)
                value = 9999;
            func_0021D334(0x1F, time, actor, 1, value >> 8, value & 0xFF,
                         narrowed, g_battle_command_stream->group, 0);
            func_0022A7B8(actor, 0, time, value, narrowed, 0);
            actor->scheduled_time = time;
        }
        if (maximum < actor->scheduled_time)
            maximum = actor->scheduled_time;
    }
    for (i = 0; i < 20; ++i) {
        scanObject = battle_roster_lookup_actor(i);
        if (battle_actor_is_absent_or_has_flag_0(scanObject) != 0)
            continue;
        if (battle_actor_has_flag_12(scanObject) != 0)
            continue;
        if (battle_actor_is_side_one(scanObject) == 0 && (void *)temporary_actor != scanObject)
            break;
    }
    lists.single[0] = battle_roster_find_actor_index(scanObject);
    lists.single[1] = -1;
    --time;
    for (i = 0; i < descriptor.count; ++i) {
        lists.ids[i] = descriptor.ids[i];
        lists.flags[i] = 0;
    }
    lists.flags[i] = -1;
    lists.ids[i] = -1;
    func_0021D2C0(0x16, time, 0, input[1],
        (int)lists.single, (int)lists.ids, (int)lists.flags);
    func_0021D230(0x3E, time, scanObject, 8);
    /* This final maximum update is otherwise dead. KMC late jump cleanup
       leaves its spill reload in the retail code; it does not set outTime. */
    if (maximum < time)
        maximum = time;
    *outTime += 0x200;
    *(int *)&g_battle_command_stream->field_825[3] = *outTime;
    func_0021D230(0x20, *outTime, 0, g_battle_command_stream->group);
    func_00023780(temporary_actor, 0xF8);
    return 1;
}

/*
 * An inline parameter keeps these two output addresses as direct call arguments.
 * A separate early address invariant changes LOOP hoisting and the saved frame.
 */
static inline void resolve_side(int *outTime, int side)
{
    battle_schedule_legion_support_attack(outTime, side);
}

void battle_build_command_stream(void)
{
    struct {
        BattleResolutionRecord records[6];
        int outTime;
    } work;
    BattleResolutionRecord selected;
    BattleRosterRecord *actor;
    BattleCommandStream *initialContext;
    BattleCommandStream *finalContext;
    BattleCommandStream *clearContext;
    BattleSceneContext *global;
    u8 *descriptor;
    int i;
    int maximum;
    int stopped;
    int oldRetry;
    int empty;
    int retries;
    u16 descriptorIndex;
    u32 globalTime;
    u32 finalTime;
    /* Sharing the count/time scalar preserves its saved register across these phases. */
    int savedValue;

    battle_load_lookup_tables();
    g_battle_command_stream->group = 0;
    g_battle_command_stream->field_822 = 0;
    initialContext = g_battle_command_stream;
    initialContext->wait = 0;
    initialContext->wait_limit = 0;
    global = g_battle_scene_context;
    initialContext->length = 0;
    *(u32 *)&initialContext->field_825[3] = 0;
    initialContext->word_00 = 0;
    global->field_6088 = 0;
    clearContext = g_battle_command_stream;
    global->result_flags = 0;
    func_00023780(clearContext->commands, sizeof(clearContext->commands));
    for (i = 0; i < 20; ++i) {
        actor = battle_roster_lookup_actor(i);
        if (actor != 0)
            actor->scheduled_time = 0;
    }

    descriptorIndex = *(u16 *)g_battle_scene_context->field_6076;
    work.outTime = 0;
    if (descriptorIndex != 0) {
        descriptor = (u8 *)func_001F21A4(descriptorIndex & 0xFF);
        /* The original has no local bit-index guard; its byte domain is upstream. */
        D_801939CC &= ~(1u << descriptor[0]);
        func_00232458(descriptor, &work.outTime);
        *(u16 *)g_battle_scene_context->field_6076 = 0;
    }

    for (;;) {
        if (g_battle_scene_context->forced_result_mode != 0 || func_0020F8DC() != 0)
            break;
        battle_build_row_action_order(work.records);
        battle_prioritize_side_one_row(work.records);
        stopped = 0;
        retries = 3;
        do {
            if (work.records[0].actors[0] != 0) {
                empty = work.records[0].actors[0] == 0;
                goto record_ready;
            }
            g_battle_command_stream->word_00++;
            {
                int firstQuantity;
                int secondQuantity;
                int side;
                int complete;
                if (func_0020BF8C() == 0) {
                    if (func_0020BF7C() == 0) {
                        firstQuantity = battle_count_legion_support_soldiers(0);
                        secondQuantity = battle_count_legion_support_soldiers(1);
                        savedValue = (firstQuantity != 0) + (secondQuantity != 0);
                    } else {
                        savedValue = 0;
                    }
                } else {
                    savedValue = 0;
                }
                if (savedValue == 0) {
                    complete = 0;
                    goto missing_head_checked;
                }
                side = battle_choose_legion_support_first_side();
                resolve_side(&work.outTime, side);
                if (func_0020F8DC() != 0) {
                    complete = 1;
                    goto missing_head_checked;
                }
                if (savedValue == 2) {
                    resolve_side(&work.outTime, side == 0);
                    if (func_0020F8DC() != 0) {
                        complete = 1;
                        goto missing_head_checked;
                    }
                }
                complete = 0;
missing_head_checked:
                if (complete) {
                    stopped = 1;
                    break;
                }
            }
            battle_build_row_action_order(work.records);
            /* Test before decrement: the missing-head path may run four times. */
            oldRetry = retries;
            --retries;
        } while (oldRetry);
        empty = work.records[0].actors[0] == 0;
record_ready:
        if (empty | stopped)
            break;
        selected = work.records[0];
        if (func_00230A9C(&selected, &work.outTime) != 0 ||
            func_0022F580(&selected, &work.outTime) != 0) {
            if (func_0020F8DC() != 0)
                break;
            continue;
        }
        if (selected.actors[0] == 0)
            continue;
        battle_actor_resolve_turn(selected.actors[0], &work.outTime);
        if (func_0020F8DC() != 0)
            break;
        if (selected.actors[1] == 0)
            continue;
        battle_actor_resolve_turn(selected.actors[1], &work.outTime);
        if (func_0020F8DC() != 0)
            break;
        if (selected.actors[2] == 0)
            continue;
        battle_actor_resolve_turn(selected.actors[2], &work.outTime);
        if (func_0020F8DC() != 0)
            break;
    }

    maximum = 0;
    for (i = 0; i < 20; ++i) {
        actor = battle_roster_lookup_actor(i);
        if (actor != 0 && maximum < actor->scheduled_time)
            maximum = actor->scheduled_time;
        finalTime = maximum;
    }
    globalTime = *(u32 *)&g_battle_command_stream->field_825[3];
    if (globalTime >= finalTime)
        finalTime = globalTime;
    savedValue = finalTime;
    g_battle_scene_context->field_6086 = 0;
    if ((func_0020BF7C() != 0 || func_0020BF8C() != 0) &&
        (func_0020F80C() != 0 || g_battle_scene_context->forced_result_mode != 0))
        g_battle_scene_context->field_6086 = 1;
    func_0021D1CC(0x41, (u32)savedValue + 20);
    battle_free_lookup_tables();
    finalContext = g_battle_command_stream;
    finalContext->group = 0;
    finalContext->cursor = 0;
    finalContext->elapsed = 0;
    finalContext->time = 0;
    g_battle_command_stream->field_822 = 0;
    g_battle_command_stream->word_00 = 0;
}

int func_002331AC(const void *left_slot, const void *right_slot)
{
    SideObject *left = *(SideObject *const *)left_slot;
    SideObject *right = *(SideObject *const *)right_slot;

    if (battle_actor_is_side_zero(left)) {
        return left->roster.formation_row - right->roster.formation_row;
    }
    return right->roster.formation_row - left->roster.formation_row;
}
