#include "game/battle_dispatch_descriptor.h"
#include "game/battle_roster_record.h"

extern void *battle_roster_lookup_actor(unsigned int index);
extern int battle_compute_dexterity_attack_power(BattleRosterRecord *, BattleRosterRecord *);
extern int battle_compute_magic_attack_power(BattleRosterRecord *, BattleRosterRecord *);

static inline void collect_powers(BattleRosterRecord *first, BattleRosterRecord *second,
                                  BattleRosterRecord *third, BattleRosterRecord *target,
                                  int *power0, int *power1, int *power2)
{
    int highest, middle, lowest, swap;
    if ((unsigned int)(first->action_kind - 4) < 2) {
        highest = first ? battle_compute_dexterity_attack_power(first, target) : 0;
        middle = second ? battle_compute_dexterity_attack_power(second, target) : 0;
        lowest = third ? battle_compute_dexterity_attack_power(third, target) : 0;
    } else {
        highest = first ? battle_compute_magic_attack_power(first, target) : 0;
        middle = second ? battle_compute_magic_attack_power(second, target) : 0;
        lowest = third ? battle_compute_magic_attack_power(third, target) : 0;
    }
    if (highest < middle) {
        swap = highest;
        highest = middle;
        middle = swap;
        if (middle < lowest) {
            swap = middle;
            middle = lowest;
            lowest = swap;
            if (highest < middle)
                swap = highest;
            highest = middle;
            middle = swap;
        }
    } else if (middle < lowest) {
        swap = middle;
        middle = lowest;
        lowest = swap;
        if (highest < middle)
            swap = highest;
        highest = middle;
        middle = swap;
    }
    *power0 = highest;
    *power1 = middle;
    *power2 = lowest;
}

void battle_evaluate_combined_attack_amounts(DispatchDescriptor *descriptor, BattleRosterRecord *first,
                   BattleRosterRecord *second, BattleRosterRecord *third)
{
    int average, i, flags = 0;

    if (first) {
        average = func_002361EC(first);
        if (second) {
            average += func_002361EC(second);
            if (third) {
                average += func_002361EC(third);
                average /= 3;
            } else {
                average /= 2;
            }
        }
    } else {
        average = 0;
    }
    if (descriptor->header[1] == 2)
        flags |= 1;
    for (i = 0; i < descriptor->count; i++) {
        BattleRosterRecord *target;
        int power[3];
        int amount, modifier;

        if (descriptor->ids[i] >= 20)
            continue;
        target = battle_roster_lookup_actor(descriptor->ids[i]);
        collect_powers(first, second, third, target, &power[0], &power[1], &power[2]);
#define COMBINED_AMOUNT(base) battle_compute_attack_amount(first, target, (float)(base), 0, 0, flags)
        amount = 0;
        switch (descriptor->bytes[i]) {
        case 0: amount = COMBINED_AMOUNT(power[0]); break;
        case 1: amount = COMBINED_AMOUNT(power[0] / 2); break;
        case 2: amount = COMBINED_AMOUNT(power[0] + power[1] / 2); break;
        case 3: amount = COMBINED_AMOUNT((power[0] + power[1] + power[2]) / 2); break;
        case 4: amount = COMBINED_AMOUNT(power[0] + power[1]); break;
        case 5: amount = COMBINED_AMOUNT(power[0] + power[1] + power[2] / 2); break;
        case 6: amount = COMBINED_AMOUNT(power[0] + power[1] + power[2]); break;
        case 7: amount = COMBINED_AMOUNT((power[0] + power[1]) / 2); break;
        case 8: amount = COMBINED_AMOUNT((power[0] + power[1]) / 4); break;
        case 9: amount = COMBINED_AMOUNT(power[0]) / 2; break;
        }
#undef COMBINED_AMOUNT
        modifier = 0;
        switch (descriptor->halfwords[i]) {
        case 0: modifier = average; break;
        case 1: modifier = 0; break;
        case 2: modifier = 100; break;
        }
        descriptor->values[i] = amount;
        descriptor->halfwords[i] = modifier;
    }
}
