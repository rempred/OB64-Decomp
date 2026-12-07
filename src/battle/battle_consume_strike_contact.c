#include "game/battle_callbacks.h"
#include "common/syncprintf.h"

typedef struct {
    u32 words[8];
    u32 flags;
    u32 word44;
} ImpactStats;

typedef struct {
    u8 prefix[0x20];
    ImpactStats stats;
    u8 gap48[0x5D];
    u8 result, high, low, byteA8, byteA9, byteAA, byteAB;
    u32 offsets[9];
    u8 queued, reload;
} ImpactActor;

typedef struct {
    u32 word00, elapsed, time, word0C;
    u8 commands[0x800];
    u32 cursor, length;
    u8 wait, wait_limit, gap81A[6], mode, byte821, byte822, group, remaining;
} ImpactStream;

typedef struct {
    u8 unk00[0x40];
    s32 flags;
    u8 unk44[0x50];
    s32 w94;
} Msg21;

extern ImpactStream *g_battle_command_stream;
extern const char D_801E6F00[];
extern void *battle_roster_lookup_actor(u32 index);
extern void func_0021CB30(u32 time);
extern u32 func_0021C970(u32 offset);
extern void battle_actor_write_back_record(void *actor);
extern void func_002242E4(u8 *, int, int, int, int, u8);
extern void func_0022431C(u8 *, int, int, int, int);
extern void func_00223874(u8 *, int, int, int, u8);
extern void func_0022390C(Msg21 *, int, int, int);
extern void func_00223978(Msg21 *, int, int);
extern void func_00223A38(u8 *, int, int, u8);
extern void func_002239D8(Msg21 *, int, int);
extern void func_00223514(u8 *, int, int, int);
extern void func_0022434C(u8 *, int, int, int, int, int);
extern void func_002244A8(u8 *, int, int, int, int);
extern void func_0022472C(Msg21 *, int, int, int, int);

static inline void update_group_waits(int preserve_current)
{
    u32 scan, first;

    if (g_battle_command_stream->remaining != 0)
        return;
    for (scan = 0; scan < g_battle_command_stream->length; scan = func_0021C970(scan)) {
        if (g_battle_command_stream->commands[scan] == 0x1E) {
            first = scan;
            while (g_battle_command_stream->commands[scan] == 0x1E)
                scan = func_0021C970(scan);
            if (g_battle_command_stream->commands[scan] == 0x20 &&
                g_battle_command_stream->commands[scan + 3] == g_battle_command_stream->group) {
                while (g_battle_command_stream->commands[first] == 0x1E) {
                    if (preserve_current && first == g_battle_command_stream->cursor)
                        g_battle_command_stream->commands[first + 2] = g_battle_command_stream->elapsed;
                    else
                        g_battle_command_stream->commands[first + 2] = 0;
                    first = func_0021C970(first);
                }
                if (preserve_current && first == g_battle_command_stream->cursor)
                    g_battle_command_stream->commands[first + 2] = g_battle_command_stream->elapsed;
                else
                    g_battle_command_stream->commands[first + 2] = 0;
                break;
            }
        }
    }
}

void battle_consume_strike_contact(s16 actor_index, s32 argument)
{
    ImpactActor *actor;
    ImpactStats saved;
    u8 *command;
    int amount;

    if (g_battle_command_stream == 0)
        return;
    if (actor_index == 0xFF && g_battle_command_stream->mode == 0x79) {
        func_0021CB30(g_battle_command_stream->time);
        update_group_waits(1);
        return;
    }
    actor = battle_roster_lookup_actor(actor_index);
    if (actor == 0) {
        int stopped = 0, resume = 1;
        func_80093540(D_801E6F00);
        while (stopped != resume) {}
    }
    if (actor->queued == 0)
        return;

    saved = actor->stats;
    g_battle_command_stream->wait = g_battle_command_stream->wait_limit;
    if (actor->reload) {
        command = &g_battle_command_stream->commands[*(u32 *)((u32)actor + ((u32)actor->queued << 2) + 0xAC)];
        actor->result = command[4];
        actor->high = command[5];
        actor->low = command[6];
        actor->byteA8 = command[7];
        actor->byteA9 = command[8];
        actor->byteAA = command[9];
    }
    amount = (actor->high << 8) + actor->low;
    switch (actor->result) {
    case 0:
        func_002242E4((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->byteA8, actor->byteAA);
        break;
    case 1:
        func_0022431C((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->byteA8);
        break;
    case 2:
        func_00223874((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->byteAA);
        break;
    case 3:
        func_0022390C((Msg21 *)actor, argument, g_battle_command_stream->time, actor->byteA8);
        break;
    case 4:
        func_00223978((Msg21 *)actor, argument, g_battle_command_stream->time);
        break;
    case 6:
        func_00223A38((u8 *)actor, argument, g_battle_command_stream->time, actor->high);
        break;
    case 7:
        func_002239D8((Msg21 *)actor, argument, g_battle_command_stream->time);
        break;
    case 11:
        func_00223514((u8 *)actor, argument, g_battle_command_stream->time, actor->low);
        break;
    case 13:
        func_0022434C((u8 *)actor, argument, g_battle_command_stream->time, amount, actor->byteA8, actor->byteAA);
        saved.flags |= 0x2000;
        break;
    case 14:
        func_002244A8((u8 *)actor, argument, g_battle_command_stream->time, actor->low, actor->byteAA);
        saved.flags |= 0x2000;
        break;
    case 15:
        func_0022472C((Msg21 *)actor, argument, g_battle_command_stream->time, actor->byteAA, amount);
        break;
    }
    func_0021CB30(g_battle_command_stream->time);
    actor->stats = saved;
    battle_actor_write_back_record(actor);
    actor->queued--;
    g_battle_command_stream->remaining--;
    update_group_waits(0);
}
