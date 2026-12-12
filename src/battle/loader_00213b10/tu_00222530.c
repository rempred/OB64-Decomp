#include "common/syncprintf.h"
#include "common/types.h"
#include "game/battle_callbacks.h"
#include "game/battle_predicates.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"
#include "game/class_comparison.h"
#include "game/combat_evaluator.h"
#include "game/combat_selector.h"

typedef struct TerminalPosition {
    unsigned char prefix[0x1C];
    short x;
    short y;
    short z;
} TerminalPosition;

enum {
    CMD_GROUP_WAIT_ENTRY = 0x1E,
    CMD_GROUP_WAIT_END = 0x20,
    ACTOR_INDEX_BROADCAST = 0xFF,
    STREAM_MODE_BROADCAST = 0x79,
    BATTLE_FLAG_STRIKE_APPLIED = 0x2000
};

typedef struct BattleImpactStats {
    u32 words[8];
    u32 flags;
    u32 word44;
} BattleImpactStats;

typedef struct BattleImpactActor {
    u8 prefix[0x20];
    BattleImpactStats stats;
    u8 gap48[0x5D];
    u8 result_kind;
    u8 amount_high;
    u8 amount_low;
    u8 param_a8;
    u8 param_a9;
    u8 param_aa;
    u8 param_ab;
    u32 command_offsets[9];
    u8 queued_count;
    u8 reload_pending;
} BattleImpactActor;

/* Matches the parameter struct layout used by func_0022390C/3978/39D8/472C. */
typedef struct {
    u8 unk00[0x40];
    s32 flags;
    u8 unk44[0x50];
    s32 w94;
} Msg21;

typedef struct {
    u8 b[8];
} Col222;

typedef struct {
    u8 prefix[0x40];
    void *object;
} StrikeResource;

typedef union {
    struct {
        u32 words[19];
        StrikeResource *resource;
    } source;
    Func001F0E64Record selector;
    Func001F197CState evaluator;
} StrikeRecord;

typedef struct {
    u8 prefix[0x44];
    StrikeRecord record;
} StrikeChild;

static const char D_801E6F00[8] = "NULL\n";

float func_001FF7EC(short x, short z);
s32 func_0020BF98(void);
void *battle_roster_lookup_actor(u32 index);
void func_0021CB30(u32 time);
u32 battle_command_next_offset(u32 offset);
void battle_actor_write_back_record(void *actor);
u8 **D_801C8FE8(s32 i);
s32 D_801C8E30(u8 **u);
void D_8020B1E0(u8 mode, s16 *in, u16 *out);
u8 D_801BC76C(void);
u8 D_801BC838(void);
u8 D_801BC914(void);
void battle_roster_write_back_members(void);
void func_00048294(void);
s32 func_0004813C(s32);
void func_000466f4(void);
void func_0021D200(s32, s32, void *);
void func_0021D230(s32, s32, void *, s32);
void func_0021D25C(s32, s32, void *, s32, s32);
void func_0021D28C(s32, s32, void *, s32, s32, s32);
void D_801D9F60(s32 a, s32 b, void *c, s32 d);
void D_801D9F30(s32 a, s32 b, void *c);
s32 D_801C8E9C(void *u);
void D_801D9FF0(s32 a, s32 b, void *c, s32 d, s32 e, s32 f, s32 g);
void D_801D9F8C(s32 a, s32 b, void *c, s32 d, s32 e);
void D_801D9FBC(s32 a, s32 b, void *c, s32 d, s32 e, s32 f);
s32 D_801C8E64(u8 *u);
s32 D_801C8E80(u8 *u);
s32 D_801C8C74(void *u);
s32 D_801CA29C(void *u);
s32 D_801C9FB4(s32 a, s32 b);

