#include "common/types.h"
#include "game/battle_roster_record.h"
#include "game/class_field_lookups.h"
#include "game/equipment_data.h"

typedef float f32;

extern s8 D_801F6A44[][7];
extern u8 D_801976D9;
extern s8 g_battle_terrain_movement_modifiers[7][27];
extern s8 g_battle_element_affinity_table[][5];
extern s8 g_battle_attack_row_modifiers[][3];

u8 D_801C9FA4(int formation_row);
int D_801C8D84(BattleRosterRecord *target);
int D_8016F580(int equipment_id);
int battle_compute_leader_class_bonus(BattleRosterRecord *actor);
u16 D_801C8FB8(void *actor);
unsigned char D_8016DBD8(int, int);
u8 D_8016D2FC(int primary_class_id, int secondary_class_id);
int equipment_is_weapon(int item_id);
float battle_compute_physical_attack_modifier(BattleRosterRecord *actor, BattleRosterRecord *target);
u8 D_8016D3A4(int primary_class_id, int secondary_class_id);
float battle_compute_target_defense_modifier(BattleRosterRecord *actor, BattleRosterRecord *target);
u8 D_8016D350(int primary_class_id, int secondary_class_id);
u8 D_8016D3F8(int primary_class_id, int secondary_class_id);
s8 D_8016F7EC(u16 id);
s8 D_8016F79C(u16 id);
s32 D_801C8B84(BattleRosterRecord *u);
s32 D_801C8E64(BattleRosterRecord *u);
s32 D_801C8E80(BattleRosterRecord *u);
s32 D_801C8E9C(BattleRosterRecord *u);
s32 D_801C8B68(BattleRosterRecord *u);
signed char D_8016F644(int);
s32 D_801C8C74(BattleRosterRecord *u);
int D_8016FEF4(signed short);

static inline float battle_element_adjustment(u32 element, BattleRosterRecord *actor)
{
    switch (element) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        break;
    case 11:
        element = 3;
        break;
    case 12:
        element = 4;
        break;
    case 9:
    case 13:
        element = 1;
        break;
    case 10:
    case 14:
        element = 2;
        break;
    default:
        element = 0;
        break;
    }

    if (element == 5) {
        return (actor->alignment - 50) * 0.1;
    }
    if (element == 6) {
        return (50 - actor->alignment) * 0.1;
    }
    return g_battle_element_affinity_table[element][actor->element];
}

static inline int battle_equipment_adjustment(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    int result = 0;

    if (D_801C8D84(target)) {
        if (actor->secondary_class_id.word == 20) {
            result = 5;
        } else {
            u8 slot0_flags = D_8016F580(actor->equipment_slot_0);
            u8 slot1_flags = D_8016F580(actor->equipment_slot_1);
            u8 slot2_flags = D_8016F580(actor->equipment_slot_2);
            u8 slot3_flags = D_8016F580(actor->equipment_slot_3);

            if ((slot0_flags | slot1_flags | slot2_flags | slot3_flags) & 1) {
                result = 5;
            }
        }
    }
    return result;
}

static inline int battle_equipment_element_adjustment(BattleRosterRecord *actor)
{
    u8 element = attack_get_effective_element((u8)actor->action_id, actor->equipment_slot_0,
                                              actor->equipment_slot_1, actor->equipment_slot_2,
                                              actor->equipment_slot_3);
    u8 equipment_element = equipment_get_element(D_801C8FB8(actor));

    switch (element) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        break;
    case 11:
        element = 3;
        break;
    case 12:
        element = 4;
        break;
    case 9:
    case 13:
        element = 1;
        break;
    case 10:
    case 14:
        element = 2;
        break;
    default:
        element = 0;
        break;
    }

    return D_801F6A44[equipment_element][element];
}

