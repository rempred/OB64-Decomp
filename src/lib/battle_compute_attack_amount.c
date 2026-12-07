#include "game/battle_record_flag.h"
#include "game/battle_roster_types.h"

typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef signed short s16;
typedef unsigned int u32;
typedef struct InputRecord { u8 bytes[16]; } InputRecord;

extern const InputRecord g_battle_action_table[];
extern s8 D_801F6A14[][5];
extern int battle_compute_physical_defense_power(BattleRosterRecord *, BattleRosterRecord *);
extern int battle_compute_magic_defense_power(BattleRosterRecord *, BattleRosterRecord *);
extern u8 D_8016E470(int, int, int, int, u16);
extern u8 class_get_physical_resistance(int, int);
extern s8 equipment_get_physical_resistance_bonus(int);
extern u8 class_get_air_resistance(int, int);
extern s8 equipment_get_air_resistance_bonus(int);
extern u8 class_get_fire_resistance(int, int);
extern s8 equipment_get_fire_resistance_bonus(int);
extern u8 class_get_earth_resistance(int, int);
extern s8 equipment_get_earth_resistance_bonus(int);
extern u8 class_get_water_resistance(int, int);
extern s8 equipment_get_water_resistance_bonus(int);
extern u8 class_get_virtue_resistance(int, int);
extern s8 equipment_get_virtue_resistance_bonus(int);
extern u8 class_get_bane_resistance(int, int);
extern s8 equipment_get_bane_resistance_bonus(int);
extern s8 equipment_get_luck_bonus(int);
extern int D_801CD108(int);
extern int event_flag_test(s16);

#define DEFINE_EQUIPMENT_SUM(name, first_bonus, getter) \
    static inline s8 first_bonus(u16 id) { return id ? getter(id) : 0; } \
    static inline s16 name(BattleRosterRecord *unit) \
    { \
        s16 sum; \
        if (!unit) return 0; \
        sum = first_bonus(unit->equipment_slot_0); \
        if (unit->equipment_slot_1) sum += getter(unit->equipment_slot_1); \
        if (unit->equipment_slot_2) sum += getter(unit->equipment_slot_2); \
        return unit->equipment_slot_3 ? sum + getter(unit->equipment_slot_3) : sum; \
    }

DEFINE_EQUIPMENT_SUM(equipment_sum_F83C, first_bonus_F83C, equipment_get_physical_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F854, first_bonus_F854, equipment_get_air_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F86C, first_bonus_F86C, equipment_get_fire_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F884, first_bonus_F884, equipment_get_earth_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F89C, first_bonus_F89C, equipment_get_water_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F8B4, first_bonus_F8B4, equipment_get_virtue_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F8CC, first_bonus_F8CC, equipment_get_bane_resistance_bonus)
DEFINE_EQUIPMENT_SUM(equipment_sum_F644, first_bonus_F644, equipment_get_luck_bonus)

static inline float element_adjustment(u32 element, BattleRosterRecord *target)
{
    switch (element) {
    case 1: case 2: case 3: case 4: case 5: case 6:
        break;
    case 11:
        element = 3;
        break;
    case 12:
        element = 4;
        break;
    case 9: case 13:
        element = 1;
        break;
    case 10: case 14:
        element = 2;
        break;
    default:
        element = 0;
        break;
    }
    if (element == 5)
        return (target->alignment - 50) * 0.1;
    if (element == 6)
        return (50 - target->alignment) * 0.1;
    return D_801F6A14[element][target->element];
}

#define LOWER_BOUND(value, minimum) ((value) > (minimum) ? (value) : (minimum))
#define UPPER_BOUND(value, maximum) ((value) < (maximum) ? (value) : (maximum))

int battle_compute_attack_amount(BattleRosterRecord *actor, BattleRosterRecord *target, float power,
                  int secondary, int fixed_amount, int flags)
{
    float defense, resistance, luck_difference, variation;
    int actor_luck, amount;
    u8 element;

    if (!secondary) {
        switch (g_battle_action_table[actor->action_id].bytes[4]) {
        case 7: power *= 1.5; break;
        case 8: power *= 1.6; break;
        }
    } else {
        switch (g_battle_action_table[actor->action_id].bytes[8]) {
        case 7: power *= 1.5; break;
        case 8: power *= 1.6; break;
        }
    }
    defense = actor->action_kind == 3 ? battle_compute_magic_defense_power(actor, target) : battle_compute_physical_defense_power(actor, target);
    element = D_8016E470((u8)actor->action_id, actor->equipment_slot_0,
                         actor->equipment_slot_1, actor->equipment_slot_2, actor->equipment_slot_3);
    switch (element) {
    case 0:
        resistance = class_get_physical_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F83C(target);
        break;
    case 1: case 9: case 13:
        resistance = class_get_air_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F854(target);
        resistance += element_adjustment(element, target);
        break;
    case 2: case 10: case 14:
        resistance = class_get_fire_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F86C(target);
        resistance += element_adjustment(element, target);
        break;
    case 3: case 11:
        resistance = class_get_earth_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F884(target);
        resistance += element_adjustment(element, target);
        break;
    case 4: case 12:
        resistance = class_get_water_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F89C(target);
        resistance += element_adjustment(element, target);
        break;
    case 5:
        resistance = class_get_virtue_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F8B4(target);
        resistance += element_adjustment(5, target);
        break;
    case 6:
        resistance = class_get_bane_resistance(target->primary_class_id.bytes.low, target->secondary_class_id.bytes.low);
        resistance += equipment_sum_F8CC(target);
        resistance += element_adjustment(6, target);
        break;
    default:
        resistance = 0.0f;
        break;
    }
    resistance = UPPER_BOUND(LOWER_BOUND(resistance, 0.0f), 100.0f);
    if (flags & 1)
        resistance = 0.0f;
    actor_luck = actor->luck + equipment_sum_F644(actor);
    luck_difference = actor_luck - (target->luck + equipment_sum_F644(target));
    variation = (D_801CD108(10) + 100) / 100.0;
    if (flags & 2)
        variation = 1.0f;
    amount = (power - defense + luck_difference) * (100.0f - resistance) / 100.0f * variation;
    if (!secondary) {
        switch (g_battle_action_table[actor->action_id].bytes[4]) {
        case 5: amount = power / 6.0f; break;
        case 2: amount /= 2; break;
        case 3: amount = (u16)(actor->hp / 20); break;
        case 4: amount = target->hp / 2; break;
        case 6: amount = fixed_amount; break;
        case 9: amount = actor->hp / 2; break;
        case 10: amount *= 0.8; break;
        }
    } else {
        switch (g_battle_action_table[actor->action_id].bytes[8]) {
        case 5: amount = power / 6.0f; break;
        case 2: amount /= 2; break;
        case 3: amount = (u16)(actor->hp / 20); break;
        case 4: amount = target->hp / 2; break;
        case 6: amount = fixed_amount; break;
        case 9: amount = actor->hp / 2; break;
        case 10: amount *= 0.8; break;
        }
    }
    if (amount < 1)
        amount = 1;
    if (amount > 9999)
        amount = 9999;
    if (event_flag_test(0xB2) && battle_actor_is_side_zero(actor)) {
        return UPPER_BOUND(LOWER_BOUND(amount * 4, 0), 9999);
    }
    if (event_flag_test(0xB2) && battle_actor_is_side_one(actor))
        return 0;
    return amount;
}