static void func_00223514(u8 *m, s32 a, s32 pos, s32 c);
void func_00223874(u8 *o, s32 a, s32 b, s32 c, u8 d);
static void func_0022390C(Msg21 *m, s32 a, s32 b, s32 c);
void func_00223978(Msg21 *m, s32 a, s32 b);
static void func_002239D8(Msg21 *m, s32 a, s32 b);
static void func_00223A38(u8 *m, s32 a, s32 b, u8 k);
static void func_002242E4(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 f);
static void func_0022431C(unsigned char *actor, int argument, int time, int amount, int parameter);
static void func_0022434C(u8 *m, s32 a, s32 pos, s32 c, s32 d, s32 e);
static void func_002244A8(u8 *m, s32 a, s32 pos, s32 c, s32 e);
static void func_0022472C(Msg21 *m, s32 a, s32 b, s32 d, s32 e);

int func_00222530(TerminalPosition *first, TerminalPosition *second)
{
    int value = (int)func_001FF7EC(first->x, first->z);

    second->y = (short)value;
    first->y = (short)value;
    return value;
}

inline s32 func_0022257C(void *record, s32 selector, s32 *out)
{
    StrikeRecord local;

    /* The five retail copy iterations each transfer four words: retain the
     * complete 0x50-byte envelope, including its final pointer word. */
    local = *(StrikeRecord *)record;
    func_001F0E64(&local.selector, selector);
    return func_001F197C(
        ((StrikeRecord *)record)->source.resource->object, &local.evaluator, out);
}

s32 func_00222604(void *record, s32 incoming_flags)
{
    s32 result;
    s32 flags;
    s32 selector;
    s32 predicate;

    flags = incoming_flags;
    result = 0;
    /* Retail performs this query even when the 0x8000 flag rejects the record. */
    selector = func_0020BF98();
    if (flags & 0x8000) {
        return 0;
    }
    if (battle_actor_is_side_zero(record) != 0 && (flags & 0x400) != 0) {
        result = 1;
    }
    if (battle_actor_is_side_one(record) != 0 && (flags & 0x400) == 0) {
        result = 1;
    }
    result &= 0 - (selector != 0);
    if (result != 0) {
        if (selector == 0xFF) {
            predicate = battle_actor_has_flag_9(record) != 0;
        } else {
            predicate = class_ids_are_equivalent(((BattleRosterRecord *)record)->primary_class_id.bytes.low, selector) != 0;
        }
        result &= 0 - predicate;
    }
    return result;
}

static inline void clear_command_wait(u32 command_offset, int preserve_current)
{
    if (preserve_current && command_offset == g_battle_command_stream->cursor) {
        g_battle_command_stream->commands[command_offset + 2] = g_battle_command_stream->elapsed;
    } else {
        g_battle_command_stream->commands[command_offset + 2] = 0;
    }
}

static inline void update_group_waits(int preserve_current)
{
    u32 scan_offset;
    u32 entry_offset;

    if (g_battle_command_stream->remaining != 0) {
        return;
    }

    for (scan_offset = 0; scan_offset < (u32)g_battle_command_stream->length; scan_offset = battle_command_next_offset(scan_offset)) {
        if (g_battle_command_stream->commands[scan_offset] == CMD_GROUP_WAIT_ENTRY) {
            entry_offset = scan_offset;
            while (g_battle_command_stream->commands[scan_offset] == CMD_GROUP_WAIT_ENTRY) {
                scan_offset = battle_command_next_offset(scan_offset);
            }
            if (g_battle_command_stream->commands[scan_offset] == CMD_GROUP_WAIT_END &&
                g_battle_command_stream->commands[scan_offset + 3] == g_battle_command_stream->group) {
                while (g_battle_command_stream->commands[entry_offset] == CMD_GROUP_WAIT_ENTRY) {
                    clear_command_wait(entry_offset, preserve_current);
                    entry_offset = battle_command_next_offset(entry_offset);
                }
                clear_command_wait(entry_offset, preserve_current);
                break;
            }
        }
    }
}