static float battle_compute_magic_attack_modifier(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    u8 element = attack_get_effective_element((u8)actor->action_id, actor->equipment_slot_0,
                                              actor->equipment_slot_1, actor->equipment_slot_2,
                                              actor->equipment_slot_3);
    u32 movement_index = class_get_movement_type(actor->primary_class_id.bytes.low,
                                                 actor->secondary_class_id.bytes.low);
    u32 mode = 15;
    float adjustment;
    u8 formation;
    int fatigue_penalty;

    movement_index = (movement_index - 1) % 7;
    if (!(D_801976D9 & 0x80)) {
        mode = D_801976D9;
    }
    mode %= 27;

    adjustment = g_battle_terrain_movement_modifiers[movement_index][mode];
    adjustment += battle_element_adjustment(element, actor);
    adjustment += battle_equipment_element_adjustment(actor);
    formation = D_801C9FA4(actor->formation_row);
    adjustment += g_battle_attack_row_modifiers[(u8)attack_get_category((u8)actor->action_id)][formation];
    adjustment += battle_equipment_adjustment(actor, target);
    adjustment += battle_compute_leader_class_bonus(actor);

    if (actor == 0 || actor->fatigue < 70) {
        fatigue_penalty = 0;
    } else if (actor->fatigue < 80) {
        fatigue_penalty = 5;
    } else if (actor->fatigue < 90) {
        fatigue_penalty = 18;
    } else {
        fatigue_penalty = 40;
    }
    return adjustment - fatigue_penalty;
}

f32 func_0023559C(BattleRosterRecord *actor)
{
    f32 base = battle_compute_leader_class_bonus(actor);
    s32 penalty = 0;
    if (actor != 0) {
        if (actor->fatigue >= 70) {
            if (actor->fatigue < 80) {
                penalty = 5;
            } else if (actor->fatigue < 90) {
                penalty = 18;
            } else {
                penalty = 40;
            }
        }
    }
    return base - penalty;
}

static f32 battle_compute_evasion_modifier(BattleRosterRecord *actor)
{
    u32 movement = D_8016DBD8((u8)actor->primary_class_id.word,
                               (u8)actor->secondary_class_id.word);
    u32 terrain;
    f32 modifier;
    s32 penalty;
    movement = (movement - 1) % 7;
    terrain = 15;
    if (!(D_801976D9 & 0x80)) {
        terrain = D_801976D9;
    }
    terrain %= 27;
    modifier = g_battle_terrain_movement_modifiers[movement][terrain];
    modifier += battle_compute_leader_class_bonus(actor);
    if (actor == 0 || actor->fatigue < 70) {
        penalty = 0;
    } else if (actor->fatigue < 80) {
        penalty = 5;
    } else if (actor->fatigue < 90) {
        penalty = 18;
    } else {
        penalty = 40;
    }
    return modifier - penalty;
}

static inline s8 item_bonus(u16 item_id, s8 (*get_bonus)(u16))
{
    return item_id != 0 ? get_bonus(item_id) : 0;
}

static inline s16 sum_equipment_bonus(BattleRosterRecord *actor, s8 (*get_bonus)(u16))
{
    s16 sum;

    if (actor == 0) {
        return 0;
    }
    sum = item_bonus(actor->equipment_slot_0, get_bonus);
    if (actor->equipment_slot_1 != 0) {
        sum += get_bonus(actor->equipment_slot_1);
    }
    if (actor->equipment_slot_2 != 0) {
        sum += get_bonus(actor->equipment_slot_2);
    }
    return actor->equipment_slot_3 != 0 ? sum + get_bonus(actor->equipment_slot_3) : sum;
}

static inline s16 weapon_strength_bonus(BattleRosterRecord *actor)
{
    u16 item_id;

    if (actor == 0) {
        return 0;
    }
    item_id = D_801C8FB8(actor);
    return item_id != 0 ? equipment_get_strength_bonus(item_id) : 0;
}

