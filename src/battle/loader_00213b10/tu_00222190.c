#include "common/types.h"
#include "game/battle_roster_record.h"

float vec3_distance(const float origin[3], const float destination[3]);
float func_00201670(int sourceArt, int ownerContext);
int battle_formation_row_to_world_x(int value);
int battle_formation_column_to_world_z(int value);
unsigned char func_00201838(int sourceArt, int ownerContext);
unsigned char func_002018A0(int sourceArt, int ownerContext);
float func_002016F4(int sourceArt, int ownerContext);
void battle_roster_write_back_members(void);
void func_00048294(void);
s32 func_0004813C(s32 arg0);
void func_000466f4(void);

int func_00222190(BattleRosterRecord *actor, int x0, int z0, int x1, int z1)
{
    float origin[3];
    float destination[3];
    float distance;
    int allocation_value;

    /* Pinned GCC needs this equivalent word identity to retain the incoming
     * integer in a general register. The plain form uses a direct COP1 load
     * and is eight bytes shorter than retail. */
    allocation_value = z1 | x1;
    z1 = allocation_value & z1;

    origin[0] = (float)x0;
    origin[1] = 0.0f;
    origin[2] = (float)z0;
    destination[0] = (float)x1;
    destination[1] = 0.0f;
    destination[2] = (float)z1;
    distance = vec3_distance(origin, destination);
    distance /= func_00201670(actor->primary_class_id.word, actor->secondary_class_id.word);
    return (int)distance;
}

int func_0022222C(BattleRosterRecord *actor, BattleRosterRecord *target, int x, int z)
{
    float origin[3];
    float destination[3];
    int target_x;
    int target_z;
    unsigned char sourceAdjustment;
    unsigned char targetAdjustment;
    int adjustment;
    float distance;

    target_x = battle_formation_row_to_world_x(target->formation_row);
    target_z = battle_formation_column_to_world_z(target->formation_column);
    sourceAdjustment = func_00201838(actor->primary_class_id.word, actor->secondary_class_id.word);
    targetAdjustment = func_002018A0(target->primary_class_id.word, target->secondary_class_id.word);
    adjustment = (int)sourceAdjustment + (int)targetAdjustment;
    origin[0] = (float)x;
    origin[1] = 0.0f;
    origin[2] = (float)z;
    destination[0] = (float)target_x;
    destination[1] = 0.0f;
    destination[2] = (float)target_z;
    distance = vec3_distance(origin, destination);
    distance -= (float)adjustment;
    distance /= func_00201670(actor->primary_class_id.word, actor->secondary_class_id.word);
    return (int)distance;
}

int func_00222344(BattleRosterRecord *actor, int x0, int z0, int x1, int z1)
{
    float destination[3];
    float origin[3];
    float distance;
    int allocation_value;

    /* The plain form loads the fifth integer directly through COP1 and is
     * eight bytes short. Reuse the equivalent word identity proven for the
     * corresponding incoming argument in func_00222190. */
    allocation_value = z1 | x1;
    z1 = allocation_value & z1;

    destination[0] = (float)x1;
    destination[1] = 0.0f;
    destination[2] = (float)z1;
    origin[0] = (float)x0;
    origin[1] = 0.0f;
    origin[2] = (float)z0;
    distance = vec3_distance(destination, origin);
    distance /= func_002016F4(actor->primary_class_id.word, actor->secondary_class_id.word);
    return (int)distance;
}

int func_002223E0(BattleRosterRecord *actor, BattleRosterRecord *target, int formation_column, int formation_row, int x, int z)
{
    float origin[3];
    float destination[3];
    int target_x;
    int target_z;
    unsigned char sourceAdjustment;
    unsigned char targetAdjustment;
    int adjustment;
    float distance;

    target_x = battle_formation_row_to_world_x(formation_row);
    target_z = battle_formation_column_to_world_z(formation_column);
    origin[0] = (float)x;
    origin[1] = 0.0f;
    origin[2] = (float)z;
    destination[0] = (float)target_x;
    destination[1] = 0.0f;
    destination[2] = (float)target_z;
    distance = vec3_distance(origin, destination);
    sourceAdjustment = func_00201838(actor->primary_class_id.word, actor->secondary_class_id.word);
    targetAdjustment = func_002018A0(target->primary_class_id.word, target->secondary_class_id.word);
    adjustment = (int)sourceAdjustment + (int)targetAdjustment;
    distance -= (float)adjustment;
    distance /= func_002016F4(actor->primary_class_id.word, actor->secondary_class_id.word);
    return (int)distance;
}

s32 func_002224F4(void)
{
    s32 result;

    battle_roster_write_back_members();
    func_00048294();
    result = func_0004813C(0x10);
    func_000466f4();
    return result;
}
