#include "common/types.h"
#include "game/army_records.h"
#include "game/battle_clash.h"
#include "game/battle_record_flag.h"
#include "game/battle_roster_record.h"
#include "game/battle_roster_side_one.h"
#include "game/battle_roster_types.h"
#include "game/battle_scene.h"

typedef struct {
    s32 field00, x, y, z;
    u8 pad10[0xC];
    s16 x1, y1, z1;
    u8 pad22[6];
    s16 x2, y2, z2;
} ChildPosition;

typedef struct { s32 x, z; } FormationOffset;

extern FormationOffset D_801E5E20[];
extern s32 D_801E5FE0[];
extern s32 D_801E5FD0[];

s32 battle_actor_has_flag_10(void *actor);
u16 D_801C8FB8(u8 *actor);
void D_801C41C8(s32 *primary, s32 *secondary, s32 *side, s32 *flag, s32 *variant, s32 mode);
u16 battle_actor_find_weapon(void *);
void func_00207658(int *, int *, int *, int *, int *, u32);
void func_001F0F6C(void *);
void func_001F102C(void *);
void func_0020CB64(BattleUnit *, BattleUnit *);
u32 func_00022e60(void);
void *battle_roster_lookup_actor(u32);

u8 *battle_find_side_legion_desc(s32 side);

inline u8 *battle_get_active_side_legion_desc(s32 side)
{
    BattleSideSource *descriptor = &g_battle_side1_source;
    if (!side) {
        descriptor--;
    }
    if (descriptor->flags & 1) {
        return battle_find_side_legion_desc(side);
    }
    return 0;
}

u8 *battle_find_side_legion_desc(s32 side)
{
    BattleSideSource *descriptor = &g_battle_side0_source + 1;
    s32 legion_index;
    u8 *first_squad;
    LegionRecord *legion;
    u8 *base;
    s32 offset;
    if (!side)
        descriptor--;

    legion_index = 0;
    base = g_legion_records[0].squads;
    legion = (LegionRecord *)(base - 2);
    first_squad = base;
    offset = 0;
    for (; legion_index < 10; legion_index++) {
        if (((u8 *)0x801969B9)[offset] & 1) {
            int group_index = descriptor->squad_index;
            LegionRecord *result = legion;
            u8 *slot = first_squad;
            do {
                if (*slot == group_index)
                    return (u8 *)result;
            } while (++slot < first_squad + 5);
        }
        legion++;
        first_squad += sizeof(LegionRecord);
        offset += sizeof(LegionRecord);
    }
    return 0;
}

inline u8 func_00224860(s32 side)
{
    u8 *legion = battle_get_active_side_legion_desc(side);
    if (legion != 0) {
        return ((LegionRecord *)legion)->formation;
    }
    return 0xFF;
}

void func_002248B0(u8 *actor, s32 new_class)
{
    s32 primary;
    s32 secondary;
    s32 side;
    s32 flag;
    s32 variant;

    primary = ((BattleRosterRecord *)actor)->primary_class_id.word;
    side = battle_actor_is_side_one(actor);
    flag = battle_actor_has_flag_10(actor);
    secondary = new_class;
    variant = D_801C8FB8(actor);
    D_801C41C8(&primary, &secondary, &side, &flag, &variant, 1);
}

void *func_00224930(void *record, int new_class, int slot)
{
    BattleRosterRecord *replacement;
    BattleRosterRecord *peer;
    int primary, secondary, side, flag, variant;
    int primary_class;
    BattleRosterRecord *source;

    new_class = (u8)new_class;
    primary_class = new_class;
    replacement = &g_battle_scene_context->roster[(u8)slot];
    source = record;
    if (source->secondary_class_id.word != source->primary_class_id.word) {
        primary_class = source->primary_class_id.word;
    }
    replacement->primary_class_id.word = primary_class;
    replacement->secondary_class_id.word = new_class;
    replacement->member_index = source->member_index;
    replacement->actions_used = source->actions_used;
    replacement->level = source->level;
    replacement->element = source->element;
    replacement->max_hp = source->max_hp;
    replacement->hp = source->hp;
    replacement->strength = source->strength;
    replacement->vitality = source->vitality;
    replacement->intelligence = source->intelligence;
    replacement->mentality = source->mentality;
    replacement->agility = source->agility;
    replacement->dexterity = source->dexterity;
    replacement->luck = source->luck;
    replacement->alignment = source->alignment;
    replacement->reference_alignment = source->reference_alignment;
    replacement->battle_flags = source->battle_flags;
    replacement->formation_row = source->formation_row;
    replacement->formation_column = source->formation_column;
    func_0020CBDC(replacement, 0);
    if (battle_actor_is_side_zero(record)) {
        peer = battle_roster_find_first_side_zero_with_flag_9();
    } else {
        peer = battle_roster_find_first_side_one_with_flag_9();
    }
    func_0020CB64((BattleUnit *)record, (BattleUnit *)peer);
    primary = replacement->primary_class_id.word;
    side = battle_actor_is_side_one(replacement);
    flag = battle_actor_has_flag_10(replacement);
    secondary = new_class;
    variant = battle_actor_find_weapon(replacement);
    func_00207658(&primary, &secondary, &side, &flag, &variant, 1);
    func_001F0F6C(replacement->primary_children[0]);
    func_001F102C(replacement->secondary_children[0]);
    return replacement;
}