static inline s16 sum_non_weapon_strength_bonus(BattleRosterRecord *actor)
{
    s16 sum;

    if (!equipment_is_weapon(actor->equipment_slot_0)) {
        sum = equipment_get_strength_bonus(actor->equipment_slot_0);
    } else {
        sum = 0;
    }
    if (!equipment_is_weapon(actor->equipment_slot_1)) {
        sum += equipment_get_strength_bonus(actor->equipment_slot_1);
    }
    if (!equipment_is_weapon(actor->equipment_slot_2)) {
        sum += equipment_get_strength_bonus(actor->equipment_slot_2);
    }
    return !equipment_is_weapon(actor->equipment_slot_3)
        ? sum + equipment_get_strength_bonus(actor->equipment_slot_3)
        : sum;
}

int battle_compute_physical_attack_power(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    u8 base = D_8016D2FC((u8)actor->primary_class_id.word, (u8)actor->secondary_class_id.word);
    float power;

    power = (float)(base + weapon_strength_bonus(actor)) / 6.0f;
    power *= (float)(actor->strength + sum_non_weapon_strength_bonus(actor) + 50) / 50.0f;
    power *= (float)(actor->dexterity + sum_equipment_bonus(actor, equipment_get_dexterity_bonus) + 100) / 100.0f;
    power *= (battle_compute_physical_attack_modifier(actor, target) + 100.0f) / 100.0f;
    return power;
}

int battle_compute_physical_defense_power(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    float defense = D_8016D3A4((u8)target->primary_class_id.word, (u8)target->secondary_class_id.word) / 20.0f;

    defense *= (float)(target->vitality + sum_equipment_bonus(target, equipment_get_vitality_bonus) + 25) / 25.0f;
    defense *= (float)(target->strength + sum_equipment_bonus(target, equipment_get_strength_bonus) + 100) / 100.0f;
    defense *= (battle_compute_target_defense_modifier(actor, target) + 100.0f) / 100.0f;
    return defense;
}

int battle_compute_dexterity_attack_power(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    u8 base = D_8016D2FC((u8)actor->primary_class_id.word, (u8)actor->secondary_class_id.word);
    float power;

    power = (float)(base + sum_equipment_bonus(actor, equipment_get_dexterity_bonus)) / 6.0f;
    power *= (float)(actor->dexterity + 50) / 50.0f;
    power *= (float)(actor->vitality + sum_equipment_bonus(actor, equipment_get_vitality_bonus) + 100) / 100.0f;
    power *= (battle_compute_physical_attack_modifier(actor, target) + 100.0f) / 100.0f;
    return power;
}

int battle_compute_magic_attack_power(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    u8 base = D_8016D350((u8)actor->primary_class_id.word, (u8)actor->secondary_class_id.word);
    float power;

    power = (float)(base + sum_equipment_bonus(actor, equipment_get_intelligence_bonus)) / 6.0f;
    power *= (float)(actor->intelligence + 50) / 50.0f;
    power *= (float)(actor->mentality + sum_equipment_bonus(actor, equipment_get_mentality_bonus) + 100) / 100.0f;
    power *= (battle_compute_magic_attack_modifier(actor, target) + 100.0f) / 100.0f;
    return power;
}

int battle_compute_magic_defense_power(BattleRosterRecord *actor, BattleRosterRecord *target)
{
    float defense = D_8016D3F8((u8)target->primary_class_id.word, (u8)target->secondary_class_id.word) / 20.0f;

    defense *= (float)(target->mentality + sum_equipment_bonus(target, equipment_get_mentality_bonus) + 25) / 25.0f;
    defense *= (float)(target->intelligence + sum_equipment_bonus(target, equipment_get_intelligence_bonus) + 100) / 100.0f;
    defense *= (battle_compute_target_defense_modifier(actor, target) + 100.0f) / 100.0f;
    return defense;
}

/* The separate first-pair sum keeps KMC register allocation stable in func_002361EC. */
static inline short equipment_bonus(BattleRosterRecord *actor, signed char (*lookup)(unsigned short))
{
    short first_pair, sum;
    if (!actor)
        return 0;
    first_pair = item_bonus(actor->equipment_slot_0, lookup);
    if (actor->equipment_slot_1)
        first_pair += lookup(actor->equipment_slot_1);
    sum = first_pair;
    if (actor->equipment_slot_2)
        sum += lookup(actor->equipment_slot_2);
    return actor->equipment_slot_3 ? sum + lookup(actor->equipment_slot_3) : sum;
}

