#include "game/battle_roster_types.h"
#include "game/effect_callbacks_p02.h"
#include "game/effect_math_e04.h"

extern void *battle_roster_lookup_actor(unsigned int index);
extern int func_0020BDFC(BattleRosterRecord *value);

void func_0025F6C0(unsigned short *values, int count)
{
    int i;
    int j;
    unsigned short temporary;

    if (count < 2) {
        return;
    }
    for (i = 0; i < count - 1; i++) {
        for (j = i; j < count; j++) {
            if (values[i] > values[j]) {
                temporary = values[i];
                values[i] = values[j];
                values[j] = temporary;
            }
        }
    }
}

u32 func_0025F73C(s32 index)
{
    return *(unsigned char *)((signed char *)(index + 0x80220000) - 0xBB0);
}

int func_0025F74C(unsigned int index)
{
    return func_0020BDFC(battle_roster_lookup_actor(index));
}

int func_0025F770(void *state)
{
    return *(int *)((unsigned char *)state + 0x5C);
}

/* Read the scene actor's world X coordinate. */
int battle_roster_get_actor_world_x(unsigned int actor_index)
{
    unsigned char *actor_bytes = battle_roster_lookup_actor(actor_index);

    return *(int *)(actor_bytes + 0x5C);
}

int func_0025F798(void *state)
{
    return *(int *)((unsigned char *)state + 0x60);
}

/* Read the scene actor's world Y coordinate. */
int battle_roster_get_actor_world_y(unsigned int actor_index)
{
    unsigned char *actor_bytes = battle_roster_lookup_actor(actor_index);

    return *(int *)(actor_bytes + 0x60);
}

int func_0025F7C0(void *state)
{
    return *(int *)((unsigned char *)state + 0x64);
}

/* Read the scene actor's world Z coordinate. */
int battle_roster_get_actor_world_z(unsigned int actor_index)
{
    unsigned char *actor_bytes = battle_roster_lookup_actor(actor_index);

    return *(int *)(actor_bytes + 0x64);
}