/* The command copies six bytes into the roster row starting at 0xA5. */
enum {
    CHILD_FLAGS = 0xA5 - 0x98,
    CHILD_COUNT,
    CHILD_SIDE,
    CHILD_SELECTOR,
    CHILD_FIELD_A9,
    CHILD_FIELD_AA
};

void func_00224AE0(BattleRosterRecord *actor)
{
    u8 count = actor->unknown98[CHILD_COUNT];
    s32 pattern = func_00224860(actor->unknown98[CHILD_SIDE]);
    int base, i;
    if (!actor->unknown98[CHILD_SIDE]) {
        switch (pattern) {
        case 5: pattern = 7; break;
        case 6: pattern = 8; break;
        case 7: pattern = 5; break;
        case 8: pattern = 6; break;
        }
    }
    base = pattern * 6 + (actor->unknown98[CHILD_SELECTOR] & 1) * 3;
    for (i = 0; i < count; i++) {
        FormationOffset *offset = &D_801E5E20[base + i];
        ChildPosition *first = actor->primary_children[i];
        ChildPosition *second = actor->secondary_children[i];
        int jitter = 0;
        if ((base == 0) | (base == 24)) {
            jitter = (s32)func_00022e60() % 15;
        }
        first->x1 = first->x2 = second->x1 = second->x2 = actor->world_x + offset->x + jitter;
        first->z1 = first->z2 = second->z1 = second->z2 = actor->world_z + offset->z;
        first->y1 = first->y2 = second->y1 = second->y2 = *(s16 *)&actor->world_y_bytes[2];
        first->x = second->x = actor->world_x + offset->x * 30;
        first->z = second->z = actor->world_z + offset->z * 30;
        first->y = second->y = *(s32 *)actor->world_y_bytes;
    }
}

void *func_00224D18(void *record, u8 *command)
{
    BattleRosterRecord *actor = record;
    BattleRosterRecord *other;
    s32 row, i;
    s32 primary, secondary, side, flag, variant;
    s32 secondary_class;
    if (!command[3]) {
        battle_roster_init_actor_from_army_member(actor, 0);
        row = D_801E5FE0[command[4]];
        actor->formation_column = 1;
    } else {
        battle_roster_init_actor_from_scenario_member(actor, 0);
        actor->battle_flags |= 0x500;
        row = D_801E5FD0[command[4]];
        actor->formation_column = 1;
    }
    actor->formation_row = row;
    actor->unknown98[CHILD_FLAGS] = command[1];
    actor->unknown98[CHILD_COUNT] = command[2];
    actor->unknown98[CHILD_SIDE] = command[3];
    actor->unknown98[CHILD_SELECTOR] = command[4];
    actor->unknown98[CHILD_FIELD_A9] = command[5];
    actor->unknown98[CHILD_FIELD_AA] = command[6];
    actor->hp = actor->unknown98[CHILD_COUNT] * (actor->max_hp / 3U);
    func_0020CBDC(actor, 0);
    func_00224AE0(actor);
    actor->member_index = 0;
    primary = actor->primary_class_id.word;
    secondary_class = actor->secondary_class_id.word;
    side = battle_actor_is_side_one(actor);
    flag = battle_actor_has_flag_10(actor);
    secondary = secondary_class;
    variant = battle_actor_find_weapon(actor);
    func_00207658(&primary, &secondary, &side, &flag, &variant, 1);
    for (i = 0; (u32)i < 3; i++) {
        if (((actor->unknown98[CHILD_FLAGS] >> 1) & 1) && actor->primary_children[i]) {
            func_001F0F6C(actor->primary_children[i]);
            func_001F102C(actor->secondary_children[i]);
        }
    }
    for (i = 0; i < 20; i++) {
        int opposing;
        other = battle_roster_lookup_actor(i);
        if (!other) {
            continue;
        }
        if (!actor->unknown98[CHILD_SIDE]) {
            opposing = battle_actor_is_side_one(other);
        } else {
            opposing = battle_actor_is_side_zero(other);
        }
        if (opposing) {
            other->battle_flags |= 0x800;
        }
    }
    return actor;
}