void battle_consume_strike_contact(s16 actor_index, s32 argument)
{
    BattleImpactActor *actor;
    BattleImpactStats saved_stats;
    u8 *command;
    int amount;

    if (g_battle_command_stream == 0) {
        return;
    }

    if (actor_index == ACTOR_INDEX_BROADCAST && g_battle_command_stream->mode == STREAM_MODE_BROADCAST) {
        func_0021CB30(g_battle_command_stream->time);
        update_group_waits(1);
        return;
    }

    actor = battle_roster_lookup_actor(actor_index);
    if (actor == 0) {
        int stopped = 0;
        int resume = 1;
        func_80093540(D_801E6F00);
        while (stopped != resume) {
        }
    }

    if (actor->queued_count == 0) {
        return;
    }

    saved_stats = actor->stats;
    g_battle_command_stream->wait = g_battle_command_stream->wait_limit;
    if (actor->reload_pending) {
        u32 *command_offsets = actor->command_offsets;
        command = &g_battle_command_stream->commands[command_offsets[actor->queued_count]];
        actor->result_kind = command[4];
        actor->amount_high = command[5];
        actor->amount_low = command[6];
        actor->param_a8 = command[7];
        actor->param_a9 = command[8];
        actor->param_aa = command[9];
    }

    amount = (actor->amount_high << 8) + actor->amount_low;
    switch (actor->result_kind) {
    case 0:
        func_002242E4((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->param_a8, actor->param_aa);
        break;
    case 1:
        func_0022431C((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->param_a8);
        break;
    case 2:
        func_00223874((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->param_aa);
        break;
    case 3:
        func_0022390C((Msg21 *)actor, argument, g_battle_command_stream->time, actor->param_a8);
        break;
    case 4:
        func_00223978((Msg21 *)actor, argument, g_battle_command_stream->time);
        break;
    case 6:
        func_00223A38((u8 *)actor, argument, g_battle_command_stream->time, actor->amount_high);
        break;
    case 7:
        func_002239D8((Msg21 *)actor, argument, g_battle_command_stream->time);
        break;
    case 11:
        func_00223514((u8 *)actor, argument, g_battle_command_stream->time, actor->amount_low);
        break;
    case 13:
        func_0022434C((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->param_a8, actor->param_aa);
        saved_stats.flags |= BATTLE_FLAG_STRIKE_APPLIED;
        break;
    case 14:
        func_002244A8((u8 *)actor, argument, g_battle_command_stream->time, actor->amount_low, actor->param_aa);
        saved_stats.flags |= BATTLE_FLAG_STRIKE_APPLIED;
        break;
    case 15:
        func_0022472C((Msg21 *)actor, argument, g_battle_command_stream->time, actor->param_aa, amount);
        break;
    }

    func_0021CB30(g_battle_command_stream->time);
    actor->stats = saved_stats;
    battle_actor_write_back_record(actor);
    actor->queued_count--;
    g_battle_command_stream->remaining--;
    update_group_waits(0);
}

void func_00222CA8(s16 id) {
    s32 i;
    u32 j;
    u8 **u;
    u8 *o;
    u16 out[4];
    s16 in[12];
    if (g_battle_command_stream == ((void *)0) || g_battle_command_stream->field_822 == 0) {
        return;
    }
    if (g_battle_command_stream->field_821 != id) {
        return;
    }
    for (i = 0; i < 20; i++) {
        u = D_801C8FE8(i);
        if (D_801C8E30(u) != 0) {
            continue;
        }
        for (j = 0; j < 3; j++) {
            o = u[j];
            if (o != ((void *)0)) {
                in[0] = o[0x37];
                in[1] = o[0x38];
                in[2] = o[0x39];
                in[3] = o[0x3A];
                in[5] = o[0x3B];
                in[6] = o[0x3C];
                in[7] = o[0x3D];
                D_8020B1E0(o[0x36], in, out);
                o[0x3B] = out[0];
                o[0x3C] = out[1];
                o[0x3D] = out[2];
                o[0x38] = D_801BC76C();
                o[0x39] = D_801BC838();
                o[0x3A] = D_801BC914();
                o[0x36] = 0;
                o[0x37] = 10;
            }
        }
        if (u[6] != ((void *)0)) {
            *(Col222 *)(u[6] + 0x36) = *(Col222 *)(u[0] + 0x36);
        }
        if (u[7] != ((void *)0)) {
            *(Col222 *)(u[7] + 0x36) = *(Col222 *)(u[0] + 0x36);
        }
    }
    g_battle_command_stream->field_822 = 0;
}

static inline s32 playback_length(void *actor_bytes, s32 selector)
{
    BattleRosterRecord *actor = actor_bytes;
    StrikeChild *child = actor->primary_children[0];
    StrikeRecord *record = &child->record;
    StrikeRecord copy = *record;
    func_001F0E64(&copy.selector, selector);
    return func_001F197C(record->source.resource->object, &copy.evaluator, 0);
}

static inline u32 read_strike_flags(void)
{
    u32 flags;
    battle_roster_write_back_members();
    func_00048294();
    flags = func_0004813C(0x10);
    func_000466f4();
    return flags;
}

static inline s32 allows_followup(u8 *actor, u32 flags)
{
    s32 allowed = 0;
    s32 class_id = func_0020BF98();
    if (flags & 0x8000)
        return 0;
    if (battle_actor_is_side_zero(actor) && (flags & 0x400))
        allowed = 1;
    if (battle_actor_is_side_one(actor) && !(flags & 0x400))
        allowed = 1;
    if (class_id == 0)
        allowed = 0;
    if (allowed) {
        if (class_id == 0xFF) {
            if (!battle_actor_has_flag_9(actor))
                allowed = 0;
        } else if (!class_ids_are_equivalent(((BattleRosterRecord *)actor)->primary_class_id.bytes.low, class_id)) {
            allowed = 0;
        }
    }
    return allowed;
}

static s32 func_00222E50(u8 *actor, s32 time, u8 kind)
{
    u32 flags;

    switch (kind) {
    case 3:
        func_0021D230(0x23, time, actor, 0xFF);
        time += playback_length(actor, 0x26);
        time += 0x16;
        ((BattleRosterRecord *)actor)->battle_flags |= 2;
        func_0021D200(0x2C, time, actor);
        flags = read_strike_flags();
        if (flags && allows_followup(actor, flags)) {
            func_0021D25C(0x1D, time, actor, 0xFF, 0x24);
            return time + playback_length(actor, 0x24);
        }
        return time;
    case 8:
        func_0021D28C(0x1A, time, actor, 0xFF, 0, 0);
        time += playback_length(actor, 0x20);
        ((BattleRosterRecord *)actor)->battle_flags |= 8;
        func_0021D200(0x2C, time, actor);
        return time;
    case 4:
        func_0021D230(0x25, time, actor, 0xFF);
        time += playback_length(actor, 0x22);
        ((BattleRosterRecord *)actor)->battle_flags |= 4;
        func_0021D200(0x2C, time, actor);
        return time;
    case 10:
        func_0021D230(0x27, time, actor, 0xFF);
        ((BattleRosterRecord *)actor)->battle_flags |= 0x10;
        break;
    case 5:
        func_0021D230(0x29, time, actor, 0xFF);
        break;
    case 6:
        func_0021D230(0x2A, time, actor, 0xFF);
        break;
    case 11:
        func_0021D230(0x2B, time, actor, 0xFF);
        if (battle_actor_has_flag_1(actor)) {
            func_0021D230(0x24, time, actor, 0xFF);
            time += playback_length(actor, 0x27);
            time += 0x16;
            func_0021D200(0x2C, time, actor);
        } else if (battle_actor_has_flag_3(actor)) {
            func_0021D230(0x1B, time, actor, 0xFF);
            time += playback_length(actor, 0x21);
        } else if (battle_actor_has_flag_2(actor)) {
            func_0021D230(0x26, time, actor, 0xFF);
            time += playback_length(actor, 0x23);
        } else if (battle_actor_has_flag_4(actor)) {
            func_0021D230(0x28, time, actor, 0xFF);
        }
        ((BattleRosterRecord *)actor)->battle_flags &= ~0x3E;
        return time;
    case 2:
        break;
    }
    if (!battle_actor_has_flag_1(actor)) {
        if (battle_actor_has_flag_3(actor)) {
            func_0021D25C(0x1D, time, actor, 0xFF, 0x20);
            time += playback_length(actor, 0x20);
        } else if (battle_actor_has_flag_2(actor)) {
            func_0021D25C(0x1D, time, actor, 0xFF, 0x22);
            time += playback_length(actor, 0x22);
        }
    }
    return time;
}

static void func_00223514(u8 *m, s32 a, s32 pos, s32 c) {
    u32 f;
    if (D_801C8E9C(m) == 0) {
        D_801D9FF0(0xC, pos, m, 0xFF, 0xFF, 0xFF, c & 0xFF);
        pos += func_0022257C(*(u8 **)m + 0x44, 0x11, 0) + a;
        D_801D9F60(0xD, pos, m, 0xFF);
        pos += func_0022257C(*(u8 **)m + 0x44, 0x12, 0);
        D_801D9F60(0x23, pos, m, 0xFF);
        pos += func_0022257C(*(u8 **)m + 0x44, 0x26, 0);
        pos += 0x16;
        ((BattleRosterRecord *)m)->battle_flags |= 2;
        D_801D9F30(0x2C, pos, m);
        f = read_strike_flags();
        if (f != 0 && allows_followup(m, f)) {
            D_801D9F8C(0x1D, pos, m, 0xFF, 0x24);
            func_0022257C(*(u8 **)m + 0x44, 0x24, 0);
        }
    } else {
        D_801D9FF0(0xC, pos, m, 0xFF, 0xFF, 0xFF, c & 0xFF);
    }
}

void func_00223874(u8 *o, s32 a, s32 b, s32 c, u8 d) {
    s32 e;
    D_801D9FBC(0x18, b, o, 0xFF, c >> 8, c & 0xFF);
    e = b + a;
    D_801D9F60(0x19, e, o, 0xFF);
    ((BattleRosterRecord *)o)->scheduled_time = func_00222E50(o, e, d);
}

static void func_0022390C(Msg21 *m, s32 a, s32 b, s32 c) {
    D_801D9FBC(0x1A, b, m, 0xFF, b + 100, c);
    m->w94 = b + a;
    m->flags |= 8;
}

void func_00223978(Msg21 *m, s32 a, s32 b) {
    D_801D9F60(0x25, b, m, 0xFF);
    m->w94 = b + a;
    m->flags |= 4;
}

static void func_002239D8(Msg21 *m, s32 a, s32 b) {
    D_801D9F60(0x27, b, m, 0xFF);
    m->w94 = b + a;
    m->flags |= 0x10;
}

static void func_00223A38(u8 *m, s32 a, s32 b, u8 k) {
    D_801D9F8C(0x11, b, m, 0xFF, k);
    b += func_0022257C(*(u8 **)m + 0x44, 0x19, 0) + a;
    D_801D9F60(0x12, b, m, 0xFF);
    b += func_0022257C(*(u8 **)m + 0x44, 0x1A, 0);
    ((BattleRosterRecord *)m)->scheduled_time = b;
}

static void func_00223B78(u8 *m, s32 pos, s32 hit, u8 extra) {
    if (D_801C8E9C(m) == 0) {
        D_801D9F60(hit ? 0xD : 0x12, pos, m, 0xFF);
        pos += func_0022257C(*(u8 **)m + 0x44, hit ? 0x12 : 0x1A, 0);
    } else {
        D_801D9F30(0x2C, pos, m);
    }
    if (extra != 0) {
        pos = func_00222E50(m, pos, extra);
    } else if (D_801C8E9C(m) == 0) {
        if (D_801C8E64(m) != 0) {
            D_801D9F8C(0x1D, pos, m, 0xFF, 0x20);
            pos += func_0022257C(*(u8 **)m + 0x44, 0x20, 0);
        } else if (D_801C8E80(m) != 0) {
            D_801D9F8C(0x1D, pos, m, 0xFF, 0x22);
            pos += func_0022257C(*(u8 **)m + 0x44, 0x22, 0);
        }
    }
    ((BattleRosterRecord *)m)->scheduled_time = pos;
}

static void func_00223D9C(u8 *m, s32 pos, u8 kind) {
    s32 f;
    s32 n;
    ((BattleRosterRecord *)m)->hp = 0;
    ((BattleRosterRecord *)m)->battle_flags = (((BattleRosterRecord *)m)->battle_flags & ~0x3EU) | 1;
    f = read_strike_flags();
    if (f != 0 && allows_followup(m, f)) {
        D_801D9F8C(0x1D, pos, m, 0xFF, 0x24);
        func_0022257C(*(u8 **)m + 0x44, 0x24, 0);
        return;
    }
    n = func_0022257C(*(u8 **)m + 0x44, 0x1D, 0);
    if (kind == 7) {
        D_801D9F60(0x30, pos, m, 0xFF);
        D_801D9F60(0x31, pos + n, m, 0xFF);
    } else {
        D_801D9F60(0x13, pos, m, 0xFF);
        D_801D9F60(0x14, pos + n, m, 0xFF);
    }
    ((BattleRosterRecord *)m)->scheduled_time = pos + n;
}

static void func_00224004(u8 *actor, s32 argument, s32 time, s32 amount, s32 parameter, u8 f, s32 g, s32 h, s32 k) {
    s32 delay;
    s32 before;
    s32 after;
    s32 bits;
    if (D_801C8E9C(actor) == 0) {
        delay = func_0022257C(*(u8 **)actor + 0x44, g ? 0x11 : 0x19, 0) + argument;
        if (g == 0) {
            D_801D9FF0(0x10, time, actor, 0xFF, amount >> 8, amount & 0xFF, parameter);
        } else {
            D_801D9FF0(k ? 0x32 : 0xC, time, actor, 0xFF, amount >> 8, amount & 0xFF, parameter);
            if (h) {
                D_801D9FF0(0x17, time, 0, 0x5D, parameter, g_battle_command_stream->field_821, D_801CA29C(actor));
            }
        }
    } else {
        delay = 6;
        D_801D9FF0(k ? 0x32 : 0xC, time, actor, 0xFF, amount >> 8, amount & 0xFF, parameter);
        if (h) {
            D_801D9FF0(0x17, time, 0, 0x5D, parameter, g_battle_command_stream->field_821, D_801CA29C(actor));
        }
    }
    if (D_801C8C74(actor)) {
        if (amount < ((BattleRosterRecord *)actor)->hp) {
            after = D_801C9FB4(((BattleRosterRecord *)actor)->hp - amount, ((BattleRosterRecord *)actor)->max_hp);
            before = D_801C9FB4(((BattleRosterRecord *)actor)->hp, ((BattleRosterRecord *)actor)->max_hp);
            ((BattleRosterRecord *)actor)->hp -= amount;
            if (before != after) {
                bits = ((1 << before) - 1) ^ ((1 << after) - 1);
                D_801D9F60(0x13, time + delay, actor, bits);
                delay += func_0022257C(*(u8 **)actor + 0x44, 0x1D, 0);
                D_801D9F60(0x15, time + delay, actor, bits);
            }
            if (after != 0) {
                func_00223B78(actor, time + delay, g, f);
            }
        } else {
            func_00223D9C(actor, time + delay, f);
        }
    } else if (amount < ((BattleRosterRecord *)actor)->hp) {
        ((BattleRosterRecord *)actor)->hp -= amount;
        func_00223B78(actor, time + delay, g, f);
    } else {
        func_00223D9C(actor, time + delay, f);
    }
}

static void func_002242E4(u8 *a, s32 b, s32 c, s32 d, s32 e, u8 f) {
    func_00224004(a, b, c, d, e, f, 1, 0, 0);
}

static void func_0022431C(unsigned char *actor, int argument, int time, int amount, int parameter)
{
    func_00224004(actor, argument, time, amount, parameter, 0, 0, 0, 0);
}

static void func_0022434C(u8 *m, s32 a, s32 pos, s32 c, s32 d, s32 e) {
    BattleRosterRecord *busy[6];
    s32 n = 0;
    s32 i;
    BattleRosterRecord *u;
    s32 line;
    BattleSceneContext *base;
    ((BattleRosterRecord *)m)->scheduled_time = pos;
    for (i = 0; i < 20; i++) {
        u = &g_battle_scene_context->roster[i];
        if (u->battle_flags & 0x2000) {
            busy[n++] = u;
        }
    }
    for (i = 0; i < n; i++) {
        s32 t = busy[i]->scheduled_time;
        if (((BattleRosterRecord *)m)->scheduled_time < t) {
            ((BattleRosterRecord *)m)->scheduled_time = t;
        }
    }
    if (pos < ((BattleRosterRecord *)m)->scheduled_time) {
        pos = ((BattleRosterRecord *)m)->scheduled_time;
    }
    func_00224004(m, a, pos, c, d, 0, 1, 0, 0);
    line = ((BattleRosterRecord *)m)->scheduled_time;
    i = 0;
    base = g_battle_scene_context;
    for (; i < 20; i++) {
        u = &base->roster[i];
        if (u->primary_class_id.word == 0 && u->secondary_class_id.word == 0) {
            u->secondary_class_id.word = 1;
            break;
        }
    }
    D_801D9F8C(0x39, line, m, e, i);
    D_801D9F60(0x3A, line + 0x23, m, i);
    ((BattleRosterRecord *)m)->scheduled_time = line + 0x23;
}

static void func_002244A8(u8 *m, s32 a, s32 pos, s32 c, s32 e) {
    BattleRosterRecord *busy[6];
    s32 n;
    s32 i;
    BattleRosterRecord *u;
    BattleSceneContext *base;
    s32 line;
    if (D_801C8E9C(m) == 0) {
        n = 0;
        ((BattleRosterRecord *)m)->scheduled_time = pos;
        for (i = 0; i < 20; i++) {
            u = &g_battle_scene_context->roster[i];
            if (u->battle_flags & 0x2000) {
                busy[n++] = u;
            }
        }
        for (i = 0; i < n; i++) {
            s32 t = busy[i]->scheduled_time;
            if (((BattleRosterRecord *)m)->scheduled_time < t) {
                ((BattleRosterRecord *)m)->scheduled_time = t;
            }
        }
        if (pos < ((BattleRosterRecord *)m)->scheduled_time) {
            pos = ((BattleRosterRecord *)m)->scheduled_time;
        }
        D_801D9FF0(0xC, pos, m, 0xFF, 0xFF, 0xFF, c);
        line = pos + (func_0022257C(*(u8 **)m + 0x44, 0x11, 0) + a);
        D_801D9F60(0xD, line, m, 0xFF);
        line += func_0022257C(*(u8 **)m + 0x44, 0x12, 0);
        base = g_battle_scene_context;
        for (i = 0; i < 20; i++) {
            u = &base->roster[i];
            if (u->primary_class_id.word == 0 && u->secondary_class_id.word == 0) {
                u->secondary_class_id.word = 1;
                break;
            }
        }
        D_801D9F8C(0x39, line, m, e, i);
        D_801D9F60(0x3A, line + 0x23, m, i);
        ((BattleRosterRecord *)m)->scheduled_time = line + 0x23;
        return;
    }
    D_801D9FF0(0xC, pos, m, 0xFF, 0xFF, 0xFF, c);
}

static void func_0022472C(Msg21 *m, s32 a, s32 b, s32 d, s32 e) {
    D_801D9FBC(0x36, b, m, d, e >> 8, e & 0xFF);
    m->w94 = b + a;
}