int func_002361EC(BattleRosterRecord *actor)
{
    float power = actor->dexterity + equipment_bonus(actor, equipment_get_dexterity_bonus) + 50;
    float adjustment;
    int penalty;

    power *= (float)(actor->agility + equipment_bonus(actor, equipment_get_agility_bonus) + 100) / 55.0f;
    adjustment = battle_compute_leader_class_bonus(actor);
    if (!actor || actor->fatigue < 70)
        penalty = 0;
    else if (actor->fatigue < 80)
        penalty = 5;
    else if (actor->fatigue < 90)
        penalty = 18;
    else
        penalty = 40;
    adjustment -= penalty;
    power *= (adjustment + 100.0f) / 100.0f;
    return power;
}

s32 battle_compute_evasion_power(BattleRosterRecord *actor)
{
    f32 power = actor->agility + sum_equipment_bonus(actor, D_8016F79C) + 50;
    power *= (f32)(actor->dexterity + sum_equipment_bonus(actor, D_8016F7EC) + 100) / 50.0f;
    power *= (battle_compute_evasion_modifier(actor) + 100.0f) / 100.0f;
    return power;
}

static inline s8 luck_item_bonus(u16 item_id)
{
    return item_id ? D_8016F644(item_id) : 0;
}

static inline s16 sum_luck_bonus(BattleRosterRecord *actor)
{
    s16 sum;

    if (!actor) {
        return 0;
    }
    sum = luck_item_bonus(actor->equipment_slot_0);
    if (actor->equipment_slot_1) {
        sum += D_8016F644(actor->equipment_slot_1);
    }
    if (actor->equipment_slot_2) {
        sum += D_8016F644(actor->equipment_slot_2);
    }
    return actor->equipment_slot_3 ? sum + D_8016F644(actor->equipment_slot_3) : sum;
}

s32 battle_compute_hit_chance(BattleRosterRecord *actor, BattleRosterRecord *target, s32 numerator, s32 denominator)
{
    s32 chance;
    s32 actor_luck;
    if (D_801C8E9C(target) != 0 || D_801C8E80(target) != 0 || D_801C8E64(target) != 0) {
        return 100;
    }
    if (D_801C8C74(target) != 0) {
        return 100;
    }
    actor_luck = actor->luck + sum_luck_bonus(actor);
    chance = (f32)numerator / (f32)denominator * (f32)(actor_luck - (target->luck + sum_luck_bonus(target)) + 100);
    if (D_801C8B84(actor) != 0) {
        chance += 10;
    }
    if (chance < 0) {
        chance = 0;
    }
    if (chance > 100) {
        chance = 100;
    }
    if (D_8016FEF4(0xB2) != 0 && D_801C8B84(actor) != 0) {
        return 100;
    }
    if (D_8016FEF4(0xB2) != 0) {
        if (D_801C8B68(actor) != 0) {
            return 0;
        }
    }
    return chance;
}

s32 func_0023683C(u8 first, u8 second)
{
    s32 difference;
    if (first == 0 || second == 0) {
        return 0;
    }
    if (first == 7 || second == 7) {
        return 0;
    }
    if (first == 8 || second == 8) {
        return 0;
    }
    if (first == 15 || second == 15) {
        return 0;
    }
    if ((u8)(first - 5) < 2) {
        if ((u8)(second - 5) < 2) {
            return (first != second) ? -1 : 1;
        }
        return 0;
    }
    if ((u8)(second - 5) < 2) {
        return 0;
    }
    if (first >= 9) {
        first = (first - 9) % 4 + 1;
    }
    if (second >= 9) {
        second = (second - 9) % 4 + 1;
    }
    difference = first - second;
    if (difference <= 0) {
        difference = second - first;
    }
    return 1 - difference;
}
